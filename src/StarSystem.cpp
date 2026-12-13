// 模块说明：星级与通关结算。星级只看“是否通关 + 三个独立条件”，不因重生或重玩回退，并且多次重玩星级取最高。
// drawLevelStars() 供选关卡片复用；drawVictoryScreen() 负责结算页与“下一关”按钮。
// 独立星级模块：第一星按关卡判断；白饭与金币各占一星。
#include "StarSystem.h"
#include "World.h"
#pragma warning(push)
#pragma warning(disable: 4201)
#include <graphics.h>
#pragma warning(pop)
#include <algorithm>
#include <cmath>
#include <string>

namespace game {
// 每行是本关的秒数和金币目标，非计时关只使用金币目标。
StarRules starRules(int chapter) {
   // 定义十五组星级评价规则
    constexpr StarRules rules[]{
        // 第一阶段：新手适应
        { 60, 12},   // 第1关
        {120, 14},   // 第2关
        {135, 18},   // 第3关
        {150, 18},   // 第4关：躲激光
        {180, 20},   // 第5关：BOSS星

        // 第二阶段：进阶挑战
        { 90, 20},   // 第6关
        { 85, 22},   // 第7关
        {100, 24},   // 第8关
        {180, 27},   // 第9关：躲齿轮
        {210, 24},   // 第10关：BOSS星

        // 第三阶段：极限试炼
        {165, 26},   // 第11关
        {210, 24},   // 第12关：地图最长，断桥较多
        {180, 28},   // 第13关
        { 75, 30},   // 第14关：三命速通
        {240, 28}    // 第15关：最终BOSS星
    };
    if (chapter < 0) {
        chapter = 0;
    }

    if (chapter > 14) {
        chapter = 14;
    }
    // 获取对应的评价规则
    StarRules result = rules[chapter];

    // 返回结果
    return result;
}

// 这里按实际关号写规则，和选关卡片上的数字一致。第 1、6、7、8 关沿用限时。
static bool earnedFirstStar(const World& w, int limit) {
    switch (w.chapter + 1) {
    case 2:  return !w.challenge.fellIntoPit;
    case 3:  return w.scoring.defeatedEnemyCount() >= 3;
    case 4:  return !w.challenge.killedByLaser;
    case 5: case 10: case 15: return w.scoring.hasDefeatedBoss();
    case 9:  return !w.challenge.killedBySaw;
    case 11: return !w.challenge.killedByClaude;
    case 12: return w.challenge.blastedClaude;
    case 13: return !w.challenge.hitByGpt;
    case 14: return w.deaths < 3 && w.elapsed <= limit;
    default: return w.elapsed <= limit;
    }
}

// 选关与结算使用同一份目标文字，秒数从上方表格读取。
std::wstring firstStarGoal(int chapter) {
    const std::wstring timed = std::to_wstring(starRules(chapter).timeLimit) + L" 秒内通关";
    switch (chapter + 1) {
    case 2:  return L"全程不坠入深渊";
    case 3:  return L"击败至少 3 名不同的敌人";
    case 4:  return L"不被激光击杀";
    case 5: case 10: case 15: return L"击败本关 BOSS";
    case 9:  return L"不被齿轮击杀";
    case 11: return L"不被 Claude 击杀";
    case 12: return L"用手榴弹直接炸死一名 Claude";
    case 13: return L"全程不被 GPT 文字击中（抵挡也算命中）";
    case 14: return L"三命速通：" + timed + L"，最多死亡 2 次";
    default: return timed;
    }
}

StarResult evaluateStars(const World& world) {
    // 只在闯关成功后授星，无尽、死亡和未通关状态都不提前结算。
    StarResult result;
    if (!world.won || world.dead || world.endless) return result;
    const auto rules = starRules(world.chapter);
    result.achieved[0] = earnedFirstStar(world, rules.timeLimit);
    result.achieved[1] = std::any_of(world.level.feathers.begin(), world.level.feathers.end(),
        [](const auto& rice) { return rice.collected; });
    result.achieved[2] = world.scoring.coinsCollected() >= rules.coinTarget;
    for (bool achieved : result.achieved) if (achieved) ++result.count;
    return result;
}
namespace {
// 按钮与命中共用逻辑坐标，全屏与窗口缩放沿用主循环的坐标转换。
constexpr Rect buttons[]{{160, 506, 200, 54}, {380, 506, 200, 54}, {600, 506, 200, 54}};
void textAt(int x, int y, const std::wstring& text, int size, COLORREF color) {
    settextstyle(size, 0, L"Microsoft YaHei"); settextcolor(color);
    outtextxy(x, y, text.c_str());
}
void centered(int y, const std::wstring& text, int size, COLORREF color) {
    settextstyle(size, 0, L"Microsoft YaHei");
    textAt((ScreenWidth - textwidth(text.c_str())) / 2, y, text, size, color);
}
void star(int x, int y, bool filled, double scale = 1) {
    // 外半径与内半径交替构成十个顶点；未获得时仅画边，不填充内部。
    POINT points[10];
    for (int i = 0; i < 10; ++i) {
        const double angle = -1.57079632679 + i * 3.14159265359 / 5;
        const double radius = (i % 2 == 0 ? 43 : 19) * scale;
        points[i] = {static_cast<LONG>(x + std::cos(angle) * radius), static_cast<LONG>(y + std::sin(angle) * radius)};
    }
    setlinecolor(filled ? RGB(255, 215, 96) : RGB(115, 137, 162));
    setlinestyle(PS_SOLID, 3);
    if (filled) { setfillcolor(RGB(255, 202, 70)); fillpolygon(points, 10); }
    else polygon(points, 10);
    setlinestyle(PS_SOLID, 1);
}
}
void drawLevelStars(int x, int y, int earned) {
    // 选关卡片沿用结算页的星形：亮星为历史最高星数，空星提示还有目标未达成。
    const int filled = std::clamp(earned, 0, 3);
    for (int i = 0; i < 3; ++i) star(x + i * 20, y, i < filled, 0.16);
}
VictoryAction victoryScreenClick(int x, int y) {
    // 点击按钮外不执行操作，末关的“下一步”由主循环改为返回首页。
    for (int i = 0; i < 3; ++i) {
        const auto& r = buttons[i];
        if (x >= r.x && x < r.right() && y >= r.y && y < r.bottom())
            return i == 0 ? VictoryAction::Next : (i == 1 ? VictoryAction::Restart : VictoryAction::Home);
    }
    return VictoryAction::None;
}
void drawVictoryScreen(const World& world, float age) {
    // 第一步：覆盖游戏场景，展示关卡标题、总星数、最终分数与实际用时。
    const auto result = evaluateStars(world);
    const auto rules = starRules(world.chapter);
    setfillcolor(RGB(13, 22, 37)); solidrectangle(90, 42, 870, 600);
    setlinecolor(RGB(68, 94, 124)); rectangle(90, 42, 870, 600);
    centered(62, L"挑战完成 / " + world.level.name, 28, RGB(237, 245, 255));
        // 依次揭晓：空轮廓先占位，获得的星放大回弹，周围短暂散射金色光点。
    for (int i = 0; i < 3; ++i) {
        const float t = age - 0.25f - i * 0.45f;
        star(360 + i * 120, 164, false);
        if (i >= result.count || t < 0) continue;
        const double scale = t < 0.15f ? t / 0.15f * 1.35 : 1 + 0.35 * std::exp(-(t - 0.15) * 9) * std::cos((t - 0.15) * 15);
        star(360 + i * 120, 164, true, scale);
        if (t < 0.65f) for (int ray = 0; ray < 10; ++ray) {
            const double angle = ray * 0.62831853;
            setfillcolor(RGB(255, 220, 110));
            solidcircle(360 + i * 120 + static_cast<int>(std::cos(angle) * (45 + t * 65)),
                164 + static_cast<int>(std::sin(angle) * (45 + t * 65)), std::max(1, static_cast<int>(4 * (1 - t / 0.65f))));
        }
    }
    centered(220, std::to_wstring(result.count) + L" / 3 星     得分 " + std::to_wstring(world.scoring.total()), 28, RGB(255, 220, 117));
    centered(261, L"用时 " + std::to_wstring(static_cast<int>(std::ceil(world.elapsed))) + L" 秒    死亡 " +
        std::to_wstring(world.deaths) + L" 次", 20, RGB(171, 190, 211));
    // 第二步：逐项显示获星原因，独立达成任意一项都加一星，无需按顺序领取。
    const std::wstring first = firstStarGoal(world.chapter);
    const std::wstring objectives[]{first, L"探索目标：吃到本关白饭", L"金币目标：" +
        std::to_wstring(world.scoring.coinsCollected()) + L" / " + std::to_wstring(rules.coinTarget) + L" 枚"};
    for (int i = 0; i < 3; ++i)
        textAt(194, 310 + i * 48, (result.achieved[i] ? L"已达成   " : L"未达成   ") + objectives[i], 23,
            result.achieved[i] ? RGB(125, 228, 175) : RGB(154, 170, 192));
    // 第三步：保留快捷键，同时提供可点击的下一关、重玩与首页按钮。
    const wchar_t* labels[]{world.chapter < 14 ? L"下一关  Enter" : L"返回首页  Enter", L"重玩本关  R", L"主页面  Esc"};
    for (int i = 0; i < 3; ++i) {
        const auto& r = buttons[i];
        setfillcolor(i == 0 ? RGB(49, 104, 108) : RGB(44, 60, 82));
        solidrectangle(static_cast<int>(r.x), static_cast<int>(r.y), static_cast<int>(r.right()), static_cast<int>(r.bottom()));
        settextstyle(21, 0, L"Microsoft YaHei");
        textAt(static_cast<int>(r.x) + (200 - textwidth(labels[i])) / 2, 521, labels[i], 21, RGB(239, 245, 255));
    }
}
}
