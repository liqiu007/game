// 模块说明：关卡设计层。十五关共用同一套操作与物理，差异全部集中在下面的“身份表”与四段装配代码：
//   Stages[15]            —— 每关的身份卡：关名、主题、地形卡（间距/宽度/高度）、开局起伏与宽窄、断桥位
//   buildBaseLayout()     —— 按该关的台阶表重建开局地形（第 1、2 块保持教学关位置）
//   addBaseHazards()      —— 开局段的招牌机关
//   addCampaignHazards()  —— 扩展段的招牌机关
// 装配顺序固定：铺地形 → 定终点 → 放机关 → 补怪物 → 限额裁剪与断桥终检 → 按危险权重摆旗帜与末段补威胁 → 补金币。
// 旗帜后置生成：在所有平台、断桥、机关限额和巡逻怪落位后，统计全关危险权重动态选取安全实体平台，
// 并对非 BOSS 关收紧终点前强制留白、消除第二面旗帜至终点门之间的真空段。修改某一关时：先找 Stages 的对应行，再找两个 add*Hazards 的 case。
// 每关只保留一到三种“招牌机关”，避免十五关都变成同一种机关大杂烩。
// 十五关配置与无尽地图生成：关卡共享基础操作，主题、机关和通关目标各不相同。
#include "World.h"
#include "AdventureMechanics.h"
#include <algorithm>
#include <iterator>
#include <random>
// 每次创建怪物独立抽签，重生保留形象（0=Claude、1=GPT、2=Grok、3=Gemini）。
namespace { int avatar(int maxInclusive = 3) { static std::mt19937 rng(std::random_device{}()); return std::uniform_int_distribution<int>(0, maxInclusive)(rng); } }

