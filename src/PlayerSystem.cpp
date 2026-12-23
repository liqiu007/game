// 模块说明：账户与存档。一个昵称对应一个文本存档（文件名是昵称的 UTF-16 十六进制）。
// 关键流程：loginInDirectories() 探测可写目录 → 读最新一份旧档 → 迁移写回 → complete() 记录通关。
// 存档目录候选顺序：%LOCALAPPDATA% → 程序目录 saves → 当前目录 saves → 临时目录。
// 写盘使用临时文件 + MoveFileExW 原子替换；失败会置 lastSaveFailed，由 Game.cpp 的 HUD 红字提示。
// 玩家系统：昵称映射到独立文件，内存保留当前玩家，原子落盘保存进度和账户。
// 存档目录在登录时按候选顺序探测可写位置：默认在 %LOCALAPPDATA%，受限进程（例如被沙箱或代理启动）
// 会自动改用程序目录、当前目录或临时目录，避免通关后写入失败却没有任何界面提示。
#include "Account.h"
#include <windows.h>
#include <fstream>
#include <cstdlib>
#include <algorithm>
#include <climits>
#include <vector>
namespace game {
namespace {
// 每份档案最多记录 15 关的最高星级和最高分，与关卡总数保持一致。
constexpr int SlotCount = 15;

// 读取环境变量；未设置或为空时返回空路径，由调用方决定是否跳过该候选目录。
std::filesystem::path environmentPath(const wchar_t* name) {
    wchar_t* value = nullptr; std::size_t length = 0;
    _wdupenv_s(&value, &length, name);
    std::filesystem::path result;
    if (value && *value) result = value;
    std::free(value);
    return result;
}

// 程序所在目录：默认目录不可写时，优先在安装位置旁边建立 saves/players。
std::filesystem::path executableDirectory() {
    wchar_t buffer[MAX_PATH]{};
    const DWORD length = GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) return {};
    return std::filesystem::path(buffer).parent_path();
}

// 探测目录是否真的可写：建立目录、写入探测文件再删除；任何一步失败都视为不可写。
bool writableDirectory(const std::filesystem::path& directory) {
    if (directory.empty()) return false;
    std::error_code error;
    std::filesystem::create_directories(directory, error);
    if (error) return false;
    const auto probe = directory / L".save-probe";
    {
        std::ofstream file(probe, std::ios::trunc);
        file << '1'; file.flush();
        if (!file) { std::filesystem::remove(probe, error); return false; }
    }
    std::filesystem::remove(probe, error);
    return true;
}

// 候选存档目录顺序：系统用户目录 → 程序目录 → 当前目录 → 临时目录；重复路径只保留一次。
std::vector<std::filesystem::path> candidateDirectories() {
    std::vector<std::filesystem::path> candidates;
    // 只追加非空且尚未出现过的路径，避免同一位置被探测两次。
    const auto push = [&candidates](const std::filesystem::path& value) {
        if (value.empty()) return;
        if (std::find(candidates.begin(), candidates.end(), value) == candidates.end()) candidates.push_back(value);
    };
    push(environmentPath(L"LOCALAPPDATA") / L"IWannaGame" / L"players");
    push(executableDirectory() / L"saves" / L"players");
    std::error_code error;
    const auto working = std::filesystem::current_path(error);
    if (!error) push(working / L"saves" / L"players");
    push(environmentPath(L"TEMP") / L"IWannaGame" / L"players");
    return candidates;
}

// 昵称转文件名：去掉首尾空格，最多 20 字，用 UTF-16 十六进制编码，任何昵称都不能形成路径。
bool encodeNickname(const std::wstring& name, std::wstring& clean, std::wstring& key) {
    const auto first = name.find_first_not_of(L" ");
    if (first == std::wstring::npos) return false;
    clean = name.substr(first, name.find_last_not_of(L" ") - first + 1);
    if (clean.size() > 20) return false;
    key.clear();
    for (wchar_t c : clean) {
        if (c < 32) return false;
        for (int shift : {12, 8, 4, 0}) key += L"0123456789abcdef"[(c >> shift) & 15];
    }
    return true;
}
// 校验配色编号是否属于合法且已解锁的鲸鱼娘配色（0 深海蓝、1 海盐青、2 暮光紫、6 暖阳金、7 玫瑰红）。
bool validEquippedPalette(int palette, int ownedMask) {
    if (palette == 0 || palette == 1 || palette == 2) return true;
    if (palette == 6) return (ownedMask & 1) != 0;
    if (palette == 7) return (ownedMask & 2) != 0;
    return false;
}

// 只读检索：在候选目录链中查找该编码键对应的最后一次写入存档路径，不创建任何目录或临时探测文件。
std::filesystem::path findNewestProfileFile(const std::wstring& key, const std::vector<std::filesystem::path>& directories) {
    std::filesystem::path newestFile;
    std::filesystem::file_time_type newestTime = std::filesystem::file_time_type::min();
    for (const auto& folder : directories) {
        if (folder.empty()) continue;
        const auto file = folder / (key + L".txt");
        std::error_code error;
        if (!std::filesystem::exists(file, error) || error) continue;
        const auto stamp = std::filesystem::last_write_time(file, error);
        if (error) continue;
        if (newestFile.empty() || stamp > newestTime) { newestFile = file; newestTime = stamp; }
    }
    return newestFile;
}

// 只读解析：将磁盘存档解析并校验至 candidate，兼容版本 2～6 及可选尾部装备配色字段。
bool parseProfileFile(const std::filesystem::path& file, Account& candidate) {
    std::ifstream input(file);
    int version = 0;
    if (!(input >> version >> candidate.coins >> candidate.owned >> candidate.unlocked) ||
        (version < 2 || version > 6) || candidate.coins < 0 || candidate.owned < 0 || candidate.owned > 3 ||
        candidate.unlocked < 1 || candidate.unlocked > (version == 2 ? 5 : SlotCount)) return false;
    // 版本 4 在原有账户字段之后追加养成数据；旧版本按全零养成进度兼容读取。
    if (version >= 4) {
        if (!(input >> candidate.riceMask >> candidate.attributePoints >>
            candidate.speedUpgrades >> candidate.jumpUpgrades)) return false;
        const int maxMask = (1 << SlotCount) - 1;
        if (candidate.riceMask < 0 || candidate.riceMask > maxMask ||
            candidate.attributePoints < 0 || candidate.speedUpgrades < 0 || candidate.jumpUpgrades < 0)
            return false;
        int earned = 0;
        for (int bit = 0; bit < SlotCount; ++bit) earned += (candidate.riceMask >> bit) & 1;
        // 当前版本只有白饭一种点数来源，因此已分配点数 + 剩余点数必须等于已领取白饭数。
        if (candidate.attributePoints + candidate.speedUpgrades + candidate.jumpUpgrades != earned) return false;
    }
    // 版本 5 在养成字段后追加商店手榴弹数量；版本 4 存档没有该字段，按 0 枚兼容。
    if (version >= 5 && (!(input >> candidate.grenades) || candidate.grenades < 0)) return false;
    // 版本 6 保存昵称库存；旧档保留默认的零瓶。
    if (version >= 6 && (!(input >> candidate.potions) || candidate.potions < 0 || candidate.potions > Account::PotionLimit)) return false;
    for (int i = 0; i < (version == 2 ? 5 : SlotCount); ++i)
        if (!(input >> candidate.bestStars[i] >> candidate.bestScores[i]) ||
            candidate.bestStars[i] < 0 || candidate.bestStars[i] > 3 || candidate.bestScores[i] < 0) return false;
    // 未显式保存装备配色的旧档按已购最高档商店配色回推，存在尾部配色字段时以实际装备值为准。
    candidate.equippedPalette = (candidate.owned & 2) ? 7 : ((candidate.owned & 1) ? 6 : 0);
    int savedPalette = -1;
    if (input >> savedPalette) {
        if (!validEquippedPalette(savedPalette, candidate.owned)) return false;
        candidate.equippedPalette = savedPalette;
    }
    return true;
}
}

