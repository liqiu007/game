// 模块说明：积分与死亡结算。所有加分都走一次性编号，保证同一金币/尖刺/敌人不会重复计分。
// 死亡时冻结当前得分，重生按规则扣分；drawDeathScreen() 绘制死亡页与重生按钮。
// 积分与结算实现：发放一次性奖励、冻结死亡分数，并绘制可点击的结算界面。
#include "system.h"
#include "World.h"
#include "Account.h"
#include "DisplayLayout.h"
#include "RetroUI.h"
// 仅在第三方 EasyX 头文件范围内关闭匿名结构体警告，不影响项目自身检查。
#pragma warning(push)
#pragma warning(disable: 4201)
#include <graphics.h>
#pragma warning(pop)
#include <algorithm>
#include <cmath>
#include <string>

namespace game {
void ScoreSystem::award(std::size_t id, int points) {
    // 先拒绝无分值或已计分的障碍，再登记编号并累加奖励。
    if (points <= 0 || std::find(awarded.begin(), awarded.end(), id) != awarded.end()) return;
    awarded.push_back(id);
    if (!distanceOnly) score += points;
}

void ScoreSystem::update(const Player& before, const Player& after, const Level& level) {
    // 第一步：逐枚检测尖刺的向右跨越，分值按原始尖刺索引读取。
    for (std::size_t i = 0; i < level.spikes.size(); ++i) {
        const auto& spike = level.spikes[i];
        // 玩家左边缘跨过尖刺右边缘才算整个人通过；从底座下方经过不计分。
        if (before.body.x < spike.right() && after.body.x >= spike.right() &&
            after.body.bottom() <= spike.bottom()) {
            const int points = i < level.spikeScores.size() ? level.spikeScores[i] : 100;
            award(i, points);
        }
    }
    // 第二步：检测由空中进入落地的瞬间，避免站在平台上每帧重复得分。
    for (std::size_t i = 0; i < level.platforms.size(); ++i) {
        const auto& platform = level.platforms[i];
        // 确认脚底确实落到这个平台，再使用与尖刺不重叠的编号发分。
        if (!before.grounded && after.grounded && after.body.right() > platform.x &&
            after.body.x < platform.right() && std::abs(after.body.bottom() - platform.y) < 0.1f) {
            const int points = i < level.platformScores.size() ? level.platformScores[i] : 0;
            // 使用固定编号区间，无尽模式新增尖刺时不会改变旧平台的奖励编号。
            award((std::size_t{1} << 30) + i, points);
        }
    }
    // 第三步：安全从倒挂尖刺下方穿过同样获得奖励，夹击上排与地面合并计分。
    for (std::size_t i = 0; i < level.overheadTraps.size(); ++i) {
        const auto& trap = level.overheadTraps[i];
        if (before.body.x < trap.body.right() && after.body.x >= trap.body.right() && after.body.y >= trap.body.bottom())
            award((std::size_t{1} << 31) + i, trap.points);
    }
}
// 死亡冻结显示分数；只有重新开始才同时清除累计分数和已计分记录。
void ScoreSystem::settleDeath() { finalScore = score; }
void ScoreSystem::reset() { score = 0; finalScore = 0; coinCount = 0; distanceMeters = 0; distanceOnly = false; awarded.clear(); }
void ScoreSystem::collectCoin(std::size_t index) {
    // 金币使用独立编号，重复触碰或错误的重复调用都不能发第二次奖励。
    const auto before = awarded.size();
    award(std::size_t{0xE0000000} + index, CoinPoints);
    if (awarded.size() > before) ++coinCount;
}
void ScoreSystem::advanceDistance(float pixels) {
    if (!distanceOnly) return;
    distanceMeters = std::max(distanceMeters, static_cast<int>(std::max(0.0f, pixels) / 10));
    score = distanceMeters * 20;
}
void ScoreSystem::resetCoins() {
    // 重生只清理金币奖励编号，保持距离分数。
    awarded.erase(std::remove_if(awarded.begin(), awarded.end(), [](std::size_t id) { return id >= 0xE0000000 && id < 0xF0000000; }), awarded.end());
    coinCount = 0;
}
void ScoreSystem::spendRespawn() { score = std::max(0, score - RespawnCost); }
void ScoreSystem::defeatEnemy(std::size_t index) { award(std::size_t{0xC0000000} + index, 200); }
int ScoreSystem::defeatedEnemyCount() const {
    // 按已发奖的敌人编号计数，重生后重复击败同一只不会多算。
    int count = 0;
    for (auto id : awarded) if (id >= 0xC0000000 && id < 0xD0000000) ++count;
    return count;
}
bool ScoreSystem::hasDefeatedBoss() const {
    return std::find(awarded.begin(), awarded.end(), std::size_t{0xFFFFFFFE}) != awarded.end();
}
void ScoreSystem::defeatBoss() { award(std::size_t{0xFFFFFFFE}, 1000); }
void ScoreSystem::collectFeather(std::size_t index) { award(std::size_t{0xD0000000} + index, 500); }

namespace {
// 绘制与命中共用逻辑坐标，整行都能切换复选框。
constexpr Rect GrowthOption{280, 294, 400, 36};
constexpr Rect RespawnButton{280, 342, 400, 54};
constexpr Rect RestartButton{280, 412, 400, 54};
bool contains(const Rect& r, int x, int y) {
    // 检查屏幕鼠标坐标是否位于按钮内部。
    return x >= r.x && x < r.right() && y >= r.y && y < r.bottom();
}
// 保留选项使用松绿色勾选框，右侧展示死亡前投入的两种点数。
void drawGrowthOption(bool checked, POINT mouse) {
    const bool hover = contains(GrowthOption, mouse.x, mouse.y);
    const int x = static_cast<int>(GrowthOption.x), y = static_cast<int>(GrowthOption.y);
    const COLORREF ink = checked || hover ? RGB(35, 96, 69) : RGB(98, 65, 42);
    DrawTranslucentPanel(x, y, static_cast<int>(GrowthOption.w), static_cast<int>(GrowthOption.h),
        checked ? RGB(209, 230, 192) : RGB(238, 221, 189), 240, hover ? ink : RGB(184, 154, 110));
    setlinecolor(ink);
    setfillcolor(checked ? ink : RGB(255, 245, 218));
    solidrectangle(x + 10, y + 9, x + 28, y + 27);
    rectangle(x + 10, y + 9, x + 28, y + 27);
    if (checked) {
        setlinecolor(RGB(255, 248, 211));
        setlinestyle(PS_SOLID, 3);
        line(x + 14, y + 18, x + 18, y + 22);
        line(x + 18, y + 22, x + 25, y + 14);
        setlinestyle(PS_SOLID, 1);
    }
    DrawRetroText(x + 38, y + 8, L"复活后属性点分配不变  [K]", 18, ink);
    DrawRetroTextRight(x + 388, y + 10, L"移速 " + std::to_wstring(account.speedUpgrades) +
        L"   弹跳 " + std::to_wstring(account.jumpUpgrades), 15, ink);
}

// 复用点击区域和窗口缩放后的鼠标坐标，悬停时切换成绿色木牌。
void button(const Rect& r, const wchar_t* text, POINT mouse, bool enabled = true) {
    const bool hover = enabled && contains(r, mouse.x, mouse.y);
    COLORREF body = r.y == RespawnButton.y ? RGB(53, 124, 80) : RGB(110, 70, 60);
    DrawRetroButton(static_cast<int>(r.x), static_cast<int>(r.y), static_cast<int>(r.w),
        static_cast<int>(r.h), text, hover, enabled, hover ? RGB(42, 108, 69) : body);
}
}

DeathAction deathScreenClick(int x, int y, bool canRespawn) {
    // 按命中区域返回动作，点击按钮外的地方不改变游戏状态。
    if (canRespawn && contains(GrowthOption, x, y)) return DeathAction::ToggleGrowth;
    if (canRespawn && contains(RespawnButton, x, y)) return DeathAction::Respawn;
    if (contains(RestartButton, x, y)) return DeathAction::Restart;
    return DeathAction::None;
}

void drawDeathScreen(const World& world, bool keepGrowth) {
    // 先叠加暗红色遮罩，再绘制羊皮纸结算卡。
    DrawScreenTint(RGB(80, 25, 30), 95);

    // 第二步：中央羊皮纸面板，色号/边框/四角装饰与菜单相同
    DrawRetroPanel(170, 90, 620, 460);

    // 第三步：标题 + 像素星星 + 分隔线（复用菜单装饰）
    DrawPixelStar(300, 124, 10, RGB(255, 120, 190));
    DrawPixelStar(336, 120, 8, RGB(255, 205, 90));
    DrawPixelStar(660, 124, 10, RGB(255, 120, 190));
    DrawPixelStar(624, 120, 8, RGB(255, 205, 90));
    DrawRetroTextCentered(480, 106,
        world.returnToEleven ? L"封禁命中" : world.canRespawn() ? L"你死了！" : L"体力耗尽",
        46, RGB(50, 30, 20), true);
    DrawDivider(300, 660, 182);

    // 第四步：死亡原因、冻结分数、金币/体力/死亡次数（深棕为主，分数用金色）
    DrawRetroTextCentered(480, 190, world.deathReason, 20, RGB(120, 90, 60), true);
    DrawRetroTextCentered(480, 224, L"分数：" + std::to_wstring(world.scoring.deathScore()),
                          30, RGB(137, 82, 25), true);
    DrawRetroTextCentered(480, 263,
        L"金币 " + std::to_wstring(world.scoring.coinsCollected()) +
        (world.endless ? L"    无限重生    死亡 " : L"    体力 " + std::to_wstring(world.stamina) + L" / 10    死亡 ") +
        std::to_wstring(world.deaths),
        18, RGB(120, 90, 60), true);

    // 鼠标坐标从窗口映射到逻辑画布。
    POINT mouse{};
    GetCursorPos(&mouse);
    ScreenToClient(GetHWnd(), &mouse);
    // 窗口可缩放，按钮布局仍使用 960×640 逻辑坐标。
    RECT client{};
    GetClientRect(GetHWnd(), &client);
    int logicalX = -1, logicalY = -1;
    if (client.right > 0 && client.bottom > 0)
        fitViewport(client.right, client.bottom).mapPoint(mouse.x, mouse.y, logicalX, logicalY);
    mouse.x = logicalX; mouse.y = logicalY;
    // 耗尽体力或等待封禁存档时不能重生，此时也不接受保留选项的输入。
    if (world.canRespawn()) drawGrowthOption(keepGrowth, mouse);
    if (account.lastSaveFailed && world.canRespawn())
        DrawRetroTextCentered(480, 473, L"存档写入失败，请重试或勾选保留分配后重生。", 15, RGB(152, 51, 39));
    if (world.returnToEleven) {
        button(RespawnButton, world.banPending ? L"正在保存进度…" : L"回到第 11 关起点  [Enter / R]", mouse, !world.banPending);
        button(RestartButton, L"重新挑战第 11 关  [Shift + R]", mouse, !world.banPending);
        DrawRetroTextCentered(480, 491, L"历史星级、最高分、金币和背包已保留", 17, RGB(110, 78, 48));
        return;
    }
    button(RespawnButton, world.endless ? L"免费重生  [Enter / R]" : (world.canRespawn() ? L"重生  -1 体力 / -100 分  [Enter / R]" : L"体力不足，无法重生"), mouse, world.canRespawn());
    button(RestartButton, L"重新开始  [Shift + R]", mouse);
    DrawRetroTextCentered(480, 491, world.endless ? L"最远距离每米 20 分 · 回头不重复计分 · 金币不加分" : (world.canRespawn() ? L"重生扣分最低为 0 · 已吃金币不刷新 · 保留存档点" : L"本次挑战结束，请重新开始本关"), 17, RGB(110, 78, 48));
    DrawRetroTextCentered(480, 520, world.endless ? L"重新开始：距离和分数清零、金币恢复" : L"重新开始：分数清零、金币恢复、体力重置为 10", 17, RGB(110, 78, 48));
}
}
