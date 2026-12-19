// 游戏表现层声明：管理窗口、输入、暂停、绘制和自动截图模式。
#pragma once
#include "World.h"
#include "Menu.h"
#include <optional>

namespace game {
// 验证模式只改变启动场景；正常游戏使用 None。
enum class Preview { None, Login, Scene, Death, DeathKeep, Spikes, Map, Home, Levels, Settings, Skins, Traps, Modes, Window, Bridge, Enemies, Lasers, Boss, Cloud, Popcorn, Final, Highland, Goal, Start, Endless, Adventure, Exhausted, Victory, VictoryFull, Weapons, GrenadeShop, ShopConfirm, Pause, GrenadeAim };
class Game {
public:
    // 初始化窗口，持续处理输入、更新规则和绘图，退出时释放图形资源。
    int run(Preview preview = Preview::None, bool debugSix = false, bool allLevels = false);
private:
    // 世界保存游戏规则状态；暂停只控制主循环是否推进世界。
    World world;
    // 切换到闯关时保存本次无尽世界，继续菜单只恢复此快照。
    std::optional<World> endlessSession;
    bool paused = false;
    // 本次运行记住重生页的勾选状态，方便后续按 Enter 或 R 快速重生。
    bool keepGrowth = false;
    // 测试用无敌开关：HUD 按钮和 I 键切换，跨关卡保持，不写入存档。
    bool invincible = false;
    // 手榴弹界面状态：手持时禁用射击，鼠标移动直接更新预瞄线。
    bool grenadeHeld = false;
    bool mouseAimArmed = false;
    float grenadeAimAngle = 0.5235988f; // 默认斜上 30°
    int mouseX = 0, mouseY = 0;
    // 结算动画独立于被冻结的世界时间。
    float victoryAge = 0;
    Menu menu;
    // 先画世界与固定信息，再根据死亡或通关状态覆盖相应界面。
    void render() const;
};
}