namespace game {
namespace {
void addRoadCoins(Level& level, std::size_t index) {
    // 在平台安全入口和跳跃弧线上放金币，追加顺序作为稳定编号供无尽模式使用。
    const auto& p = level.platforms[index];
    for (float offset : {32.0f, 62.0f}) level.coins.push_back({{p.x + offset + (index == 0 ? 68 : 0), p.y - 26, 16, 16}});
    if (index > 0) {
        const auto& previous = level.platforms[index - 1];
        level.coins.push_back({{(previous.right() + p.x) * 0.5f - 8, std::min(previous.y, p.y) - 70, 16, 16}});
    }
}
// 无尽模式的怪物形象随深度放开：开头只有近战 Grok，随后加入 GPT 与 Gemini，很远之后 Claude 也可能出现。
int endlessAvatar(std::size_t index) {
    if (index < 6) return 2;
    if (index < 14) return 1 + avatar(1);
    if (index < 30) return 1 + avatar(2);
    return avatar(3);
}
// 开局段的一块平台：与上一块平台右边的间距、顶面高度、平台宽度。
// 十五关各写一张这样的台阶表，地形语言完全不同：长桥、高台、窄柱、深井、连续登高、V 形谷……
// 硬约束：间距不超过 205 像素、上升不超过 62 像素（单跳 94、二段跳约 180），
// 否则只按“右 + 跳”的回归脚本会卡住。
struct BaseStep {
    int gap;      // 距上一块平台右边的间距
    int y;        // 顶面高度（世界坐标，越小越高）
    int width;    // 平台宽度
};

// 一关的身份卡。地形卡与开局卡分开描述，是为了让“起步区手感”和“后段地形”能各自拉开差异：
//   gaps / widths / heights —— 扩展段（开局段之后）的间距、宽度与高度循环
//   count                   —— 扩展段平台数量，长关与短关因此长度明显不同
//   steps / stepCount       —— 开局台阶表：第 1 关为空，直接沿用教学关的十块平台
//   fragileBase             —— 断桥位掩码（第 i 位为 1 表示第 i 块平台会坍塌）
//   groundTrigger           —— 落刺是否允许在平台正上方触发（只有“头顶威胁”类关卡打开）
struct StageSpec {
    const wchar_t* name;        // 关名后缀
    const wchar_t* tagline;     // 选关界面的一句话玩法
    const wchar_t* hint;        // 关卡内底部的操作提示
    int theme;                  // 背景主题 0~4
    float gaps[3];              // 扩展段间距循环：随关卡递增，越往后空隙越宽
    float widths[3];            // 扩展段宽度循环：随关卡递减，越往后落脚点越窄
    int heights[6];             // 扩展段高度循环（世界坐标 Y，向下变大）
    int count;                  // 扩展段平台数量：随关卡递增，越往后越长
    const BaseStep* steps;      // 开局台阶表（nullptr 表示沿用教学关）
    int stepCount;              // 台阶数量
    unsigned fragileBase;       // 断桥位掩码
    bool groundTrigger;         // 落刺是否在平台正上方也能触发
};

// 十五张开局台阶表：每关一种完全不同的地形语言，玩家一进关就能看出来“这是哪一关”。
// 表里第一项是离上一块平台右边的间距，第二项是顶面高度（越小越高），第三项是平台宽度。
// 第 2～15 关用跨度配合最多 62 像素的抬升保留开局二段跳门槛。
// 第 1 关（教学）不写表，直接沿用 tutorial() 的十块平台。

// 2 断桥危机：出门先是一道必须二段跳才够得到的断口，之后是一串又窄又高的残柱，
// 落脚点窄、缺口大，脚下全是空的，一步没踩稳就得重来。
const BaseStep StepsBreak[] = {
    {205, 528, 90}, {0, 495, 180}, {150, 505, 140}, {45, 470, 110}, {165, 498, 190},
    {55, 470, 130}, {120, 500, 160}, {40, 475, 110}, {90, 505, 220}};

// 3 敌人来袭：斜向二段跳接宽阔高台，给巡逻战斗留出空间。
const BaseStep StepsPlateau[] = {
    {164, 488, 116}, {0, 470, 130},
    {55, 452, 210}, {45, 400, 260},
    {58, 344, 300}, {52, 340, 290}, {56, 336, 320},
    {52, 340, 300}, {56, 346, 280}, {52, 340, 260},
    // 旗台附近的人海巡逻迁往后段两块高台。
    {56, 372, 230}, {52, 340, 240}};

// 4 小心激光：二段跳落上窄柱，之后在高低交替的柱间躲避光束。
const BaseStep StepsPillars[] = {
    {164, 488, 110}, {11, 428, 150},
    {78, 388, 120}, {92, 452, 110}, {86, 390, 118}, {94, 452, 108},
    {88, 392, 120}, {92, 452, 110}, {86, 390, 118}, {94, 448, 130}};

// 5 终章：瘫坐眩晕：开局是全作最远的一道平断口（200 像素），落脚点只有 78 宽，
// 过桥之后是一整条又宽又平的竞技场跑道，平台少而大。
const BaseStep StepsArena[] = {
    {200, 526, 78}, {7, 508, 140},
    {55, 486, 300}, {50, 476, 300}, {48, 462, 320}, {46, 452, 300}};

// 6 水平弹幕：长桥分段错高，炮台沿各自桥面平射。
const BaseStep StepsLongBridge[] = {
    {164, 488, 100}, {21, 478, 130},
    {44, 486, 320}, {40, 458, 320}, {42, 486, 320}, {40, 458, 320},
    {44, 486, 320}, {40, 458, 320}, {42, 486, 320}};

// 7 隐藏拳头：斜跳接窄阶，隐藏拳头会把踩中地板的玩家弹起。
const BaseStep StepsStairs[] = {
    {164, 488, 121}, {0, 430, 150},
    {52, 396, 150}, {48, 370, 140}, {48, 346, 132}, {46, 324, 126},
    {44, 304, 120}, {44, 288, 115}, {42, 276, 110}, {40, 264, 120}};

// 8 伏击林径：开局是一道 195 像素的宽断口（只抬 26），对面板窄 88；
// 过去之后是两道山脊，先翻上去再翻回来，头顶的刺跟着地形起落。
const BaseStep StepsRidges[] = {
    {195, 524, 88}, {2, 500, 130},
    {70, 452, 190}, {70, 402, 180}, {72, 352, 170}, {76, 306, 160},
    {78, 352, 170}, {76, 400, 165}, {74, 352, 175}, {72, 308, 185}};

// 9 霓虹回廊：斜向缺口后是先升后降的小山。
const BaseStep StepsHill[] = {
    {164, 488, 115}, {6, 462, 130},
    {60, 404, 170}, {58, 364, 160}, {58, 344, 150}, {56, 348, 150},
    {58, 364, 155}, {58, 400, 160}, {60, 434, 170}, {58, 466, 180}};

// 10 熔心终局：开局 178 像素平断口，过桥后一路沉进 V 形深谷，再爬回高处。
const BaseStep StepsValley[] = {
    {178, 516, 92}, {15, 495, 130},
    {60, 468, 190}, {62, 496, 180}, {64, 516, 170}, {66, 512, 160},
    {64, 490, 150}, {62, 464, 145}, {60, 436, 140}, {58, 408, 135}};

// 11 苍崖逐风：越过开局断口，再沿台阶攀崖。
const BaseStep StepsClimb[] = {
    {164, 488, 105}, {11, 432, 150},
    {50, 396, 150}, {46, 368, 140}, {46, 342, 132}, {44, 318, 126},
    {42, 296, 120}, {42, 276, 116}, {40, 258, 112}, {40, 244, 118}};

// 12 残桥悬梯：开局 190 像素断口，之后是下坠的残梯，落脚板一块比一块低，脚下全是空的。
const BaseStep StepsFracture[] = {
    {190, 518, 85}, {10, 500, 130},
    {70, 478, 190}, {66, 496, 180}, {70, 514, 190}, {66, 524, 180},
    {70, 516, 190}, {66, 508, 180}, {70, 500, 190}, {60, 492, 240}};

// 13 暗林猎场：斜跳过桥，随后宽台与窄柱交替。
const BaseStep StepsMixed[] = {
    {164, 488, 108}, {13, 470, 130},
    {58, 430, 230}, {84, 470, 96}, {58, 414, 240}, {88, 468, 92},
    {58, 412, 230}, {84, 470, 96}, {58, 412, 250}, {80, 462, 120}};

// 14 光栅深井：二段跳上井沿，后半段沿井底行进。
const BaseStep StepsWell[] = {
    {164, 488, 119}, {0, 436, 150},
    {62, 458, 190}, {64, 480, 180}, {66, 500, 175}, {68, 514, 170},
    {66, 524, 165}, {64, 524, 170}, {62, 518, 175}, {60, 520, 200}};

// 15 终焉：斜跳接高台，沿连续起伏的地形抵达王座。
const BaseStep StepsFinale[] = {
    {164, 488, 118}, {1, 432, 150},
    {60, 400, 240}, {52, 360, 220}, {50, 320, 200}, {54, 356, 190},
    {56, 400, 200}, {54, 444, 210}, {52, 484, 220}, {50, 512, 230}};

// 十五张身份卡，同时是一张难度阶梯：间距 62→106、宽度 225→135、段数 6→13、怪物 6→12。
// 第 1 关是教学基准（从 tutorial() 读取平台与机关），从第 2 关起整张开局台阶表都被替换，
// 平台数量、宽窄、坡度走向都不一样，相邻平台依然保证单跳或二段跳能上去。
const StageSpec Stages[15] = {
    // 1 小试牛刀：教学基准，不参与难度递增。
    {L"小试牛刀", L"缓坡入门 / 地面尖刺", L"", 0,
     {68.0f, 62.0f, 68.0f}, {210.0f, 195.0f, 225.0f}, {360, 415, 455, 415, 360, 330}, 6,
     nullptr, 0, 0u, false},
    // 2 断桥危机：整条路线都是断桥，踩上去就塌，只能不停地往前跳。
    {L"断桥危机", L"二段跳过断口 / 窄残柱", L"", 1,
     {72.0f, 66.0f, 72.0f}, {205.0f, 192.0f, 218.0f}, {380, 345, 310, 345, 380, 415}, 10,
     StepsBreak, static_cast<int>(std::size(StepsBreak)), (1u << 3) | (1u << 5) | (1u << 7), false},
    // 3 敌人来袭：开局斜跳上台，宽平台上的巡逻战中穿插断桥和地刺。
    {L"敌人来袭", L"Grok 登场 / 巡逻战", L"", 2,
     {76.0f, 70.0f, 76.0f}, {200.0f, 188.0f, 212.0f}, {385, 345, 305, 345, 385, 425}, 9,
     StepsPlateau, static_cast<int>(std::size(StepsPlateau)), 1u << 7, false},
    // 4 小心激光：开局要斜跳上高崖，之后穿插断桥和地刺，节奏全在“亮起/熄灭”的窗口上。
    {L"小心激光", L"斜跳高崖 / 错峰光栅", L"", 3,
     {80.0f, 74.0f, 80.0f}, {195.0f, 184.0f, 206.0f}, {380, 310, 350, 390, 430, 400}, 7,
     StepsPillars, static_cast<int>(std::size(StepsPillars)), 1u << 9, false},
    // 5 终章：瘫坐眩晕：开局是全作最远的平断口，之后平台加宽成竞技场，结尾可选挑战 BOSS。
    {L"终章：瘫坐眩晕", L"GPT 登场 / 焦糖王爵", L"", 4,
     {84.0f, 78.0f, 84.0f}, {190.0f, 180.0f, 200.0f}, {370, 340, 370, 410, 450, 410}, 11,
     StepsArena, static_cast<int>(std::size(StepsArena)), 1u << 4, false},
    // 6 水平弹幕：开局斜跳下补一段，桥面连成一条，炮台按固定周期平射，考验贴地冲刺。
    {L"水平弹幕", L"斜跳落桥 / 长桥炮阵", L"", 3,
     {88.0f, 80.0f, 88.0f}, {185.0f, 176.0f, 195.0f}, {400, 372, 390, 418, 390, 362}, 8,
     StepsLongBridge, static_cast<int>(std::size(StepsLongBridge)), 1u << 3, false},
    // 7 隐藏拳头：开局是竖井斜跳，之后平台收窄，主要靠地板里的拳头把角色弹过去。
    {L"隐藏拳头", L"竖井斜跳 / 拳台弹射", L"", 0,
     {90.0f, 82.0f, 90.0f}, {180.0f, 172.0f, 190.0f}, {330, 300, 330, 370, 410, 370}, 9,
     StepsStairs, static_cast<int>(std::size(StepsStairs)), 1u << 3, false},
    // 8 伏击林径：开局一道宽断口，之后要同时留意脚下的断桥和头顶的落刺。
    {L"伏击林径", L"宽断口 / 头顶威胁", L"", 4,
     {92.0f, 84.0f, 92.0f}, {176.0f, 168.0f, 186.0f}, {420, 380, 340, 300, 340, 380}, 9,
     StepsRidges, static_cast<int>(std::size(StepsRidges)), 1u << 7, true},
    // 9 霓虹回廊：开局是斜跳里最高的一段，之后窄柱走廊，锯轮与光柱交替把路线切开。
    {L"霓虹回廊", L"高斜跳 / 锯轮配光柱", L"", 1,
     {94.0f, 86.0f, 94.0f}, {172.0f, 164.0f, 182.0f}, {340, 380, 340, 300, 340, 380}, 10,
     StepsHill, static_cast<int>(std::size(StepsHill)), 0u, false},
    // 10 熔心终局：开局平断口，落差最大，先一路下探再爬回高处，拉开锯轮、炮台和巡逻队之间的距离。
    {L"熔心终局", L"Gemini 登场 / 绯梦雷君", L"", 2,
     {96.0f, 88.0f, 96.0f}, {168.0f, 160.0f, 178.0f}, {470, 430, 390, 350, 390, 430}, 15,
     StepsValley, static_cast<int>(std::size(StepsValley)), 0u, false},
    // 11 苍崖逐风：开局斜跳上崖，之后每块平台都比前一块高，一路向上攀崖，崖壁不断掉落尖刺。
    {L"苍崖逐风", L"Claude 登场 / 连续登高", L"躲开 Claude 的封禁图，别撞上她！被击杀将退回第 11 关。", 4,
     {98.0f, 90.0f, 98.0f}, {164.0f, 156.0f, 174.0f}, {420, 380, 340, 300, 260, 290}, 11,
     StepsClimb, static_cast<int>(std::size(StepsClimb)), 0u, false},
    // 12 残桥悬梯：开局平断口，一路向下再回环，脆板与落刺同时逼你保持移动。
    {L"残桥悬梯", L"断口残梯 / 脆板下坠", L"", 3,
     {100.0f, 92.0f, 100.0f}, {160.0f, 152.0f, 170.0f}, {520, 470, 420, 380, 420, 470}, 16,
     StepsFracture, static_cast<int>(std::size(StepsFracture)), (1u << 3) | (1u << 5) | (1u << 7), true},
    // 13 暗林猎场：开局斜跳，敌人与三种陷阱混编，是终焉前的综合演练。
    {L"暗林猎场", L"斜跳过林 / 敌人与陷阱", L"", 0,
     {102.0f, 94.0f, 102.0f}, {156.0f, 148.0f, 166.0f}, {390, 350, 390, 430, 390, 350}, 12,
     StepsMixed, static_cast<int>(std::size(StepsMixed)), 0u, false},
    // 14 光栅深井：开局斜跳上井沿，井形地形配双列错峰光栅，是全作对时机要求最苛刻的一关。
    {L"光栅深井", L"斜跳井沿 / 双列错峰", L"", 1,
     {104.0f, 96.0f, 104.0f}, {150.0f, 142.0f, 160.0f}, {360, 400, 440, 480, 440, 400}, 12,
     StepsWell, static_cast<int>(std::size(StepsWell)), 0u, false},
    // 15 终焉：封禁王座：开局最后一道斜跳，五类机关综合 + BOSS 门 + 守门 Claude，难度最高。
    {L"终焉：封禁王座", L"斜跳开篇 / BOSS 守门", L"", 2,
     {106.0f, 98.0f, 106.0f}, {145.0f, 135.0f, 155.0f}, {400, 360, 320, 360, 400, 440}, 13,
     StepsFinale, static_cast<int>(std::size(StepsFinale)), 0u, false},
};

// 平台顶面高度；索引越界时返回 500，避免机关被放到屏幕之外。
float platformTop(const Level& level, std::size_t index) {
    return index < level.platforms.size() ? level.platforms[index].y : 500.0f;
}

// 在某块平台顶面放一组（两枚）缩地刺：底座贴着平台，整组会随接近伸缩。
void addSpikePair(Level& level, std::size_t index, float offset, int points = 100) {
    if (index >= level.platforms.size()) return;
    const float x = level.platforms[index].x + offset;
    const float y = platformTop(level, index) - 24.0f;
    level.spikes.push_back({x, y, 24, 24});
    level.spikes.push_back({x + 24.0f, y, 24, 24});
    level.spikeScores.push_back(points);
    level.spikeScores.push_back(points);
}

// 在平台上方挂一排倒挂尖刺：数量决定这一组有多宽，固定不会下落。
void addCeilingGroup(Level& level, std::size_t index, float offset, int count, int points = 120) {
    if (index >= level.platforms.size()) return;
    const float x = level.platforms[index].x + offset;
    const float y = platformTop(level, index) - 170.0f;
    for (int k = 0; k < count; ++k)
        level.overheadTraps.push_back({{x + k * 24.0f, y, 24, 42}, TrapStyle::Ceiling, 0, 120.0f, points});
}

// 预警落刺：平时挂在板上方，角色走到下方后先预警再砸下来。
void addFallingSpike(Level& level, std::size_t index, float offset) {
    if (index >= level.platforms.size()) return;
    const float x = level.platforms[index].x + offset;
    const float y = platformTop(level, index) - 185.0f;
    level.fallingSpikes.push_back({{x, y, 22, 28}, y});
}

// 定时光柱：period 为一个完整周期，active 为亮起的秒数，phase 让相邻光柱错峰。
void addLaser(Level& level, std::size_t index, float offset, float period, float active, float phase) {
    if (index >= level.platforms.size()) return;
    const float x = level.platforms[index].x + offset;
    level.lasers.push_back({{x, platformTop(level, index) - 120.0f, 10, 120}, period, active, phase});
}

// 水平锯轮：在 originX 附近按正弦往返，range 是往返半径。
void addSaw(Level& level, std::size_t index, float offset, float range, float rate) {
    if (index >= level.platforms.size()) return;
    const float x = level.platforms[index].x + offset;
    level.saws.push_back({{x, platformTop(level, index) - 85.0f, 22, 22}, x, range, rate});
}

// 水平炮台：架在平台右端，按 period 平射一发。
void addCannon(Level& level, std::size_t index, float offset, float period) {
    if (index >= level.platforms.size()) return;
    const float x = level.platforms[index].x + offset;
    level.cannons.push_back({{x, platformTop(level, index) - 24.0f, 24, 24}, -1, period});
}

// 隐藏拳头：埋在地板接缝里，踩上去把角色弹到高处。
void addFist(Level& level, std::size_t index, float offset) {
    if (index >= level.platforms.size()) return;
    level.fists.push_back({{level.platforms[index].x + offset, platformTop(level, index) - 4.0f, 32, 4}});
}

// 初始站位与巡逻两端共用同一个构造入口，供放置、迁移与射界预检使用。
Enemy patrolOn(const Rect& platform, float offset) {
    const float left = platform.x + 20.0f;
    const float right = std::max(left, platform.right() - 40.0f);
    const float x = std::clamp(platform.x + offset, left, right);
    return {{x, platform.y - 28.0f, 26, 28}, left, right};
}

void addPatrol(Level& level, std::size_t index, float offset) {
    if (index < level.platforms.size()) level.enemies.push_back(patrolOn(level.platforms[index], offset));
}

// 某块平台是不是断桥（踩上去会坍塌）。断桥上不允许摆放任何东西。
bool isFragileIndex(const Level& level, std::size_t index) {
    for (const auto& piece : level.fragile)
        if (piece.index == index) return true;
    return false;
}

// 判断某个矩形是否压在断桥上：水平范围相交，且垂直方向处在桥面或桥面上方的机关高度内。
bool standsOnFragile(const Level& level, const Rect& body) {
    for (const auto& piece : level.fragile) {
        if (piece.index >= level.platforms.size()) continue;
        const Rect& bridge = level.platforms[piece.index];
        const bool overBridge = body.right() > bridge.x && body.x < bridge.right();
        if (overBridge && body.y < bridge.y + 4.0f && body.bottom() > bridge.y - 300.0f) return true;
    }
    return false;
}

// 断桥清理：门、旗帜、怪物、各类机关与金币都不能落在会坍塌的平台上；
// 最后一个平台承载终点门，必须保持实体，因此也从断桥名单里剔除。
void sanitizeFragile(Level& level) {
    level.fragile.erase(std::remove_if(level.fragile.begin(), level.fragile.end(),
        [&](const FragilePlatform& piece) { return piece.index + 1 >= level.platforms.size(); }),
        level.fragile.end());
    auto purge = [&](auto& props) {
        props.erase(std::remove_if(props.begin(), props.end(),
            [&](const auto& prop) { return standsOnFragile(level, prop.body); }), props.end());
    };
    purge(level.enemies);
    purge(level.lasers);
    purge(level.saws);
    purge(level.cannons);
    purge(level.fists);
    purge(level.fallingSpikes);
    purge(level.overheadTraps);
    purge(level.coins);
    // 旗帜已经在挑选阶段跳过断桥，这里只需处理意外落到桥面上的矩形。
    level.checkpoints.erase(std::remove_if(level.checkpoints.begin(), level.checkpoints.end(),
        [&](const Rect& flag) { return standsOnFragile(level, flag); }), level.checkpoints.end());
}

// 判断某块平台是否已有存档旗帜：供旗帜生成后的末段威胁补齐跳过旗帜同台，避免新增威胁压住重生点。
bool holdsCampaignFlag(const Level& level, const Rect& platform) {
    for (const auto& flag : level.checkpoints)
        if (flag.right() > platform.x && flag.x < platform.right()) return true;
    return false;
}

// 从已定型的前两块推算下一块顶面。触及视口边界时反向修正，不消耗随机数。
float nextRoadHeight(const std::vector<Rect>& platforms, std::size_t index, float wanted, bool arenaEntry = false) {
    const float last = platforms[index - 1].y;
    const float low = std::max(240.0f, last - 62.0f);
    const float high = std::min(528.0f, last + 65.0f);
    const float y = std::clamp(wanted, low, high);
    if (index < 2) return y;
    const float earlier = platforms[index - 2].y;
    if (std::max({earlier, last, y}) - std::min({earlier, last, y}) >= 24.0f &&
        (!arenaEntry || std::abs(y - last) >= 24.0f)) return y;
    const float step = last >= earlier ? -28.0f : 28.0f;
    const float alternate = last + step;
    return alternate >= low && alternate <= high ? alternate : last - step;
}

// 教学关预置了绝对坐标的尖刺与顶部机关，其余机关和敌人在台面定型后才按台面生成。
void snapBaseProps(Level& level, const Rect& platform, float offsetY) {
    if (offsetY == 0) return;
    auto followPlatform = [&](Rect& body) {
        if (body.x >= platform.x && body.x < platform.right()) body.y += offsetY;
    };
    for (auto& spike : level.spikes) followPlatform(spike);
    for (auto& trap : level.overheadTraps) followPlatform(trap.body);
}

// 套用身份卡：先登记断桥位，再把第 1 块起的开局平台整体换成这张台阶表。
// 只有第 0 块出生台保持教学关的位置（弹簧与高路的入口正好压在它上面），
// 从第 1 块落脚板开始全部由台阶表决定：起跳距离、抬升高度、板面宽窄逐关不同，
// 玩家一进关跳的第一下就和别的关不一样。
// 台阶表的第 1、2 项固定是“第一块落脚板”和“第二块板”，它们必须给 x≈560~660 留出落脚面，
// 星羽支线从高路右沿跳下来就落在那一段上。
void buildBaseLayout(Level& level, const StageSpec& spec) {
    for (std::size_t index = 0; index < 10; ++index)
        if (spec.fragileBase & (1u << index)) level.fragile.push_back({index});
    // 教学关保留原台面的水平位置，并将旧机关吸附到修正后的台面。
    if (spec.steps == nullptr) {
        for (std::size_t i = 1; i < level.platforms.size(); ++i) {
            Rect& p = level.platforms[i];
            const float y = nextRoadHeight(level.platforms, i, p.y);
            snapBaseProps(level, p, y - p.y);
            p.y = y;
        }
        return;
    }
    level.platforms.resize(1);
    level.platformScores.resize(1);
    for (int i = 0; i < spec.stepCount; ++i) {
        const BaseStep& step = spec.steps[i];
        const Rect& previous = level.platforms.back();
        const float x = previous.right() + static_cast<float>(step.gap);
        const float y = nextRoadHeight(level.platforms, level.platforms.size(), static_cast<float>(step.y));
        const float w = std::max(80.0f, static_cast<float>(step.width));
        level.platforms.push_back({x, y, w, 24});
        level.platformScores.push_back(200);
    }
}

// 扩展段只负责铺路：先生成全部平台与断桥标记，机关、巡逻怪与后置动态旗帜随后分阶段独立装配。
void buildCampaignExpansion(Level& level, const StageSpec& spec, int stage) {
    const bool arena = (stage + 1) % 5 == 0;
    const int arenaStart = spec.count - 3;
    for (int i = 0; i < spec.count; ++i) {
        const float spacing = spec.gaps[i % 3];
        const float x = level.platforms.back().right() + spacing;
        // 跑道入口预留一次真实高差，只有最后三块彼此之间可以全平。
        float y = level.platforms.back().y;
        if (!arena || i <= arenaStart) {
            const bool enteringRunway = arena && i == arenaStart;
            const int heightStep = enteringRunway ? spec.count - 1 : i;
            y = nextRoadHeight(level.platforms, level.platforms.size(),
                static_cast<float>(spec.heights[heightStep % 6]), enteringRunway);
        }
        const float width = spec.widths[i % 3];
        level.platforms.push_back({x, y, width, 24});
        level.platformScores.push_back(250);
        // 断桥类关卡在扩展段掺入踩踏后坍塌的平台；它们在挑选旗帜之前加入，
        // 让第二面旗帜自动避开这些会消失的落脚点。最后一块平台承载终点门，永远保持实体。
        const bool brittleStage = stage == 1 || stage == 11;
        const bool brittleSlot = stage == 1 ? (i % 3 == 2) : (i % 3 == 0);
        if (brittleStage && brittleSlot && i + 1 < spec.count) level.fragile.push_back({level.platforms.size() - 1});
    }
    // 终点平台统一加宽，保证“终点门 + 可选 BOSS + 收尾落脚点”放得下。
    level.platforms.back().w = std::max(level.platforms.back().w, 220.0f);
}

// 机关在平台上的横向落点：既要避开“从左边起跳后约 30~40 像素的落地区”，
// 又要给撤退留出余地，所以按平台宽度的比例摆放，再夹进安全区间。
// 宽平台上机关落在中间，窄平台上贴着右端，落点永远在玩家脚下之外。
float hazardOffset(const Level& level, std::size_t index, float fraction) {
    if (index >= level.platforms.size()) return 0.0f;
    const float w = level.platforms[index].w;
    const float low = std::min(96.0f, std::max(64.0f, w * 0.35f));
    const float high = std::max(low, w - 44.0f);
    return std::clamp(w * fraction, low, high);
}

// 开局段机关：每关只摆自己的一两种招牌机关，数量与位置都贴合该关的主题。
// 平台宽窄逐关不同，所以机关的横向落点一律用 hazardOffset() 按比例算，避免压住落地区。
// difficulty 是 1~5 的难度档：第 4 档起追加光柱，第 5 档再加一排倒挂尖刺，让后段关卡从起步区就施压。
void addBaseHazards(Level& level, int stage, int difficulty) {
    switch (stage) {
    case 0:
        // 小试牛刀：只保留地面尖刺，给新手留出观察和起跳的空间。
        break;
    case 1:
        // 断桥危机：专注跳过断桥，地刺只放在实体平台。
        addSpikePair(level, 8, hazardOffset(level, 8, 0.55f));
        break;
    case 2:
        // 敌人来袭：高台平原，宽平台容纳正面战斗，断桥让玩家无法一直停在原处。
        addSpikePair(level, 4, hazardOffset(level, 4, 0.62f));
        addPatrol(level, 1, 55.0f);
        addPatrol(level, 3, hazardOffset(level, 3, 0.45f));
        addPatrol(level, 6, hazardOffset(level, 6, 0.45f));
        addPatrol(level, 9, hazardOffset(level, 9, 0.42f));
        break;
    case 3:
        // 小心激光：锯齿窄柱，四束错峰光柱插在柱间，第一束固定在 x=430 作为教学窗口。
        addLaser(level, 1, 90.0f, 3.4f, 1.2f, 0.0f);
        addLaser(level, 4, hazardOffset(level, 4, 0.5f), 3.8f, 1.3f, 1.8f);
        addLaser(level, 6, hazardOffset(level, 6, 0.5f), 3.6f, 1.2f, 0.7f);
        addLaser(level, 8, hazardOffset(level, 8, 0.5f), 3.8f, 1.1f, 2.0f);
        addPatrol(level, 3, hazardOffset(level, 3, 0.4f));
        break;
    case 4:
        // 终章：瘫坐眩晕：竞技场前的宽跑道，用上一关的激光热身。
        addLaser(level, 6, hazardOffset(level, 6, 0.72f), 4.0f, 1.0f, 2.0f);
        addPatrol(level, 3, hazardOffset(level, 3, 0.45f));
        break;
    case 5:
        // 水平弹幕：一条分段错高的长桥，三门炮台按周期平射，考验贴地冲刺。
        addCannon(level, 2, 90.0f, 2.6f);
        addCannon(level, 5, 150.0f, 2.8f);
        addCannon(level, 8, 130.0f, 2.4f);
        addCeilingGroup(level, 6, 120.0f, 2);
        break;
    case 6:
        // 隐藏拳头：一级级往上抬的窄台阶，地板里的拳头把角色直接弹到更高一层。
        addFist(level, 2, 104.0f);
        addFist(level, 5, hazardOffset(level, 5, 0.72f));
        addFist(level, 8, hazardOffset(level, 8, 0.72f));
        addPatrol(level, 6, hazardOffset(level, 6, 0.4f));
        break;
    case 7:
        // 伏击林径：两道山脊，在断桥前安排倒挂尖刺与预警落刺。
        addCeilingGroup(level, 2, 112.0f, 3);
        addCeilingGroup(level, 5, hazardOffset(level, 5, 0.55f), 3);
        addFallingSpike(level, 4, hazardOffset(level, 4, 0.4f));
        addFallingSpike(level, 6, hazardOffset(level, 6, 0.45f));
        addPatrol(level, 8, hazardOffset(level, 8, 0.45f));
        addLaser(level, 9, hazardOffset(level, 9, 0.55f), 3.6f, 1.0f, 1.4f);
        break;
    case 8:
        // 霓虹回廊：中间一座小山，窄台上锯轮与光柱交替，先在起步区体会一次完整节奏。
        addLaser(level, 3, hazardOffset(level, 3, 0.35f), 3.4f, 1.0f, 0.5f);
        addSaw(level, 5, 30.0f, 30.0f, 1.6f);
        addLaser(level, 7, hazardOffset(level, 7, 0.35f), 3.8f, 0.9f, 1.6f);
        addSaw(level, 8, 24.0f, 32.0f, 1.3f);
        addFist(level, 4, hazardOffset(level, 4, 0.65f));
        addFallingSpike(level, 9, hazardOffset(level, 9, 0.55f));
        break;
    case 9:
        // 熔心终局：V 形深谷，落差最大，用锯轮与炮台填住谷底。
        addSaw(level, 4, 32.0f, 44.0f, 1.2f);
        addCannon(level, 8, hazardOffset(level, 8, 0.6f), 3.6f);
        addPatrol(level, 6, hazardOffset(level, 6, 0.45f));
        break;
    case 10:
        // 苍崖逐风：八级连续登高，崖壁不断落刺；平台已经很窄，只在低处布机关。
        addFallingSpike(level, 4, hazardOffset(level, 4, 0.35f));
        addFallingSpike(level, 5, hazardOffset(level, 5, 0.35f));
        addFallingSpike(level, 6, hazardOffset(level, 6, 0.35f));
        addSpikePair(level, 8, hazardOffset(level, 8, 0.6f));
        break;
    case 11:
        // 残桥悬梯：下坠的残梯，脆板与落刺同时逼你保持移动。
        addFallingSpike(level, 4, hazardOffset(level, 4, 0.4f));
        addFallingSpike(level, 6, hazardOffset(level, 6, 0.4f));
        addSpikePair(level, 8, hazardOffset(level, 8, 0.6f));
        break;
    case 12:
        // 暗林猎场：宽台与窄杵交替，敌人 + 三种陷阱混编，开局就给出“先清再走”的提示。
        addSaw(level, 3, hazardOffset(level, 3, 0.5f), 24.0f, 1.5f);
        addLaser(level, 5, hazardOffset(level, 5, 0.5f), 3.6f, 1.0f, 1.0f);
        addFallingSpike(level, 6, hazardOffset(level, 6, 0.45f));
        addPatrol(level, 2, hazardOffset(level, 2, 0.35f));
        addPatrol(level, 7, hazardOffset(level, 7, 0.35f));
        break;
    case 13:
        // 光栅深井：整段沉进井里，两对光栅相位彼此错开，只能等同一个窗口。
        addLaser(level, 3, hazardOffset(level, 3, 0.3f), 3.2f, 0.9f, 0.0f);
        addLaser(level, 3, hazardOffset(level, 3, 0.72f), 3.2f, 0.9f, 1.6f);
        addLaser(level, 7, hazardOffset(level, 7, 0.3f), 3.6f, 0.8f, 0.8f);
        addLaser(level, 7, hazardOffset(level, 7, 0.72f), 3.6f, 0.8f, 2.4f);
        addPatrol(level, 4, hazardOffset(level, 4, 0.4f));
        break;
    default:
        // 终焉：封禁王座：开局段把五类机关各摆一次，作为最终综合考验的预告。
        addCannon(level, 3, hazardOffset(level, 3, 0.55f), 2.8f);
        addLaser(level, 5, hazardOffset(level, 5, 0.35f), 3.8f, 1.0f, 1.0f);
        addSaw(level, 7, 30.0f, 40.0f, 1.4f);
        addFallingSpike(level, 8, hazardOffset(level, 8, 0.5f));
        break;
    }
    // 难度递进：第 4 档起在开局段补一束光柱，第 5 档再加一排倒挂尖刺。
    // 前 3 档（第 1~9 关）保持各自的招牌机关，不加额外压力，教学节奏不变。
    if (difficulty >= 4) addLaser(level, 6, hazardOffset(level, 6, 0.55f), 3.6f, 1.1f, 1.2f);
    if (difficulty >= 5) addCeilingGroup(level, 3, hazardOffset(level, 3, 0.4f), 3);
}

// 扩展段机关：新机关优先演示，已学过的机关穿插在其他平台上。
// difficulty 是 1~5 的难度档：第 4 档起在中段补光柱，第 5 档把光柱加密一倍。
void addCampaignHazards(Level& level, int stage, int difficulty, std::size_t first) {
    // 非 BOSS 关将终点门前强制安全区从 420 像素收紧至 180 像素，避免末段出现长距离无威胁真空；
    // BOSS 关仍保留 420 像素竞技场缓冲，防止常规炮台或光柱干扰终局 BOSS 对决。
    const float goalSafeMargin = level.boss ? 420.0f : 180.0f;
    // 扩展段从开局台阶表之后开始（first 由 campaign() 按实际块数算好）；
    // i 用于让机关按“段序”错开摆放，不依赖绝对下标。
    for (std::size_t index = first; index < level.platforms.size(); ++index) {
        // 断桥上什么都不能有：整段跳过，连怪物密度也不往这里补。
        if (isFragileIndex(level, index)) continue;
        const Rect platform = level.platforms[index];
        // 终点平台以及终点前安全留白内不摆常规机关，保证进门结算落脚区干净。
        if (index + 1 >= level.platforms.size() || platform.right() > level.goal.x - goalSafeMargin) continue;
        const std::size_t i = index - first;
        const bool reserved = holdsCampaignFlag(level, platform);
        switch (stage) {
        case 0:
            // 小试牛刀：每两段一组缩地刺，节奏放到最慢。
            if (i % 2 == 0) addSpikePair(level, index, 90.0f, 120);
            break;
        case 1:
            // 断桥危机：在相隔较远的实体台上放地刺。
            if (i % 3 == 1) addSpikePair(level, index, 90.0f);
            break;
        case 2:
            // 敌人来袭：在巡逻战之间安排地刺，给玩家留出起跳距离。
            if (i % 3 == 1) addSpikePair(level, index, platform.w * 0.55f);
            else if (!reserved) addPatrol(level, index, platform.w * 0.35f);
            break;
        case 3:
            // 小心激光：每两段一束光柱，相位逐段推进，形成连续的光门节奏。
            if (i % 2 == 0) addLaser(level, index, platform.w * 0.5f, 3.4f, 1.0f, static_cast<float>(i) * 0.6f);
            else if (i % 4 == 1) addSpikePair(level, index, platform.w * 0.55f);
            break;
        case 4:
            // 瘫坐眩晕：地刺与激光之间留一块缓冲台，便于躲开文字。
            if (i % 4 == 0) addSpikePair(level, index, platform.w * 0.55f);
            if (i % 4 == 2) addLaser(level, index, platform.w * 0.55f, 3.8f, 1.0f, i * 0.5f);
            break;
        case 5:
            // 水平弹幕：长桥上每隔一段架一门炮台，需要卡着炮击间隔冲刺。
            if (!reserved && i % 2 == 0) addCannon(level, index, platform.w - 44.0f, 2.6f);
            if (i % 3 == 1) addCeilingGroup(level, index, platform.w * 0.5f, 2);
            if (i == 3) addLaser(level, index, platform.w * 0.55f, 3.6f, 1.0f, 1.2f);
            if (i == 5) addSpikePair(level, index, platform.w * 0.55f);
            break;
        case 6:
            // 隐藏拳头：每两段埋一个拳头，踩中直接飞过下一段间距，落点靠空中修正。
            // 拳头必须避开落点（平台左端约 25~50 像素），否则玩家每次落地都会被弹飞。
            if (i % 2 == 0) addFist(level, index, std::max(84.0f, platform.w * 0.6f));
            else if (i == 1) addSpikePair(level, index, platform.w * 0.55f);
            else if (i == 3) addLaser(level, index, platform.w * 0.55f, 3.6f, 1.0f, 0.6f);
            else if (i == 5) addCannon(level, index, platform.w - 44.0f, 3.0f);
            break;
        case 7:
            // 伏击林径：头顶机关的空档穿插地面机关。
            if (i % 2 == 0) addCeilingGroup(level, index, platform.w * 0.4f, 3);
            if (i % 3 == 2) addFallingSpike(level, index, platform.w * 0.6f);
            if (i == 1) addSpikePair(level, index, platform.w * 0.55f);
            if (i == 3) addFist(level, index, platform.w * 0.6f);
            if (i == 7) addCannon(level, index, platform.w - 44.0f, 3.0f);
            break;
        case 8:
            // 霓虹回廊：窄台上锯轮与光柱交替出现，站位必须精确。
            if (i % 2 == 0) addLaser(level, index, platform.w * 0.6f, 3.6f, 0.8f, static_cast<float>(i) * 0.5f);
            else addSaw(level, index, platform.w * 0.5f, 26.0f, 1.7f);
            break;
        case 9:
            // 熔心终局：锯轮和炮台隔开四块台面，后方留出调整落点和还击的空间。
            if (i == 1) addSaw(level, index, platform.w - 60.0f, 30.0f, 1.4f);
            if (i == 5) addCannon(level, index, platform.w - 44.0f, 3.6f);
            break;
        case 10:
            // 苍崖逐风：连续登高的崖壁上落刺不断，越往上越密。
            if (i % 2 == 1) addFallingSpike(level, index, platform.w * 0.5f);
            if (i % 3 == 0) addCeilingGroup(level, index, platform.w - 70.0f, 2);
            break;
        case 11:
            // 残桥悬梯：一路下坠的残梯中夹着落刺，踩上脆板要立刻起跳。
            if (i % 3 == 1) addFallingSpike(level, index, platform.w * 0.4f);
            if (i % 3 == 2) addSpikePair(level, index, platform.w * 0.55f, 120);
            break;
        case 12:
            // 暗林猎场：巡逻者、树冠倒刺与落刺混合的狩猎场。
            if (i % 2 == 0) addCeilingGroup(level, index, platform.w * 0.45f, 2);
            if (i % 3 == 1) addFallingSpike(level, index, platform.w * 0.3f);
            if (i % 4 == 2 && !reserved) addPatrol(level, index, platform.w * 0.5f);
            break;
        case 13:
            // 光栅深井：井底的双列光栅，只有在两束同时熄灭的瞬间才能穿过。
            if (i % 2 == 0) {
                addLaser(level, index, platform.w * 0.3f, 3.0f, 0.9f, static_cast<float>(i) * 0.4f);
                addLaser(level, index, platform.w * 0.7f, 3.0f, 0.9f, static_cast<float>(i) * 0.4f + 1.5f);
            }
            break;
        default:
            // 终焉：王座台阶把前面用过的机关各取一点，作为最后的综合考验。
            if (i % 3 == 0) addCannon(level, index, platform.w - 44.0f, 2.8f);
            else if (i % 3 == 1) addLaser(level, index, platform.w * 0.45f, 3.8f, 1.0f, static_cast<float>(i) * 0.3f);
            else addSaw(level, index, platform.w * 0.55f, 30.0f, 1.5f);
            if (i % 2 == 1) addFallingSpike(level, index, platform.w * 0.75f);
            break;
        }
    }
    // 难度递进：第 4 档起在扩展段每隔一段补一束光柱，第 5 档再加密一倍，
    // 让后段关卡的中段变成连续的“光门”，前段关卡完全不受影响。
    if (difficulty < 4) return;
    for (std::size_t index = first; index < level.platforms.size(); ++index) {
        if (isFragileIndex(level, index)) continue;
        const Rect platform = level.platforms[index];
        if (index + 1 >= level.platforms.size() || platform.right() > level.goal.x - goalSafeMargin) continue;
        const std::size_t i = index - first;
        const bool wanted = difficulty >= 5 ? (i % 2 == 1) : (i % 3 == 1);
        if (wanted) addLaser(level, index, platform.w * 0.35f, 3.4f, 1.0f, static_cast<float>(i) * 0.35f + 0.9f);
    }
}

// 旗台与左右各一台组成禁放区；其外还要检查弹道是否可能从任意巡逻位置穿过旗帜。
struct FlagZone {
    float x, ground, leftEdge, rightEdge;

