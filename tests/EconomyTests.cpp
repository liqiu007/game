// 金币、重生费用与伪随机回归：验证单次领取、原子扣费、耗尽限制和随机参数稳定性。
#include "World.h"
#include "Account.h"
#include "Controls.h"
#include "Combat.h"
#include <windows.h>
#include <fstream>
#include "Menu.h"
#include "DisplayLayout.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <set>
#include <stdexcept>

namespace game {
namespace {
void expect(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
void ticks(World& w, int count, Input input = {}) { for (int i = 0; i < count; ++i) w.update(input, FixedStep); }
bool sameParameters(const SpikeActivity& a, const SpikeActivity& b) {
    if (a.traps.size() != b.traps.size()) return false;
    for (std::size_t i = 0; i < a.traps.size(); ++i)
        if (a.traps[i].triggerDistance != b.traps[i].triggerDistance || a.traps[i].extensionSpeed != b.traps[i].extensionSpeed) return false;
    return true;
}
}
// 用独立昵称模拟闯关攒点、继续无尽、再回闯关，整个过程只保留一本账。
static void checkSharedGrowth(const std::filesystem::path& folder) {
    Account profile;
    expect(profile.login(L"共享属性", folder) && profile.awardRice(0) && profile.awardRice(1) &&
        profile.spendAttribute(0), "Campaign point setup failed");
    World road;
    road.load(0, true);
    road.applyGrowth(profile);
    expect(profile.attributePoints == 1 && std::abs(road.speedStat - 10.618f) < 0.001f &&
        road.jumpStat == 10, "Endless lost campaign allocation or spare point");

    // 两个小按钮之间留有空隙。落盘失败时不加属性，也不吞掉余额。
    expect(growthButtonAt(531, 568) == 0 && growthButtonAt(721, 590) == 1 &&
        growthButtonAt(625, 572) == -1 && growthButtonAt(600, 600) == -1, "Growth hitboxes");
    Account blocked = profile;
    blocked.path = profile.path / "invalid.txt";
    expect(!road.trySpendAttribute(blocked, 1) && blocked.lastSaveFailed && blocked.attributePoints == 1 &&
        blocked.jumpUpgrades == 0 && road.jumpStat == 10, "Failed save consumed a shared point");
    expect(road.trySpendAttribute(profile, 1) && profile.attributePoints == 0 &&
        !road.trySpendAttribute(profile, 0), "Endless must spend exactly one point");
    World base;
    base.load(0, true);
    base.update({false, true, true}, FixedStep);
    road.update({false, true, true}, FixedStep);
    expect(road.player.vx > base.player.vx && road.player.vy < base.player.vy, "Shared perks did not affect motion");

    // 恢复旧无尽快照时，以昵称最新的闯关分配为准，距离与位置不受影响。
    const World snapshot = road;
    Account reopened;
    expect(reopened.login(L"共享属性", folder) && reopened.attributePoints == 0 &&
        reopened.speedUpgrades == 1 && reopened.jumpUpgrades == 1, "Endless allocation lost on reload");
    road.load(2);
    road.applyGrowth(reopened);
    expect(road.jumpStat == snapshot.jumpStat && reopened.awardRice(2) &&
        road.trySpendAttribute(reopened, 0) && reopened.awardRice(3), "Campaign did not share points");
    road = snapshot;
    road.applyGrowth(reopened);
    road.applyGrowth(reopened);
    expect(std::abs(road.speedStat - 11.236f) < 0.001f && road.jumpStat == snapshot.jumpStat &&
        road.player.body.x == snapshot.player.body.x && road.scoring.total() == snapshot.scoring.total() &&
        reopened.attributePoints == 1, "Resume lost progress or duplicated growth");

    // 无尽重生继续沿用“保留分配”的选择，退款后仍在同一账户里使用。
    road.die(L"无尽重生保留");
    expect(!road.trySpendAttribute(reopened, 0) && road.applyDeathAction(DeathAction::Respawn, reopened, true) &&
        reopened.attributePoints == 1 && reopened.speedUpgrades == 2, "Endless retention failed");
    road.die(L"无尽重生退点");
    expect(road.applyDeathAction(DeathAction::Respawn, reopened, false) && reopened.attributePoints == 4 &&
        road.speedStat == 10 && road.jumpStat == 10 && !reopened.awardRice(0), "Endless refund duplicated points");
    expect(road.trySpendAttribute(reopened, 0) && reopened.attributePoints == 3, "Refunded points unavailable");
    std::filesystem::remove(profile.path);
}

void runEconomyTests() {
        // 玩家昵称隔离、解锁持久化与空昵称验证，测试不接触真实玩家目录。
    // 同一进程号可能被系统重复使用，避免读取过去中断测试遗留的档案。
    const auto testId = std::to_string(GetCurrentProcessId()) + "-" + std::to_string(GetTickCount64());
    // 测试程序旁边的目录可写时优先使用，避免受系统临时目录权限影响。
    wchar_t executable[MAX_PATH]{};
    GetModuleFileNameW(nullptr, executable, MAX_PATH);
    auto testRoot = std::filesystem::path(executable).parent_path();
    std::error_code probeError;
    const auto probe = testRoot / ("game-probe-" + testId);
    if (std::filesystem::create_directory(probe, probeError))
        std::filesystem::remove(probe, probeError);
    else
        testRoot = std::filesystem::temp_directory_path();
    const auto folder = testRoot / ("game-profiles-" + testId);
    checkSharedGrowth(folder);
    // 音频偏好保存到临时目录，验证重新启动时能还原两个独立开关。
    const auto audioFile = folder / "audio.txt";
    AudioSettings preferences, reopened;
    preferences.music = false;
    expect(preferences.save(audioFile), "Audio preference save failed");
    reopened.load(audioFile);
    expect(!reopened.music && reopened.effects, "Music preference not restored");
    preferences.music = true;
    preferences.effects = false;
    expect(preferences.save(audioFile), "Effects preference save failed");
    reopened.load(audioFile);
    expect(reopened.music && !reopened.effects, "Effects preference not restored");
    std::ofstream(audioFile) << "0";
    reopened.load(audioFile);
    expect(reopened.music && !reopened.effects, "Truncated audio file partially applied");
    std::filesystem::remove(audioFile);
    Account firstPlayer, secondPlayer, restored;
    expect(!firstPlayer.login(L"   ", folder), "Blank nickname accepted");
    expect(firstPlayer.login(L"测试甲", folder), "Cannot create temporary test profile");
    expect(firstPlayer.unlocked == 1, "New player must start with one level");
    expect(!firstPlayer.complete(1, 3, 100), "Locked level awarded progress");
    expect(firstPlayer.earn(25) && firstPlayer.complete(0, 2, 600), "Progress write failed");
    expect(secondPlayer.login(L"测试乙", folder) && secondPlayer.coins == 0 && secondPlayer.unlocked == 1, "Profiles mixed");
    expect(restored.login(L"测试甲", folder) && restored.coins == 25 && restored.unlocked == 2 &&
        restored.bestStars[0] == 2 && restored.bestScores[0] == 600, "Profile reload failed");
    // 独立昵称验证购买、持久化、实战命中和按键边沿。
    Account medicine, loaded;
    expect(medicine.login(L"药水测试", folder) && !medicine.buyPotion() && medicine.earn(36), "Potion wallet setup");
    expect(medicine.buyPotion() && medicine.coins == 24 && medicine.buyPotion(), "Potion price");
    expect(!medicine.buyPotion() && medicine.coins == 12 && medicine.potions == 2, "Potion cap");
    expect(loaded.login(L"药水测试", folder) && loaded.potions == 2, "Potion reload");
    bool current[256]{}, previous[256]{};
    current['4'] = true;
    World awake; awake.load(0, false);
    expect(potionPressed(current, previous) && awake.tryUsePotion(loaded) && awake.player.stunShields == 3, "Potion activation");
    previous['4'] = true;
    expect(!potionPressed(current, previous) && !awake.tryUsePotion(loaded) && loaded.potions == 1, "Potion repeat");
    awake.projectiles.push_back({awake.player.body,0,0,2,true,ShotKind::Text,L"NS方程"});
    updateCombat(awake, {}, awake.player, FixedStep);
    expect(awake.player.stun == 0, "Potion immunity");
    Input right{}; right.right = true;
    awake.update(right, FixedStep);
    expect(std::abs(awake.player.vx - 250.0f) < 0.01f, "Potion speed");
    ticks(awake, static_cast<int>(std::ceil(6.0f / FixedStep)));
    awake.update(right, FixedStep);
    expect(awake.player.stunShields == 2, "Unused shields expired");
    for (int remaining = 1; remaining >= 0; --remaining) {
        expect(!awake.tryUsePotion(loaded) && loaded.potions == 1, "Active shields allowed refill");
        awake.projectiles.push_back({awake.player.body,0,0,2,true,ShotKind::Text,L"NS方程"});
        updateCombat(awake, {}, awake.player, FixedStep);
        expect(awake.player.stunShields == remaining && awake.player.stun == 0, "Shield count mismatch");
    }
    awake.projectiles.push_back({awake.player.body,0,0,2,true,ShotKind::Text,L"NS方程"});
    updateCombat(awake, {}, awake.player, FixedStep);
    expect(awake.player.stun > 0 && !awake.tryUsePotion(loaded), "Stun blocks potion");
    awake.restart();
    expect(awake.tryUsePotion(loaded), "Second bottle");
    awake.die(L"测试");
    expect(awake.player.stunShields == 0 && loaded.potions == 0, "Potion death reset");
    // 模拟版本 5 档案，手雷后的第一组星级与积分不能误读为药水。
    {
        std::ofstream old(medicine.path);
        old << "5 12 0 1 0 0 0 0 3 2 400";
        for (int i = 1; i < static_cast<int>(loaded.bestScores.size()); ++i) old << " 0 0";
    }
    expect(loaded.login(L"药水测试", folder) && loaded.potions == 0 && loaded.grenades == 3 &&
        loaded.bestScores[0] == 400, "Legacy potion migration");
    std::filesystem::remove(medicine.path);
    // 后期封禁只锁回第十一关，原有纪录与库存保留，重新登录仍可从十一关继续解锁。
    expect(restored.returnToChapterEleven() && restored.unlocked == 2, "Ban unlocked new levels");
    for (int i = 1; i < 15; ++i) expect(restored.complete(i, 3, 1000), "Prepare late game");
    expect(restored.returnToChapterEleven(), "Ban save failed");
    Account bannedReload;
    expect(bannedReload.login(L"测试甲", folder) && bannedReload.unlocked == 11 && bannedReload.bestStars[0] == 2 &&
        bannedReload.bestScores[14] == 1000 && bannedReload.coins == 25, "Ban lost records");
    expect(bannedReload.complete(10, 1, 10) && bannedReload.unlocked == 12 && bannedReload.bestStars[10] == 3, "Replay after ban");
    expect(secondPlayer.coins == 0 && secondPlayer.unlocked == 1, "Ban affected another profile");
    std::filesystem::remove(firstPlayer.path); std::filesystem::remove(secondPlayer.path); std::filesystem::remove(folder);
    // 存档目录回退：默认目录不可写时自动换成备用目录，保证通关解锁不会静默丢失。
    const auto fallbackRoot = testRoot / ("game-fallback-" + testId);
    std::error_code fallbackError;
    std::filesystem::create_directories(fallbackRoot, fallbackError);
    const auto blocked = fallbackRoot / L"blocked";
    { std::ofstream placeholder(blocked, std::ios::trunc); placeholder << 'x'; }   // 用同名文件占位，目录无法建立
    const auto fallback = fallbackRoot / L"players";
    Account fallbackPlayer;
    expect(!fallbackPlayer.loginInDirectories(L"回退甲", {blocked}), "Unwritable profile directory must fail cleanly");
    expect(fallbackPlayer.loginInDirectories(L"回退甲", {blocked, fallback}) && fallbackPlayer.directory == fallback &&
        fallbackPlayer.fallbackDirectory, "Writable fallback directory must be selected");
    expect(fallbackPlayer.complete(0, 2, 450), "Fallback profile save failed");
    Account fallbackReload;
    expect(fallbackReload.loginInDirectories(L"回退甲", {blocked, fallback}) && fallbackReload.unlocked == 2 &&
        fallbackReload.bestStars[0] == 2 && fallbackReload.bestScores[0] == 450, "Fallback profile reload failed");
    // 落盘失败必须留下标志供界面提示，而不是每帧静默重试。
    std::filesystem::remove_all(fallback, fallbackError);
    { std::ofstream blocker(fallback, std::ios::trunc); blocker << 'x'; }
    expect(!fallbackReload.earn(10) && fallbackReload.lastSaveFailed && fallbackReload.coins == 0, "Write failure must be reported");
    std::filesystem::remove_all(fallbackRoot, fallbackError);
    // 多份档案并存时取最新写入的一份：沙箱里产生的进度回到普通启动后仍然生效，不会被旧档覆盖。
    const auto newestRoot = testRoot / ("game-newest-" + testId);
    const auto olderDir = newestRoot / L"older";
    const auto newerDir = newestRoot / L"newer";
    std::filesystem::create_directories(olderDir, fallbackError); std::filesystem::create_directories(newerDir, fallbackError);
    Account olderProfile, newerProfile;
    expect(olderProfile.loginInDirectories(L"最新甲", {olderDir}) && olderProfile.complete(0, 1, 100), "Older profile setup failed");
    expect(newerProfile.loginInDirectories(L"最新甲", {newerDir}) && newerProfile.complete(0, 3, 900) &&
        newerProfile.complete(1, 2, 500), "Newer profile setup failed");
    // 显式拉开两份档案的修改时间，避免依赖文件系统时间戳精度。
    std::filesystem::last_write_time(olderProfile.path,
        std::filesystem::file_time_type::clock::now() - std::chrono::minutes(10), fallbackError);
    std::filesystem::last_write_time(newerProfile.path, std::filesystem::file_time_type::clock::now(), fallbackError);
    Account mergedProfile;
    expect(mergedProfile.loginInDirectories(L"最新甲", {olderDir, newerDir}) && mergedProfile.directory == olderDir &&
        mergedProfile.unlocked == 3 && mergedProfile.bestScores[0] == 900 && mergedProfile.bestScores[1] == 500,
        "Newest profile must win");
    std::filesystem::remove_all(newestRoot, fallbackError);
    // 登录界面只读实时预览、角色配色联动、20 字上限、异常拦截与全分辨率坐标换算测试。
    {
        const auto loginRoot = testRoot / ("game-login-preview-" + testId);
        const auto uncreatedDir = loginRoot / L"never-created";
        std::filesystem::remove_all(loginRoot, fallbackError);

        // 1. 严禁未确认前写盘：在不存在的候选目录中连续键入与退格，目录与文件均不得被创建。
        Menu loginMenu;
        loginMenu.resetLogin({uncreatedDir});
        expect(loginMenu.loginPreview.empty && loginMenu.loginDisplayPalette() == 0 &&
            loginMenu.loginBadgeText() == L"请输入 1–20 字昵称", "Initial empty login preview mismatch");
        for (wchar_t ch : std::wstring(L"新勇者")) expect(loginMenu.loginTypeChar(ch, {uncreatedDir}), "Typing valid nickname failed");
        expect(!std::filesystem::exists(uncreatedDir, fallbackError), "Read-only login preview must never create directories or files");
        expect(!loginMenu.loginPreview.exists && loginMenu.loginPreview.validName &&
            loginMenu.loginDisplayPalette() == 0 &&
            loginMenu.loginBadgeText() == L"新冒险者档案 · 从第一关启程", "New adventurer preview badge mismatch");

        // 2. 20 字长度硬限制与退格回退为空昵称提示。
        loginMenu.loginSetInput(L"一二三四五六七八九十一二三四五六七八九十超", {uncreatedDir});
        expect(loginMenu.loginInput.size() == 20 && !loginMenu.loginTypeChar(L'A', {uncreatedDir}),
            "Login input must clamp strictly to 20 characters");
        loginMenu.loginSetInput(L"   ", {uncreatedDir});
        Account rejectedAccount;
        expect(loginMenu.submitLogin(rejectedAccount, {uncreatedDir}) == LoginResult::RejectedEmpty &&
            !rejectedAccount.ready && !loginMenu.loginError.empty(), "Empty nickname login must be blocked with error message");

        // 3. 命中已有存档：实时还原五种合法装备配色与“已通关 X/15 关  |  累计 ★XX  |  金币 XXX”徽章文案。
        const auto existingDir = loginRoot / L"profiles";
        Account veteran;
        expect(veteran.loginInDirectories(L"老玩家", {existingDir}), "Veteran setup login failed");
        expect(veteran.earn(135) && veteran.buy(1), "Veteran rose palette purchase failed");
        expect(veteran.complete(0, 3, 1200) && veteran.complete(1, 2, 950) && veteran.complete(2, 3, 1500),
            "Veteran chapter completions failed");
        // 输入前缀时仍视为新档案（深海蓝），补齐最后一个字立即命中老玩家档案并切换为玫瑰红（7）。
        loginMenu.resetLogin({existingDir});
        loginMenu.loginTypeChar(L'老', {existingDir});
        loginMenu.loginTypeChar(L'玩', {existingDir});
        expect(!loginMenu.loginPreview.exists && loginMenu.loginDisplayPalette() == 0, "Prefix must not prematurely match full profile");
        loginMenu.loginTypeChar(L'家', {existingDir});
        expect(loginMenu.loginPreview.exists && loginMenu.loginDisplayPalette() == 7 &&
            loginMenu.loginPreview.clearedLevels == 3 && loginMenu.loginPreview.totalStars == 8 &&
            loginMenu.loginPreview.coins == 85 &&
            loginMenu.loginBadgeText() == L"已通关 3/15 关  |  累计 ★8  |  金币 85",
            "Existing profile live preview badge or rose palette mismatch");
        // 切换为海盐青（1）或暖阳金（6）以及打通第 15 关后，只读预览均能准确还原。
        expect(veteran.equipPalette(1), "Equip sea-salt cyan failed");
        loginMenu.loginSetInput(L"老玩家", {existingDir});
        expect(loginMenu.loginDisplayPalette() == 1, "Equipped sea-salt cyan preview failed");
        for (int c = 3; c < 15; ++c) expect(veteran.complete(c, 1, 500), "Full campaign clear setup failed");
        expect(veteran.buy(0), "Buy/equip warm gold failed");
        loginMenu.loginSetInput(L"老玩家", {existingDir});
        expect(loginMenu.loginPreview.clearedLevels == 15 && loginMenu.loginPreview.totalStars == 20 &&
            loginMenu.loginDisplayPalette() == 6 &&
            loginMenu.loginBadgeText() == L"已通关 15/15 关  |  累计 ★20  |  金币 55",
            "Full 15/15 clear or warm gold preview mismatch");
        // 删掉一字变回新昵称，左侧鲸鱼娘配色立即恢复默认深海蓝（0）。
        expect(loginMenu.loginTypeChar(L'\b', {existingDir}) && loginMenu.loginDisplayPalette() == 0 &&
            loginMenu.loginBadgeText() == L"新冒险者档案 · 从第一关启程", "Backspace must revert preview to default palette");

        // 4. 四处目录均不可写时阻止登录并保留错误提示；鼠标按压下沉、全屏与三档窗口等比缩放命中精准。
        const auto unwritableFile = loginRoot / L"locked-file";
        { std::ofstream lockOut(unwritableFile, std::ios::trunc); lockOut << 'x'; }
        loginMenu.loginSetInput(L"受阻玩家", {unwritableFile});
        Account blockedAccount;
        expect(loginMenu.submitLogin(blockedAccount, {unwritableFile}) == LoginResult::RejectedStorage &&
            !blockedAccount.ready && !loginMenu.loginError.empty(), "Unwritable directory must reject login and set error text");

        for (const auto& res : {std::pair<int, int>{960, 640}, {1200, 800}, {1440, 960}, {1920, 1080}, {2560, 1440}, {900, 1600}}) {
            const Viewport vp = fitViewport(res.first, res.second);
            int lx = -1, ly = -1;
            // 验证开始按钮中心 (438, 404)、退出按钮中心 (708, 404) 与输入框中心 (620, 236) 在所有分辨率下精确命中。
            expect(vp.mapPoint(vp.x + vp.width * 438 / 960, vp.y + vp.height * 404 / 640, lx, ly) &&
                loginMenu.loginHitButton(lx, ly) == 0, "Start button mapping failed across resolutions");
            expect(vp.mapPoint(vp.x + vp.width * 708 / 960, vp.y + vp.height * 404 / 640, lx, ly) &&
                loginMenu.loginHitButton(lx, ly) == 1, "Exit button mapping failed across resolutions");
            expect(vp.mapPoint(vp.x + vp.width * 620 / 960, vp.y + vp.height * 236 / 640, lx, ly) &&
                loginMenu.loginHitInput(lx, ly), "Nickname plaque mapping failed across resolutions");
            if (vp.x > 0) expect(!vp.mapPoint(vp.x - 1, vp.y + 100, lx, ly), "Horizontal letterbox leaked into login UI");
            if (vp.y > 0) expect(!vp.mapPoint(vp.x + 100, vp.y - 1, lx, ly), "Vertical letterbox leaked into login UI");
        }
        // 验证鼠标点击下沉与确认登录同步装备配色、点击退出返回 Exit。
        loginMenu.loginSetInput(L"老玩家", {existingDir});
        loginMenu.loginMouseDown(438, 404);
        expect(loginMenu.loginPressedButton == 0, "Mouse press must sink Start Trial button");
        Account confirmedAccount;
        expect(loginMenu.loginMouseUp(438, 404, confirmedAccount, {existingDir}) == LoginResult::LoggedIn &&
            confirmedAccount.ready && loginMenu.settings.playerPalette == 6 && loginMenu.loginPressedButton == -1,
            "Mouse click login must load profile and sync player palette");
        loginMenu.loginMouseDown(708, 404);
        expect(loginMenu.loginPressedButton == 1 &&
            loginMenu.loginMouseUp(708, 404, confirmedAccount, {existingDir}) == LoginResult::Exit,
            "Mouse click on Exit button must return LoginResult::Exit");

        std::filesystem::remove_all(loginRoot, fallbackError);
    }
    // 临时账户与真实用户存档隔离，验证存盘、余额不足、去重购买及菜单返回。
    Account wallet; wallet.ready = true;
    wallet.path = testRoot / ("game-wallet-test-" + testId + ".txt");
    expect(wallet.earn(40) && wallet.coins == 40, "Wallet credit failed");
    expect(!wallet.buy(1) && wallet.coins == 40, "Insufficient purchase charged coins");
    expect(wallet.buy(0) && wallet.coins == 10 && wallet.owned == 1, "Purchase failed");
    expect(wallet.buy(0) && wallet.coins == 10, "Owned item charged twice");
    { std::ifstream file(wallet.path); int version, balance, owned; file >> version >> balance >> owned;
      expect(version == 6 && balance == 10 && owned == 1, "Account persistence failed"); }
    // 手榴弹商店：20 金币一枚，购买/投掷都会落盘，余额不足时不扣款。
    expect(wallet.earn(10) && wallet.buyGrenade() && wallet.coins == 0 && wallet.grenades == 1,
        "Grenade purchase failed");
    expect(wallet.useGrenade() && wallet.grenades == 0, "Grenade consume failed");
    expect(!wallet.buyGrenade() && wallet.coins == 0, "Insufficient grenade purchase charged coins");
    { std::ifstream file(wallet.path); int version, balance, owned; file >> version >> balance >> owned;
      expect(version == 6 && balance == 0 && owned == 1, "Grenade persistence failed"); }
    std::filesystem::remove(wallet.path);
    // 养成账目：白饭只记一次、点数可分配、速度/弹跳公式严格线性。
    Account grow; grow.ready = true;
    grow.path = testRoot / ("game-growth-test-" + testId + ".txt");
    expect(grow.awardRice(0) && grow.attributePoints == 1 && grow.riceMask == 1, "Rice award failed");
    expect(!grow.awardRice(0) && grow.attributePoints == 1, "Duplicate rice awarded");
    expect(grow.spendAttribute(0) && grow.attributePoints == 0 && grow.speedUpgrades == 1, "Speed point spend failed");
    expect(grow.awardRice(1) && grow.spendAttribute(1) && grow.jumpUpgrades == 1, "Jump point spend failed");
    { std::ifstream file(grow.path); int version, coins, owned, unlocked, mask, points, speed, jump, grenades;
      file >> version >> coins >> owned >> unlocked >> mask >> points >> speed >> jump >> grenades;
      expect(version == 6 && mask == 3 && points == 0 && speed == 1 && jump == 1 && grenades == 0, "Growth persistence failed"); }
    // 第三次白饭继续投移速，构造“2 移速 + 1 弹跳”；死亡退款应把 3 点全部退回。
    expect(grow.awardRice(2) && grow.spendAttribute(0) && grow.speedUpgrades == 2, "Third growth point failed");
    // 重生之前可以反复切换，点击整行都不应触发重生。体力耗尽后不显示也不响应。
    expect(deathScreenClick(295, 310) == DeathAction::ToggleGrowth &&
        deathScreenClick(650, 310) == DeathAction::ToggleGrowth &&
        deathScreenClick(400, 310, false) == DeathAction::None &&
        deathScreenClick(400, 335) == DeathAction::None, "Growth toggle hitbox");
    World revived;
    revived.load(2);
    revived.setGrowth(2, 1);
    revived.scoring.defeatEnemy(0);
    revived.die(L"保留属性");
    const int staminaBefore = revived.stamina, scoreBefore = revived.scoring.total();
    expect(revived.applyDeathAction(DeathAction::Respawn, grow, true) &&
        revived.stamina == staminaBefore - 1 && revived.scoring.total() == scoreBefore - ScoreSystem::RespawnCost &&
        grow.speedUpgrades == 2 && grow.jumpUpgrades == 1 && grow.attributePoints == 0 &&
        std::abs(revived.speedStat - 11.236f) < 0.0005f && std::abs(revived.jumpStat - 10.618f) < 0.0005f,
        "Retaining attributes changed points or respawn cost");
    expect(!revived.applyDeathAction(DeathAction::Respawn, grow, false) && grow.speedUpgrades == 2 &&
        revived.stamina == staminaBefore - 1, "Duplicate respawn refunded points");
    { std::ifstream file(grow.path); int version, coins, owned, unlocked, mask, points, speed, jump;
      file >> version >> coins >> owned >> unlocked >> mask >> points >> speed >> jump;
      expect(points == 0 && speed == 2 && jump == 1, "Retained allocation lost on disk"); }

    // 封禁回第十一关会重新加载地图，仍需恢复角色实际属性。
    revived.load(14);
    revived.dieFromClaude();
    expect(!revived.applyDeathAction(DeathAction::Respawn, grow, false) && grow.speedUpgrades == 2,
        "Pending ban consumed allocation");
    revived.banPending = false;
    expect(revived.applyDeathAction(DeathAction::Respawn, grow, true) && revived.chapter == 10 &&
        revived.speedStat > 11 && revived.jumpStat > 10, "Ban reload lost growth");

    // 退点写入失败时不消耗体力，也不能产生重复的可用点数。
    revived.die(L"模拟保存失败");
    Account blockedRefund = grow;
    blockedRefund.path = grow.path / "invalid.txt";
    expect(!revived.applyDeathAction(DeathAction::Respawn, blockedRefund, false) &&
        blockedRefund.lastSaveFailed && blockedRefund.speedUpgrades == 2 && blockedRefund.attributePoints == 0 &&
        revived.dead && revived.stamina == World::InitialStamina, "Refund failure changed progress");
    expect(revived.applyDeathAction(DeathAction::Respawn, grow, false) && grow.attributePoints == 3 &&
        grow.speedUpgrades == 0 && grow.jumpUpgrades == 0 && revived.speedStat == 10 && revived.jumpStat == 10,
        "Death refund failed");
    { std::ifstream file(grow.path); int version, coins, owned, unlocked, mask, points, speed, jump, grenades;
      file >> version >> coins >> owned >> unlocked >> mask >> points >> speed >> jump >> grenades;
      expect(version == 6 && mask == 7 && points == 3 && speed == 0 && jump == 0 && grenades == 0, "Refund persistence failed"); }
    // 未分配的点数不受影响。死亡后重开本关仍按旧规则退款。
    expect(grow.spendAttribute(1), "Spend before restart");
    revived.die(L"最后一次重生已用完");
    revived.stamina = 0;
    expect(!revived.applyDeathAction(DeathAction::Respawn, grow, false) && grow.attributePoints == 2 &&
        grow.jumpUpgrades == 1, "Exhaustion must not spend or refund");
    expect(revived.applyDeathAction(DeathAction::Restart, grow, true) && grow.attributePoints == 3 &&
        grow.jumpUpgrades == 0 && !revived.dead, "Restart did not refund points");
    World growthWorld; growthWorld.setGrowth(1, 2);
    expect(std::abs(growthWorld.speedStat - 10.618f) < 0.0005f &&
        std::abs(growthWorld.jumpStat - 11.236f) < 0.0005f, "Growth formula failed");
    // 无敌只屏蔽普通伤害/死亡，玩家主动结束挑战仍可强制死亡。
    World god; god.invincible = true;
    god.hurt(L"测试伤害");
    expect(!god.dead && god.health == World::MaxHealth, "Invincible damage failed");
    god.die(L"测试死亡");
    expect(!god.dead && god.deaths == 0, "Invincible death failed");
    god.die(L"强制结束", true);
    expect(god.dead && god.deaths == 1, "Forced death failed");
    // 手榴弹爆炸：范围内敌人死亡，普通地块进入脆弱列表；原本脆弱的地块立即坍塌。
    World blast; blast.load(0);
    blast.level.enemies.clear();
    Enemy target; target.body = {100, 550, 26, 28}; target.alive = true;
    blast.level.enemies.push_back(target);
    blast.level.fragile.push_back({0});
    blast.detonateGrenade(112, 550);
    expect(!blast.level.enemies.front().alive, "Grenade enemy kill failed");
    expect(blast.level.fragile.front().collapsed, "Grenade fragile collapse failed");
    // 普通平台只转为脆弱平台，不会在爆炸瞬间直接坍塌。
    World softened; softened.load(0);
    softened.detonateGrenade(112, 550);
    expect(!softened.level.fragile.empty() && !softened.level.fragile.front().collapsed,
        "Grenade normal platform conversion failed");
    // 爆炸半径外的敌人也要随平台消失，另一块平台仍承重的敌人保留。
    softened.level.platforms = {{0,550,275,24}, {275,550,100,24}};
    softened.level.enemies = {{{200,522,26,28},200,200}, {{263,522,26,28},263,263}};
    softened.detonateGrenade(112,550);
    expect(!softened.level.enemies[0].alive && softened.level.enemies[1].alive,
        "Collapse must remove only enemies that lost support");
    // 投掷弹道：碰到第一个敌人立即爆炸并击杀，不会继续飞行。
    World thrown; thrown.load(0); thrown.level.enemies.clear();
    Enemy flyingTarget; flyingTarget.body = {400, 480, 26, 28}; flyingTarget.alive = true;
    thrown.level.enemies.push_back(flyingTarget);
    thrown.launchGrenade(350, 480, 600, 0);
    for (int i = 0; i < 12 && thrown.grenadeActive; ++i) thrown.updateGrenade(FixedStep);
    expect(!thrown.grenadeActive && !thrown.level.enemies.front().alive, "Thrown grenade collision failed");
    // 只有真实引爆才触发一次声音，剩余光圈和飞出地图不应重复触发。
    expect(thrown.explosionSerial == 1, "Missing grenade explosion cue");
    thrown.updateGrenade(FixedStep);
    thrown.launchGrenade(-150, 10, -100, 0);
    thrown.updateGrenade(FixedStep);
    expect(!thrown.grenadeActive && thrown.explosionSerial == 1, "Spurious grenade explosion cue");
    // BOSS 满血 12 点；手榴弹每颗 4 点，必须三颗才能击杀。
    World bossBlast; bossBlast.load(14);
    const int bossX = static_cast<int>(bossBlast.level.bossBody.x + bossBlast.level.bossBody.w * 0.5f);
    const int bossY = static_cast<int>(bossBlast.level.bossBody.y + bossBlast.level.bossBody.h * 0.5f);
    bossBlast.detonateGrenade(static_cast<float>(bossX), static_cast<float>(bossY));
    bossBlast.detonateGrenade(static_cast<float>(bossX), static_cast<float>(bossY));
    expect(bossBlast.explosionSerial == 2, "Rapid blasts shared a single cue");
    expect(bossBlast.platformSolid(bossBlast.level.platforms.size() - 1), "Boss arena lost its floor");
    expect(bossBlast.bossHealth == 4 && !bossBlast.won, "Grenade boss damage failed");
    bossBlast.detonateGrenade(static_cast<float>(bossX), static_cast<float>(bossY));
    expect(bossBlast.bossHealth == 0, "Grenade boss three-hit kill failed");
    std::filesystem::remove(grow.path);
    Menu shop; shop.selected = 5; shop.activate();
    expect(shop.page == Page::Shop && shop.itemCount() == 5, "Shop entry missing");
    // 使用临时钱包验证弹窗隔离、取消、真实扣款和可重复补货。
    const auto previousWallet = account;
    account = wallet; account.coins = 40;
    shop.click(550,200); expect(shop.shopModal && !shop.confirmPurchase && account.coins==40, "Opening dialog charged coins");
    shop.hover(80,180); shop.click(80,180); expect(shop.shopModal && shop.selected==2, "Click leaked through dialog");
    shop.back(); expect(!shop.shopModal && shop.page==Page::Shop && account.coins==40, "Cancel changed wallet");
    shop.activate(); shop.move(-1); shop.activate(); expect(account.coins==20 && account.grenades==1 && !shop.shopModal, "Keyboard confirm failed");
    shop.activate(); shop.click(310,375); expect(account.coins==0 && account.grenades==2, "Restock failed");
    expect(shop.activate()==MenuAction::Denied && !shop.shopModal, "Insufficient funds opened dialog");
    shop.selected=0; expect(shop.activate()==MenuAction::Owned && !shop.shopModal, "Owned item opened dialog");
    // 衣橱使用临时钱包。锁定款能试穿但不能扣费，已购款和免费款都能重新装备。
    const auto skinFolder = testRoot / ("game-skins-" + testId);
    Account wardrobeAccount;
    expect(wardrobeAccount.login(L"换装测试", skinFolder) && wardrobeAccount.earn(110) &&
        wardrobeAccount.buy(0), "Wardrobe profile setup failed");
    std::filesystem::remove(account.path);
    account = wardrobeAccount;
    Menu skins;
    skins.page = Page::Settings;
    skins.settings.playerPalette = account.equippedPalette;
    skins.click(110, 314);
    expect(skins.page == Page::Skins && skins.selected == 3, "Wardrobe did not select equipped gold");
    skins.hover(110, 484);
    expect(skins.selected == 4 && skins.activate() == MenuAction::Denied && !skins.shopModal &&
        account.coins == 80 && account.owned == 1 && account.equippedPalette == 6, "Locked skin changed wallet");
    skins.click(110, 366);
    expect(account.equippedPalette == 2 && skins.settings.playerPalette == 2, "Free skin not equipped");
    Account reloadedSkin;
    expect(reloadedSkin.login(L"换装测试", skinFolder) && reloadedSkin.equippedPalette == 2 &&
        reloadedSkin.coins == 80, "Wardrobe selection did not persist");
    // 模拟存档不可用，不应留下只在本次运行中生效的假装备。
    account.ready = false;
    expect(skins.click(110, 250) == MenuAction::Denied && skins.settings.playerPalette == 2,
        "Failed save changed active skin");
    account.ready = true;
    skins.selected = 2;
    skins.move(1);
    skins.activate();
    expect(account.equippedPalette == 6 && account.coins == 80, "Re-equipping gold charged coins");
    skins.click(110, 544);
    expect(skins.page == Page::Settings && skins.selected == 1, "Click did not return from wardrobe");
    std::filesystem::remove(account.path);
    std::filesystem::remove(skinFolder);
    account = previousWallet;
    shop.selected = 4; shop.activate(); expect(shop.page == Page::Home, "Shop return failed");
    // 局内商店先关闭购买弹窗，再通过返回项恢复游戏。
    shop.openPlayShop();
    shop.shopModal = true;
    shop.back();
    expect(shop.page == Page::Shop && !shop.shopModal, "Cancel should stay in shop");
    shop.selected = 4;
    shop.activate();
    expect(shop.page == Page::Playing, "Shop should resume game");
    // 无尽重生恢复金币并允许再次计数；闯关重生保留已吃状态。
    World refill; refill.load(0, true);
    refill.level.coins[0].collected = true; refill.scoring.collectCoin(0);
    refill.die(L"刷新金币"); refill.respawn();
    expect(!refill.level.coins[0].collected && refill.scoring.coinsCollected() == 0, "Endless coins not reset");
    refill.scoring.collectCoin(0);
    expect(refill.scoring.coinsCollected() == 1 && refill.scoring.total() == 0, "Reset coin cannot be collected again");
    // 无尽以最远距离计分，金币和战斗不加分，重生不扣费也不限制次数。
    World distanceWorld; distanceWorld.load(0, true);
    distanceWorld.scoring.advanceDistance(100);
    distanceWorld.scoring.collectCoin(0); distanceWorld.scoring.defeatEnemy(0);
    expect(distanceWorld.scoring.total() == 200 && distanceWorld.scoring.coinsCollected() == 1, "Endless distance-only scoring failed");
    distanceWorld.scoring.advanceDistance(50);
    for (int i = 0; i < 15; ++i) { distanceWorld.die(L"无限重生"); expect(distanceWorld.respawn(), "Endless respawn limited"); }
    expect(distanceWorld.scoring.total() == 200 && distanceWorld.stamina == 10, "Endless respawn charged a fee");
    distanceWorld.restart(); expect(distanceWorld.scoring.total() == 0 && distanceWorld.scoring.distanceMeters == 0, "Endless restart retained distance");
    // 混合类型回归：靠近固定组不伸长，活动组仍响应，重生保持类型。
    World mixed; mixed.load(0);
    expect(mixed.spikeActivity.traps[0].retractable && !mixed.spikeActivity.traps[1].retractable, "Mixed spike types missing");
    const auto fixedIndex = mixed.spikeActivity.traps[1].indices.front();
    const auto base = mixed.level.spikes[fixedIndex];
    for (int i = 0; i < 240; ++i) mixed.spikeActivity.update(base, mixed.level.spikes, FixedStep);
    expect(mixed.spikeActivity.bounds(fixedIndex, base).h == base.h &&
        mixed.spikeActivity.traps[1].extension == 0, "Fixed spikes must never extend");
    const auto movingIndex = mixed.spikeActivity.traps[0].indices.front();
    mixed.spikeActivity.update(mixed.level.spikes[movingIndex], mixed.level.spikes, FixedStep);
    expect(mixed.spikeActivity.traps[0].extension > 0, "Moving spikes must still extend");
    mixed.die(L"类型复位测试"); mixed.respawn();
    expect(!mixed.spikeActivity.traps[1].retractable, "Respawn changed fixed spike type");
    // 第一组：开局不扣体力、不自动送金币；真实移动收集两枚，每枚 50 分且只领一次。
    World w; w.load(0);
    expect(w.stamina == 10 && w.scoring.total() == 0 && w.level.coins.size() == 47, "New challenge must start at ten stamina with road coins");
    ticks(w, 3); expect(w.scoring.total() == 0, "Spawn must not overlap a coin");
    expect(!w.respawn() && w.stamina == 10, "Alive player cannot spend a respawn");
    ticks(w, 30, {false, true}); ticks(w, 5);
    expect(w.scoring.total() == 100 && w.scoring.coinsCollected() == 2, "Two collected road coins must award exactly 100");
    w.scoring.collectCoin(0); expect(w.scoring.total() == 100, "Repeated coin ID must not award twice");
    w.scoring.defeatBoss(); const int beforeDeath = w.scoring.total();
    const auto beforeRandom = w.spikeActivity;
    w.die(L"扣费测试"); w.die(L"重复死亡");
    expect(w.stamina == 10 && w.deaths == 1 && w.scoring.deathScore() == beforeDeath, "Death itself must not spend a respawn");
    expect(w.respawn() && w.stamina == 9 && w.scoring.total() == beforeDeath - 100, "Successful respawn must spend exactly one stamina and 100 points");
    expect(!w.respawn() && w.stamina == 9, "Double-clicking respawn must not double charge");
    expect(!sameParameters(beforeRandom, w.spikeActivity), "A new life must draw fresh group parameters");
    ticks(w, 30, {false, true});
    expect(w.scoring.coinsCollected() == 2 && w.scoring.total() == beforeDeath - 100, "Collected coins must stay absent after respawn");
    // 第二组：最后一点可支付最后一次重生，之后死亡只能重开，所有入口共享限制。
    for (int i = 9; i > 0; --i) { w.die(L"消耗体力"); expect(w.respawn() && w.stamina == i - 1, "Each life must consume one remaining respawn"); }
    w.die(L"体力已耗尽");
    const int exhaustedScore = w.scoring.total();
    expect(!w.canRespawn() && !w.respawn() && w.dead && w.stamina == 0 && w.scoring.total() == exhaustedScore, "Exhausted run must reject respawn without extra charges");
    expect(deathScreenClick(400, 360, false) == DeathAction::None && deathScreenClick(400, 440, false) == DeathAction::Restart,
        "Exhausted death screen must disable revive but allow restart");
    w.restart();
    expect(w.stamina == 10 && !w.dead && w.scoring.total() == 0 && w.scoring.coinsCollected() == 0 &&
        std::none_of(w.level.coins.begin(), w.level.coins.end(), [](const auto& c) { return c.collected; }), "Restart must reset stamina, score and coins");
    w.die(L"零分重生"); w.respawn(); expect(w.scoring.total() == 0, "Respawn score cannot become negative");
    w.load(1); expect(w.stamina == 10 && w.scoring.total() == 0, "Changing chapter must start a fresh challenge");
    // 第三组：金币与危险同时触碰时先结算死亡，不让死亡帧获得金币。
    World lethal; lethal.load(0); lethal.health = 1; lethal.level.coins.push_back({{185, 522, 16, 16}});
    lethal.player.body.x = 185; ticks(lethal, 1);
    expect(lethal.dead && !lethal.level.coins.back().collected && lethal.scoring.total() == 0, "Death frame must not collect a coin");
    // 第四组：相同种子和操作可重现，新种子覆盖 5–15 的端点，更新过程不重抽参数。
    World a(42), b(42); a.load(0); b.load(0);
    expect(sameParameters(a.spikeActivity, b.spikeActivity), "Identical seeds must reproduce spike parameters");
    a.die(L"test"); b.die(L"test"); a.respawn(); b.respawn();
    expect(sameParameters(a.spikeActivity, b.spikeActivity), "Identical respawn sequences must reproduce parameters");
    std::set<int> distances, speeds;
    for (std::uint32_t seed = 1; seed <= 128; ++seed) {
        World sample(seed);
        for (const auto& trap : sample.spikeActivity.traps) {
            expect(trap.triggerDistance >= 5 && trap.triggerDistance <= 15 && trap.extensionSpeed >= 5 && trap.extensionSpeed <= 15,
                "Spike distance and speed must stay within inclusive 5–15");
            distances.insert(static_cast<int>(trap.triggerDistance)); speeds.insert(static_cast<int>(trap.extensionSpeed));
        }
    }
    expect(distances.size() == 11 && speeds.size() == 11, "Seed sample must cover both endpoints and varied values");
    const auto original = a.spikeActivity;
    ticks(a, 60); expect(sameParameters(original, a.spikeActivity), "Ordinary frames must not reroll spike parameters");
    // 第五组：边界外不触发、边界内触发；不同时间步的总伸长相同，整组同步。
    const auto bases = a.level.spikes;
    auto sixty = a.spikeActivity, oneTwenty = a.spikeActivity;
    const float distance = sixty.traps[0].triggerDistance;
    sixty.update({bases[0].x - distance - 24 - 0.1f, 522, 24, 28}, bases, FixedStep);
    expect(sixty.traps[0].phase == SpikePhase::Idle, "Outside the sampled trigger radius must not activate");
    const Rect trigger{bases[0].x - distance - 24, 522, 24, 28};
    for (int i = 0; i < 6; ++i) sixty.update(trigger, bases, 1.0f / 60);
    for (int i = 0; i < 12; ++i) oneTwenty.update(trigger, bases, FixedStep);
    const float expectedHeight = 24 + sixty.traps[0].extensionSpeed * 60 * 0.1f;
    expect(std::abs(sixty.bounds(0, bases[0]).h - expectedHeight) < 0.01f &&
        std::abs(sixty.bounds(0, bases[0]).h - oneTwenty.bounds(0, bases[0]).h) < 0.01f, "Extension speed must use elapsed time, not render frames");
    expect(sixty.bounds(0, bases[0]).h == sixty.bounds(1, bases[1]).h, "Neighbors must share randomized extension progress");
    // 第六组：无尽生成追加金币和新组，旧金币、积分和正在伸长的组全部保留。
    World endless(7); endless.load(0, true);
    endless.scoring.collectCoin(0); endless.level.coins[0].collected = true;
    endless.spikeActivity.traps[0].phase = SpikePhase::Holding; endless.spikeActivity.traps[0].extension = 1;
    const auto old = endless.spikeActivity.traps[0]; const auto count = endless.level.coins.size();
    endless.player.body.x = endless.level.width - 200; endless.extendEndless();
    const auto& kept = endless.spikeActivity.traps[0];
    expect(endless.level.coins.size() > count && endless.level.coins[0].collected && endless.scoring.total() == 0,
        "Endless extension must append coins without duplicating old rewards");
    expect(kept.triggerDistance == old.triggerDistance && kept.extensionSpeed == old.extensionSpeed && kept.extension == 1 && kept.phase == old.phase,
        "Endless extension must preserve old spike parameters and state");
    // 用同一个种子从头生成整张图，核对逐段追加后的分组顺序、随机参数和每枚尖刺的归属。
    for (int i = 0; i < 12; ++i) {
        endless.player.body.x = endless.level.width - 500;
        endless.extendEndless();
    }
    std::mt19937 referenceSeed(7);
    World initial;
    initial.spikeActivity.reset(initial.level.spikes, referenceSeed); // 构造世界时先初始化教学地图。
    auto reference = SpikeActivity::tutorial(endless.level.spikes);
    reference.reset(endless.level.spikes, referenceSeed);
    expect(sameParameters(reference, endless.spikeActivity), "Endless growth changed spike random sequence");
    for (std::size_t i = 0; i < reference.traps.size(); ++i) {
        const auto& actual = endless.spikeActivity.traps[i];
        expect(actual.indices == reference.traps[i].indices && actual.retractable == reference.traps[i].retractable,
            "Incremental spike groups differ from full layout");
        for (auto index : actual.indices)
            expect(endless.spikeActivity.groupFor(index) == &actual, "Spike lookup lost its group after growth");
    }
}
}