LoginPreview Account::preview(const std::wstring& name, std::filesystem::path root) {
    if (!root.empty()) return previewInDirectories(name, {root});
    return previewInDirectories(name, candidateDirectories());
}

LoginPreview Account::previewInDirectories(const std::wstring& name, const std::vector<std::filesystem::path>& directories) {
    LoginPreview result;
    const auto first = name.find_first_not_of(L" ");
    result.empty = (first == std::wstring::npos);
    std::wstring clean, key;
    if (!encodeNickname(name, clean, key)) return result;
    result.validName = true;
    const auto newestFile = findNewestProfileFile(key, directories);
    if (newestFile.empty()) return result;

    Account candidate;
    candidate.nickname = clean;
    if (!parseProfileFile(newestFile, candidate)) {
        result.corrupted = true;
        return result;
    }
    result.exists = true;
    // unlocked 表示当前开放到的最大关号（1..15）：前 14 关通关即推高 unlocked，第 15 关通过最高星或最高分判断是否已通关。
    const bool finalCleared = candidate.unlocked >= SlotCount && (candidate.bestStars[SlotCount - 1] > 0 || candidate.bestScores[SlotCount - 1] > 0);
    result.clearedLevels = std::clamp(candidate.unlocked - 1, 0, SlotCount - 1) + (finalCleared ? 1 : 0);
    int stars = 0;
    for (int s : candidate.bestStars) stars += s;
    result.totalStars = stars;
    result.coins = candidate.coins;
    result.palette = candidate.equippedPalette;
    return result;
}