    bool threatenedBy(float left, float right, const Rect& body, int direction = 0) const {
        if (right > leftEdge && left < rightEdge) return true;
        // 旗帜与角色宽 24、炮口左偏 12，右侧放宽到 +686 以覆盖整段 650 像素射程与旗面宽度。
        if (right < x - 650.0f || left > x + 686.0f ||
            body.bottom() < ground - 56.0f || body.y > ground + 16.0f) return false;
        return direction == 0 || (direction > 0 ? left <= x + 24.0f : right >= x);
    }

    bool unsafe(const Enemy& enemy) const {
        return threatenedBy(std::min(enemy.left, enemy.body.x),
            std::max(enemy.right + enemy.body.w, enemy.body.right()), enemy.body);
    }

    bool unsafe(const HorizontalCannon& cannon) const {
        return threatenedBy(cannon.body.x, cannon.body.right(), cannon.body, cannon.direction);
    }
};

FlagZone flagZone(const Level& level, std::size_t i, float x) {
    return {x, level.platforms[i].y, level.platforms[i == 0 ? 0 : i - 1].x,
        level.platforms[std::min(i + 1, level.platforms.size() - 1)].right()};
}

std::vector<FlagZone> checkpointZones(const Level& level) {
    std::vector<FlagZone> zones;
    for (const Rect& flag : level.checkpoints) {
        for (std::size_t i = 0; i < level.platforms.size(); ++i) {
            const Rect& p = level.platforms[i];
            if (flag.x >= p.x && flag.right() <= p.right()) {
                zones.push_back(flagZone(level, i, flag.x));
                break;
            }
        }
    }
    return zones;
}

template<class Threat>
bool safeForFlags(const std::vector<FlagZone>& zones, const Threat& threat) {
    return std::none_of(zones.begin(), zones.end(), [&](const FlagZone& z) { return z.unsafe(threat); });
}

// 用出生点和终点作为两端边界，按候选落点到最近巡逻中心的距离选址。
auto mostIsolatedPlatform(const Level& level, const std::vector<std::size_t>& candidates) {
    auto spacing = [&](std::size_t index) {
        const Rect& p = level.platforms[index];
        const float x = p.x + p.w * 0.55f;
        float gap = std::min(x - level.spawnX, level.goal.x - x);
        for (const auto& enemy : level.enemies)
            gap = std::min(gap, std::abs(x - (enemy.left + enemy.right + enemy.body.w) * 0.5f));
        return gap;
    };
    return std::max_element(candidates.begin(), candidates.end(),
        [&](auto a, auto b) { return spacing(a) < spacing(b); });
}

// 第十关每处锯轮或炮台都留出本台和下一台，补怪与旗帜迁移时同时避开。
bool inRecoveryZone(const Level& level, std::size_t index) {
    const float left = level.platforms[index - 1].x;
    const float right = level.platforms[index].right();
    for (const auto& saw : level.saws)
        if (saw.originX >= left && saw.originX < right) return true;
    for (const auto& cannon : level.cannons)
        if (cannon.body.x >= left && cannon.body.x < right) return true;
    return false;
}

// 数量兜底：沿主路中段向后均匀补足到目标怪物数。
// 出生区与星羽支线回落平台（前 3 块平台）留出安全区，断桥不摆巡逻者；非 BOSS 关终点前安全区收紧至 180 像素。
void ensureEnemyCount(Level& level, int stage, int target, const std::vector<FlagZone>& zones) {
    if (static_cast<int>(level.enemies.size()) >= target) return;
    const float goalSafeMargin = level.boss ? 420.0f : 180.0f;
    std::vector<std::size_t> candidates;
    for (std::size_t index = 3; index + 1 < level.platforms.size(); ++index) {
        if (isFragileIndex(level, index)) continue;
        const Rect& platform = level.platforms[index];
        if (stage == 9 && inRecoveryZone(level, index)) continue;
        if (platform.w < 96.0f) continue;
        if (platform.x < level.spawnX + 300.0f) continue;
        if (platform.right() > level.goal.x - goalSafeMargin) continue;
        if (holdsCampaignFlag(level, platform) || !safeForFlags(zones, patrolOn(platform, platform.w * 0.55f))) continue;
        const bool occupied = std::any_of(level.enemies.begin(), level.enemies.end(), [&](const Enemy& enemy) {
            return enemy.body.x < platform.right() && enemy.body.x + enemy.body.w > platform.x;
        });
        if (!occupied) candidates.push_back(index);
    }
    // 每次把下一只补到离已有巡逻中心最远的空台，按实际横距兼顾宽台和长断口。
    while (!candidates.empty() && static_cast<int>(level.enemies.size()) < target) {
        const auto best = mostIsolatedPlatform(level, candidates);
        const std::size_t index = *best;
        addPatrol(level, index, level.platforms[index].w * 0.55f);
        candidates.erase(best);
    }
}

// 这里用玩家看到的关号，避免把第十关写成第十一关。前两关不会调用补怪。
int rollStageAvatar(int stage) {
    const int number = stage + 1;
    if (number < 5) return 2;                          // 只有 Grok
    if (number < 10) return 1 + avatar(1);            // GPT、Grok
    if (number >= 11 && avatar(99) < 60 + (number - 11) * 5) return 0;
    return avatar(1) == 0 ? 1 : 3;                    // 第十关开始不再投放 Grok
}

// 迁移、补怪后再保底，避免随机抽签让新角色或星级目标整关缺席。
void ensureFeaturedEnemies(Level& level, int number) {
    if (level.enemies.empty()) return;
    if (number == 5 || number == 13 || number == 15) level.enemies.front().avatar = 1;
    if (number == 10) level.enemies.front().avatar = 3;
    if (number == 11 || number == 12) level.enemies.front().avatar = 0;
}

bool nearPlatformSurface(const Rect& surface, const Rect& hazard) {
    return hazard.right() > surface.x && hazard.x < surface.right() &&
        hazard.bottom() >= surface.y - 300.0f && hazard.y <= surface.bottom() + 4.0f;
}

// 统计某块主路平台当前已占用的危险机关名额（上限 2），用于判断纯净度及末段补机关时不超预算。
int countPlatformHazardSlots(const Level& level, std::size_t platformIndex, const SpikeActivity& groups) {
    if (platformIndex >= level.platforms.size()) return 0;
    const Rect& p = level.platforms[platformIndex];
    int total = 0;
    for (const auto& group : groups.traps) {
        bool present = false;
        for (auto idx : group.indices) {
            if (level.spikes[idx].w <= 0) continue;
            present |= nearPlatformSurface(p, level.spikes[idx]);
            for (const auto& trap : level.overheadTraps)
                if (trap.style == TrapStyle::Crusher && trap.linkedSpike == idx && trap.body.w > 0)
                    present |= nearPlatformSurface(p, trap.body);
        }
        total += present ? 1 : 0;
    }
    for (const auto& trap : level.overheadTraps)
        if (trap.style == TrapStyle::Ceiling && trap.body.w > 0) total += nearPlatformSurface(p, trap.body) ? 1 : 0;
    for (const auto& saw : level.saws)
        if (saw.body.w > 0)
            total += nearPlatformSurface(p, {saw.originX - saw.range, saw.body.y, saw.body.w + 2.0f * saw.range, saw.body.h}) ? 1 : 0;
    auto countList = [&](const auto& items) {
        for (const auto& item : items)
            if (item.body.w > 0) total += nearPlatformSurface(p, item.body) ? 1 : 0;
    };
    countList(level.lasers);
    countList(level.cannons);
    countList(level.fists);
    countList(level.fallingSpikes);
    return total;
}

// 判断新增一个机关包围盒后，是否会让任何主路平台或高路平台超过单台 2 机关的预算（断桥预算为 0）。
bool fitsHazardBudgetEverywhere(const Level& level, const Rect& candidateFootprint, const SpikeActivity& groups) {
    for (std::size_t i = 0; i < level.platforms.size(); ++i) {
        if (!nearPlatformSurface(level.platforms[i], candidateFootprint)) continue;
        if (isFragileIndex(level, i) || countPlatformHazardSlots(level, i, groups) >= 2) return false;
    }
    for (const auto& sky : level.skyPlatforms) {
        if (!nearPlatformSurface(sky.body, candidateFootprint)) continue;
        int skyCount = 0;
        for (const auto& fs : level.fallingSpikes)
            if (fs.body.w > 0 && nearPlatformSurface(sky.body, fs.body)) ++skyCount;
        for (const auto& trap : level.overheadTraps)
            if (trap.style == TrapStyle::Ceiling && trap.body.w > 0 && nearPlatformSurface(sky.body, trap.body)) ++skyCount;
        if (skyCount >= 2) return false;
    }
    return true;
}

// 判断某块主路平台上是否已有巡逻敌人（含完整巡逻往返区间），有敌人的平台不立存档旗帜。
bool platformHasEnemy(const Level& level, std::size_t platformIndex) {
    if (platformIndex >= level.platforms.size()) return false;
    const Rect& p = level.platforms[platformIndex];
    for (const auto& enemy : level.enemies) {
        if (!enemy.alive || enemy.body.w <= 0) continue;
        const float left = std::min(enemy.left, enemy.body.x);
        const float right = std::max(enemy.right + enemy.body.w, enemy.body.right());
        if (right > p.x && left < p.right() && enemy.body.bottom() >= p.y - 36.0f && enemy.body.y <= p.bottom() + 4.0f)
            return true;
    }
    return false;
}

// 在候选实体平台上寻找无重叠机关/敌人的安全旗帜横坐标：避开伸缩刺随机触发圈、落刺下落柱、锯轮扫掠区与各类贴地机关。
bool findSafeFlagX(const Level& level, std::size_t platformIndex, float preferredX, float minAllowedX, float maxAllowedX, float& outX, bool requireClear) {
    if (platformIndex + 1 >= level.platforms.size()) return false;
    if (isFragileIndex(level, platformIndex) || platformHasEnemy(level, platformIndex)) return false;
    const Rect& p = level.platforms[platformIndex];
    const float low = std::max(p.x + 10.0f, minAllowedX);
    const float high = std::min(p.right() - 34.0f, maxAllowedX);
    if (low > high) return false;

    // 单个威胁在同一高度的禁放范围是连续区间；若它覆盖两端，整台都无需逐点试探。
    if (requireClear) {
        const auto left = flagZone(level, platformIndex, low);
        const auto right = flagZone(level, platformIndex, high);
        auto blocksPlatform = [&](const auto& threat) { return left.unsafe(threat) && right.unsafe(threat); };
        if (std::any_of(level.enemies.begin(), level.enemies.end(), blocksPlatform) ||
            std::any_of(level.cannons.begin(), level.cannons.end(), blocksPlatform)) return false;
    }

    auto spotSafe = [&](float fx) {
        if (requireClear) {
            const FlagZone zone = flagZone(level, platformIndex, fx);
            for (const auto& e : level.enemies) if (zone.unsafe(e)) return false;
            for (const auto& c : level.cannons) if (zone.unsafe(c)) return false;
        }
        const Rect flag{fx, p.y - 44.0f, 24.0f, 44.0f};
        // 伸缩地刺最大随机触发半径为 15 像素，留出 20 像素安全余量保证重生不诱发尖刺。
        const Rect spikeGuard{fx - 20.0f, p.y - 152.0f, 64.0f, 152.0f};
        for (const auto& spike : level.spikes)
            if (spike.w > 0 && overlaps(spikeGuard, spike)) return false;
        for (const auto& laser : level.lasers)
            if (laser.body.w > 0 && overlaps({fx - 8.0f, flag.y, 40.0f, flag.h}, laser.body)) return false;
        for (const auto& cannon : level.cannons)
            if (cannon.body.w > 0 && overlaps({fx - 12.0f, flag.y, 48.0f, flag.h}, cannon.body)) return false;
        for (const auto& fist : level.fists)
            if (fist.body.w > 0 && overlaps({fx - 6.0f, p.y - 32.0f, 36.0f, 36.0f}, fist.body)) return false;
        for (const auto& saw : level.saws) {
            if (saw.body.w <= 0) continue;
            const Rect swept{saw.originX - saw.range - 4.0f, saw.body.y - 4.0f,
                saw.body.w + 2.0f * saw.range + 8.0f, saw.body.h + 8.0f};
            if (overlaps(flag, swept)) return false;
        }
        for (const auto& trap : level.overheadTraps) {
            if (trap.body.w <= 0) continue;
            const float h = trap.style == TrapStyle::Crusher ? std::max(trap.body.h, trap.extendedHeight) : trap.body.h;
            if (overlaps(flag, {trap.body.x - 4.0f, trap.body.y, trap.body.w + 8.0f, h})) return false;
        }
        // 落刺严格垂直下落，避开其垂直下落轨迹并留出 8 像素横向余量即可保证站在旗帜处绝不会被砸中。
        constexpr float FallMargin = 8.0f;
        for (const auto& fs : level.fallingSpikes) {
            if (fs.body.w <= 0) continue;
            const float dropH = std::max(fs.body.h, p.y - fs.homeY);
            if (overlaps(flag, {fs.body.x - FallMargin, fs.homeY, fs.body.w + 2.0f * FallMargin, dropH})) return false;
        }
        for (const auto& enemy : level.enemies)
            if (enemy.alive && enemy.body.w > 0 && overlaps({fx - 8.0f, flag.y, 40.0f, flag.h}, enemy.body)) return false;
        return true;
    };

    const float clamped = std::clamp(preferredX, low, high);
    if (spotSafe(clamped)) { outX = clamped; return true; }
    float bestX = low;
    float bestDist = 1.0e9f;
    bool found = false;
    for (float fx = low; fx <= high + 0.01f; fx += 4.0f) {
        const float candidate = std::min(fx, high);
        if (!spotSafe(candidate)) continue;
        const float dist = std::abs(candidate - preferredX);
        if (dist < bestDist) { bestDist = dist; bestX = candidate; found = true; }
    }
    if (found) outX = bestX;
    return found;
}

// 危险权重条目：记录每个平台、机关与巡逻敌人的中心横坐标及分值，用于计算累计危险比例。
struct DangerNode {
    float x;
    int score;
    int platformOwner; // 平台自身条目记为对应下标，机关与敌人记为 -1
};

// 汇总全关危险权重：实体平台 1 分，断桥 2 分，每个危险机关 +3 分，普通巡逻怪 +3 分，Claude 敌人 +5 分。
std::vector<DangerNode> collectDangerNodes(const Level& level, const SpikeActivity& groups) {
    std::vector<DangerNode> nodes;
    nodes.reserve(level.platforms.size() + level.enemies.size() + groups.traps.size() + level.overheadTraps.size() +
        level.lasers.size() + level.saws.size() + level.cannons.size() + level.fists.size() + level.fallingSpikes.size());
    for (std::size_t i = 0; i < level.platforms.size(); ++i) {
        const Rect& p = level.platforms[i];
        nodes.push_back({p.x + p.w * 0.5f, isFragileIndex(level, i) ? 2 : 1, static_cast<int>(i)});
    }
    for (const auto& group : groups.traps) {
        float left = 1.0e9f, right = -1.0e9f;
        bool valid = false;
        for (auto idx : group.indices) {
            if (level.spikes[idx].w <= 0) continue;
            left = std::min(left, level.spikes[idx].x);
            right = std::max(right, level.spikes[idx].right());
            valid = true;
            for (const auto& trap : level.overheadTraps) {
                if (trap.style == TrapStyle::Crusher && trap.linkedSpike == idx && trap.body.w > 0) {
                    left = std::min(left, trap.body.x);
                    right = std::max(right, trap.body.right());
                }
            }
        }
        if (valid) nodes.push_back({(left + right) * 0.5f, 3, -1});
    }
    for (const auto& trap : level.overheadTraps)
        if (trap.style == TrapStyle::Ceiling && trap.body.w > 0)
            nodes.push_back({trap.body.x + trap.body.w * 0.5f, 3, -1});
    for (const auto& laser : level.lasers)
        if (laser.body.w > 0) nodes.push_back({laser.body.x + laser.body.w * 0.5f, 3, -1});
    for (const auto& saw : level.saws)
        if (saw.body.w > 0) nodes.push_back({saw.originX + saw.body.w * 0.5f, 3, -1});
    for (const auto& cannon : level.cannons)
        if (cannon.body.w > 0) nodes.push_back({cannon.body.x + cannon.body.w * 0.5f, 3, -1});
    for (const auto& fist : level.fists)
        if (fist.body.w > 0) nodes.push_back({fist.body.x + fist.body.w * 0.5f, 3, -1});
    for (const auto& fs : level.fallingSpikes)
        if (fs.body.w > 0) nodes.push_back({fs.body.x + fs.body.w * 0.5f, 3, -1});
    for (const auto& enemy : level.enemies) {
        if (!enemy.alive || enemy.body.w <= 0) continue;
        const float cx = (std::min(enemy.left, enemy.body.x) + std::max(enemy.right + enemy.body.w, enemy.body.right())) * 0.5f;
        nodes.push_back({cx, enemy.avatar == 0 ? 5 : 3, -1});
    }
    return nodes;
}

// 在平台、断桥、机关与怪物全部就位后动态摆放两面存档旗帜：
// 第一面保持在出生区安全实体平台；非 BOSS 关第二面按首旗至次旗累计危险分最接近全关总危险分的 55%～60% 选点；
// BOSS 关第二面精准放置在 BOSS 警戒触发区（bossBody.x - 385）左侧最近且距终点至少 600 像素的安全实体平台上。
std::size_t placeCampaignCheckpoints(Level& level) {
    level.checkpoints.clear();
    constexpr float WantedFirstX = 555.0f;
    std::size_t firstPlatform = 0;
    float firstX = level.spawnX;
    float bestFirstDist = 1.0e9f;
    bool foundFirst = false;
    for (bool requireClear : {true, false}) {
        for (std::size_t i = 0; i + 1 < level.platforms.size(); ++i) {
            const Rect& p = level.platforms[i];
            if (p.x > 850.0f) break;
            if (i == 0) continue;
            float candidateX = 0.0f;
            if (!findSafeFlagX(level, i, WantedFirstX, 0.0f, level.goal.x - 600.0f, candidateX, requireClear)) continue;
            const float dist = std::abs(candidateX - WantedFirstX);
            if (dist < bestFirstDist) {
                bestFirstDist = dist;
                firstPlatform = i;
                firstX = candidateX;
                foundFirst = true;
            }
        }
        if (foundFirst) break;
    }
    if (!foundFirst) {
        firstPlatform = 0;
        firstX = std::clamp(WantedFirstX, level.platforms[0].x + 10.0f, level.platforms[0].right() - 34.0f);
    }
    level.checkpoints.push_back({firstX, level.platforms[firstPlatform].y - 44.0f, 24.0f, 44.0f});

    std::size_t secondPlatform = firstPlatform;
    float secondX = firstX;
    bool foundSecond = false;

    // 同一次选址中地形不变，严格筛选与迁移兜底共用分组及权重。BOSS 关只看警戒线。
    const auto groups = level.boss ? SpikeActivity{} : SpikeActivity::tutorial(level.spikes);
    const auto nodes = level.boss ? std::vector<DangerNode>{} : collectDangerNodes(level, groups);
    int totalDanger = 0;
    for (const auto& node : nodes) totalDanger += node.score;
    totalDanger = std::max(1, totalDanger);

    for (bool requireClear : {true, false}) {
        if (level.boss) {
            // BOSS 警戒触发线为 bossBody.x - 385，同时满足距终点不少于 600 像素（严格小于 goal.x - 600 兼容既有回归边界）。
            const float bossTriggerLeft = level.bossBody.x - 385.0f - 24.0f;
            const float maxAllowedX = std::min(bossTriggerLeft, level.goal.x - 601.0f);
            const float minAllowedX = firstX + 450.0f;
            for (std::size_t i = level.platforms.size() - 1; i > firstPlatform; --i) {
                if (i + 1 >= level.platforms.size()) continue;
                float candidateX = 0.0f;
                if (!findSafeFlagX(level, i, maxAllowedX, minAllowedX, maxAllowedX, candidateX, requireClear)) continue;
                secondPlatform = i;
                secondX = candidateX;
                foundSecond = true;
                break;
            }
        } else {
            const float firstCenter = firstX + 12.0f;
            const float minAllowedX = firstX + 450.0f;
            const float maxAllowedX = level.goal.x - 360.0f;
            float bestCost = 1.0e9f;

            // 与终点所在平台之间至少间隔 3 块平台，即候选下标 i 满足 i + 5 <= platforms.size()。
            for (std::size_t i = firstPlatform + 1; i + 5 <= level.platforms.size(); ++i) {
                const Rect& p = level.platforms[i];
                float candidateX = 0.0f;
                if (!findSafeFlagX(level, i, p.x + p.w * 0.35f, minAllowedX, maxAllowedX, candidateX, requireClear)) continue;

                const float secondCenter = candidateX + 12.0f;
                int segmentDanger = 0;
                for (const auto& node : nodes) {
                    if (node.platformOwner == static_cast<int>(i)) {
                        segmentDanger += node.score;
                    } else if (node.x > firstCenter && node.x <= secondCenter) {
                        segmentDanger += node.score;
                    }
                }
                const float ratio = static_cast<float>(segmentDanger) / static_cast<float>(totalDanger);
                const float bandDist = ratio < 0.55f ? (0.55f - ratio) : (ratio > 0.60f ? (ratio - 0.60f) : 0.0f);
                const float midDist = std::abs(ratio - 0.575f);
                const float cleanBonus = countPlatformHazardSlots(level, i, groups) == 0 ? 0.0f : 0.005f;
                const float cost = bandDist + midDist * 0.05f + cleanBonus;
                if (cost < bestCost) {
                    bestCost = cost;
                    secondPlatform = i;
                    secondX = candidateX;
                    foundSecond = true;
                }
            }
        }
        if (foundSecond) break;
    }

    if (foundSecond) {
        level.checkpoints.push_back({secondX, level.platforms[secondPlatform].y - 44.0f, 24.0f, 44.0f});
    }
    return secondPlatform;
}

// 统计第二面旗帜右侧到终点门之间的保守有效威胁数（敌人与致命/伤害型机关，隐藏弹射拳头不充当有效威胁）。
int countEffectiveTailThreats(const Level& level, float afterX, float beforeX) {
    int threats = 0;
    const auto inSpan = [&](float cx) { return cx > afterX && cx < beforeX; };
    for (const auto& enemy : level.enemies) {
        if (!enemy.alive || enemy.body.w <= 0) continue;
        if (inSpan(enemy.body.x + enemy.body.w * 0.5f)) ++threats;
    }
    const auto groups = SpikeActivity::tutorial(level.spikes);
    for (const auto& group : groups.traps) {
        float left = 1.0e9f, right = -1.0e9f;
        bool valid = false;
        for (auto idx : group.indices) {
            if (level.spikes[idx].w <= 0) continue;
            left = std::min(left, level.spikes[idx].x);
            right = std::max(right, level.spikes[idx].right());
            valid = true;
        }
        if (valid && inSpan((left + right) * 0.5f)) ++threats;
    }
    for (const auto& laser : level.lasers)
        if (laser.body.w > 0 && inSpan(laser.body.x + laser.body.w * 0.5f)) ++threats;
    for (const auto& saw : level.saws)
        if (saw.body.w > 0 && inSpan(saw.originX + saw.body.w * 0.5f)) ++threats;
    for (const auto& cannon : level.cannons)
        if (cannon.body.w > 0 && inSpan(cannon.body.x + cannon.body.w * 0.5f)) ++threats;
    for (const auto& fs : level.fallingSpikes)
        if (fs.body.w > 0 && inSpan(fs.body.x + fs.body.w * 0.5f)) ++threats;
    // 同平台的多枚倒挂尖刺保守合算为 1 处有效威胁，避免单组倒刺虚增计数导致末段仍偏空。
    float lastCeilingRight = -1.0e9f;
    for (const auto& trap : level.overheadTraps) {
        if (trap.style != TrapStyle::Ceiling || trap.body.w <= 0) continue;
        if (!inSpan(trap.body.x + trap.body.w * 0.5f)) continue;
        if (trap.body.x > lastCeilingRight + 8.0f) ++threats;
        lastCeilingRight = std::max(lastCeilingRight, trap.body.right());
    }
    return threats;
}

// 消除非 BOSS 关末段真空：若第二面旗帜到终点门之间的有效威胁不足 2 个，
// 自动在第二面旗帜之后、终点之前的非断桥实体平台上补充 1～2 个巡逻怪或本关适配机关（不与旗帜同台、单台最多 2 机关）。
void ensureTailThreats(Level& level, int stage, std::size_t secondFlagPlatform, const std::vector<FlagZone>& zones) {
    if (level.boss || level.checkpoints.size() < 2) return;
    const float afterX = level.checkpoints[1].right();
    const float beforeX = level.goal.x;

    while (countEffectiveTailThreats(level, afterX, beforeX) < 2) {
        bool added = false;
        std::vector<std::size_t> candidates;
        // 优先在旗帜之后、无旗帜且无敌人的安全实体平台上补充巡逻怪，贴合原有战斗密度且不挤占机关预算。
        for (std::size_t idx = secondFlagPlatform + 1; idx + 1 < level.platforms.size(); ++idx) {
            if (isFragileIndex(level, idx) || holdsCampaignFlag(level, level.platforms[idx])) continue;
            const Rect& p = level.platforms[idx];
            if (p.w < 96.0f || p.right() > level.goal.x - 180.0f) continue;
            if (platformHasEnemy(level, idx) || !safeForFlags(zones, patrolOn(p, p.w * 0.55f))) continue;
            candidates.push_back(idx);
        }
        if (stage >= 2 && !candidates.empty()) {
            const auto idx = *mostIsolatedPlatform(level, candidates);
            addPatrol(level, idx, level.platforms[idx].w * 0.55f);
            level.enemies.back().avatar = rollStageAvatar(stage);
            continue;
        }

        // 若所有候选平台均已有巡逻怪或偏窄，则在未满 2 机关预算的安全实体平台上补 1 处适配机关。
        const auto groups = SpikeActivity::tutorial(level.spikes);
        for (std::size_t idx = secondFlagPlatform + 1; idx + 1 < level.platforms.size(); ++idx) {
            if (isFragileIndex(level, idx) || holdsCampaignFlag(level, level.platforms[idx])) continue;
            const Rect& p = level.platforms[idx];
            if (p.right() > level.goal.x - 180.0f || countPlatformHazardSlots(level, idx, groups) >= 2) continue;
            if (stage <= 2 || stage == 11) {
                const float offset = hazardOffset(level, idx, 0.55f);
                if (!fitsHazardBudgetEverywhere(level, {p.x + offset, p.y - 24.0f, 48.0f, 24.0f}, groups)) continue;
                addSpikePair(level, idx, offset, 120);
            } else if (stage == 5) {
                const float offset = std::max(64.0f, p.w - 44.0f);
                const HorizontalCannon cannon{{p.x + offset, p.y - 24.0f, 24, 24}, -1, 2.6f};
                if (!safeForFlags(zones, cannon) || !fitsHazardBudgetEverywhere(level, cannon.body, groups)) continue;
                addCannon(level, idx, offset, 2.6f);
            } else {
                const float offset = hazardOffset(level, idx, 0.5f);
                if (!fitsHazardBudgetEverywhere(level, {p.x + offset, p.y - 120.0f, 10.0f, 120.0f}, groups)) continue;
                addLaser(level, idx, offset, 3.4f, 1.0f, 0.8f);
            }
            added = true;
            break;
        }
        if (!added) break;
    }
}
}

// 每关的展示信息：选关界面与关卡内提示都从这里取，避免关名与玩法说明各写一份。
LevelInfo levelInfo(int chapter) {
    const auto& stage = Stages[std::clamp(chapter, 0, 14)];
    return {stage.name, stage.tagline, stage.hint, stage.theme};
}

// 难度档（1~5）：按关卡序号线性递增，选关界面用它画出星级。
// 对应关系：第 1~5 关 1 档、第 6~9 关 2 档、第 10~11 关 3 档、第 12~14 关 4 档、第 15 关 5 档。
int levelDifficulty(int chapter) {
    return 1 + (std::clamp(chapter, 0, 14) * 4) / 14;
}

// 在生成阶段一次性分配名额。跨平台的机关必须在所有关联平台上都有空位。
void Level::limitPlatformHazards(int stage) {
    // 齿尖距主路台面至少 80 像素；检查整段水平往返扫过的范围，包括相邻高台。
    for (auto& saw : saws) {
        for (const auto& p : platforms) {
            if (saw.originX + saw.range + 29 > p.x && saw.originX - saw.range - 5 < p.right())
                saw.body.y = std::min(saw.body.y, p.y - 80.0f - 29.0f);
        }
    }
    std::vector<Rect> surfaces = platforms;
    for (const auto& sky : skyPlatforms) surfaces.push_back(sky.body);
    std::vector<int> remaining(surfaces.size(), 2);
    for (const auto& bridge : fragile) remaining.at(bridge.index) = 0;

    auto reserve = [&](const Rect& footprint) {
        std::vector<std::size_t> owners;
        for (std::size_t i = 0; i < surfaces.size(); ++i) {
            const auto& p = surfaces[i];
            // 覆盖悬在上方的危险区，以及紧贴平台底面悬挂的机关。
            if (footprint.right() <= p.x || footprint.x >= p.right() ||
                footprint.bottom() < p.y - 300 || footprint.y > p.bottom() + 4) continue;
            if (remaining[i] == 0) return false;
            owners.push_back(i);
        }
        for (auto i : owners) --remaining[i];
        return true;
    };
    auto trim = [&](auto& hazards) {
        hazards.erase(std::remove_if(hazards.begin(), hazards.end(),
            [&](const auto& hazard) { return !reserve(hazard.body); }), hazards.end());
    };

    // 标志性机制先取名额；同类机关保持原有摆放顺序。
    const bool laserStage = stage == 3 || stage == 8 || stage == 13;
    if (laserStage) trim(lasers);
    if (stage == 5) trim(cannons);
    if (stage == 6) trim(fists);

    // 沿用实战中的相邻地刺分组，把所有联动上排纳入同一个包围范围。
    const auto groups = SpikeActivity::tutorial(spikes);
    std::vector<bool> keep(spikes.size());
    for (const auto& group : groups.traps) {
        Rect bounds = spikes[group.indices.front()];
        auto include = [&](const Rect& r) {
            const float right = std::max(bounds.right(), r.right());
            const float bottom = std::max(bounds.bottom(), r.bottom());
            bounds.x = std::min(bounds.x, r.x);
            bounds.y = std::min(bounds.y, r.y);
            bounds.w = right - bounds.x;
            bounds.h = bottom - bounds.y;
        };
        for (auto index : group.indices) include(spikes[index]);
        for (const auto& upper : overheadTraps)
            if (upper.style == TrapStyle::Crusher &&
                std::find(group.indices.begin(), group.indices.end(), upper.linkedSpike) != group.indices.end())
                include(upper.body);
        const bool accepted = reserve(bounds);
        for (auto index : group.indices) keep[index] = accepted;
    }

    // 同步压紧分数表，修正上排引用；夹击被裁时上下两排一并消失。
    std::vector<std::size_t> remap(spikes.size());
    std::size_t count = 0, scored = 0;
    for (std::size_t i = 0; i < spikes.size(); ++i) {
        if (!keep[i]) continue;
        remap[i] = count;
        spikes[count] = spikes[i];
        if (i < spikeScores.size()) spikeScores[scored++] = spikeScores[i];
        ++count;
    }
    spikes.resize(count);
    spikeScores.resize(scored);
    if (!laserStage) trim(lasers);
    if (stage != 5) trim(cannons);
    if (stage != 6) trim(fists);
    trim(fallingSpikes);
    // 锯轮按整个水平运动范围占位。
    saws.erase(std::remove_if(saws.begin(), saws.end(), [&](const Saw& saw) {
        return !reserve({saw.originX - saw.range, saw.body.y, saw.body.w + 2 * saw.range, saw.body.h});
    }), saws.end());
    overheadTraps.erase(std::remove_if(overheadTraps.begin(), overheadTraps.end(), [&](const OverheadTrap& trap) {
        if (trap.style == TrapStyle::Ceiling) return !reserve(trap.body);
        return trap.linkedSpike >= keep.size() || !keep[trap.linkedSpike];
    }), overheadTraps.end());
    for (auto& trap : overheadTraps)
        if (trap.style == TrapStyle::Crusher) trap.linkedSpike = remap[trap.linkedSpike];
}

Level Level::campaign(int index) {
    // 第一步：取本关身份卡，复用教学关的十块基础平台，再清空它自带的全部机关。
    const int stage = std::clamp(index, 0, 14);
    const StageSpec& spec = Stages[stage];
    const LevelInfo info = levelInfo(stage);
    Level result = tutorial();
    result.theme = spec.theme;
    result.name = L"第" + std::to_wstring(stage + 1) + L"关 · " + info.name;
    // 第一关直接沿用教学关的机关布局：它的机关位置与分值就是整个游戏的教学基准，
    // 后续关卡才把这些机关清空，再按各自的身份卡重建。
    if (stage != 0) {
        result.spikes.clear(); result.spikeScores.clear();
    }
    result.overheadTraps.clear();
    result.lasers.clear(); result.saws.clear(); result.cannons.clear(); result.fists.clear();
    result.enemies.clear(); result.fallingSpikes.clear(); result.fragile.clear();
    result.fallingSpikeGroundTrigger = spec.groundTrigger;
    // 难度档与怪物目标都由关卡序号推出：难度 1~5（选关页显示），第三关起怪物 6~12 只，逐关递增。
    const int difficulty = levelDifficulty(stage);
    int enemyTarget = stage < 2 ? 0 : 6 + (stage * 6) / 14;
    // 第三关原有十名 Grok，地刺占用的巡逻位置由补怪逻辑重新分配。
    if (stage == 2) enemyTarget = 10;
    // 第二步：套用身份卡（起伏、宽窄、断桥），再铺高路与扩展段。
    // 顺序不能换：宽度会影响扩展段的起点，断桥要在挑旗帜之前确定。
    buildBaseLayout(result, spec);
    buildAdventureRoute(result);
    // 高路跟随主题生成，不能让相同背景提前带入第八关的落刺。
    if (stage < 7) result.fallingSpikes.clear();
    // 开局台阶表的块数逐关不同（9~12 块），扩展段从“开局段之后”开始，所以下标要现算。
    const std::size_t baseCount = result.platforms.size();
    buildCampaignExpansion(result, spec, stage);
    const auto end = result.platforms.back();
    // 后段落脚面较窄，门与守门怪均需落在最后一块平台以内。
    result.goal = {end.x + std::min(130.0f, end.w - 46.0f), end.y - 52, 32, 52};
    result.width = end.right();
    // 第三步：BOSS 关把终点平台向右加长，站得下 BOSS（第 5、10 关可绕过，第 15 关必须击败）。
    if (stage == 4 || stage == 9 || stage == 14) {
        result.boss = true;
        if (stage == 9) result.bossKind = BossKind::Cloud;
        if (stage == 14) result.bossKind = BossKind::Kraken;
        result.platforms.back().w += 80.0f;
        result.width = result.platforms.back().right();
        result.bossBody = {result.goal.x + 40.0f, result.goal.y + result.goal.h - 72.0f, 56, 72};
        result.bossGate = stage == 14;
    }
    // 第四步：先清空教学关默认旗帜，依次铺设开局与扩展段机关、补充巡逻敌人、分配形象，
    // 再执行单平台最多 2 机关限额裁剪与断桥清理；终焉关的守门 Claude 一并在此阶段就位。
    result.checkpoints.clear();
    addBaseHazards(result, stage, difficulty);
    addCampaignHazards(result, stage, difficulty, baseCount);
    // 先预留两块可放旗帜的落脚台，补怪后再根据最终危险分重新选旗。
    placeCampaignCheckpoints(result);
    ensureEnemyCount(result, stage, enemyTarget, checkpointZones(result));
    for (auto& enemy : result.enemies) enemy.avatar = rollStageAvatar(stage);
    result.limitPlatformHazards(stage);
    sanitizeFragile(result);
    if (stage == 14) {
        result.banStorm = true;
        result.enemies.push_back({{result.goal.x + 100.0f, result.goal.y + result.goal.h - 28.0f, 26, 28},
            result.goal.x + 100.0f, result.goal.x + 100.0f, 0.0f, 1, true, 0});
    }
    // 第五步：在地形、断桥、机关与怪物全部确定后，按动态危险权重或 BOSS 警戒线定位两面存档旗帜，
    // 并检查非 BOSS 关第二面旗帜至终点门之间的有效威胁数，不足 2 个时自动在安全实体平台上补齐。
    const std::size_t secondFlagPlatform = placeCampaignCheckpoints(result);
    const auto zones = checkpointZones(result);
    // 只有没有天然净空候选时才需要迁移。迁移时沿用原形象，补怪位置同样检查两面旗。
    std::vector<int> displaced;
    result.enemies.erase(std::remove_if(result.enemies.begin(), result.enemies.end(), [&](const Enemy& e) {
        if (safeForFlags(zones, e)) return false;
        displaced.push_back(e.avatar);
        return true;
    }), result.enemies.end());
    result.cannons.erase(std::remove_if(result.cannons.begin(), result.cannons.end(),
        [&](const HorizontalCannon& c) { return !safeForFlags(zones, c); }), result.cannons.end());
    const auto kept = result.enemies.size();
    const int target = std::max(enemyTarget + (result.banStorm ? 1 : 0), static_cast<int>(kept + displaced.size()));
    ensureEnemyCount(result, stage, target, zones);
    for (std::size_t i = kept; i < result.enemies.size(); ++i) {
        result.enemies[i].avatar = i - kept < displaced.size() ? displaced[i - kept] : rollStageAvatar(stage);
    }
    ensureTailThreats(result, stage, secondFlagPlatform, zones);
    ensureFeaturedEnemies(result, stage + 1);
    // 第六步：金币最后统一补齐；断桥上的金币会随桥面消失，所以直接跳过。
    for (std::size_t i = 0; i < result.platforms.size(); ++i)
        if (!isFragileIndex(result, i)) addRoadCoins(result, i);
    return result;
}
void World::load(int index, bool endlessMode, bool hiddenBoss) {
    // 加载模式时清除上一局状态；继续游戏不调用这里，因此不会丢失进度。
    chapter = std::clamp(index, 0, 14);
    endless = endlessMode;
    // 地图先按基础数值初始化。闯关和无尽开局后都由 World::applyGrowth 同步昵称属性。
    speedStat = 10.0f;
    jumpStat = 10.0f;
    // 两种模式独立构造，避免进入无尽时先生成并丢弃整张闯关地图。
    if (!endless) {
        level = Level::campaign(chapter);
        // 隐藏挑战借用第五关地图；只有主动选择才换成拳王并锁住终点。
        if (chapter == 4 && hiddenBoss) {
            level.bossKind = BossKind::Popcorn;
            level.bossGate = true;
            level.name = L"第5关 · 隐藏挑战：爆米花拳王";
        }
    } else {
        // 无尽模式从安全起点开始，前方按固定规则生成，永远没有终点判定。
        level = Level{};
        level.name = L"无尽模式";
        level.theme = 5;
        level.platforms = {{0, 550, 275, 90}};
        level.platformScores = {0};
        level.spawnX = 60; level.spawnY = 522;
        level.checkpoints.clear(); level.goal = {-1000, 0, 1, 1};
        level.width = 275;
        // 无尽模式没有高路平台，允许落刺在角色正上方直接进入预警。
        level.fallingSpikeGroundTrigger = true;
        addRoadCoins(level, 0);
    }
    checkpointActive = false; checkpointIndex = 0; won = false; elapsed = 0; deaths = 0;
    challenge = {};
    banPending = false;
    returnToEleven = false;
    stamina = InitialStamina;
    scoring.reset();
    scoring.distanceOnly = endless;
    spikeActivity = SpikeActivity::tutorial(level.spikes);
    resetPlayer();
    if (endless) extendEndless();
}
void World::extendEndless() {
    // 保持角色前方至少一屏半有地形；旧平台不改编号，积分可稳定防止重复领取。
    if (!endless || level.width >= player.body.x + 1440) return;
    while (level.width < player.body.x + 1440) {
        const std::size_t index = level.platforms.size();
        // 第一步：平台高低起伏、宽窄交替，间距保持固定，保证每一段都还能跳过去。
        const float heights[]{500, 440, 400, 460, 520, 430, 480};
        const float widths[]{180, 210, 200, 170, 220};
        const float x = level.platforms.back().right() + (index % 4 == 0 ? 80 : 60);
        const float y = nextRoadHeight(level.platforms, index, heights[(index - 1) % 7]);
        const float width = widths[index % 5];
        level.platforms.push_back({x, y, width, 24});
        level.platformScores.push_back(100);
        addRoadCoins(level, index);
        // 只检查新段，旧段的活动计时、数组编号与已结算的分数均保留。
        Level segment{};
        segment.platforms.push_back(level.platforms.back());
        // 第二步：每三段设置一组伸缩尖刺，平台落脚区留出引诱机关的安全位置。
        if (index % 3 == 0) {
            segment.spikes.push_back({x + 90, y - 24, 24, 24});
            segment.spikes.push_back({x + 114, y - 24, 24, 24});
            segment.spikeScores.push_back(100); segment.spikeScores.push_back(100);
        }
        // 第三步：部分平台在正上方布置预警落刺，跑过去要迅速，长时间停留会被砸中。
        if (index > 4 && index % 5 == 2) segment.fallingSpikes.push_back({{x + 140, y - 200, 22, 28}, y - 200});
        // 第四步：分段组合避免每个平台同时堆叠机关；首段留作熟悉操作。
        if (index > 3 && index % 3 != 0) {
            // 用 index % 7 轮换机关类型：它与平台的“每三段一组”错开，保证七种都真的会出现。
            switch (index % 7) {
            case 0:
                level.fragile.push_back({index});
                segment.fragile.push_back({0});
                break;
            case 1: break; // 敌人按独立间隔投放。
            case 2: segment.lasers.push_back({{x + 135, y - 120, 10, 120}, 4.4f, 0.9f, 1.5f}); break;
            case 3: segment.saws.push_back({{x + 140, y - 100, 20, 20}, x + 140, 22, 1.4f}); break;
            case 4: segment.overheadTraps.push_back({{x + 115, y - 190, 24, 40}, TrapStyle::Ceiling}); break;
            case 5: segment.cannons.push_back({{x + width - 40, y - 24, 24, 24}, -1, 2.6f}); break;
            default: segment.fallingSpikes.push_back({{x + 70, y - 190, 22, 28}, y - 190}); break;
            }
        }
        // 每 21 段安排两名巡逻者，间隔交替为 10、11 段，避开断桥。
        if (index % 21 == 8 || index % 21 == 18) {
            const float left = x + 30, right = x + width - 30;
            level.enemies.push_back({{x + width * 0.5f, y - 28, 26, 28}, left, right, 65, 1, true, endlessAvatar(index)});
            if (index >= 30) level.enemies.back().avatar = endlessAvatar(index);
        }
        segment.limitPlatformHazards(-1);
        auto append = [](auto& target, const auto& additions) {
            target.insert(target.end(), additions.begin(), additions.end());
        };
        // 局部地刺编号转换成整张无尽地图上的编号。
        for (auto& trap : segment.overheadTraps)
            if (trap.style == TrapStyle::Crusher) trap.linkedSpike += level.spikes.size();
        append(level.spikes, segment.spikes);
        // 平台间距至少 60 像素，大于地刺合组间隙 4 像素；只需处理这一台新增的底座。
        if (!segment.spikes.empty()) spikeActivity.appendSeparated(level.spikes, spikeRandom);
        append(level.spikeScores, segment.spikeScores);
        append(level.lasers, segment.lasers);
        append(level.saws, segment.saws);
        append(level.cannons, segment.cannons);
        append(level.fists, segment.fists);
        append(level.overheadTraps, segment.overheadTraps);
        append(level.fallingSpikes, segment.fallingSpikes);
        level.width = x + width;
        // 第五步：每八段切换一次背景主题，让无尽长跑沿途风景不断变化。
        if (index >= 8) level.theme = static_cast<int>((index / 8) % 6);
    }
}
bool World::platformSolid(std::size_t index) const {
    // 坍塌平台保留原编号，只跳过碰撞和绘制，不挤动其余计分索引。
    for (const auto& fragile : level.fragile) if (fragile.index == index && fragile.collapsed) return false;
    return true;
}
}

