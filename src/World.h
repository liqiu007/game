// 模块说明：规则层的数据与接口中心。坐标原点在左上角、Y 向下；所有物理与碰撞都以世界像素为单位。
// 读这个文件建议的顺序：常量 → Rect/Player → 各类机关结构体 → Level → World → 全局 account 之前的声明。
// 约定：结构体字段按“位置 → 尺寸 → 行为参数 → 运行时状态”排列；新增机关时同时在 World::update 与渲染中接线。
// 修改血量、跳跃、重力等手感常量时只改这里；不要在其他文件里再写一份魔法数字。
// 游戏规则与关卡数据：坐标、角色物理、碰撞、积分、重生和镜头计算。
#pragma once
#include "system.h"
#include "Feedback.h"
#include "SpikeActivity.h"
#include <string>
#include <vector>
#include <cstdint>
#include <cmath>

namespace game {
class Account;
// 固定窗口尺寸与模拟步长；地图宽度独立于窗口宽度。
inline constexpr int ScreenWidth = 960;
inline constexpr int ScreenHeight = 640;
// 封禁图片绘制与碰撞共用尺寸，保持原图三比二比例。
inline constexpr int BanWidth = 240, BanHeight = 160;
inline constexpr float FixedStep = 1.0f / 120.0f;

// 世界矩形以左上角定位，右边缘和下边缘用于碰撞与距离计算。
struct Rect {
    float x, y, w, h;
    float right() const { return x + w; }
    float bottom() const { return y + h; }
};
// 只有面积相交才算重叠；单纯边缘接触不算进入障碍。
bool overlaps(const Rect& a, const Rect& b);

// 移动是持续状态；jump 由主循环转换为单次按下事件。
struct Input {
    bool left = false, right = false, jump = false, shoot = false, fastFall = false;
    // 模拟输入默认长按；真实键盘传入 W 当前状态，用于短按小跳。
    bool jumpHeld = true;
};
// 支线机关使用单向平台，不改变原有实体平台的碰撞和积分编号。
struct SkyPlatform {
    Rect body;
    float homeX, homeY, travelX = 0, travelY = 0, period = 4;
    bool timed = false;
    float dx = 0, dy = 0;
};
struct Spring { Rect body; float flash = 0; };
enum class FallingPhase { Idle, Warning, Falling, Resting };
struct FallingSpike {
    Rect body;
    float homeY, speed = 0, timer = 0;
    FallingPhase phase = FallingPhase::Idle;
};
struct Feather { Rect body; bool collected = false; };
// 金币位置属于世界坐标，已领取标记在重生时保留，重新挑战时恢复。
struct Coin { Rect body; bool collected = false; };
// 各类机关的数据与运行状态分开保存，重生时恢复初始状态。
struct FragilePlatform { std::size_t index; float timer = 0.65f; bool touched = false, collapsed = false; };
struct Enemy { Rect body; float left, right, speed = 65; int direction = 1; bool alive = true; int avatar = -1; float attackTimer = 0, axeFlash = 0; };
struct Laser { Rect body; float period = 3.4f, activeSeconds = 1.2f, offset = 0; };
struct Saw { Rect body; float originX, range, rate; };
// 水平炮台按固定周期射击；拳头藏在平台内，踩踏后弹出并进入冷却。
struct HorizontalCannon { Rect body; int direction = -1; float period = 2.6f, timer = 0; };
struct SpringFist { Rect body; float timer = 0; };
// 敌方弹幕分四类：普通圆形子弹、Claude 的封禁图片、GPT 的文字字符串，以及 Gemini 的四芒星。
enum class ShotKind { Normal, Ban, Text, Star };
// GPT 提前发现同高度的玩家，跳出高度范围时暂停计时。
inline constexpr float GptHorizontalRange = 620.0f;
inline constexpr float GptFireInterval = 2.7f;
// Gemini 双子星攻击常量：每 2.6 秒蓄力 0.60 秒后发射反相位正弦双星。
inline constexpr float GeminiFireInterval = 2.6f;
inline constexpr float GeminiChargeSeconds = 0.60f;
inline constexpr float GeminiStarSpeed = 155.0f;
inline constexpr float GeminiStarAmplitude = 26.0f;
inline constexpr float GeminiStarPeriod = 1.2f;
// 字符串弹幕把要显示的文字一并存进弹丸；accent 用于区分 Gemini 金(0)/粉(1)异色四芒星。
struct Projectile { Rect body; float vx, vy, life = 3; bool hostile = false; ShotKind kind = ShotKind::Normal; std::wstring text; int accent = 0;
    // 同一发的双星共用编号和中心线，颜色决定摆动方向。
    unsigned long long volley = 0;
    float centerY = 0, waveAge = 0;
    // 实际弹道和拖尾共用同一条曲线，返回碰撞盒顶边的世界坐标。
    float starY(float age) const {
        const float wave = std::sin(age * (6.2831853f / GeminiStarPeriod));
        return centerY + (accent ? -wave : wave) * GeminiStarAmplitude;
    }
};
// 特殊陷阱保持世界坐标；夹击类型关联现有地面尖刺，使上下两侧同步动作。
enum class TrapStyle { Ceiling, Crusher };
struct OverheadTrap {
    Rect body;
    TrapStyle style = TrapStyle::Ceiling;
    std::size_t linkedSpike = 0;
    float extendedHeight = 120;
    // 普通倒刺独立奖励；上下夹击与关联的地面尖刺合并计分，配置为 0。
    int points = 100;
};
// 玩家包含碰撞盒、速度和跳跃次数；落地后补满两次跳跃。
struct Player {
    Rect body{60, 522, 24, 28};
    float vx = 0, vy = 0;
    int jumpsLeft = 2;
    // 只在实际起跳时递增，供表现层触发一次音效。
    unsigned jumpSerial = 0;
    bool grounded = false;
    // 参考 JubilWanna：离边容错、落地前缓存，以及起跳/落地的形变动画。
    float coyote = 0, jumpBuffer = 0, jumpCut = 0;
    float animTime = 0, runPhase = 0, squash = 0, stretch = 0, springCooldown = 0;
    float stun = 0;
    int stunShields = 0;
    int standingSky = -1;
};
// 每关的展示信息：关名后缀、选关界面的一句话玩法、进入关卡后的底部提示。
// 选关页与 HUD 都从这里取文案，避免关名和玩法说明在两个文件里各写一份而走样。
struct LevelInfo { const wchar_t* name; const wchar_t* tagline; const wchar_t* hint; int theme; };
LevelInfo levelInfo(int chapter);
// 难度档 1~5：由关卡序号推出，选关界面用它画出星级，也用来决定追加压力的多少。
int levelDifficulty(int chapter);

// 三个主线首领和第五关的隐藏挑战共用血量、受击和结算规则。
enum class BossKind { Pudding, Cloud, Kraken, Popcorn };

// 关卡使用世界坐标；分值数组与对应的尖刺/平台数组按索引匹配。
struct Level {
    std::vector<Rect> platforms;
    std::vector<Rect> spikes;
    // 每关可以摆放多个存档旗帜；角色只保留走过的最后一处作为重生点。
    std::vector<Rect> checkpoints;
    Rect goal;
    float spawnX, spawnY;
    std::vector<int> spikeScores;
    std::vector<int> platformScores;
    float width = 2240;
    std::vector<OverheadTrap> overheadTraps;
    int theme = 0;
    std::wstring name = L"小试牛刀";
    std::vector<FragilePlatform> fragile;
    std::vector<Enemy> enemies;
    std::vector<Laser> lasers;
    std::vector<Saw> saws;
    bool boss = false;
    // BOSS 的站位按终点平台推导，三个 BOSS 关都守在关卡最后。
    Rect bossBody;
    BossKind bossKind = BossKind::Pudding;
    // 是否必须击败 BOSS 才能进入终点：第 5、10 关可以选择绕过，第 15 关必须击败。
    bool bossGate = false;
    // 终焉关专属：Claude 与 BOSS 一起守在关卡最后，持续甩出封禁图片。
    bool banStorm = false;
    std::vector<SkyPlatform> skyPlatforms;
    std::vector<Spring> springs;
    std::vector<FallingSpike> fallingSpikes;
    // 闯关模式的高路落刺只在高处触发；无尽模式没有高路平台，需要允许从平台正上方触发。
    bool fallingSpikeGroundTrigger = false;
    std::vector<Feather> feathers;
    std::vector<Coin> coins;
    std::vector<HorizontalCannon> cannons;
    std::vector<SpringFist> fists;
    // 创建第一关的基础路线：10 个平台、4 组地面尖刺、倒刺与夹击机关。
    static Level tutorial();
    // 闯关模式按编号创建十五关、循环五种主题；无尽模式在前方继续生成可跳跃的平台。
    static Level campaign(int index);
    // 地形生成完成后统一分配平台的两个机关名额；无尽段使用 -1。
    void limitPlatformHazards(int stage);
};

// 一次挑战的经历：普通重生保留，重开或换关时统一清空。
struct ChallengeRecord {
    bool fellIntoPit = false;
    bool killedByLaser = false;
    bool killedBySaw = false;
    bool killedByClaude = false;
    bool blastedClaude = false;
    bool hitByGpt = false;
};

// 规则层不直接调用 EasyX，便于在不创建窗口的情况下验证物理与通关。
class World {
public:
    // 关卡必须先初始化，随后才能依据尖刺布局构建活动分组。
    Level level = Level::tutorial();
    Player player;
    // 血量系统由 World 自己维护（原 blood.cpp 已并入 World.cpp），与重生体力分别计算；玩家只有一滴血，任何伤害都会直接死亡。
    static constexpr int MaxHealth = 1;
    // GPT 的字符串弹幕只眩晕不扣血；眩晕时间 2026-11-04 从 10 秒缩短为 2 秒。
    static constexpr float GptStunSeconds = 2.0f;
    unsigned long long nextStarVolley = 1;
    int health = MaxHealth;
    float hurtCooldown = 0;
    void resetBlood();
    void updateBlood(float dt);
    void hurt(const wchar_t* reason, int damage = 1);
    int deaths = 0;
    static constexpr int InitialStamina = 10;
    int stamina = InitialStamina;
    bool checkpointActive = false;
    // 已激活存档点在 checkpoints 中的下标；重生与 HUD 都使用这一处。
    std::size_t checkpointIndex = 0;
    bool won = false;
    bool dead = false;
    // 测试用无敌：跳过伤害、死亡和封禁结算，但仍允许手动强制死亡。
    bool invincible = false;
    ChallengeRecord challenge;
    bool banPending = false;       // 等待写入昵称档案
    bool returnToEleven = false;   // 本次死亡只能回到第十一关起点
    void dieFromClaude();
    DeathBurst deathBurst;
    std::wstring deathReason;
    ScoreSystem scoring;
    SpikeActivity spikeActivity = SpikeActivity::tutorial(level.spikes);
    float elapsed = 0;
    int chapter = 0;
    bool endless = false;
    // 养成后的实际属性值：基础 10，每次投入增加 0.618；速度与跳跃分别独立成长。
    float speedStat = 10.0f;
    float jumpStat = 10.0f;
    // 将账户中的升级次数换算为实际属性；关卡加载、重生与加点后调用。
    void setGrowth(int speedUpgrades, int jumpUpgrades);
    // 两个模式共用昵称档案。无尽快照只保存世界，恢复时重新读取当前加点。
    void applyGrowth(const Account& wallet);
    bool trySpendAttribute(Account& wallet, int kind);
    int facing = 1, bossHealth = 12;
    float shootCooldown = 0, bossTimer = 0;
    float bossAttackTime = 0;  // 攻击姿态剩余秒数
    float lightningX = 0;      // 落雷预警后锁定位置，不再跟随玩家
    float bossInterval = 2.0f;  // 每轮结束再调速，保证预警不会被半血切换跳过
    // 首领行动和血条共用警戒线。冲撞时本体会移动，所以用终点定位。
    float bossTriggerX() const { return level.goal.x + 40 - 385; }
    bool bossActive() const {
        return level.boss && bossHealth > 0 && (player.body.x > bossTriggerX() || bossAttackTime > 0);
    }
    bool bossCharging() const { return bossTimer >= bossInterval - 0.6f; }
    Rect lightningArea() const { return {lightningX - 16, 112, 32, level.bossBody.bottom() - 112}; }
    std::vector<Projectile> projectiles;