bool Account::login(const std::wstring& name, std::filesystem::path root) {
    // 显式传入目录时只使用该目录（测试与调试）；正常启动使用完整候选链。
    if (!root.empty()) return loginInDirectories(name, {root});
    return loginInDirectories(name, candidateDirectories());
}

bool Account::loginInDirectories(const std::wstring& name, const std::vector<std::filesystem::path>& directories) {
    std::wstring clean, key;
    if (!encodeNickname(name, clean, key)) return false;
    if (directories.empty()) return false;
    // 第一步：在候选目录里挑出最后写入的一份存档来读取。同一台机器上普通启动和沙箱启动
    // 可能把进度写到不同目录，取最新一份才不会让新解锁被旧档案覆盖回去。
    Account candidate;
    candidate.nickname = clean;
    const auto newestFile = findNewestProfileFile(key, directories);
    if (!newestFile.empty() && !parseProfileFile(newestFile, candidate)) return false;
    // 第二步：选择第一个可写目录作为写入位置；全部不可写时登录失败，由主循环弹窗提示玩家。
    std::filesystem::path chosen;
    for (const auto& folder : directories) {
        if (writableDirectory(folder)) { chosen = folder; break; }
    }
    if (chosen.empty()) return false;
    candidate.directory = chosen;
    candidate.path = chosen / (key + L".txt");
    candidate.fallbackDirectory = directories.size() > 1 && chosen != directories.front();
    candidate.ready = true;
    // 第三步：新档立即建立文件；旧档写入选中目录即完成迁移，并把旧版本统一升级为版本 5。
    if (!candidate.save(candidate.coins, candidate.owned)) return false;
    *this = candidate;
    return true;
}

bool Account::save(int balance, int items) {
    // 完整档案写入临时文件后替换，失败不修改余额，并记录失败供界面提示。
    if (!ready || balance < 0 || items < 0 || items > 3) return false;
    std::error_code error;
    std::filesystem::create_directories(path.parent_path(), error);
    if (error) { lastSaveFailed = true; return false; }
    auto temporary = path; temporary += L".tmp";
    {
        std::ofstream file(temporary, std::ios::trunc);
        // 版本 6：在手榴弹库存后追加药水数量，保持旧版本可向上迁移。
        file << 6 << ' ' << balance << ' ' << items << ' ' << unlocked << ' '
            << riceMask << ' ' << attributePoints << ' ' << speedUpgrades << ' ' << jumpUpgrades
            << ' ' << grenades << ' ' << potions;
        for (int i = 0; i < SlotCount; ++i) file << ' ' << bestStars[i] << ' ' << bestScores[i];
        // 在十五关星级/最高分之后追加当前装备配色，既保持版本 6 前序字段位置不变，又支持登录页实时还原外观。
        const int safePalette = validEquippedPalette(equippedPalette, items) ? equippedPalette : 0;
        file << ' ' << safePalette;
        file.flush();
        if (!file) { lastSaveFailed = true; return false; }
    }
    if (!MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        lastSaveFailed = true; return false;
    }
    coins = balance; owned = items; equippedPalette = validEquippedPalette(equippedPalette, items) ? equippedPalette : 0;
    lastSaveFailed = false; return true;
}

bool Account::earn(int amount) { return amount > 0 && amount <= INT_MAX - coins && save(coins + amount, owned); }