    // 构造时放置角色；每个固定步长推进一次物理与机关。
    explicit World(std::uint32_t seed = 0xC0FFEEu);
    void update(const Input& input, float dt);
    // 死亡结算只记录一次；重生扣费并保留存档点；重开清空本局、恢复体力。
    // 只有死亡且有体力时才执行付费重生；初始化和换关走独立复位入口。
    bool respawn();
    // 玩家作出选择后再处理账户属性，重生费用仍由 respawn() 统一结算。
    bool applyDeathAction(DeathAction action, Account& wallet, bool keepGrowth);
    bool canRespawn() const { return dead && !banPending && (endless || stamina > 0 || returnToEleven); }
    // force=true 用于玩家主动结束挑战，无视无敌测试开关。
    // 手榴弹运行状态：位置/速度属于世界坐标，爆炸计时只用于表现层扩散光圈。
    // 半径按角色视觉身高约 54px 的 4/3 直径换算，约等于 36px。
    static constexpr float GrenadeRadius = 36.0f;
    bool grenadeActive = false;
    float grenadeX = 0, grenadeY = 0, grenadeVX = 0, grenadeVY = 0;
    // 每次真正引爆只递增一次，音效不依赖光圈是否还在显示。
    unsigned explosionSerial = 0;
    float explosionTimer = 0, explosionX = 0, explosionY = 0;
    bool tryUsePotion(Account& wallet);
    void launchGrenade(float x, float y, float vx, float vy);
    void updateGrenade(float dt);
    void detonateGrenade(float x, float y);
    void die(const wchar_t* reason, bool force = false);
    void restart();
    void load(int index, bool endlessMode = false, bool hiddenBoss = false);
    void extendEndless();
    void collapsePlatform(FragilePlatform& piece);
    bool platformSolid(std::size_t index) const;
    // 镜头跟随角色但不会超出地图左右边界。
    float cameraX() const;
private:
    // 复制世界时随机引擎也被复制，使路线搜索和故障复现稳定。
    std::mt19937 spikeRandom;
    void resetPlayer();
};
// 测试入口返回 0 表示通过，非零表示发现问题。
int runSelfTests();
int runRouteTests();
void runExtendedTests();
void runAdventureTests();
void runEconomyTests();
}