bool Account::buy(int item) {
    // 已拥有物品只切换为当前装备配色，不重复支付；新购成功后自动装备并落盘。
    if (item < 0 || item > 1 || !ready) return false;
    const int targetPalette = 6 + item;
    if (owned & (1 << item)) return equipPalette(targetPalette);
    const int price = item == 0 ? 30 : 50;
    if (coins < price) return false;
    const int previousPalette = equippedPalette;
    equippedPalette = targetPalette;
    if (save(coins - price, owned | (1 << item))) return true;
    equippedPalette = previousPalette;
    return false;
}

bool Account::equipPalette(int palette) {
    if (!ready || !validEquippedPalette(palette, owned)) return false;
    if (equippedPalette == palette) return true;
    const int previousPalette = equippedPalette;
    equippedPalette = palette;
    if (save(coins, owned)) return true;
    equippedPalette = previousPalette;
    return false;
}

bool Account::awardRice(int chapter) {
    // 同一关的白饭只兑换一次；重复进入不会刷点。
    if (!ready || chapter < 0 || chapter >= SlotCount) return false;
    const int bit = 1 << chapter;
    if (riceMask & bit) return false;
    const Account previous = *this;
    riceMask |= bit;
    ++attributePoints;
    if (save(coins, owned)) return true;
    *this = previous;
    return false;
}

bool Account::spendAttribute(int kind) {
    // 0 = 移速，1 = 弹跳；先改内存再原子落盘，失败完整回滚。
    if (!ready || kind < 0 || kind > 1 || attributePoints <= 0) return false;
    const Account previous = *this;
    --attributePoints;
    if (kind == 0) ++speedUpgrades; else ++jumpUpgrades;
    if (save(coins, owned)) return true;
    *this = previous;
    lastSaveFailed = true;
    return false;
}

bool Account::resetUpgrades() {
    // 选择退点后再把已投入的点数转回可用余额，属性重新从 10 开始。
    // 只改内存并在落盘成功后生效；没有可退点数时返回 false，避免产生无意义写盘。
    if (!ready || speedUpgrades + jumpUpgrades <= 0) return false;
    const Account previous = *this;
    attributePoints += speedUpgrades + jumpUpgrades;
    speedUpgrades = 0;
    jumpUpgrades = 0;
    if (save(coins, owned)) return true;
    *this = previous;
    lastSaveFailed = true;
    return false;
}

bool Account::buyPotion() {
    // 使用原有账户存盘事务；写入失败时还原余额与库存。
    if (!ready || coins < PotionPrice || potions >= PotionLimit) return false;
    const Account previous = *this;
    coins -= PotionPrice;
    ++potions;
    if (save(coins, owned)) return true;
    *this = previous;
    return false;
}

bool Account::usePotion() {
    // 成功保存后才允许世界激活效果。
    if (!ready || potions <= 0) return false;
    --potions;
    if (save(coins, owned)) return true;
    ++potions;
    return false;
}

bool Account::buyGrenade() {
    // 商店补给：每枚固定 20 金币，购买次数不设上限；落盘失败时金币和库存一起回滚。
    constexpr int price = 20;
    if (!ready || coins < price) return false;
    const Account previous = *this;
    coins -= price;
    ++grenades;
    if (save(coins, owned)) return true;
    *this = previous;
    return false;
}

bool Account::useGrenade() {
    // 投掷消耗：先减库存再保存；失败回滚，避免库存与磁盘状态分叉。
    if (!ready || grenades <= 0) return false;
    const Account previous = *this;
    --grenades;
    if (save(coins, owned)) return true;
    *this = previous;
    return false;
}

bool Account::returnToChapterEleven() {
    // 不给低进度账号越级解锁；写入失败也不能把内存误当成已保存。
    if (unlocked <= 11) return true;
    const int oldUnlocked = unlocked;
    unlocked = 11;
    if (save(coins, owned)) return true;
    unlocked = oldUnlocked;
    return false;
}

bool Account::complete(int chapter, int stars, int score) {
    // 只接受已经开放的关卡；任何星数通关都解锁下一关，最高纪录只增不减。
    if (!ready || chapter < 0 || chapter >= unlocked || chapter > 14 || stars < 0 || stars > 3 || score < 0) return false;
    const Account previous = *this;
    unlocked = std::max(unlocked, std::min(15, chapter + 2));
    bestStars[chapter] = std::max(bestStars[chapter], stars);
    bestScores[chapter] = std::max(bestScores[chapter], score);
    if (save(coins, owned)) return true;
    *this = previous; return false;
}
}
