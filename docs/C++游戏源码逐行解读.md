# C++ 游戏源码逐行解读

[liqiu007/game · 固定提交](https://github.com/liqiu007/game/commit/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944) ｜ 分支 `feature/caffeine-shop` ｜ SHA `9ddd66dc9af4039f6b04cbcb9146c1cec1faa944`

本册只读该提交中的自有 C++ 文件和测试。行号从 1 开始，保留源文件的空行位置。没有读取 Windows 工作区或运行游戏。文中“为何”指代码能直接说明的用途，设计意图若无明文依据仅作推断。

<a id="contents"></a>
## 目录与模块职责

[先走一帧](#route) · [核对清单](#audit) · [100 处抽查](#checks)

1. [`src/main.cpp`](#f1)　命令行分流，返回游戏或测试的退出码
2. [`src/Game.h`](#f2)　预览模式与应用接口
3. [`src/Game.cpp`](#f3)　窗口、登录、消息、固定步进、结算和画面合成
4. [`src/Controls.h`](#f4)　从两份按键快照提取持续状态和按下事件
5. [`src/World.h`](#f5)　世界坐标、实体字段和规则接口
6. [`src/World.cpp`](#f6)　移动、碰撞、道具、生命与复活
7. [`src/AdventureMechanics.h`](#f7)　高路和跳跃的调用接口
8. [`src/AdventureMechanics.cpp`](#f8)　跳跃宽限、单向平台、弹簧与落刺
9. [`src/SpikeActivity.h`](#f9)　成组尖刺的状态及参数
10. [`src/SpikeActivity.cpp`](#f10)　随机分组、触发与实时外框
11. [`src/SpecialTraps.h`](#f11)　上排机关的几何接口
12. [`src/SpecialTraps.cpp`](#f12)　倒刺和夹击的形状与受击
13. [`src/Combat.h`](#f13)　战斗更新的继续条件
14. [`src/Combat.cpp`](#f14)　断桥、敌人、首领和弹丸的处理次序
15. [`src/LevelDesign.cpp`](#f15)　开局台阶、十五关装配、旗帜与无尽延伸
16. [`src/system.h`](#f16)　积分账本与死亡界面接口
17. [`src/system.cpp`](#f17)　事件去重、里程、复活成本和死亡页
18. [`src/StarSystem.h`](#f18)　挑战指标和通关操作类型
19. [`src/StarSystem.cpp`](#f19)　按关判星和绘制结算
20. [`src/DisplayLayout.h`](#f20)　逻辑画布与实际窗口之间的映射
21. [`src/SceneRenderer.h`](#f21)　场景绘制入口
22. [`src/SceneRenderer.cpp`](#f22)　远景、地形、机关和战斗图层
23. [`src/CharacterRenderer.h`](#f23)　角色与成长条接口
24. [`src/CharacterRenderer.cpp`](#f24)　逐像素取色、转向、拉伸和道具图标
25. [`src/CharacterSprites.h`](#f25)　主角图集的索引规则
26. [`src/AiSprites.h`](#f26)　三类敌人图集的索引规则
27. [`src/GeminiSprites.h`](#f27)　Gemini 图集的索引规则
28. [`src/Feedback.h`](#f28)　反馈动画及采样生成
29. [`src/RetroUI.h`](#f29)　通用界面部件参数
30. [`src/RetroUI.cpp`](#f30)　字体、对齐、面板、按钮与透明混色
31. [`src/Menu.h`](#f31)　页面状态、登录结果和菜单操作
32. [`src/Menu.cpp`](#f32)　选项导航、商店确认、昵称输入与展示
33. [`src/Account.h`](#f33)　账户字段、升级与持久化接口
34. [`src/PlayerSystem.cpp`](#f34)　昵称、选档、校验、写盘与购买
35. [`src/AudioSettings.h`](#f35)　本机音乐和音效偏好
36. [`src/Music.h`](#f36)　单声道采样率和返回类型
37. [`src/Music.cpp`](#f37)　乐谱、音符合成、鼓点与混音
38. [`src/Sound.h`](#f38)　Windows 异步播放和设备生命周期
39. [`tests/WorldTests.cpp`](#f39)　自测总入口与世界规则断言
40. [`tests/AdventureTests.cpp`](#f40)　高路可达性与跳跃行为
41. [`tests/EconomyTests.cpp`](#f41)　账户、消费、成长及相关回归
42. [`tests/ExtendedTests.cpp`](#f42)　平台限制、旗帜、模拟通行和综合规则
43. [`tests/StarTests.cpp`](#f43)　挑战达成与授星边界
44. [`tests/RouteTests.cpp`](#f44)　复制世界并搜索可通关输入序列

<a id="route"></a>
## 先走一帧

1. **谁接管程序？** 在 main.cpp L5–13 检查第一个参数。L7、8 提前返回，绕开 L9 的 Game 构造。L11–13 直接指定运行组合。L15–49 把截图选项转成枚举，不认识的参数保持 None。L52 进入 Game.cpp L55。字符串视图借用 argv，L16 先检查参数个数。
2. **一帧要算几步？** Game.cpp L57–121 准备窗口、画布和音频，L127 起处理登录，L252–369 有预览专用布景。L413 外循环以窗口和运行标志为界，L444 收消息。Controls.h L11 把 A、D 的持续状态、W 的按下沿、J、S、W 的持续状态按 World.h L34–38 的顺序装进 Input。调换两个 bool 仍可能编译通过。L580 锁存跳跃，L586–605 消费时间。若余量为零且本帧恰好过去 1/60 秒，理论上做两次 1/120 秒更新，第二次已清掉 pendingJump，仍可保留 jumpHeld。
3. **算一次起跳。** World.cpp L302–323 先复制输入，眩晕清操作但重力继续。属性都是 10、只按右并长按起跳时，水平速度 250 像素/秒，每步约 2.08 像素。AdventureMechanics.cpp L74–87 让提前 0.12 秒的按键有机会在落地后兑现，离边宽限 0.1 秒。初速 −540，竖直向下为正，第一步加上 1550/120 后约为 −527.08 像素/秒，未碰撞时上升约 4.39 像素。松键截速只在短窗口生效一次。
4. **为什么站稳还要重算接地？** World.cpp L326–335 横向推进后贴墙，L337–351 记住旧脚底、纵移、撤销旧接地状态并重新检查。若平台顶为 400，角色高 28，落地后左上角 y 为 372。L14 的严格相交排除仅接边。L354 调 AdventureMechanics.cpp L89–99，用旧脚底区分穿过顶面和从下方钻入。L357 用清零前的速度决定压扁动画。
5. **同一步里谁先结算？** World.cpp L360–377 先记里程、推进爆炸，再算伸缩刺和上排机关，之后是 Combat.cpp L58 和 AdventureMechanics.cpp L100。L371 即使 hurt 因冷却而没有扣血，也会结束本步。L379–401 才检查深渊、计分、金币、旗和门。L395 用横坐标比较进度，短路求值避免首次激活前读取旧旗。L401 的门禁来自 LevelDesign.cpp L1316–1325，普通第五、十关可绕过首领，下标 14 对应的第十五关必须击败首领。L1379–1382 还会锁住隐藏第五关的终点。
6. **何时看见结果？** 回到 Game.cpp L594–603，拾取数取前后差，跳跃序号变化才发声。L623–629 把 StarSystem.cpp L88–99 的三项结果和分数送给账户，保存失败保留重试机会。L679–689 把游戏或菜单画面交给窗口。L736 起的 render 将世界横坐标减去镜头偏移，屏幕上的固定文字不用跟着跑。

### 其余章节的读法

- **地图。** LevelDesign.cpp L41–65 定义台阶与关卡卡片。L378 和 L405 分别消费开局与扩展数据，L1281 开始总装。间距从上一块右端量起，Y 是绝对顶面位置。掩码第 i 位对应平台 i。L1194 的限额处理会改变候选布局，所以放置调用不能保证成品里一定保留该机关。
- **战斗。** Combat.cpp L60–78 先处理桥和环境，L80–156 分敌人，L157–188 处理朝向、射击、首领、炮台与拳头。L190 起推进弹丸，L202 先做拦截，L219 再查命中。读 bool 返回时回看 World.cpp L376，false 会中止本步余下判定。
- **界面。** Menu.cpp L134–172 将鼠标坐标变成选择，L193 按页面解释同一个序号。登录另走 L601–636 的按下、松开、提交。RetroUI 的矩形有的传右下角，有的传宽高，先看形参名。颜色状态会影响后面的绘制。
- **存档。** PlayerSystem.cpp L93–145 负责选文件与解析，对照 L211–236 的写入顺序。版本 6 在库存后逐关交替写星和分，最后跟配色。临时文件流先离开作用域，再用 MoveFileExW 替换，成功后才提交余额等字段。其他函数若预先改变库存，还要查失败分支是否恢复。AudioSettings.h L12–30 单独读写两个开关。
- **声音。** Music.cpp L10 的整数除法给出每格 2625 个采样，16 格一小节。每个旋律位占两格，0 休止，−1 延音。Sound.h L21–47 让系统异步引用采样，停止并收回缓冲后才能释放。短音效走另一条播放路径。
- **测试。** WorldTests.cpp L37 起用异常汇总失败，末尾串起另外四组测试。断言后的英文是失败时显示的预期。RouteTests.cpp L29 起另做有限搜索，L41 复制世界让候选互不污染。找到路线说明该模拟能通过，搜索失败不能证明无解。这里解读测试条件，没有执行测试。


### 怎样查一行

按目录进入文件，找到包含目标行的段落。每段先解释数据从哪来、改了什么、谁会用到，再列出带物理行号的原文。相邻语句合读，特别是跨行的条件和参数。省略空行、纯分隔符和图集资产。原注保留在代码块内，便于区分源码的说法与实际执行结果。代码块左侧数字不属于 C++。

- 头文件里的 `#pragma once` 防止同一翻译单元重复展开。引号包含本项目接口，尖括号查找库头。匿名命名空间把辅助名字限在当前翻译单元，`game` 则供不同文件共用。
- 以下标和结构体字段为线索读花括号。矩形依次写左、上、宽、高，单位 px。先用世界 x 减去镜头偏移，再把逻辑画布缩放到窗口视口，碰撞仍用世界坐标。关卡下标从零起，章节标题从一开始。逻辑 dt 以秒计，速度单位 px/s。
- 画图时先分辨右下角与宽高。RGB 三数是红、绿、蓝通道，越大越亮。设置画笔、填充及字体会影响后续调用。绘制顺序决定谁盖住谁，画出的形状本身不会改变碰撞。测试中传给断言的英文是失败时的诊断，并非本次执行结果。


<a id="f1"></a>
## 1　src/main.cpp · 命令行分流，返回游戏或测试的退出码

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/main.cpp) · [回到目录](#contents) · [回到路线](#route)

[入口分流](#c1l5) · [从启动参数到截图文件](#c1l18)


### L1–4

Game.h 提供 Game 和测试入口，string_view 用于比较首参数的内容。对照下面逐行说明，注意两条测试和三条特殊启动路径都在通用预览解析前返回。

```cpp
   1  // 程序入口：选择正常游戏或自动验证模式，再把控制权交给游戏主循环。
   2  #include "Game.h"
   3  #include <string_view>
```


<a id="c1l5"></a>
### L5–17

- **L5**　`int main(int argc, char* argv[]) {`　argc 含程序名，argv 是参数指针数组，int 返回进程退出码。

> L6　 第一步：自测只运行规则测试，不创建图形窗口，退出码供命令行检查。

- **L7**　`if (argc > 1 && std::string_view(argv[1]) == "--self-test") return game::runSelfTests();`　有首个选项才比较文本，命中就把 WorldTests.cpp L37 的退出码交给系统。
- **L8**　`if (argc > 1 && std::string_view(argv[1]) == "--route-test") return game::runRouteTests();`　参数匹配即转到 RouteTests.cpp L84，搜索路径不创建窗口。
- **L9**　`game::Game application;`　在栈上构造应用，下面的 run 都使用这个对象。

> L10　 第六关交互调试直接启动，不修改玩家正式存档。

- **L11**　`if (argc > 1 && std::string_view(argv[1]) == "--all-levels") return application.run(game::Preview::None, false, true);`　第三个参数打开全关模式，第二个参数仍关闭第六关调试。
- **L12**　`if (argc > 1 && std::string_view(argv[1]) == "--debug-level-6") return application.run(game::Preview::None, true);`　正常可交互模式开启第六关调试，省略的参数取声明默认值。
- **L13**　`if (argc > 1 && std::string_view(argv[1]) == "--debug-level-6-smoke-test") return application.run(game::Preview::Scene, true);`　同样调试第六关，但指定场景截图，绕过一般选项解析。

> L14　 第二步：解析可选截图参数；没有参数时进入正常可操作的游戏。

- **L15**　`game::Preview preview = game::Preview::None;`　预置无预览，空参数或未知选项均沿用它。
- **L16**　`if (argc > 1) {`　保护下一行的数组访问。
- **L17**　`const std::string_view option(argv[1]);`　只借用参数字符，用内容比较代替比较两个指针。

<a id="c1l18"></a>
### L18–50

每行左侧是可传给程序的完整参数，右侧是要交给 Game::run 的预览值。它们都是独立的 if，同一字符串至多命中一个。比如 L22 选择伸缩刺，Game.cpp L295–298 只等待 12 步，L700 才选定输出文件。L43 与 L44 区别在于是否预先补齐奖励条件。L47 只展示购物确认，L49 只展示瞄准。按下表可以从开关反查 Game.cpp 的输出分支。这里列的是源码指定的文件名，没有生成截图。

|main.cpp|参数|预览枚举|Game.cpp|输出文件|
|---|---|---|---|---|
|L18|`--login-smoke-test`|Login|L694|`login-smoke-test.png`|
|L19|`--weapons-smoke-test`|Weapons|L710|`weapons-smoke-test.png`|
|L20|`--smoke-test`|Scene|L692|`smoke-test.png`|
|L21|`--death-smoke-test`|Death|L699|`death-smoke-test.png`|
|L22|`--spike-smoke-test`|Spikes|L700|`spike-smoke-test.png`|
|L23|`--map-smoke-test`|Map|L701|`map-smoke-test.png`|
|L24|`--menu-smoke-test`|Home|L695|`menu-smoke-test.png`|
|L25|`--levels-smoke-test`|Levels|L696|`levels-smoke-test.png`|
|L26|`--skins-smoke-test`|Skins|L697|`skins-smoke-test.png`|
|L27|`--settings-smoke-test`|Settings|L698|`settings-smoke-test.png`|
|L28|`--traps-smoke-test`|Traps|L702|`traps-smoke-test.png`|
|L29|`--modes-smoke-test`|Modes|L703|`modes-smoke-test.png`|
|L30|`--window-smoke-test`|Window|L704|`window-smoke-test.png`|
|L31|`--bridge-smoke-test`|Bridge|L705|`bridge-smoke-test.png`|
|L32|`--enemies-smoke-test`|Enemies|L706|`enemies-smoke-test.png`|
|L33|`--lasers-smoke-test`|Lasers|L707|`lasers-smoke-test.png`|
|L34|`--cloud-smoke-test`|Cloud|L708|`cloud-smoke-test.png`|
|L35|`--popcorn-smoke-test`|Popcorn|L709|`popcorn-smoke-test.png`|
|L36|`--boss-smoke-test`|Boss|L711|`boss-smoke-test.png`|
|L37|`--final-smoke-test`|Final|L712|`final-smoke-test.png`|
|L38|`--highland-smoke-test`|Highland|L713|`highland-smoke-test.png`|
|L39|`--goal-smoke-test`|Goal|L714|`goal-smoke-test.png`|
|L40|`--start-smoke-test`|Start|L715|`start-smoke-test.png`|
|L41|`--endless-smoke-test`|Endless|L716|`endless-smoke-test.png`|
|L42|`--adventure-smoke-test`|Adventure|L717|`adventure-smoke-test.png`|
|L43|`--victory-smoke-test`|Victory|L719|`victory-smoke-test.png`|
|L44|`--victory-full-smoke-test`|VictoryFull|L720|`victory-full-smoke-test.png`|
|L45|`--exhausted-smoke-test`|Exhausted|L718|`exhausted-smoke-test.png`|
|L46|`--grenade-shop-smoke-test`|GrenadeShop|L721|`grenade-shop-smoke-test.png`|
|L47|`--shop-confirm-smoke-test`|ShopConfirm|L722|`shop-confirm-smoke-test.png`|
|L48|`--pause-smoke-test`|Pause|L723|`pause-smoke-test.png`|
|L49|`--grenade-aim-smoke-test`|GrenadeAim|L724|`grenade-aim-smoke-test.png`|

```cpp
  18  if (option == "--login-smoke-test") preview = game::Preview::Login;
  19  if (option == "--weapons-smoke-test") preview = game::Preview::Weapons;
  20  if (option == "--smoke-test") preview = game::Preview::Scene;
  21  if (option == "--death-smoke-test") preview = game::Preview::Death;
  22  if (option == "--spike-smoke-test") preview = game::Preview::Spikes;
  23  if (option == "--map-smoke-test") preview = game::Preview::Map;
  24  if (option == "--menu-smoke-test") preview = game::Preview::Home;
  25  if (option == "--levels-smoke-test") preview = game::Preview::Levels;
  26  if (option == "--skins-smoke-test") preview = game::Preview::Skins;
  27  if (option == "--settings-smoke-test") preview = game::Preview::Settings;
  28  if (option == "--traps-smoke-test") preview = game::Preview::Traps;
  29  if (option == "--modes-smoke-test") preview = game::Preview::Modes;
  30  if (option == "--window-smoke-test") preview = game::Preview::Window;
  31  if (option == "--bridge-smoke-test") preview = game::Preview::Bridge;
  32  if (option == "--enemies-smoke-test") preview = game::Preview::Enemies;
  33  if (option == "--lasers-smoke-test") preview = game::Preview::Lasers;
  34  if (option == "--cloud-smoke-test") preview = game::Preview::Cloud;
  35  if (option == "--popcorn-smoke-test") preview = game::Preview::Popcorn;
  36  if (option == "--boss-smoke-test") preview = game::Preview::Boss;
  37  if (option == "--final-smoke-test") preview = game::Preview::Final;
  38  if (option == "--highland-smoke-test") preview = game::Preview::Highland;
  39  if (option == "--goal-smoke-test") preview = game::Preview::Goal;
  40  if (option == "--start-smoke-test") preview = game::Preview::Start;
```

```cpp
  41  if (option == "--endless-smoke-test") preview = game::Preview::Endless;
  42  if (option == "--adventure-smoke-test") preview = game::Preview::Adventure;
  43  if (option == "--victory-smoke-test") preview = game::Preview::Victory;
  44  if (option == "--victory-full-smoke-test") preview = game::Preview::VictoryFull;
  45  if (option == "--exhausted-smoke-test") preview = game::Preview::Exhausted;
  46  if (option == "--grenade-shop-smoke-test") preview = game::Preview::GrenadeShop;
  47  if (option == "--shop-confirm-smoke-test") preview = game::Preview::ShopConfirm;
  48  if (option == "--pause-smoke-test") preview = game::Preview::Pause;
  49  if (option == "--grenade-aim-smoke-test") preview = game::Preview::GrenadeAim;
```


### L51–53

L52 把本次选出的枚举交给应用，另外两个参数用 Game.h L13 的 false；直接 return 让调用脚本能看到窗口检查的非零退出码。

```cpp
  51  // 第三步：启动窗口和游戏循环，并把运行结果返回操作系统。
  52  return application.run(preview);
```


<a id="f2"></a>
## 2　src/Game.h · 预览模式与应用接口

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/Game.h) · [回到路线](#route)


### L1–13

Preview 是启动时要求的截图场景，与运行时可变化的 Menu::page 分开。None 走常规流程。公开的 run 接受截图、第六关调试、临时全关三个输入，默认调用不启用任何特殊路径。

```cpp
   1  // 游戏表现层声明：管理窗口、输入、暂停、绘制和自动截图模式。
   2  #pragma once
   3  #include "World.h"
   4  #include "Menu.h"
   5  #include <optional>
   7  namespace game {
   8  // 验证模式只改变启动场景；正常游戏使用 None。
   9  enum class Preview { None, Login, Scene, Death, Spikes, Map, Home, Levels, Settings, Skins, Traps, Modes, Window, Bridge, Enemies, Lasers, Boss, Cloud, Popcorn, Final, Highland, Goal, Start, Endless, Adventure, Exhausted, Victory, VictoryFull, Weapons, GrenadeShop, ShopConfirm, Pause, GrenadeAim };
  10  class Game {
  11  public:
  12      // 初始化窗口，持续处理输入、更新规则和绘图，退出时释放图形资源。
  13      int run(Preview preview = Preview::None, bool debugSix = false, bool allLevels = false);
```


### L14–22

world 是正在玩的那一局。optional 允许还没有无尽记录，Game.cpp L476 保存整个世界，L482 恢复副本。暂停阻止模拟，无敌影响伤害判断，两个状态独立。

```cpp
  14  private:
  15      // 世界保存游戏规则状态；暂停只控制主循环是否推进世界。
  16      World world;
  17      // 切换到闯关时保存本次无尽世界，继续菜单只恢复此快照。
  18      std::optional<World> endlessSession;
  19      bool paused = false;
  20      // 测试用无敌开关：HUD 按钮和 I 键切换，跨关卡保持，不写入存档。
  21      bool invincible = false;
  22      // 手榴弹界面状态：手持时禁用射击，鼠标移动直接更新预瞄线。
```


### L23–33

手持、是否已经移动鼠标、当前弧度角、最后的逻辑鼠标位置分开存，避免刚切换就沿旧鼠标方向抛出。victoryAge 只管结算动画，menu 保持跨帧选择。render 的 const 限制改动 Game 成员，仍可向 EasyX 输出。

```cpp
  23  bool grenadeHeld = false;
  24  bool mouseAimArmed = false;
  25  float grenadeAimAngle = 0.5235988f; // 默认斜上 30°
  26  int mouseX = 0, mouseY = 0;
  27  // 结算动画独立于被冻结的世界时间。
  28  float victoryAge = 0;
  29  Menu menu;
  30  // 先画世界与固定信息，再根据死亡或通关状态覆盖相应界面。
  31  void render() const;
```


<a id="f3"></a>
## 3　src/Game.cpp · 窗口、登录、消息、固定步进、结算和画面合成

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/Game.cpp) · [回到目录](#contents) · [回到路线](#route)

[创建应用环境](#c3l55) · [登录循环](#c3l121) · [预览布景](#c3l246) · [每帧入口](#c3l413) · [菜单分流](#c3l455) · [游玩输入](#c3l503) · [固定步进](#c3l586) · [存档与重试](#c3l609) · [切换窗口](#c3l645) · [截图出口](#c3l691) · [合成画面](#c3l736) · [瞄准预览](#c3l832) · [结算与暂停](#c3l898)


### L1–28

前十个项目头把入口接到账户、评星、UI、音频、上下陷阱、场景、按键、尺寸与角色。L16–19 只在读取 graphics.h 时屏蔽匿名联合警告。后续标准头分别服务于限幅与遍历、计时、角度、宽文本、休眠、测试诊断。

```cpp
   1  // 模块说明：表现层主循环。负责窗口、输入采集、120 Hz 固定步长更新、页面切换与全部绘制。
   2  // 主循环顺序：读取键盘/鼠标 → 菜单交互 → world.update(...) → 通关/死亡处理 → render()。
   3  // 自动截图模式（Preview 枚举）也在这里：加载指定关卡跑几帧后把画面存成 *-smoke-test.png。
   4  // 新增 HUD 文案或结算提示时改 render()；新增自动截图模式时同时改 Game.h、main.cpp 与这里的分支。
   5  // 游戏主循环与画面：收集输入、按固定步长更新世界，再绘制当前状态。
   6  #include "Game.h"
   7  #include "Account.h"
   8  #include "StarSystem.h"
   9  #include "RetroUI.h"
  10  #include "Sound.h"
  11  #include "SpecialTraps.h"
  12  #include "SceneRenderer.h"
  13  #include "Controls.h"
  14  #include "DisplayLayout.h"
  15  #include "CharacterRenderer.h"
  16  #pragma warning(push)
  17  #pragma warning(disable: 4201) // EasyX 消息结构使用匿名联合，仅在此头文件内忽略警告。
  18  #include <graphics.h>
  19  #pragma warning(pop)
  20  #include <algorithm>
  21  #include <chrono>
  22  #include <cmath>
  23  #include <string>
```

```cpp
  24  #include <thread>
  25  #include <iostream>
  27  namespace game {
  28  namespace {
```


### L29–41

box 先设填色，再把浮点边界向零截断。右、下减一把半开区间转成含末像素的矩形，例如 x=10、宽 3 时画 10 到 12。label 依次选字体、字色、输出宽字符串，c_str() 在调用期间借出字符地址。

```cpp
  29  void box(const Rect& r, COLORREF color) {
  30      // 将浮点外框转换为像素矩形，右下边缘减一以匹配矩形宽高。
  31      setfillcolor(color);
  32      solidrectangle(static_cast<int>(r.x), static_cast<int>(r.y),
  33          static_cast<int>(r.right()) - 1, static_cast<int>(r.bottom()) - 1);
  35  void label(int x, int y, const std::wstring& text, int size, COLORREF color) {
  36      // 统一设置字体、字号和颜色后输出界面文字。
  37      settextstyle(size, 0, L"Microsoft YaHei");
  38      settextcolor(color);
  39      outtextxy(x, y, text.c_str());
  41  // 只读取按键当前是否按住；单次触发由主循环比较上一帧状态实现。
```


### L42–54

down 只看最高位，按下沿还要由 L436 比较两帧。applyGrowth 按速度、弹跳顺序传升级次数，换算在 World.cpp L184–185。按钮的逻辑矩形同时供绘制和命中使用。速度 720 px/s 和默认角 π/6 同时服务于预测与实际投掷。

```cpp
  42  bool down(int key) { return (GetAsyncKeyState(key) & 0x8000) != 0; }
  43  // 把账户里累计的升级次数同步到物理属性；加载关卡和加点后都走这里。
  44  void applyGrowth(World& world) {
  45      world.setGrowth(account.speedUpgrades, account.jumpUpgrades);
  47  // HUD 右下角的测试无敌按钮；逻辑坐标与鼠标映射使用同一套 960×640 画布。
  48  const Rect kInvincibleButton{744, 590, 184, 32};
  49  constexpr float kGrenadeThrowSpeed = 720.0f;
  50  constexpr float kDefaultGrenadeAngle = 0.5235988f; // 30°
```


<a id="c3l55"></a>
### L55–63

两种调试共用 debugSession，截图另由 preview 判断。pendingCoins 是未写入账户的增量。非截图才用高精度时钟低 32 位重建世界，影响 spikeRandom，不能据此认定所有随机源都固定。

```cpp
  55  int Game::run(Preview preview, bool debugSix, bool allLevels) {
  56      const bool debugSession = debugSix || allLevels;
  57      // 第一步：创建窗口。正常启动停留主页面，截图模式直接进入指定页面或场景。
  58      const bool smokeTest = preview != Preview::None;
  59      // 昵称登录在图形窗口创建后执行。
  60      int pendingCoins = 0;
  61      // 正常启动使用时间种子；自动回归和预览保持固定种子，便于复现随机陷阱。
  62      if (!smokeTest) world = World(static_cast<std::uint32_t>(std::chrono::high_resolution_clock::now().time_since_epoch().count()));
  63      // 使用固定逻辑画布，窗口大小只影响最终缩放，不改变物理坐标。
```


### L64–70

前三对尺寸是窗口档，最后一对用系统值兜底。appliedSize 记住已应用的档位，以便和菜单请求比较。窗口按实际大小创建，离屏图像始终用 960×640。创建失败返回 1。

```cpp
  64  int widths[]{960, 1200, 1440, GetSystemMetrics(SM_CXSCREEN)};
  65  int heights[]{640, 800, 960, GetSystemMetrics(SM_CYSCREEN)};
  66  int appliedSize = menu.settings.windowSize;
  67  HWND window = initgraph(widths[appliedSize], heights[appliedSize]);
  68  IMAGE canvas(ScreenWidth, ScreenHeight);
  69  if (!window) return 1;
  70  // 大尺寸若超过当前显示器工作区，保持 3:2 比例缩小，防止系统单独截掉高度。
```


### L71–80

MONITORINFO 首字段告知系统结构长度，先填默认显示器边界。外框减客户区得到装饰占用。查询最近显示器成功时，全屏取完整宽高，普通窗口从工作区减去装饰，避免标题栏把可绘区域挤出屏幕。

```cpp
  71  MONITORINFO monitor{sizeof(MONITORINFO)};
  72  monitor.rcMonitor = {0, 0, widths[3], heights[3]};
  73  RECT outer{}, client{};
  74  GetWindowRect(window, &outer); GetClientRect(window, &client);
  75  if (GetMonitorInfo(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &monitor)) {
  76      // 全屏使用整块显示器区域；窗口档仍按不遮挡任务栏的工作区适配。
  77      widths[3] = monitor.rcMonitor.right - monitor.rcMonitor.left;
  78      heights[3] = monitor.rcMonitor.bottom - monitor.rcMonitor.top;
  79      const int maxW = static_cast<int>(monitor.rcWork.right - monitor.rcWork.left - (outer.right - outer.left - client.right));
  80      const int maxH = static_cast<int>(monitor.rcWork.bottom - monitor.rcWork.top - (outer.bottom - outer.top - client.bottom));
```


### L81–91

每档在目标尺寸和可用空间的四个整数商中取最小，乘回 3 和 2 保证比例，至少保留一个单位。若初次客户区已被系统缩放，就用修正后的请求重建并再查失败。

```cpp
  81      for (int i = 0; i < 3; ++i) {
  82          const int unit = std::max(1, std::min({widths[i] / 3, heights[i] / 2, maxW / 3, maxH / 2}));
  83          widths[i] = unit * 3; heights[i] = unit * 2;
  85      // 起始窗口也可能受小屏幕限制，首次绘制前用适配后的尺寸重新建立。
  86      if (client.right != widths[appliedSize] || client.bottom != heights[appliedSize]) {
  87          closegraph(); window = initgraph(widths[appliedSize], heights[appliedSize]);
  88          if (!window) return 1;
  91  // 无边框全屏不修改系统分辨率，覆盖当前显示器，仍可正常 Alt+Tab 切换应用。
```


### L92–98

引用捕获使同一段代码可在换窗口后读取新句柄。只有档位 3 才用可见弹窗去标题栏，并用取反掩码清边框。定位使用显示器左上点，可能不在 (0,0)。最后两标志要求刷新边框并显示。

```cpp
  92  const auto applyDisplayStyle = [&]() {
  93      if (appliedSize != 3) return;
  94      SetWindowLongPtrW(window, GWL_STYLE, WS_POPUP | WS_VISIBLE);
  95      SetWindowLongPtrW(window, GWL_EXSTYLE, GetWindowLongPtrW(window, GWL_EXSTYLE) & ~(WS_EX_WINDOWEDGE | WS_EX_CLIENTEDGE));
  96      SetWindowPos(window, HWND_TOP, monitor.rcMonitor.left, monitor.rcMonitor.top,
  97          widths[3], heights[3], SWP_FRAMECHANGED | SWP_SHOWWINDOW);
```


### L99–105

首次套用样式，再算等比视口。标题与透明文字背景属于窗口状态。开启批绘后才整体提交画面。Sound 活到 run 结束，异步音频因此有持续的缓冲区。

```cpp
  99  applyDisplayStyle();
 100  Viewport viewport = fitViewport(widths[appliedSize], heights[appliedSize]);
 101  SetWindowTextW(window, L"game | 极限试炼");
 102  setbkmode(TRANSPARENT);
 103  BeginBatchDraw();
 104  Sound sound;
 105  // 音频设置在登录前生效。截图和测试不读写偏好，也不播放任何声音。
```


### L106–120

settings 是菜单设置的别名。普通会话才读 LOCALAPPDATA，长度 0 或缓冲不够就留空路径，后面保存会报失败。音乐和效果分别开关。L119 用焦点临时抑制音乐，取反把播放器返回的成功值变成失败提示。

```cpp
 106  auto& settings = menu.settings;
 107  std::filesystem::path audioPath;
 108  if (!smokeTest && !debugSession) {
 109      wchar_t folder[MAX_PATH]{};
 110      DWORD count = GetEnvironmentVariableW(L"LOCALAPPDATA", folder, MAX_PATH);
 111      if (count > 0 && count < MAX_PATH) {
 112          audioPath = std::filesystem::path(folder) / L"IWannaGame" / L"audio.txt";
 113          settings.audio.load(audioPath);
 116  sound.setEffects(!smokeTest && settings.audio.effects);
 117  // 切出窗口时只暂停播放，不改用户的开关。登录、菜单与游戏共用同一个播放位置。
 118  const auto syncMusic = [&](bool focused) {
 119      settings.musicUnavailable = !sound.setMusic(!smokeTest && focused && settings.audio.music);
```


<a id="c3l121"></a>
### L121–135

调试和预览跳过登录。先重置表单，再用单调时钟逐帧取差，最多计 0.1 秒。失焦仍刷新时钟和音乐，清掉按下按钮，防止回来时松手误提交。

```cpp
 121  if (!smokeTest && !debugSession) {
 122      // 像素风冒险者名牌登录循环：所有绘制均在 960×640 逻辑画布上完成并按 viewport 等比缩放，
 123      // 失焦时停止背景视差与角色呼吸动画，取消或 Esc 直接退出，存储不可写时红字+弹窗双重拦截。
 124      menu.resetLogin();
 125      auto loginClock = std::chrono::steady_clock::now();
 126      bool loggedIn = false;
 127      while (!loggedIn && IsWindow(window)) {
 128          const auto frameNow = std::chrono::steady_clock::now();
 129          const float dt = static_cast<float>(std::min(std::chrono::duration<double>(frameNow - loginClock).count(), 0.1));
 130          loginClock = frameNow;
 131          const bool focused = GetForegroundWindow() == window;
 132          syncMusic(focused);
 133          if (focused && !paused) menu.loginAnimTime += dt;
 134          else menu.loginPressedButton = -1;
```


### L136–148

先切到逻辑画布绘登录，再切回窗口清暗底。StretchBlt 前五项给目标上下文及视口，后五项给画布与完整源矩形，SRCCOPY 直接复制。最后统一显示，边缘空区保留底色。

```cpp
 136  const auto renderLoginFrame = [&]() {
 137      SetWorkingImage(&canvas);
 138      setbkmode(TRANSPARENT);
 139      menu.renderLogin();
 140      SetWorkingImage();
 141      setbkcolor(RGB(7, 11, 18));
 142      cleardevice();
 143      SetStretchBltMode(GetImageHDC(), COLORONCOLOR);
 144      StretchBlt(GetImageHDC(), viewport.x, viewport.y, viewport.width, viewport.height,
 145          GetImageHDC(&canvas), 0, 0, ScreenWidth, ScreenHeight, SRCCOPY);
 146      FlushBatchDraw();
```


### L149–166

局部函数把提交结果变成循环信号。成功发正反馈并置 loggedIn，退出返回负数。空名只发失败声，存储错误先重绘再弹窗。弹窗阻塞后重设时钟，返回零继续输入。

```cpp
 149  const auto handleLoginResult = [&](LoginResult result) -> int {
 150      if (result == LoginResult::LoggedIn) {
 151          sound.play(false);
 152          loggedIn = true;
 153          return 1;
 155      if (result == LoginResult::Exit) return -1;
 156      if (result == LoginResult::RejectedEmpty) {
 157          sound.play(true);
 158      } else if (result == LoginResult::RejectedStorage) {
 159          sound.play(true);
 160          renderLoginFrame();
 161          MessageBoxW(window, menu.loginError.c_str(), L"登录未完成", MB_OK | MB_ICONWARNING);
 162          loginClock = std::chrono::steady_clock::now();
 164      return 0;
```


### L167–182

逐条取消息，失焦也排空队列。字符 22 进入粘贴路径。依次打开剪贴板、取得 Unicode 句柄、锁定为可读指针。遇零字符或已有 20 个宽字符即停，过滤控制字符。解锁对应成功的锁定，关闭对应成功的打开。

```cpp
 167  ExMessage msg{};
 168  while (peekmessage(&msg)) {
 169      if (!focused) continue;
 170      if (msg.message == WM_CHAR) {
 171          if (msg.ch == 22) {
 172              // 支持 Ctrl+V 粘贴纯文本昵称，自动截断至 20 字上限。
 173              if (OpenClipboard(window)) {
 174                  if (HANDLE data = GetClipboardData(CF_UNICODETEXT)) {
 175                      if (const auto* clip = static_cast<const wchar_t*>(GlobalLock(data))) {
 176                          for (std::size_t k = 0; clip[k] != L'\0' && menu.loginInput.size() < 20; ++k)
 177                              if (clip[k] >= 32 && clip[k] != 127) menu.loginTypeChar(clip[k]);
 178                          GlobalUnlock(data);
 181                  CloseClipboard();
```


### L183–202

回车、换行、Tab、Esc 由按键路径处理，避免同时写入昵称。Esc 结束绘制关窗，F11 只改请求档位。左右或上下选定按钮，Tab 交给焦点循环。回车在退出项直接清理，否则提交账户并检查返回信号。

```cpp
 183      } else if (msg.ch != L'\r' && msg.ch != L'\n' && msg.ch != L'\t' && msg.ch != 27) {
 184          menu.loginTypeChar(msg.ch);
 186  } else if (msg.message == WM_KEYDOWN) {
 187      if (msg.vkcode == VK_ESCAPE) {
 188          EndBatchDraw(); closegraph(); return 0;
 189      } else if (msg.vkcode == VK_F11) {
 190          menu.settings.windowSize = menu.settings.windowSize == 3 ? 0 : 3;
 191      } else if (msg.vkcode == VK_LEFT || msg.vkcode == VK_UP) {
 192          menu.loginFocusButton = 0;
 193      } else if (msg.vkcode == VK_RIGHT || msg.vkcode == VK_DOWN) {
 194          menu.loginFocusButton = 1;
 195      } else if (msg.vkcode == VK_TAB) {
 196          menu.loginMoveFocus(1);
 197      } else if (msg.vkcode == VK_RETURN) {
 198          if (menu.loginFocusButton == 1) { EndBatchDraw(); closegraph(); return 0; }
 199          if (handleLoginResult(menu.submitLogin(account)) < 0) {
 200              EndBatchDraw(); closegraph(); return 0;
```


### L203–219

移动、按下、松开都先反算逻辑坐标。黑边分别清悬停、撤销按下、向松开函数送入无效点。松开时由 Menu 检查是否同一按钮，返回负值才关窗。

```cpp
 203  } else if (msg.message == WM_MOUSEMOVE) {
 204      int lx = -1, ly = -1;
 205      if (viewport.mapPoint(msg.x, msg.y, lx, ly)) menu.loginHover(lx, ly);
 206      else menu.loginHover(-1, -1);
 207  } else if (msg.message == WM_LBUTTONDOWN) {
 208      int lx = -1, ly = -1;
 209      if (viewport.mapPoint(msg.x, msg.y, lx, ly)) menu.loginMouseDown(lx, ly);
 210      else menu.loginPressedButton = -1;
 211  } else if (msg.message == WM_LBUTTONUP) {
 212      int lx = -1, ly = -1;
 213      const bool inside = viewport.mapPoint(msg.x, msg.y, lx, ly);
 214      const auto res = menu.loginMouseUp(inside ? lx : -1, inside ? ly : -1, account);
 215      if (handleLoginResult(res) < 0) {
 216          EndBatchDraw(); closegraph(); return 0;
```


### L220–234

登录已成功就跳过余下登录绘制。换档先恢复默认目标再结束批绘，销毁旧窗口后重建，重新应用样式、视口、标题与批绘。每帧睡到帧起点加目标微秒数，绘制耗时已包含其中。

```cpp
 220  if (loggedIn) break;
 222  if (appliedSize != menu.settings.windowSize) {
 223      SetWorkingImage(); EndBatchDraw(); closegraph();
 224      appliedSize = menu.settings.windowSize;
 225      window = initgraph(widths[appliedSize], heights[appliedSize]);
 226      if (!window) return 1;
 227      applyDisplayStyle();
 228      viewport = fitViewport(widths[appliedSize], heights[appliedSize]);
 229      SetWindowTextW(window, L"game | 极限试炼");
 230      BeginBatchDraw();
 232  renderLoginFrame();
 233  std::this_thread::sleep_until(frameNow + std::chrono::microseconds(1000000 / menu.settings.frameLimit));
```


### L235–245

未登录退出时只清理仍有效的窗口。成功则回首页并丢掉遗留输入。通关与封禁各自有重试时钟，防止一个写失败拖延另一个。

```cpp
 235      if (!loggedIn) {
 236          if (IsWindow(window)) { EndBatchDraw(); closegraph(); }
 237          return 0;
 239      menu.home();
 240      flushmessage();
 242  bool progressSaved = false;
 243  // 通关存档失败后的重试间隔：失败时约每秒重试一次，不再每帧静默重试。
 244  float saveRetryDelay = 0;
 245  float banRetryDelay = 0;
```


<a id="c3l246"></a>
### L246–257

预览先载入第 1 关。三行条件表达式依次分派首页或登录、选关、模式、设置或窗口，其余默认游戏。衣橱覆盖此默认值，选择下标 3，模拟拥有低位物品。

```cpp
 246  if (smokeTest) {
 247      world.load(0);
 248      menu.page = (preview == Preview::Home || preview == Preview::Login) ? Page::Home :
 249          (preview == Preview::Levels ? Page::Levels : (preview == Preview::Modes ? Page::Modes :
 250          ((preview == Preview::Settings || preview == Preview::Window) ? Page::Settings : Page::Playing)));
 252  // 衣橱预览仅模拟已拥有暖阳金的状态，不写真实存档。
 253  if (preview == Preview::Skins) {
 254      menu.page = Page::Skins;
 255      menu.selected = 3;
 256      account.owned = 1;
```


### L258–274

登录样张以空目录参数重置，直接填写昵称、预览统计和 1.15 秒动画相位。商店样张设置已就绪、60 金币和两份库存，选第 3 项。仅确认场景再激活一次，尚未执行购买。

```cpp
 258  if (preview == Preview::Login) {
 259      // 登录页自动截图仅填充内存预览状态，绝不触碰或创建任何本地玩家存档。
 260      menu.resetLogin({std::filesystem::path{}});
 261      menu.loginInput = L"鲸鱼勇者";
 262      menu.loginPreview = {false, true, true, false, 8, 21, 360, 0};
 263      menu.loginAnimTime = 1.15f;
 265  // 手榴弹预览不读写真实存档：商店给两份存货与 60 金币，投掷预览固定手持/瞄准。
 266  if (preview == Preview::GrenadeShop || preview == Preview::ShopConfirm) {
 267      account.ready = true;
 268      account.nickname = L"预览";
 269      account.coins = 60;
 270      account.grenades = 2;
 271      menu.page = Page::Shop; menu.selected = 2;
 272      // 预览只进入确认框，保持默认取消，避免写入玩家存档。
 273      if (preview == Preview::ShopConfirm) menu.activate();
```


### L275–294

暂停样张只置暂停位。瞄准样张预放一份库存、手持且未移动鼠标，采用默认角。角色脚底 462+28=490，贴第二块平台。选关样张解锁九关，用星数数组同时展示满星、部分和未获星。

```cpp
 275  if (preview == Preview::Pause) paused = true;
 276  if (preview == Preview::GrenadeAim) {
 277      account.ready = true;
 278      account.nickname = L"预览";
 279      account.grenades = 1;
 280      grenadeHeld = true;
 281      mouseAimArmed = false;
 282      grenadeAimAngle = kDefaultGrenadeAngle;
 283      // 站在第二块平台上，30° 轨迹正好落到下一块平台，便于检查虚线与落点。
 284      world.player.body = {360, 462, 24, 28};
 285      world.player.grounded = true;
 287  // 选关预览在内存档案里填入示例星数，用于核对卡片上的“历史最高星”徽标，不写入任何存档。
 288  if (preview == Preview::Levels) {
 289      account.ready = true;
 290      account.nickname = L"预览";
 291      account.unlocked = 9;
 292      account.bestStars = {3, 2, 1, 3, 2, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0};
 294  // 第二步：构造验证场景，使用真实机关和计分流程，菜单预览不伪造继续游戏记录。
```


### L295–308

两种样张先向右 45 步，死亡版再等 200 步，尖刺版等 12 步。死亡版回退 12 步后最多推进 180 步，横向到 365 停，步号 0 和 36 请求跳跃，第二跳后落地可早停。L306 直接发起死亡，所以截图本身不能证明自然掉坑。

```cpp
 295  if (preview == Preview::Death || preview == Preview::Spikes) {
 296      for (int i = 0; i < 45; ++i) world.update({false, true, false}, FixedStep);
 297      const int steps = preview == Preview::Death ? 200 : 12;
 298      for (int i = 0; i < steps; ++i) world.update({}, FixedStep);
 299      if (preview == Preview::Death) {
 300          // 近距离诱发后先后退，再跳过仍存在的普通短刺。
 301          for (int i = 0; i < 12; ++i) world.update({true, false}, FixedStep);
 302          for (int i = 0; i < 180; ++i) {
 303              world.update({false, world.player.body.x < 365, i == 0 || i == 36}, FixedStep);
 304              if (i > 36 && world.player.grounded) break;
 306          world.die(L"你坠入了深渊");
```


### L309–325

地图与陷阱分别定位至不同坐标后空跑 0.1 秒。起点和终点都加载下标 1，前者从第 3 块左缘偏 60，后者在门左侧 120，均以顶面减 28 保证脚底贴地。

```cpp
 309  if (preview == Preview::Map || preview == Preview::Traps) {
 310      world.player.body = preview == Preview::Map ? Rect{1640, 322, 24, 28} : Rect{1218, 452, 24, 28};
 311      for (int i = 0; i < 12; ++i) world.update({}, FixedStep);
 313  // 开局预览停在第二关前段，用来核对每关一开局的高低起伏与向上攀爬的路线。
 314  if (preview == Preview::Start) {
 315      world.load(1);
 316      const Rect& step = world.level.platforms[2];
 317      world.player.body = {step.x + 60.0f, step.y - 28.0f, 24, 28};
 319  // 终点预览停在第二关终点门前，用来核对门下方是实体平台而不是会坍塌的断桥。
 320  if (preview == Preview::Goal) {
 321      world.load(1);
 322      const Rect& deck = world.level.platforms.back();
 323      world.player.body = {world.level.goal.x - 120.0f, deck.y - 28.0f, 24, 28};
 325  // 主题预览定位到具有代表性的机关区域，真实关卡配置与正常游戏一致。
```


### L326–347

默认下标 14；桥、敌人、激光分别改为 1、2、3，两种第五关共用 4，云和高地改为 9、10。load 后两项独立表达无尽与隐藏首领。首领组站在对手左方 130 并对齐脚底，高地取首敌左 260，要求列表非空。无尽移至 x=2000 并补路，其余用共同观察点。

```cpp
 326  if (preview == Preview::Bridge || preview == Preview::Enemies || preview == Preview::Lasers || preview == Preview::Boss || preview == Preview::Cloud || preview == Preview::Popcorn || preview == Preview::Final || preview == Preview::Highland || preview == Preview::Endless) {
 327      int chapter = 14;
 328      if (preview == Preview::Bridge) chapter = 1;
 329      if (preview == Preview::Enemies) chapter = 2;
 330      if (preview == Preview::Lasers) chapter = 3;
 331      if (preview == Preview::Boss || preview == Preview::Popcorn) chapter = 4;
 332      if (preview == Preview::Cloud) chapter = 9;
 333      if (preview == Preview::Highland) chapter = 10;
 334      world.load(chapter, preview == Preview::Endless, preview == Preview::Popcorn);
 335      if (preview == Preview::Boss || preview == Preview::Cloud || preview == Preview::Popcorn || preview == Preview::Final) {
 336          // 停在新位置 BOSS 的左侧，画面同时拍到 BOSS 与终点门。
 337          world.player.body = {world.level.bossBody.x - 130.0f, world.level.bossBody.y + world.level.bossBody.h - 28.0f, 24, 28};
 339      // 苍崖逐风预览停在扩展段的巡逻者前方，用来核对这一关确实有怪物生成。
 340      else if (preview == Preview::Highland) {
 341          const float target = world.level.enemies.front().body.x - 260.0f;
 342          world.player.body = {target, 332, 24, 28};
 344      // 无尽预览停在开局二十段之后，让巡逻怪物、落刺与新机关一起进入画面。
 345      else if (preview == Preview::Endless) { world.player.body.x = 2000; world.extendEndless(); }
 346      else if (preview != Preview::Endless) world.player.body = {970, 397, 24, 28};
```


### L348–360

耗尽样张反复死亡和复活到初始体力次数，再死一次保持结算。探险样张在第八关高位悬空推进一步。两个死亡样张把粒子时间拨到 0.6 秒，超过 L906 的面板门槛。

```cpp
 348  if (preview == Preview::Exhausted) {
 349      // 使用真实重生流程耗尽十点体力，最后一次死亡显示禁用的重生按钮。
 350      for (int i = 0; i < World::InitialStamina; ++i) { world.die(L"验证体力消耗"); world.respawn(); }
 351      world.die(L"本次挑战已用完所有重生体力");
 353  // 第三步：记录前一帧按键，统一处理菜单与游戏的单次按下事件，防止跨页面误触发。
 354  if (preview == Preview::Adventure) {
 355      // 定位到第八关高路，真实更新触发落刺预警，便于检查角色和机关的可读性。
 356      world.load(7); world.player.body = {385, 195, 24, 28}; world.player.grounded = false;
 357      world.update({}, FixedStep);
 359  if (preview == Preview::Death || preview == Preview::Exhausted) world.deathBurst.update(0.6f);
 360  // 通关预览覆盖部分星与满星，通过真实终点更新进入结算状态。
```


### L361–370

通关样张在首关限时前一秒开始，满星版额外标记奖励和目标数量的金币，同时登记积分，避免画面和评星不一致。把人物矩形临时换成终点框后调用一次实际更新触发胜利。

```cpp
 361  if (preview == Preview::Victory || preview == Preview::VictoryFull) {
 362      world.load(0);
 363      // 预留一秒给终点碰撞，确保满星预览也满足当前限时。
 364      world.elapsed = starRules(0).timeLimit - 1.0f;
 365      if (preview == Preview::VictoryFull) {
 366          world.level.feathers.front().collected = true; world.scoring.collectFeather(0);
 367          for (int i = 0; i < starRules(0).coinTarget; ++i) { world.level.coins[i].collected = true; world.scoring.collectCoin(i); }
 369      world.player.body = world.level.goal; world.update({}, FixedStep);
```


### L371–383

第七关样张用列表整体替换弹丸。按矩形、横纵速度、寿命秒、敌对标记、种类和附加信息读。首项为静止图片，随后两条文本宽度各异，两颗星同组同中线、颜色相反。末两条敌人速度为零，朝向相反，形象 2 和 3，攻击时钟与闪光值用于定格姿态。

```cpp
 371  if (preview == Preview::Weapons) {
 372      // 素材验证场景不推进碰撞，也不读写正式存档。
 373      world.load(6); world.player.body = {60,522,24,28};
 374      world.projectiles = {
 375          {{100,180,static_cast<float>(BanWidth),static_cast<float>(BanHeight)},0,0,4,true,ShotKind::Ban},
 376          {{360,240,150,40},0,0,4,true,ShotKind::Text,L"NS方程"},
 377          {{560,300,258,40},0,0,4,true,ShotKind::Text,L"局部光滑性猜想"},
 378          {{560,397,14,14},-GeminiStarSpeed,0,4,true,ShotKind::Star,L"",0,1,423,0.9f},
 379          {{560,449,14,14},-GeminiStarSpeed,0,4,true,ShotKind::Star,L"",1,1,423,0.9f}};
 380      world.level.enemies = {
 381          {{430,430,26,28},400,470,0,1,true,2,0,0.3f},
 382          {{650,430,26,28},620,690,0,-1,true,3,1.95f,0.0f}};
```


### L384–398

两种调试都重新构造临时账户并设置可选 15 关。第一种直接装第六关、关闭无尽并显示游玩页，第二种停在选关末项。标题明确区分两种模式。

```cpp
 384  if (debugSix) {
 385      // 使用内存调试账户，直接进入第六关起点；正式昵称档案不参与读写。
 386      account = Account{}; account.nickname = L"第六关调试"; account.unlocked = 15;
 387      world.load(5); menu.chosenLevel = 5; menu.endlessMode = false; menu.page = Page::Playing;
 388      SetWindowTextW(window, L"game | 第六关调试");
 390  if (allLevels) {
 391      // 临时选关只使用内存账户，退出后恢复正常昵称登录。
 392      account = Account{};
 393      account.nickname = L"临时全关解锁";
 394      account.unlocked = 15;
 395      menu.page = Page::Levels;
 396      menu.selected = 14;
 397      SetWindowTextW(window, L"game | 临时全关解锁");
```


### L399–412

单调时钟计帧，double 累积不足一步的秒数。上帧键表先清零，交互时预读导航键，防止登录回车再次确认。待跳、运行、已退点和截图计数分别跨帧保留。

```cpp
 399  using Clock = std::chrono::steady_clock;
 400  auto previous = Clock::now();
 401  double accumulator = 0;
 402  bool previousKeys[256]{};
 403  // 登录确认瞬间仍按住的 Enter 等按键先记入上一帧状态，防止进入主页面首帧误触发“开始游戏”。
 404  if (!smokeTest) {
 405      for (int key : {VK_ESCAPE, VK_RETURN, VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, VK_SHIFT, VK_F11})
 406          previousKeys[key] = down(key);
 408  bool pendingJump = false;
 409  bool running = true;
 410  // 同一次死亡只退款一次；复活后清零，准备下一次死亡结算。
 411  bool deathGrowthReset = false;
 412  int frames = 0;
```


<a id="c3l413"></a>
### L413–423

每轮要求未请求退出且窗口存在。保留死亡旧值检测新死亡，非胜利期清掉上轮动画和保存状态。真实帧差截到 100 毫秒，超出部分丢弃，防止长卡顿导致无限追赶。按焦点同步音乐，并向规则层复制无敌开关。

```cpp
 413  while (running && IsWindow(window)) {
 414      const bool wasDead = world.dead;
 415      if (!world.won) { victoryAge = 0; progressSaved = false; saveRetryDelay = 0; }
 416      const auto now = Clock::now();
 417      const double frameTime = std::min(std::chrono::duration<double>(now - previous).count(), 0.1);
 418      previous = now;
 419      const bool focused = GetForegroundWindow() == window;
 420      syncMusic(focused);
 421      // 无敌状态属于本次运行，不写入存档；每帧同步给规则层，换关后也保持。
 422      world.invincible = invincible;
 423      // 死亡退款：把已投入的移速/弹跳点数退回剩余点，属性条立即回到基础 10。
```


### L424–431

活着时允许下一次死亡退点。普通账户死亡后，若有升级就等 resetUpgrades 写盘成功才同步属性、标记完成，失败下一帧仍可尝试。没升级直接标完成。

```cpp
 424  if (!world.dead) deathGrowthReset = false;
 425  else if (!deathGrowthReset && account.ready && !smokeTest && !debugSession) {
 426      if (account.speedUpgrades + account.jumpUpgrades > 0) {
 427          if (account.resetUpgrades()) { applyGrowth(world); deathGrowthReset = true; }
 428      } else {
 429          deathGrowthReset = true;
```


### L432–440

每帧只采集列出的虚拟键，其中 65、68、73、74、75、80、82、83、87 对应 A、D、I、J、K、P、R、S、W。失焦或截图全部为假。pressed 比较前后状态，持续操作另走 mapControls。F11 在第 0 档和全屏间切换。

```cpp
 432  bool keys[256]{};
 433  const int trackedKeys[]{VK_ESCAPE, VK_RETURN, VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, VK_SHIFT, VK_F11,
 434      '1', '2', '3', '4', 'F', 65, 68, 73, 74, 75, 80, 82, 83, 87};
 435  for (int key : trackedKeys) keys[key] = focused && !smokeTest && down(key);
 436  const auto pressed = [&](int key) { return keys[key] && !previousKeys[key]; };
 437  Input controls = mapControls(keys, previousKeys);
 438  // F11 可在任何页面切换显示模式，不重置世界进度。
 439  if (pressed(VK_F11)) menu.settings.windowSize = menu.settings.windowSize == 3 ? 0 : 3;
 440  // 第四步：收集鼠标移动和点击，菜单按钮和死亡按钮根据当前页面分别处理。
```


### L441–454

点击标志每轮重置。只处理有效区域内的移动和左键按下，两者都更新鼠标位置。持有时移动才启用鼠标角度，菜单移动只更新悬停。若同一帧多次按下，后一次覆盖先前坐标。

```cpp
 441  bool clicked = false;
 442  int clickX = 0, clickY = 0;
 443  ExMessage message;
 444  while (peekmessage(&message)) {
 445      if (!focused || smokeTest) continue;
 446      if (message.message == WM_MOUSEMOVE || message.message == WM_LBUTTONDOWN) {
 447          int x = -1, y = -1;
 448          if (!viewport.mapPoint(message.x, message.y, x, y)) continue;
 449          mouseX = x; mouseY = y;
 450          if (message.message == WM_MOUSEMOVE && grenadeHeld) mouseAimArmed = true;
 451          if (message.message == WM_MOUSEMOVE && menu.page != Page::Playing) menu.hover(x, y);
 452          if (message.message == WM_LBUTTONDOWN) { clicked = true; clickX = x; clickY = y; }
```


<a id="c3l455"></a>
### L455–466

离开游玩页后，先复制音频开关作前后对比。Esc 或 A 优先返回。商店允许左右键，模态框会拦截上下及 W/S。鼠标点击优先于同帧确认键，操作结果由 MenuAction 带回。

```cpp
 455  if (menu.page != Page::Playing) {
 456      // 第五步：菜单期间冻结模拟；闯关与无尽世界分开，继续只恢复无尽快照。
 457      const AudioSettings oldAudio = settings.audio;
 458      MenuAction action = MenuAction::None;
 459      if (pressed(VK_ESCAPE) || pressed('A')) menu.back();
 460      else {
 461          if ((menu.page == Page::Shop && pressed(VK_LEFT)) || (!menu.shopModal && (pressed('W') || pressed(VK_UP)))) menu.move(-1);
 462          if ((menu.page == Page::Shop && pressed(VK_RIGHT)) || (!menu.shopModal && (pressed('S') || pressed(VK_DOWN)))) menu.move(1);
 463          if (clicked) action = menu.click(clickX, clickY);
 464          else if (pressed(VK_RETURN) || pressed('D')) action = menu.activate();
 466      // 鼠标与键盘共用这条应用路径，仅在开关变化时保存。
```


### L467–474

音频值确实变化才同步播放。刚打开短音效会试听；普通模式把保存失败反映给 UI。Owned 和 Denied 使用两种反馈音。

```cpp
 467  if (oldAudio.music != settings.audio.music || oldAudio.effects != settings.audio.effects) {
 468      syncMusic(focused);
 469      sound.setEffects(settings.audio.effects);
 470      if (!oldAudio.effects && settings.audio.effects) sound.play(false);
 471      if (!debugSession && !smokeTest) settings.audioSaveFailed = !settings.audio.save(audioPath);
 473  if (action == MenuAction::Owned) sound.play(false);
 474  if (action == MenuAction::Denied) sound.play(true);
```


### L475–489

新开局前若当前无尽则复制世界，随后用所选关、模式和 Shift 加载，再用账户覆盖成长。继续时只在当前非无尽且备份存在时取回无尽副本。开始或继续均解除暂停。退出置循环标记，菜单帧清空欠时和缓存跳跃。

```cpp
 475  if (action == MenuAction::Start) {
 476      if (world.endless) endlessSession = world;
 477      // 在第五关卡片按住 Shift 确认，进入隐藏挑战；仍需正常解锁该关。
 478      world.load(menu.chosenLevel, menu.endlessMode, keys[VK_SHIFT]);
 479      applyGrowth(world);
 481  if (action == MenuAction::Continue && !world.endless && endlessSession) {
 482      world = *endlessSession;
 483      // 无尽快照可能来自成长前的开局；继续时按当前账户重新应用倍率。
 484      applyGrowth(world);
 486  if (action == MenuAction::Start || action == MenuAction::Continue) paused = false;
 487  if (action == MenuAction::Exit) running = false;
 488  accumulator = 0;
 489  pendingJump = false;
```


### L490–502

F 的生存检查优先于 Esc，打开局内商店。封禁尚未落盘禁止 Esc 回主页。两条路径都丢弃模拟欠时和预按，不让菜单耗时变成移动量。

```cpp
 490  } else if (pressed('F') && !world.dead && !world.won) {
 491      // 在同一局内购物，复用菜单对世界更新的暂停处理。
 492      menu.openPlayShop();
 493      accumulator = 0;
 494      pendingJump = false;
 495  } else if (pressed(VK_ESCAPE) && !world.banPending) {
 496      // 第六步：游戏中返回菜单只切换页面，不复位角色、积分或机关计时。
 497      menu.home();
 498      accumulator = 0;
 499      pendingJump = false;
 500  } else {
 501      // 第七步：处理暂停和死亡操作，重生与重开共用按钮/快捷键动作。
 502      // 无敌按钮优先吃掉点击，避免同一次点击又落到死亡/胜利按钮上。
```


<a id="c3l503"></a>
### L503–515

鼠标须处在按钮两轴闭区间且游戏未暂停或结算。翻转后立即同步世界并消费点击。键盘 I 只查暂停，限制与鼠标不同。4 用按下沿，若同帧按 P 则不使用药水。

```cpp
 503  if (clicked && !paused && !world.dead && !world.won &&
 504      clickX >= kInvincibleButton.x && clickX <= kInvincibleButton.right() &&
 505      clickY >= kInvincibleButton.y && clickY <= kInvincibleButton.bottom()) {
 506      invincible = !invincible;
 507      world.invincible = invincible;
 508      clicked = false;
 510  if (pressed('I') && !paused) {
 511      invincible = !invincible;
 512      world.invincible = invincible;
 514  if (!paused && !pressed('P') && potionPressed(keys, previousKeys)) world.tryUsePotion(account);
 515  // 3 取出手榴弹/收回；手持期间鼠标移动直接更新预瞄，左键立即投出。
```


### L516–526

3 在有效游戏中切换手持，收起不扣库存，拿出要有库存并重置角度。切换后等待新鼠标移动。朝向规范为正负一，手心放在靠前边缘内一像素、顶端下方九像素。

```cpp
 516  if (pressed('3') && !paused && !world.dead && !world.won) {
 517      if (grenadeHeld) grenadeHeld = false;
 518      else if (account.grenades > 0) {
 519          grenadeHeld = true;
 520          grenadeAimAngle = kDefaultGrenadeAngle;
 522      mouseAimArmed = false;
 524  const float facing = world.facing < 0 ? -1.0f : 1.0f;
 525  const float handX = world.player.body.x + (facing > 0 ? world.player.body.w - 1 : 1);
 526  const float handY = world.player.body.y + 9;
```


### L527–535

从鼠标 x 减去手的屏幕 x，再乘朝向，得到前方距离，限制至少 1，因而不能直接指向背后。屏幕 y 向下，向上高度用手减鼠标。atan2 返回弧度，限制在正负半 π。

```cpp
 527  if (grenadeHeld) {
 528      // 人物正前方为 0°，向上为 +90°，向下为 -90°；鼠标在背后时夹在正上方/正下方。
 529      if (mouseAimArmed) {
 530          const float forward = std::max(1.0f,
 531              (static_cast<float>(mouseX) - (handX - world.cameraX())) * facing);
 532          const float upward = handY - static_cast<float>(mouseY);
 533          grenadeAimAngle = std::clamp(std::atan2(upward, forward),
 534              -3.1415926f * 0.5f, 3.1415926f * 0.5f);
```


### L536–547

点击要通过游玩状态和库存扣除两关，才把手的世界坐标与分解后的速度送入 World。横速随朝向翻转，纵速取负使正角向上。成功后据库存决定是否继续持有；本次点击无论成功都清瞄准与点击。进入手持分支的这一帧屏蔽普通射击。

```cpp
 536  if (clicked && !paused && !world.dead && !world.won) {
 537      if (account.useGrenade()) {
 538          world.launchGrenade(handX, handY,
 539              std::cos(grenadeAimAngle) * kGrenadeThrowSpeed * facing,
 540              -std::sin(grenadeAimAngle) * kGrenadeThrowSpeed);
 541          grenadeHeld = account.grenades > 0;
 543      mouseAimArmed = false;
 544      clicked = false;
 546  controls.shoot = false;
```


### L548–556

死亡至少 0.55 秒才允许点面板。P 只在本局未结束时翻转暂停并丢掉跳跃。R 在胜利或 Shift 下重开，否则能复活就复活，再否则以强制标记请求死亡；回车也可选复活。

```cpp
 548  DeathAction action = world.dead && world.deathBurst.age >= 0.55f && clicked ? deathScreenClick(clickX, clickY, world.canRespawn()) : DeathAction::None;
 549  if (pressed('P') && !world.dead && !world.won) { paused = !paused; pendingJump = false; }
 550  if (pressed('R')) {
 551      if (world.won || keys[VK_SHIFT]) action = DeathAction::Restart;
 552      else if (world.canRespawn()) action = DeathAction::Respawn;
 553      else world.die(L"你选择了结束本次挑战", true);
 555  if (world.canRespawn() && pressed(VK_RETURN)) action = DeathAction::Respawn;
 556  // 通关按钮与快捷键共用动作；页面切换时清除缓存输入与累计时间。
```


### L557–570

胜利页重开复用死亡动作，主页直接切页并清模拟输入。回车或下一关先补试保存，真正前进要求不是末关且下一下标小于已解锁数。通过后装关、刷新成长与菜单，末关回首页，未解锁则停在原关。

```cpp
 557  const auto victory = world.won && clicked ? victoryScreenClick(clickX, clickY) : VictoryAction::None;
 558  if (victory == VictoryAction::Restart) action = DeathAction::Restart;
 559  if (victory == VictoryAction::Home) { menu.home(); accumulator = 0; pendingJump = false; }
 560  // 闯关结束后顺序进入下一关；最终关回主页面，无尽模式不会出现通关面板。
 561  if (world.won && (pressed(VK_RETURN) || victory == VictoryAction::Next)) {
 562      // 存档还没成功时先立刻重试一次，失败则留在结算页并显示红字提示，
 563      // 避免玩家按“下一关”却被静默送回主页，误以为关卡没有解锁。
 564      if (!smokeTest && !debugSession && !progressSaved)
 565          progressSaved = account.complete(world.chapter, evaluateStars(world).count, world.scoring.total());
 566      const bool advance = world.chapter < 14 && world.chapter + 1 < account.unlocked;
 567      if (advance) { world.load(world.chapter + 1); applyGrowth(world); menu.chosenLevel = world.chapter; }
 568      else if (world.chapter == 14) menu.home();
 569      accumulator = 0; pendingJump = false;
```


### L571–585

封禁未完成时丢弃复活或重开请求。其余动作执行后，同步属性、解除暂停、清待跳与欠时。L580 只在这帧没有重置动作时锁存新按下。1 和 2 分别对应速度与弹跳，短路确保消费成功才更新物理属性。

```cpp
 571  if (world.banPending) action = DeathAction::None;
 572  if (action != DeathAction::None) {
 573      if (action == DeathAction::Restart) world.restart(); else world.respawn();
 574      applyGrowth(world);
 575      paused = false;
 576      pendingJump = false;
 577      accumulator = 0;
 579  // 第八步：以 120 Hz 固定步长更新，设置中的帧率只影响绘图，不影响运动速度。
 580  if (controls.jump && !paused && !world.dead && action == DeathAction::None) pendingJump = true;
 581  // 数字键分配属性点：只在游戏进行中、无死亡结算时响应，写盘成功后再刷新物理倍率。
 582  if (!paused && !world.dead && !world.won && menu.page == Page::Playing) {
 583      if (pressed('1') && account.spendAttribute(0)) applyGrowth(world);
 584      if (pressed('2') && account.spendAttribute(1)) applyGrowth(world);
```


<a id="c3l586"></a>
### L586–608

- **L586**　`if (focused && !smokeTest && !paused && !world.dead && menu.page == Page::Playing) {`　窗口有焦点、没有在截图、没有暂停、未死亡且处在游玩页，才累积时间。这里没检查 won，胜利后的冻结靠 World.cpp L304。
- **L587**　`accumulator += frameTime;`　把真实经过的秒数并入上次余量。
- **L588**　`while (accumulator >= FixedStep) {`　每够 1/120 秒就再走一步，尾数留给下一帧。
- **L589**　`const auto jumpSerial = world.player.jumpSerial;`　拷贝真实起跳序号，供 L601 区分按键与成功起跳。
- **L590**　`const int coinsBefore = world.scoring.coinsCollected();`　冻结拾币计数，避免重复兑换累计值。
- **L591**　`const int riceBefore = static_cast<int>(std::count_if(world.level.feathers.begin(), world.level.feathers.end(),`　扫描本步前的奖励列表，计数转为 int。
- **L592**　`[](const auto& f) { return f.collected; }));`　只让已拾取项计入 L591，lambda 以引用读单项。
- **L593**　`world.update({controls.left, controls.right, pendingJump, controls.shoot, controls.fastFall, controls.jumpHeld}, FixedStep);`　六个布尔值按 World.h L35–37 排列，最后一个控制短跳，跳至 World.cpp L302。
- **L594**　`pendingCoins += world.scoring.coinsCollected() - coinsBefore;`　只把本步新捡的差额放进待入账变量。

> L595　 新拾取白饭只兑换一次；账户层用关卡位图防止重复刷点。

- **L596**　`if (!smokeTest && !debugSession && account.ready && !world.endless) {`　排除截图、调试、未就绪账户和无尽局。
- **L597**　`const int riceAfter = static_cast<int>(std::count_if(world.level.feathers.begin(), world.level.feathers.end(),`　重新统计更新后的奖励，与 L591 的旧快照配对。
- **L598**　`[](const auto& f) { return f.collected; }));`　沿用相同谓词才可比较前后计数。
- **L599**　`if (riceAfter > riceBefore) account.awardRice(world.chapter);`　本步有增加才按章节发奖励，去重见 PlayerSystem.cpp L264。
- **L601**　`if (!world.dead && world.player.jumpSerial != jumpSerial) sound.play(false);`　存活且序号改变才播跳跃声，false 选择短音类型。
- **L602**　`pendingJump = false;`　消耗按下事件，避免一帧多步变成连跳。
- **L603**　`accumulator -= FixedStep;`　扣除恰好一个步长，少扣会让 L588 无法退出。
- **L605**　`} else { accumulator = 0; pendingJump = false; }`　不能模拟时丢弃欠时与旧跳跃，恢复后不补跑。

> L608　 调试模式不写真实档案。存档失败时保留本次死亡，每秒尝试一次。


<a id="c3l609"></a>
### L609–629

封禁倒计时到零才请求回退。预览和调试短路跳过账户写入。成功清 pending，菜单选下标 10；失败设一秒再试。通关另有同样节流，只处理正式、已赢、非无尽且尚未保存的局，传入章节、星数、总分。

```cpp
 609  if (world.banPending) {
 610      banRetryDelay -= static_cast<float>(frameTime);
 611      if (banRetryDelay <= 0) {
 612          if (smokeTest || debugSession || account.returnToChapterEleven()) {
 613              world.banPending = false;
 614              menu.chosenLevel = 10;
 615              banRetryDelay = 0;
 616          } else {
 617              banRetryDelay = 1;
 621  // 通关存档：成功才标记已保存；失败时按固定间隔重试，并由 HUD 与结算页明确提示，
 622  // 避免出现“第一关打通了却没有解锁第二关”却毫无反馈的情况。
 623  if (!smokeTest && !debugSession && world.won && !world.endless && !progressSaved) {
 624      saveRetryDelay -= static_cast<float>(frameTime);
 625      if (saveRetryDelay <= 0) {
 626          progressSaved = account.complete(world.chapter, evaluateStars(world).count, world.scoring.total());
 627          saveRetryDelay = 1.0f;
```


### L630–644

结算动画只在胜利游玩页且有焦点或截图时增长，截图固定到三秒。金币入账成功才清欠款。死亡边沿解除暂停并发声，粒子独立按帧差播放。最后复制键表作为下一帧的比较基准。

```cpp
 630  if (world.won && menu.page == Page::Playing && (focused || smokeTest)) victoryAge += static_cast<float>(frameTime);
 631  if (smokeTest) victoryAge = 3;
 632  // 仅真实游玩入账，保存失败保留待存金币并重试。
 633  if (!smokeTest && !debugSession && pendingCoins > 0 && account.earn(pendingCoins)) pendingCoins = 0;
 634  // 死亡反馈单独推进，规则世界保持冻结；菜单、失焦和暂停不消耗动画。
 635  if (world.dead && !wasDead) {
 636      paused = false;
 637      if (!smokeTest) sound.play(true);
 639  if (world.dead && menu.page == Page::Playing && (focused || smokeTest) && !paused)
 640      world.deathBurst.update(static_cast<float>(frameTime));
 641  std::copy(std::begin(keys), std::end(keys), std::begin(previousKeys));
 642  // 第九步：按页面绘制；切出窗口的提示只显示在进行中的游戏画面。
 643  // 窗口设置生效时重建实际窗口，菜单、世界和当前设置仍保存在内存中。
 644  // 显示预览从全屏切换三种窗口档，再回到全屏，检查重建后的尺寸和样式。
```


<a id="c3l645"></a>
### L645–657

窗口回归从 frames 大于零才取序列，故首次读取下标 1。请求变化就恢复窗口目标、收尾、销毁、重建、重算视口，再恢复标题与批绘。失败返回 1。

```cpp
 645  if (preview == Preview::Window && frames > 0) {
 646      const int sequence[]{3, 0, 1, 2, 3, 3};
 647      menu.settings.windowSize = sequence[std::min(frames, 5)];
 649  if (appliedSize != menu.settings.windowSize) {
 650      SetWorkingImage(); EndBatchDraw(); closegraph();
 651      appliedSize = menu.settings.windowSize;
 652      window = initgraph(widths[appliedSize], heights[appliedSize]);
 653      if (!window) return 1;
 654      applyDisplayStyle();
 655      viewport = fitViewport(widths[appliedSize], heights[appliedSize]);
 656      SetWindowTextW(window, L"game | 极限试炼"); BeginBatchDraw();
```


### L658–673

首先核对客户区宽高，失败输出请求值、实测值和帧号，返回 2。全屏再查外框是否精确等于显示器且没有标题栏，失败返回 3。两种失败都结束绘制并关窗。

```cpp
 658  if (preview == Preview::Window) {
 659      RECT verifiedClient{}; GetClientRect(window, &verifiedClient);
 660      if (verifiedClient.right != widths[appliedSize] || verifiedClient.bottom != heights[appliedSize]) {
 661          std::cerr << "Window mismatch: requested=" << widths[appliedSize] << 'x' << heights[appliedSize]
 662              << " actual=" << verifiedClient.right << 'x' << verifiedClient.bottom << " frame=" << frames << '\n';
 663          EndBatchDraw(); closegraph(); return 2;
 665      // 全屏必须精确覆盖显示器且没有标题栏，不能只把窗口放大。
 666      if (appliedSize == 3) {
 667          RECT verifiedOuter{}; GetWindowRect(window, &verifiedOuter);
 668          if (!EqualRect(&verifiedOuter, &monitor.rcMonitor) || (GetWindowLongPtrW(window, GWL_STYLE) & WS_CAPTION)) {
 669              std::cerr << "Fullscreen bounds/style verification failed\n";
 670              EndBatchDraw(); closegraph(); return 3;
```


### L674–690

登录样张优先，其余由当前页面选择场景或菜单。普通游玩失焦且没有暂停、胜利、死亡覆盖层才显示继续提示。随后切回窗口，暗色清屏，用逻辑画布填视口并提交。

```cpp
 674  SetWorkingImage(&canvas);
 675  setbkmode(TRANSPARENT);
 676  if (preview == Preview::Login) {
 677      menu.renderLogin();
 678  } else if (menu.page == Page::Playing) {
 679      render();
 680      if (!focused && !smokeTest && !paused && !world.won && !world.dead)
 681          label(340, 280, L"点击游戏窗口继续", 26, RGB(255, 221, 132));
 682  } else menu.render();
 683  // 居中等比显示逻辑画布；两侧或上下留边，人物和按钮不会被拉伸。
 684  SetWorkingImage();
 685  setbkcolor(RGB(7, 11, 18)); cleardevice();
 686  SetStretchBltMode(GetImageHDC(), COLORONCOLOR);
 687  StretchBlt(GetImageHDC(), viewport.x, viewport.y, viewport.width, viewport.height,
 688      GetImageHDC(&canvas), 0, 0, ScreenWidth, ScreenHeight, SRCCOPY);
 689  FlushBatchDraw();
 690  // 第十步：截图验证保存三帧后的画面；正常运行按设置限制帧率。
```


<a id="c3l691"></a>
### L691–726

只有截图模式才自增 frames，窗口回归等六帧，其余等三帧。下表每行把 main.cpp 选出的枚举映射成实际输出文件，break 只退出 switch。未列出的 Scene 保留默认文件名。

```cpp
 691  if (smokeTest && ++frames >= (preview == Preview::Window ? 6 : 3)) {
 692      const wchar_t* path = L"smoke-test.png";
 693      switch (preview) {
 694      case Preview::Login: path = L"login-smoke-test.png"; break;
 695      case Preview::Home: path = L"menu-smoke-test.png"; break;
 696      case Preview::Levels: path = L"levels-smoke-test.png"; break;
 697      case Preview::Skins: path = L"skins-smoke-test.png"; break;
 698      case Preview::Settings: path = L"settings-smoke-test.png"; break;
 699      case Preview::Death: path = L"death-smoke-test.png"; break;
 700      case Preview::Spikes: path = L"spike-smoke-test.png"; break;
 701      case Preview::Map: path = L"map-smoke-test.png"; break;
 702      case Preview::Traps: path = L"traps-smoke-test.png"; break;
 703      case Preview::Modes: path = L"modes-smoke-test.png"; break;
 704      case Preview::Window: path = L"window-smoke-test.png"; break;
 705      case Preview::Bridge: path = L"bridge-smoke-test.png"; break;
 706      case Preview::Enemies: path = L"enemies-smoke-test.png"; break;
 707      case Preview::Lasers: path = L"lasers-smoke-test.png"; break;
 708      case Preview::Cloud: path = L"cloud-smoke-test.png"; break;
 709      case Preview::Popcorn: path = L"popcorn-smoke-test.png"; break;
 710      case Preview::Weapons: path = L"weapons-smoke-test.png"; break;
 711      case Preview::Boss: path = L"boss-smoke-test.png"; break;
 712      case Preview::Final: path = L"final-smoke-test.png"; break;
 713      case Preview::Highland: path = L"highland-smoke-test.png"; break;
```

```cpp
 714  case Preview::Goal: path = L"goal-smoke-test.png"; break;
 715  case Preview::Start: path = L"start-smoke-test.png"; break;
 716  case Preview::Endless: path = L"endless-smoke-test.png"; break;
 717  case Preview::Adventure: path = L"adventure-smoke-test.png"; break;
 718  case Preview::Exhausted: path = L"exhausted-smoke-test.png"; break;
 719  case Preview::Victory: path = L"victory-smoke-test.png"; break;
 720  case Preview::VictoryFull: path = L"victory-full-smoke-test.png"; break;
 721  case Preview::GrenadeShop: path = L"grenade-shop-smoke-test.png"; break;
 722  case Preview::ShopConfirm: path = L"shop-confirm-smoke-test.png"; break;
 723  case Preview::Pause: path = L"pause-smoke-test.png"; break;
 724  case Preview::GrenadeAim: path = L"grenade-aim-smoke-test.png"; break;
 725  default: break;
```


### L727–735

保存的是已呈现画面。这里的 break 退出外层循环，常规帧则睡到本帧起点加一个目标周期。退出前判断窗口是否仍存在，收尾并返回成功。

```cpp
 727          saveimage(path);
 728          break;
 730      std::this_thread::sleep_until(now + std::chrono::microseconds(1000000 / menu.settings.frameLimit));
 732  // 第十一步：结束批量绘图并关闭仍然存在的窗口。
 733  if (IsWindow(window)) { EndBatchDraw(); closegraph(); }
 734  return 0;
```


<a id="c3l736"></a>
### L736–747

按值捕获这帧的镜头，screenRect 改副本而不挪动碰撞数据。先画背景，定义墨色、纸色、正常和警告色，再铺两块顶栏，左栏写关名。

```cpp
 736  void Game::render() const {
 737      // 绘制步骤一：计算世界到屏幕的水平变换；背景、HUD 和结算界面不参与滚动。
 738      const float camera = world.cameraX();
 739      const auto screenRect = [camera](Rect r) { r.x -= camera; return r; };
 740      // 绘制步骤二：各关使用独立的背景主题，装饰不参与碰撞。
 741      drawBackground(world);
 742      // 绘制步骤三：半透明羊皮纸留出高路视野，所有数值都来自当前世界。
 743      const COLORREF ink = RGB(71, 44, 27), paper = RGB(245, 235, 210);
 744      const COLORREF green = RGB(27, 94, 64), red = RGB(155, 43, 30);
 745      DrawTranslucentPanel(16, 12, 456, 76, paper, 222);
 746      DrawTranslucentPanel(488, 12, 456, 76, paper, 222);
 747      DrawRetroText(32, 22, world.level.name, 22, ink);
```


### L748–755

血量显示当前与上限，旁边按模式选无限重生或体力。普通关统计已取白饭并与总数拼接。血量归零或体力不超过两点时整行变红。

```cpp
 748  std::wstring status = L"血量 " + std::to_wstring(world.health) + L" / " + std::to_wstring(World::MaxHealth);
 749  status += world.endless ? L"     无限重生" : L"     体力 " + std::to_wstring(world.stamina) + L" / 10";
 750  if (!world.endless) {
 751      const auto rice = std::count_if(world.level.feathers.begin(), world.level.feathers.end(),
 752          [](const auto& f) { return f.collected; });
 753      status += L"     白饭 " + std::to_wstring(rice) + L" / " + std::to_wstring(world.level.feathers.size());
 755  DrawRetroText(32, 56, status, 17, world.health == 0 || world.stamina <= 2 ? red : ink);
```


### L756–764

右栏区分积分、本局拾币与越障计数，时间转 int 略去小数。最右侧无尽显示米数，闯关显示旗号加一与总数，未触旗时给提示。

```cpp
 756  DrawRetroText(504, 24, L"积分 " + std::to_wstring(world.scoring.total()) +
 757      L"    金币 " + std::to_wstring(world.scoring.coinsCollected()) +
 758      L"    障碍 " + std::to_wstring(world.scoring.cleared()), 18, ink);
 759  DrawRetroText(504, 56, L"死亡 " + std::to_wstring(world.deaths) + L"    时间 " +
 760      std::to_wstring(static_cast<int>(world.elapsed)) + L" 秒", 17, ink);
 761  DrawRetroTextRight(928, 56, world.endless ? L"距离 " + std::to_wstring(world.scoring.distanceMeters) + L" m" :
 762      (world.checkpointActive ? L"存档点 " + std::to_wstring(world.checkpointIndex + 1) + L" / " +
 763      std::to_wstring(world.level.checkpoints.size()) : L"前往绿色旗帜存档"), 17, green);
 764  // 绘制步骤四：主题材质、高路、移动轨迹和预警，让地图的可探索区域更清楚。
```


### L765–779

地形、高路先画，再统一危险物轮廓。地刺取动态外框并减镜头，三个顶点依次左下、顶部中点、右下。高度多出一像素以上用更红的填色。碰撞另在 World.cpp L368 内缩。

```cpp
 765  drawTerrain(world);
 766  drawAdventureScene(world);
 767  // 危险物保留原碰撞边界，补上深色轮廓，避免与暖色远景混在一起。
 768  setlinestyle(PS_SOLID, 1);
 769  setlinecolor(RGB(99, 45, 69));
 770  // 绘制步骤五：使用尖刺活动模块的实时外框画三角形，伸长时变为更鲜明的红色。
 771  for (std::size_t i = 0; i < world.level.spikes.size(); ++i) {
 772      const auto spike = screenRect(world.spikeActivity.bounds(i, world.level.spikes[i]));
 773      POINT points[3] = {{static_cast<LONG>(spike.x), static_cast<LONG>(spike.bottom())},
 774          {static_cast<LONG>(spike.x + spike.w / 2), static_cast<LONG>(spike.y)},
 775          {static_cast<LONG>(spike.right()), static_cast<LONG>(spike.bottom())}};
 776      setfillcolor(spike.h > world.level.spikes[i].h + 1 ? RGB(255, 64, 82) : RGB(255, 105, 128));
 777      fillpolygon(points, 3);
 779  // 绘制步骤六：上排尖刺向下绘制，顶部支架固定，夹击陷阱使用联动后的高度。
```


### L780–789

上排共用 overheadBounds 算联动高度，上方另画十像素支架。两顶角加底部中点构成倒三角，橙色表示夹击，紫色为固定。

```cpp
 780  for (const auto& trap : world.level.overheadTraps) {
 781      const auto r = screenRect(overheadBounds(trap, world));
 782      box({r.x, r.y - 10, r.w, 10}, RGB(52, 71, 94));
 783      POINT points[3]{{static_cast<LONG>(r.x), static_cast<LONG>(r.y)},
 784          {static_cast<LONG>(r.right()), static_cast<LONG>(r.y)},
 785          {static_cast<LONG>(r.x + r.w / 2), static_cast<LONG>(r.bottom())}};
 786      setfillcolor(trap.style == TrapStyle::Crusher ? RGB(255, 154, 90) : RGB(186, 136, 255));
 787      fillpolygon(points, 3);
 789  // 绘制步骤七：一面旗帜对应一处存档点，当前重生点用亮绿色、尚未到达的用暗绿色。
```


### L790–805

旗杆宽三像素，亮旗要求已激活且下标完全匹配。终点只在存在首领、有门禁且有剩余生命时变暗。内框与错开一像素的两遍标签产生深边。随后画战斗，活着的角色在受击倒计时按 1/12 秒区间交替可见。

```cpp
 790  for (std::size_t i = 0; i < world.level.checkpoints.size(); ++i) {
 791      const auto flag = screenRect(world.level.checkpoints[i]);
 792      const bool active = world.checkpointActive && i == world.checkpointIndex;
 793      box({flag.x, flag.y, 3, flag.h}, RGB(177, 207, 215));
 794      box({flag.x + 3, flag.y, 24, 17}, active ? RGB(107, 255, 175) : RGB(55, 151, 115));
 796  const auto goal = screenRect(world.level.goal);
 797  // 只有必须击败 BOSS 的第 15 关会在 BOSS 存活时把终点画成暗红色；第 5、10 关的终点始终开放。
 798  box(goal, world.level.boss && world.level.bossGate && world.bossHealth > 0 ? RGB(130, 80, 80) : RGB(234, 183, 80));
 799  box({goal.x + 5, goal.y + 5, 22, 47}, RGB(76, 61, 42));
 800  label(static_cast<int>(goal.x) - 3, static_cast<int>(goal.y) - 29, L"终点", 18, RGB(60, 38, 42));
 801  label(static_cast<int>(goal.x) - 4, static_cast<int>(goal.y) - 30, L"终点", 18, RGB(255, 221, 132));
 802  drawCombatScene(world);
 803  // 绘制步骤七：鲸鱼娘随奔跑、起跳和落地播放动作，HUD 显示本关探索奖励。
 804  if (!world.dead && (world.hurtCooldown <= 0 || static_cast<int>(world.hurtCooldown * 12) % 2 == 0)) drawPlayer(world, menu.settings.playerPalette);
 805  // 手榴弹：飞行弹体、爆炸光圈、手持图标和投掷预览都画在角色之后、HUD 之前。
```


### L806–817

飞行图标半径 5。爆炸剩余秒数除以 0.45 后取补得到播放进度，外圈从 55% 扩到全半径，四成处换色，内圈小五像素且至少为二。最后把线宽还原为 1。这两圈不重复结算伤害。

```cpp
 806  if (world.grenadeActive)
 807      drawGrenadeIcon(static_cast<int>(world.grenadeX - camera), static_cast<int>(world.grenadeY), 5);
 808  if (world.explosionTimer > 0) {
 809      const float progress = 1.0f - world.explosionTimer / 0.45f;
 810      const int radius = static_cast<int>(World::GrenadeRadius * (0.55f + 0.45f * progress));
 811      setlinecolor(progress < 0.4f ? RGB(255, 240, 170) : RGB(255, 145, 64));
 812      setlinestyle(PS_SOLID, 3);
 813      circle(static_cast<int>(world.explosionX - camera), static_cast<int>(world.explosionY), radius);
 814      setlinecolor(RGB(255, 92, 48));
 815      circle(static_cast<int>(world.explosionX - camera), static_cast<int>(world.explosionY), std::max(2, radius - 5));
 816      setlinestyle(PS_SOLID, 1);
```


### L818–831

重算手部位置，减镜头得屏幕 x。护盾条总宽等于身宽，三次为满，剩余次数除以 3.0 避免整数截断。存活、未胜、未停且手持才在手边画图标。

```cpp
 818  const float handFacing = world.facing < 0 ? -1.0f : 1.0f;
 819  const float handWorldX = world.player.body.x + (handFacing > 0 ? world.player.body.w - 1 : 1);
 820  const float handWorldY = world.player.body.y + 9;
 821  const int handScreenX = static_cast<int>(handWorldX - camera);
 822  // 头顶青色细条显示剩余抗晕次数。
 823  if (world.player.stunShields > 0) {
 824      const Rect bar{world.player.body.x - camera, world.player.body.y - 8, world.player.body.w, 4};
 825      box(bar, RGB(35, 68, 78));
 826      box({bar.x, bar.y, bar.w * world.player.stunShields / 3.0f, bar.h}, RGB(132, 252, 239));
 828  const int handScreenY = static_cast<int>(handWorldY);
 829  if (grenadeHeld && !world.dead && !world.won && !paused)
 830      drawGrenadeIcon(handScreenX, handScreenY, 6);
 831  // 投掷预览：虚线采样 + 落点圆圈；鼠标移动时实时更新角度。
```


<a id="c3l832"></a>
### L832–851

用局部位置速度模拟未来，不写回世界。每 1/120 秒先加重力再移位，最多 420 步即 3.5 秒。纵向越界或横向多出 100 px 提前停。只测试点是否在实体平台内，实际飞行还查半径和其他目标，所以预览可能穿过会提前引爆的东西。

```cpp
 832  if (grenadeHeld && !world.dead && !world.won && !paused) {
 833      const float angle = grenadeAimAngle;
 834      float px = handWorldX, py = handWorldY;
 835      float vx = std::cos(angle) * kGrenadeThrowSpeed * handFacing;
 836      float vy = -std::sin(angle) * kGrenadeThrowSpeed;
 837      constexpr float previewStep = 1.0f / 120.0f;
 838      std::vector<POINT> path;
 839      for (int i = 0; i < 420; ++i) {
 840          vy += 1550.0f * previewStep;
 841          px += vx * previewStep;
 842          py += vy * previewStep;
 843          if (py > ScreenHeight + 80 || px < -100 || px > world.level.width + 100) break;
 844          bool hit = false;
 845          for (std::size_t p = 0; p < world.level.platforms.size(); ++p) {
 846              const Rect& tile = world.level.platforms[p];
 847              if (world.platformSolid(p) && px >= tile.x && px <= tile.right() && py >= tile.y && py <= tile.bottom()) {
 848                  hit = true;
 849                  break;
```


### L852–866

每四步采一个屏幕点，再按是否碰撞停。每四个点连第一个与第三个，留下空隙。非空时才取末点画圆和十字，最后一次命中未必恰好在采样步。

```cpp
 852          if (i % 4 == 0) path.push_back({static_cast<LONG>(px - camera), static_cast<LONG>(py)});
 853          if (hit) break;
 855      setlinecolor(RGB(190, 235, 255));
 856      setlinestyle(PS_SOLID, 1);
 857      for (std::size_t i = 0; i + 2 < path.size(); i += 4)
 858          line(path[i].x, path[i].y, path[i + 2].x, path[i + 2].y);
 859      if (!path.empty()) {
 860          setlinecolor(RGB(255, 236, 150));
 861          circle(path.back().x, path.back().y, 5);
 862          line(path.back().x - 8, path.back().y, path.back().x + 8, path.back().y);
 863          line(path.back().x, path.back().y - 8, path.back().x, path.back().y + 8);
 866  if (world.player.stun > 0) label(320, 125, L"眩晕 " + std::to_wstring(static_cast<int>(std::ceil(world.player.stun))) + L" 秒", 28, RGB(255,210,100));
```


### L867–876

粒子寿命剩不到三分之一秒时半径随寿命缩小，向速度反方向回推 0.018 秒画拖尾。最小半径一像素，实际移除由 Feedback.h 管。

```cpp
 867  // 血滴使用世界坐标和当前镜头，短拖尾显示飞溅方向，末段缩小消失。
 868  for (const auto& p : world.deathBurst.drops) {
 869      const float fade = std::min(1.0f, p.life * 3);
 870      const int x = static_cast<int>(p.x - camera), y = static_cast<int>(p.y);
 871      setlinecolor(RGB(145, 20, 32));
 872      line(x, y, static_cast<int>(p.x - camera - p.vx * 0.018f), static_cast<int>(p.y - p.vy * 0.018f));
 873      setfillcolor(RGB(225, 35, 48));
 874      solidcircle(x, y, std::max(1, static_cast<int>(p.radius * fade)));
 876  // 道具和按键分列在脚下平台的下方。第十一关与无尽模式沿用各自的提示。
```


### L877–897

活跃局的提示开关控制左下两行按键。无尽或下标 10 另有顶栏，无尽用固定教学，后者查 levelInfo。右下的点数和库存从账户实时读取，无敌按钮复用 L48 尺寸，文字与高亮共用同一布尔值。

```cpp
 877  if (!world.dead && !world.won && !paused) {
 878      if (menu.settings.showHints) {
 879          DrawTranslucentPanel(16, 563, 414, 59, paper, 215);
 880          DrawRetroText(30, 571, L"A / D 移动    W 二段跳    S 快速下落    J 射击", 15, ink);
 881          DrawRetroText(30, 595, L"R 重生   Shift+R 重开   P 暂停   Esc 菜单   F11 全屏", 15, ink);
 882          if (world.endless || world.chapter == 10) {
 883              DrawTranslucentPanel(16, 94, 456, 32, paper, 217);
 884              DrawRetroText(30, 101, world.endless ? L"W 短按小跳 / 长按高跳，S 快落，J 射击。" :
 885                  levelInfo(world.chapter).hint, 15, ink);
 888      DrawTranslucentPanel(444, 563, 284, 59, paper, 218);
 889      DrawRetroText(456, 571, L"属性点 " + std::to_wstring(account.attributePoints) +
 890          L"    [1] 移速    [2] 弹跳", 15, ink);
 891      DrawRetroText(456, 595, L"[3] 手雷 ×" + std::to_wstring(account.grenades) +
 892          L"    [4] 药水 ×" + std::to_wstring(account.potions) + L"    [F] 商店", 15, ink);
 893      DrawRetroButton(static_cast<int>(kInvincibleButton.x), static_cast<int>(kInvincibleButton.y),
 894          static_cast<int>(kInvincibleButton.w), static_cast<int>(kInvincibleButton.h),
 895          invincible ? L"无敌：开  (I)" : L"无敌：关  (I)", invincible);
 897  // 存档状态提示：最近一次写入失败或正在使用备用目录时直接显示，让玩家知道进度会存到哪里。
```


<a id="c3l898"></a>
### L898–915

账户就绪才给存储提示，失败优先于使用备用路径。死亡分支在 0.55 秒前只留动画，之后画面板，两者都直接返回。胜利同样绘完即返，失败时追加解锁风险提示。

```cpp
 898  if (account.ready) {
 899      if (account.lastSaveFailed)
 900          label(32, 535, L"存档写入失败：本次进度尚未保存，请检查存档目录权限。", 16, RGB(255, 118, 108));
 901      else if (account.fallbackDirectory)
 902          label(32, 535, L"存档位置：默认目录不可写，已自动改用备用目录。", 16, RGB(255, 224, 130));
 904  // 绘制步骤八：死亡结算优先覆盖整个场景，否则显示暂停或通关面板。
 905  if (world.dead) {
 906      if (world.deathBurst.age >= 0.55f) drawDeathScreen(world);
 907      return;
 909  if (world.won) {
 910      drawVictoryScreen(world, victoryAge);
 911      // 通关档写入失败时在结算页说明，避免玩家按“下一关”却回到主页而不知道原因。
 912      if (account.ready && account.lastSaveFailed)
 913          label(150, 574, L"进度保存失败：存档目录不可写，本关解锁可能不会保留。", 17, red);
 914      return;
```


### L916–925

最后才轮到暂停。先半透明压暗场景，再放居中面板、标题、分隔线和恢复键说明，因此不会与死亡或胜利面板叠加。

```cpp
 916  if (paused) {
 917      DrawScreenTint(RGB(28, 18, 12), 110);
 918      DrawRetroPanel(235, 210, 490, 178);
 919      DrawRetroTextCentered(480, 246, L"游戏已暂停", 30, ink);
 920      DrawDivider(350, 610, 300);
 921      DrawRetroTextCentered(480, 327, L"按 P 继续 / Esc 主页面", 19, ink);
```


<a id="f4"></a>
## 4　src/Controls.h · 从两份按键快照提取持续状态和按下事件

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/Controls.h) · [回到路线](#route)


### L1–8

World.h 提供 Input 的成员次序。current 与 previous 是两帧各 256 项的键表，字符作为虚拟键下标。4 与 W 都比较“现在真且之前假”，所以按住不连续消费库存，也不自动花掉第二跳。

```cpp
   1  // 按键映射：WASD 控制横版角色，跳跃只响应按下瞬间，J 可持续射击。
   2  #pragma once
   3  #include "World.h"
   4  namespace game {
   5  // 药水按下瞬间触发，持续按住不会在药效结束后自动续喝。
   6  inline bool potionPressed(const bool* current, const bool* previous) {
   7      return current['4'] && !previous['4'];
```


### L9–13

A、D 分开传给 World.cpp L318 做差，第三项 W 是一次性请求，J、S 连续有效，末项 W 是持续状态。初按两项 W 都真，次帧仍按时只有最后一项真。松手由 AdventureMechanics.cpp L86 截断上升。

```cpp
   9  inline Input mapControls(const bool* current, const bool* previous) {
  10      // 水平方向与快速下落使用持续状态；松开 W 再按才能触发二段跳。
  11      return {current['A'], current['D'], current['W'] && !previous['W'], current['J'], current['S'], current['W']};
```


<a id="f5"></a>
## 5　src/World.h · 世界坐标、实体字段和规则接口

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/World.h) · [回到路线](#route)


### L1–23

system 提供积分对象，Feedback 支持死亡动画，SpikeActivity 管成组地刺，字符串存提示，向量存动态实体，定宽整数用于种子，数学库算波形。Account 只作引用形参，先声明名字即可。逻辑画面 960×640，封禁图 240×160，FixedStep 用浮点除法才能得到非零秒数。

```cpp
   1  // 模块说明：规则层的数据与接口中心。坐标原点在左上角、Y 向下；所有物理与碰撞都以世界像素为单位。
   2  // 读这个文件建议的顺序：常量 → Rect/Player → 各类机关结构体 → Level → World → 全局 account 之前的声明。
   3  // 约定：结构体字段按“位置 → 尺寸 → 行为参数 → 运行时状态”排列；新增机关时同时在 World::update 与渲染中接线。
   4  // 修改血量、跳跃、重力等手感常量时只改这里；不要在其他文件里再写一份魔法数字。
   5  // 游戏规则与关卡数据：坐标、角色物理、碰撞、积分、重生和镜头计算。
   6  #pragma once
   7  #include "system.h"
   8  #include "Feedback.h"
   9  #include "SpikeActivity.h"
  10  #include <string>
  11  #include <vector>
  12  #include <cstdint>
  13  #include <cmath>
  15  namespace game {
  16  class Account;
  17  // 固定窗口尺寸与模拟步长；地图宽度独立于窗口宽度。
  18  inline constexpr int ScreenWidth = 960;
  19  inline constexpr int ScreenHeight = 640;
  20  // 封禁图片绘制与碰撞共用尺寸，保持原图三比二比例。
  21  inline constexpr int BanWidth = 240, BanHeight = 160;
  22  inline constexpr float FixedStep = 1.0f / 120.0f;
```


### L24–38

Rect 的 right 与 bottom 给几何边界，画实心像素时另看 Game.cpp L33。overlaps 只读两个矩形。Input 的动作默认为关，唯独 jumpHeld 默认真，故测试里只传前三项也能模拟完整高跳。

```cpp
  24  // 世界矩形以左上角定位，右边缘和下边缘用于碰撞与距离计算。
  25  struct Rect {
  26      float x, y, w, h;
  27      float right() const { return x + w; }
  28      float bottom() const { return y + h; }
  30  // 只有面积相交才算重叠；单纯边缘接触不算进入障碍。
  31  bool overlaps(const Rect& a, const Rect& b);
  33  // 移动是持续状态；jump 由主循环转换为单次按下事件。
  34  struct Input {
  35      bool left = false, right = false, jump = false, shoot = false, fastFall = false;
  36      // 模拟输入默认长按；真实键盘传入 W 当前状态，用于短按小跳。
  37      bool jumpHeld = true;
```


### L39–56

高路以 home 为原点，travel 是有符号行程，period 是整个往返的秒数；timed 控制是否消失，dx、dy 是本步位移而非速度。弹簧 flash 管亮光。落刺四阶段共享速度和倒计时，homeY 用来归位。羽毛和金币各自只需位置与是否已取。

```cpp
  39  // 支线机关使用单向平台，不改变原有实体平台的碰撞和积分编号。
  40  struct SkyPlatform {
  41      Rect body;
  42      float homeX, homeY, travelX = 0, travelY = 0, period = 4;
  43      bool timed = false;
  44      float dx = 0, dy = 0;
  46  struct Spring { Rect body; float flash = 0; };
  47  enum class FallingPhase { Idle, Warning, Falling, Resting };
  48  struct FallingSpike {
  49      Rect body;
  50      float homeY, speed = 0, timer = 0;
  51      FallingPhase phase = FallingPhase::Idle;
  53  struct Feather { Rect body; bool collected = false; };
  54  // 金币位置属于世界坐标，已领取标记在重生时保留，重新挑战时恢复。
  55  struct Coin { Rect body; bool collected = false; };
  56  // 各类机关的数据与运行状态分开保存，重生时恢复初始状态。
```


### L57–64

断桥存平台下标，踩过才启动 0.65 秒计时。敌人以左右界、速率、方向描述巡逻，alive 决定是否参与，avatar 决定行为，最后两个秒数分别管攻击和姿态。激光的总周期、亮时和偏移可独立变化。锯轮由中点、振幅和角速度定位。炮台默认向左，拳头只需冷却。

```cpp
  57  struct FragilePlatform { std::size_t index; float timer = 0.65f; bool touched = false, collapsed = false; };
  58  struct Enemy { Rect body; float left, right, speed = 65; int direction = 1; bool alive = true; int avatar = -1; float attackTimer = 0, axeFlash = 0; };
  59  struct Laser { Rect body; float period = 3.4f, activeSeconds = 1.2f, offset = 0; };
  60  struct Saw { Rect body; float originX, range, rate; };
  61  // 水平炮台按固定周期射击；拳头藏在平台内，踩踏后弹出并进入冷却。
  62  struct HorizontalCannon { Rect body; int direction = -1; float period = 2.6f, timer = 0; };
  63  struct SpringFist { Rect body; float timer = 0; };
  64  // 敌方弹幕分四类：普通圆形子弹、Claude 的封禁图片、GPT 的文字字符串，以及 Gemini 的四芒星。
```


### L65–83

弹丸类别决定命中效果，hostile 另管阵营。双星每 2.6 秒发射，预警长 0.6 秒，水平速度 155 px/s。非零 volley 关联同发两颗，waveAge 驱动正弦；1.2 秒走一圈，0.3 秒时两星相对中心各偏 26，accent 让偏移方向相反。

```cpp
  65  enum class ShotKind { Normal, Ban, Text, Star };
  66  // Gemini 双子星攻击常量：每 2.6 秒蓄力 0.60 秒后发射反相位正弦双星。
  67  inline constexpr float GeminiFireInterval = 2.6f;
  68  inline constexpr float GeminiChargeSeconds = 0.60f;
  69  inline constexpr float GeminiStarSpeed = 155.0f;
  70  inline constexpr float GeminiStarAmplitude = 26.0f;
  71  inline constexpr float GeminiStarPeriod = 1.2f;
  72  // 字符串弹幕把要显示的文字一并存进弹丸；accent 用于区分 Gemini 金(0)/粉(1)异色四芒星。
  73  struct Projectile { Rect body; float vx, vy, life = 3; bool hostile = false; ShotKind kind = ShotKind::Normal; std::wstring text; int accent = 0;
  74      // 同一发的双星共用编号和中心线，颜色决定摆动方向。
  75      unsigned long long volley = 0;
  76      float centerY = 0, waveAge = 0;
  77      // 实际弹道和拖尾共用同一条曲线，返回碰撞盒顶边的世界坐标。
  78      float starY(float age) const {
  79          const float wave = std::sin(age * (6.2831853f / GeminiStarPeriod));
  80          return centerY + (accent ? -wave : wave) * GeminiStarAmplitude;
  83  // 特殊陷阱保持世界坐标；夹击类型关联现有地面尖刺，使上下两侧同步动作。
```


### L84–101

倒刺默认固定。夹击型用 linkedSpike 找下排组，用 extendedHeight 作完全展开目标，points 是越过它可记的分。Player 起始脚底是 522+28=550，速度为零且有两跳，jumpSerial 累计成功起跳，grounded 由实际支撑修正。

```cpp
  84  enum class TrapStyle { Ceiling, Crusher };
  85  struct OverheadTrap {
  86      Rect body;
  87      TrapStyle style = TrapStyle::Ceiling;
  88      std::size_t linkedSpike = 0;
  89      float extendedHeight = 120;
  90      // 普通倒刺独立奖励；上下夹击与关联的地面尖刺合并计分，配置为 0。
  91      int points = 100;
  93  // 玩家包含碰撞盒、速度和跳跃次数；落地后补满两次跳跃。
  94  struct Player {
  95      Rect body{60, 522, 24, 28};
  96      float vx = 0, vy = 0;
  97      int jumpsLeft = 2;
  98      // 只在实际起跳时递增，供表现层触发一次音效。
  99      unsigned jumpSerial = 0;
 100      bool grounded = false;
 101      // 参考 JubilWanna：离边容错、落地前缓存，以及起跳/落地的形变动画。
```


### L102–109

三个时间窗依次服务于离边补跳、预按、松键小跳。动画总时长与按路程推进的跑步相位分开，压扁与拉伸会衰减。弹簧冷却防重复触发。眩晕按秒，抵挡按次数，standingSky 用 −1 区分未搭乘和第零块。

```cpp
 102      float coyote = 0, jumpBuffer = 0, jumpCut = 0;
 103      float animTime = 0, runPhase = 0, squash = 0, stretch = 0, springCooldown = 0;
 104      float stun = 0;
 105      int stunShields = 0;
 106      int standingSky = -1;
 108  // 每关的展示信息：关名后缀、选关界面的一句话玩法、进入关卡后的底部提示。
 109  // 选关页与 HUD 都从这里取文案，避免关名和玩法说明在两个文件里各写一份而走样。
```


### L110–128

展示信息按关名、选关文案、关内提示、主题排列，难度另查。首领枚举选择行为。Level 最前面依次存平台、地刺、旗、门、出生点、两组分数和宽度，直接对照 World.cpp L191–198。删除元素时要同步平行分数表。

```cpp
 110  struct LevelInfo { const wchar_t* name; const wchar_t* tagline; const wchar_t* hint; int theme; };
 111  LevelInfo levelInfo(int chapter);
 112  // 难度档 1~5：由关卡序号推出，选关界面用它画出星级，也用来决定追加压力的多少。
 113  int levelDifficulty(int chapter);
 115  // 三个主线首领和第五关的隐藏挑战共用血量、受击和结算规则。
 116  enum class BossKind { Pudding, Cloud, Kraken, Popcorn };
 118  // 关卡使用世界坐标；分值数组与对应的尖刺/平台数组按索引匹配。
 119  struct Level {
 120      std::vector<Rect> platforms;
 121      std::vector<Rect> spikes;
 122      // 每关可以摆放多个存档旗帜；角色只保留走过的最后一处作为重生点。
 123      std::vector<Rect> checkpoints;
 124      Rect goal;
 125      float spawnX, spawnY;
 126      std::vector<int> spikeScores;
 127      std::vector<int> platformScores;
 128      float width = 2240;
```


### L129–143

上排、主题、名称和各类机关集中在关卡，方便重建。boss 决定有没有首领，body 和 kind 决定位置与行为，bossGate 决定门锁，banStorm 缩短特定攻击间隔，互不等价。

```cpp
 129  std::vector<OverheadTrap> overheadTraps;
 130  int theme = 0;
 131  std::wstring name = L"小试牛刀";
 132  std::vector<FragilePlatform> fragile;
 133  std::vector<Enemy> enemies;
 134  std::vector<Laser> lasers;
 135  std::vector<Saw> saws;
 136  bool boss = false;
 137  // BOSS 的站位按终点平台推导，三个 BOSS 关都守在关卡最后。
 138  Rect bossBody;
 139  BossKind bossKind = BossKind::Pudding;
 140  // 是否必须击败 BOSS 才能进入终点：第 5、10 关可以选择绕过，第 15 关必须击败。
 141  bool bossGate = false;
 142  // 终焉关专属：Claude 与 BOSS 一起守在关卡最后，持续甩出封禁图片。
 143  bool banStorm = false;
```


### L144–160

高路、弹簧、落刺、探索奖励、金币、炮和拳分别遍历。groundTrigger 放宽落刺的高度限制。tutorial 和 campaign 无需先有 Level 实例；limitPlatformHazards 则改当前对象。

```cpp
 144  std::vector<SkyPlatform> skyPlatforms;
 145  std::vector<Spring> springs;
 146  std::vector<FallingSpike> fallingSpikes;
 147  // 闯关模式的高路落刺只在高处触发；无尽模式没有高路平台，需要允许从平台正上方触发。
 148  bool fallingSpikeGroundTrigger = false;
 149  std::vector<Feather> feathers;
 150  std::vector<Coin> coins;
 151  std::vector<HorizontalCannon> cannons;
 152  std::vector<SpringFist> fists;
 153  // 创建第一关的基础路线：10 个平台、4 组地面尖刺、倒刺与夹击机关。
 154  static Level tutorial();
 155  // 闯关模式按编号创建十五关、循环五种主题；无尽模式在前方继续生成可跳跃的平台。
 156  static Level campaign(int index);
 157  // 地形生成完成后统一分配平台的两个机关名额；无尽段使用 -1。
 158  void limitPlatformHazards(int stage);
```


### L161–171

六个布尔值分别记坠落、激光致死、锯致死、Claude 致死、直接炸中 Claude 和 GPT 文字命中。最后一项即使盾抵挡也记，StarSystem.cpp 判第一星时要区分“死亡”和“接触”。

```cpp
 161  // 一次挑战的经历：普通重生保留，重开或换关时统一清空。
 162  struct ChallengeRecord {
 163      bool fellIntoPit = false;
 164      bool killedByLaser = false;
 165      bool killedBySaw = false;
 166      bool killedByClaude = false;
 167      bool blastedClaude = false;
 168      bool hitByGpt = false;
 171  // 规则层不直接调用 EasyX，便于在不创建窗口的情况下验证物理与通关。
```


### L172–192

先有教学关与玩家，再用默认上限一滴血和两秒眩晕配置世界。双星组号从 1 开始，零留给无组。伤害接口接受原因和默认一点伤害。死亡次数与体力单独计，旗帜激活位决定能否使用初值为零的索引。

```cpp
 172  class World {
 173  public:
 174      // 关卡必须先初始化，随后才能依据尖刺布局构建活动分组。
 175      Level level = Level::tutorial();
 176      Player player;
 177      // 血量系统由 World 自己维护（原 blood.cpp 已并入 World.cpp），与重生体力分别计算；玩家只有一滴血，任何伤害都会直接死亡。
 178      static constexpr int MaxHealth = 1;
 179      // GPT 的字符串弹幕只眩晕不扣血；眩晕时间 2026-11-04 从 10 秒缩短为 2 秒。
 180      static constexpr float GptStunSeconds = 2.0f;
 181      unsigned long long nextStarVolley = 1;
 182      int health = MaxHealth;
 183      float hurtCooldown = 0;
 184      void resetBlood();
 185      void updateBlood(float dt);
 186      void hurt(const wchar_t* reason, int damage = 1);
 187      int deaths = 0;
 188      static constexpr int InitialStamina = 10;
 189      int stamina = InitialStamina;
 190      bool checkpointActive = false;
 191      // 已激活存档点在 checkpoints 中的下标；重生与 HUD 都使用这一处。
 192      std::size_t checkpointIndex = 0;
```


### L193–208

通关、死亡、无敌独立判断。banPending 等写盘，returnToEleven 指定下次复活位置。死亡保留原因和粒子，积分单列。尖刺组在已有 level 后才能构造。elapsed 是模拟秒数，chapter 是关卡下标，endless 区分同一下标的两种玩法。

```cpp
 193  bool won = false;
 194  bool dead = false;
 195  // 测试用无敌：跳过伤害、死亡和封禁结算，但仍允许手动强制死亡。
 196  bool invincible = false;
 197  ChallengeRecord challenge;
 198  bool banPending = false;       // 等待写入昵称档案
 199  bool returnToEleven = false;   // 本次死亡只能回到第十一关起点
 200  void dieFromClaude();
 201  DeathBurst deathBurst;
 202  std::wstring deathReason;
 203  ScoreSystem scoring;
 204  SpikeActivity spikeActivity = SpikeActivity::tutorial(level.spikes);
 205  float elapsed = 0;
 206  int chapter = 0;
 207  bool endless = false;
 208  // 养成后的实际属性值：基础 10，每次投入增加 0.618；速度与跳跃分别独立成长。
```


### L209–222

两项属性用 10 作倍率基准。朝向初值向右，首领有 12 点生命。玩家冷却、首领累计时钟、攻击剩余分别推进。间隔最后 0.6 秒为预警，电柱以锁定横坐标为中心，宽 32，从 y=112 到首领脚底。双方弹丸共用一张表。

```cpp
 209  float speedStat = 10.0f;
 210  float jumpStat = 10.0f;
 211  // 将账户中的升级次数换算为实际属性；关卡加载、重生与加点后调用。
 212  void setGrowth(int speedUpgrades, int jumpUpgrades);
 213  int facing = 1, bossHealth = 12;
 214  float shootCooldown = 0, bossTimer = 0;
 215  float bossAttackTime = 0;  // 攻击姿态剩余秒数
 216  float lightningX = 0;      // 落雷预警后锁定位置，不再跟随玩家
 217  float bossInterval = 2.0f;  // 每轮结束再调速，保证预警不会被半血切换跳过
 218  bool bossCharging() const { return bossTimer >= bossInterval - 0.6f; }
 219  Rect lightningArea() const { return {lightningX - 16, 112, 32, level.bossBody.bottom() - 112}; }
 220  std::vector<Projectile> projectiles;
 222  // 构造时放置角色；每个固定步长推进一次物理与机关。
```


### L223–231

explicit 避免把普通整数意外当作世界。update 接收只读输入和秒数。canRespawn 要求已死且没有待写封禁，此外无尽、尚有体力或强制回十一至少一项成立；respawn 才执行状态变更。

```cpp
 223  explicit World(std::uint32_t seed = 0xC0FFEEu);
 224  void update(const Input& input, float dt);
 225  // 死亡结算只记录一次；重生扣费并保留存档点；重开清空本局、恢复体力。
 226  // 只有死亡且有体力时才执行付费重生；初始化和换关走独立复位入口。
 227  bool respawn();
 228  bool canRespawn() const { return dead && !banPending && (endless || stamina > 0 || returnToEleven); }
 229  // force=true 用于玩家主动结束挑战，无视无敌测试开关。
 230  // 手榴弹运行状态：位置/速度属于世界坐标，爆炸计时只用于表现层扩散光圈。
 231  // 半径按角色视觉身高约 54px 的 4/3 直径换算，约等于 36px。
```


### L232–239

爆炸半径 36 px 与飞行检测半径不同。单份位置和速度表示同一时刻只有一份飞行状态，爆炸中心和倒计时另存。药水操作要改账户。起飞、步进、引爆分列，外部可直接测试各阶段。

```cpp
 232  static constexpr float GrenadeRadius = 36.0f;
 233  bool grenadeActive = false;
 234  float grenadeX = 0, grenadeY = 0, grenadeVX = 0, grenadeVY = 0;
 235  float explosionTimer = 0, explosionX = 0, explosionY = 0;
 236  bool tryUsePotion(Account& wallet);
 237  void launchGrenade(float x, float y, float vx, float vy);
 238  void updateGrenade(float dt);
 239  void detonateGrenade(float x, float y);
```


### L240–260

force 可绕过无敌，restart 按当前模式重建，load 可显式指定模式和隐藏首领。延长道路、坍塌会改关卡，查询是否实体和镜头位置只读。随机引擎和玩家复位不公开，重生应先走资格检查。末尾两个 int 入口供命令行，void 测试由总入口捕获异常。

```cpp
 240      void die(const wchar_t* reason, bool force = false);
 241      void restart();
 242      void load(int index, bool endlessMode = false, bool hiddenBoss = false);
 243      void extendEndless();
 244      void collapsePlatform(FragilePlatform& piece);
 245      bool platformSolid(std::size_t index) const;
 246      // 镜头跟随角色但不会超出地图左右边界。
 247      float cameraX() const;
 248  private:
 249      // 复制世界时随机引擎也被复制，使路线搜索和故障复现稳定。
 250      std::mt19937 spikeRandom;
 251      void resetPlayer();
 253  // 测试入口返回 0 表示通过，非零表示发现问题。
 254  int runSelfTests();
 255  int runRouteTests();
 256  void runExtendedTests();
 257  void runAdventureTests();
 258  void runEconomyTests();
```


<a id="f6"></a>
## 6　src/World.cpp · 移动、碰撞、道具、生命与复活

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/World.cpp) · [回到目录](#contents) · [回到路线](#route)

[矩形相交](#c6l1) · [投掷与接触](#c6l19) · [失去支撑](#c6l106) · [爆炸结算](#c6l126) · [教学地图](#c6l192) · [复活资格](#c6l212) · [重置玩家](#c6l253) · [药水](#c6l268) · [死亡与重开](#c6l285) · [移动与碰撞](#c6l304) · [危险判定](#c6l360) · [计分与存档点](#c6l385) · [终点与生命](#c6l400)


<a id="c6l1"></a>
### L1–18

头文件把碰撞接入账户、支线、战斗和机关。L16 横向两式排除完全在左或右，纵向两式排除完全在上或下。边刚好相等就不重叠。例如脚底等于顶面时，L264 可判站立，L16 却不会判嵌入。

```cpp
   1  // 模块说明：规则层实现。update() 是整个游戏的“一步物理”，按固定 1/120 秒推进，顺序不可随意调换：
   2  // 水平移动 → 跳跃与重力 → 平台/脆弱平台碰撞 → 镜头 → 地面尖刺 → 倒挂与夹击 → 机关（激光/锯轮/炮台/敌人/子弹）
   3  // → 终点判定 → 计时与积分。所有死亡都走 hurt()/die()，保证结算与解谜机关状态一致。
   4  // 原 blood.cpp 的三段血量逻辑（resetBlood/updateBlood/hurt）已并入本文件末尾，blood.cpp 不再存在。
   5  // 规则层实现：建立关卡、更新物理、处理机关和死亡，再计算积分与进度。
   6  #include "World.h"
   7  #include "Account.h"
   8  #include "SpecialTraps.h"
   9  #include "Combat.h"
  10  #include "AdventureMechanics.h"
  11  #include <algorithm>
  13  namespace game {
  14  bool overlaps(const Rect& a, const Rect& b) {
  15      // 分别检查水平与垂直区间，两个方向都相交才发生重叠。
  16      return a.x < b.right() && a.right() > b.x && a.y < b.bottom() && a.bottom() > b.y;
```


<a id="c6l19"></a>
### L19–37

投掷只写激活位、中心和两轴初速，不在这里扣库存。每步即使已无飞行物也先减少爆炸显示时间。飞行时先把重力乘秒加入纵速，再用新纵速和原横速推进坐标，半径 5 供随后接触检测。

```cpp
  19  void World::launchGrenade(float x, float y, float vx, float vy) {
  20      // 从手心生成，按固定重力抛物线飞行；是否爆炸完全由 updateGrenade 的首次碰撞决定。
  21      grenadeActive = true;
  22      grenadeX = x;
  23      grenadeY = y;
  24      grenadeVX = vx;
  25      grenadeVY = vy;
  28  void World::updateGrenade(float dt) {
  29      // 爆炸光圈只影响表现，不参与规则判定。
  30      if (explosionTimer > 0) explosionTimer = std::max(0.0f, explosionTimer - dt);
  31      if (!grenadeActive) return;
  32      constexpr float Gravity = 1550.0f;
  33      constexpr float HitRadius = 5.0f;
  34      grenadeVY += Gravity * dt;
  35      grenadeX += grenadeVX * dt;
  36      grenadeY += grenadeVY * dt;
```


### L38–46

分两轴把圆心夹在矩形范围内得到最近点。圆心在内部时两差都为零，在斜角外则是到角的距离。平方和不大于半径平方就算命中，恰好相切也算，和 L16 的严格边界不同。

```cpp
  38  const auto hitRect = [](float cx, float cy, float r, const Rect& rect) {
  39      // 圆与矩形最近点距离，既用于小弹体接触，也用于爆炸范围。
  40      const float nx = std::clamp(cx, rect.x, rect.right());
  41      const float ny = std::clamp(cy, rect.y, rect.bottom());
  42      const float dx = cx - nx, dy = cy - ny;
  43      return dx * dx + dy * dy <= r * r;
  46  // 第一个碰到的敌人/地块即引爆；玩家本身不参与碰撞，避免刚出手就炸。
```


### L47–61

顺序检查活敌人、有正生命的在场首领、仍有实体的平台。平台需要下标查询断桥。每个分支用当前位置引爆并退出，防止一次飞行重复结算。

```cpp
  47  for (const auto& enemy : level.enemies)
  48      if (enemy.alive && hitRect(grenadeX, grenadeY, HitRadius, enemy.body)) {
  49          detonateGrenade(grenadeX, grenadeY);
  50          return;
  52  if (level.boss && bossHealth > 0 && hitRect(grenadeX, grenadeY, HitRadius, level.bossBody)) {
  53      detonateGrenade(grenadeX, grenadeY);
  54      return;
  56  for (std::size_t i = 0; i < level.platforms.size(); ++i)
  57      if (platformSolid(i) && hitRect(grenadeX, grenadeY, HitRadius, level.platforms[i])) {
  58          detonateGrenade(grenadeX, grenadeY);
  59          return;
  61  // 机关同样算“第一个目标”：弹体撞到任意机关就原地爆炸，不会穿过去。
```


### L62–97

上排、激光、锯、炮、拳、落刺、地刺依次查。每组第一行选列表，第二行用宽度过滤已清除对象再查圆矩形相交，接着引爆并结束本步。地刺本身是 Rect，其他项取 body。这里未查激光亮灭，也没有取地刺伸长外框。

```cpp
  62  for (const auto& trap : level.overheadTraps)
  63      if (trap.body.w > 0 && hitRect(grenadeX, grenadeY, HitRadius, trap.body)) {
  64          detonateGrenade(grenadeX, grenadeY);
  65          return;
  67  for (const auto& laser : level.lasers)
  68      if (laser.body.w > 0 && hitRect(grenadeX, grenadeY, HitRadius, laser.body)) {
  69          detonateGrenade(grenadeX, grenadeY);
  70          return;
  72  for (const auto& saw : level.saws)
  73      if (saw.body.w > 0 && hitRect(grenadeX, grenadeY, HitRadius, saw.body)) {
  74          detonateGrenade(grenadeX, grenadeY);
  75          return;
  77  for (const auto& cannon : level.cannons)
  78      if (cannon.body.w > 0 && hitRect(grenadeX, grenadeY, HitRadius, cannon.body)) {
  79          detonateGrenade(grenadeX, grenadeY);
  80          return;
  82  for (const auto& fist : level.fists)
  83      if (fist.body.w > 0 && hitRect(grenadeX, grenadeY, HitRadius, fist.body)) {
  84          detonateGrenade(grenadeX, grenadeY);
  85          return;
  87  for (const auto& spike : level.fallingSpikes)
  88      if (spike.body.w > 0 && hitRect(grenadeX, grenadeY, HitRadius, spike.body)) {
  89          detonateGrenade(grenadeX, grenadeY);
```

```cpp
  90          return;
  92  for (const auto& spike : level.spikes)
  93      if (spike.w > 0 && hitRect(grenadeX, grenadeY, HitRadius, spike)) {
  94          detonateGrenade(grenadeX, grenadeY);
  95          return;
  97  // 没有碰到任何目标：掉出地图后直接消失，不产生爆炸。
```


### L98–105

下方超过 80 或左右超出地图 120 像素只取消飞行。坍塌入口先拒绝重复执行，再置 collapsed，让下方寻找其他支撑时不会又把本平台算上。

```cpp
  98      if (grenadeY > ScreenHeight + 80 || grenadeX < -120 || grenadeX > level.width + 120)
  99          grenadeActive = false;
 102  // 踩塌与炸塌走同一入口，失去最后一块支撑的地面敌人随平台退场。
 103  void World::collapsePlatform(FragilePlatform& piece) {
 104      if (piece.collapsed) return;
 105      piece.collapsed = true;
```


<a id="c6l106"></a>
### L106–125

onTop 同时要求脚底距台面小于 0.1 px 且横向有重合。lostSupport 先排除本来不在此桥上的对象，再寻找别的实体台面。跨两块站立时只要另一块仍能托住就返回假。只对活着且确实失去支撑的敌人置死亡并按下标计分。

```cpp
 106  const auto lostSupport = [&](const Rect& body) {
 107      const auto onTop = [&](const Rect& tile) {
 108          return std::abs(body.bottom() - tile.y) < 0.1f &&
 109              body.right() > tile.x && body.x < tile.right();
 111      if (!onTop(level.platforms[piece.index])) return false;
 112      // 敌人横跨两块相接的平台时，另一块仍可承重。
 113      for (std::size_t i = 0; i < level.platforms.size(); ++i)
 114          if (onTop(level.platforms[i]) && platformSolid(i)) return false;
 115      return true;
 117  for (std::size_t i = 0; i < level.enemies.size(); ++i) {
 118      auto& enemy = level.enemies[i];
 119      if (enemy.alive && lostSupport(enemy.body)) {
 120          enemy.alive = false;
 121          scoring.defeatEnemy(i);
```


<a id="c6l126"></a>
### L126–145

退出飞行，给特效保留 0.45 秒和固定中心。这里再次按最近点求距离，调用时换成 36 px 爆炸半径。扫描所有存活敌人，只有直接落入范围且形象为 0 才记挑战，坍塌间接击败走 L121，不会记这项。

```cpp
 126  void World::detonateGrenade(float x, float y) {
 127      // 爆炸中心固定，先清敌人再处理地形：范围内普通地块变脆弱，已脆弱地块立即坍塌。
 128      grenadeActive = false;
 129      explosionTimer = 0.45f;
 130      explosionX = x;
 131      explosionY = y;
 132      const auto hitRect = [](float cx, float cy, float r, const Rect& rect) {
 133          const float nx = std::clamp(cx, rect.x, rect.right());
 134          const float ny = std::clamp(cy, rect.y, rect.bottom());
 135          const float dx = cx - nx, dy = cy - ny;
 136          return dx * dx + dy * dy <= r * r;
 138      for (std::size_t i = 0; i < level.enemies.size(); ++i) {
 139          auto& enemy = level.enemies[i];
 140          if (!enemy.alive || !hitRect(x, y, GrenadeRadius, enemy.body)) continue;
 141          // 只有爆炸直接击杀才算；炸断脚下平台不算。
 142          if (enemy.avatar == 0) challenge.blastedClaude = true;
 143          enemy.alive = false;
 144          scoring.defeatEnemy(i);
```


### L146–161

首领在范围内一次减四，最低为零，仅从正值到零时计击败。处理平台先保护首领关最后一块，再看爆炸是否触及。按平台下标查已有断桥，已有则立即坍塌，找不到只新增默认断桥，第一次受影响的普通平台还在。

```cpp
 146  if (level.boss && bossHealth > 0 && hitRect(x, y, GrenadeRadius, level.bossBody)) {
 147      // 手榴弹对 BOSS 造成 4 点伤害；BOSS 满血 12 点，正好需要三颗。
 148      bossHealth = std::max(0, bossHealth - 4);
 149      if (bossHealth == 0) scoring.defeatBoss();
 151  // 普通地块进入脆弱列表；原本就脆弱的直接坍塌。
 152  for (std::size_t i = 0; i < level.platforms.size(); ++i) {
 153      // BOSS 守在最后一块竞技场平台上，保留其支撑和终点门的落脚点。
 154      if (level.boss && i + 1 == level.platforms.size()) continue;
 155      if (!hitRect(x, y, GrenadeRadius, level.platforms[i])) continue;
 156      auto found = std::find_if(level.fragile.begin(), level.fragile.end(),
 157          [&](const FragilePlatform& piece) { return piece.index == i; });
 158      if (found != level.fragile.end()) collapsePlatform(*found);
 159      else level.fragile.push_back({i});
 161  // 障碍物用“移出地图 + 尺寸归零”清除，保持尖刺分组索引和其它机关的编号稳定。
```


### L162–181

逐对读取地刺、倒刺、激光、锯、炮和拳。范围内有效外框移到远处且宽高归零，保留下标使分数和联动引用仍指向原项。锯额外清振幅，落刺还清出生高度和阶段，否则下次归位可能回到原处。

```cpp
 162  for (auto& spike : level.spikes)
 163      if (spike.w > 0 && hitRect(x, y, GrenadeRadius, spike)) spike = {-10000, -10000, 0, 0};
 164  for (auto& trap : level.overheadTraps)
 165      if (trap.body.w > 0 && hitRect(x, y, GrenadeRadius, trap.body)) trap.body = {-10000, -10000, 0, 0};
 166  for (auto& laser : level.lasers)
 167      if (laser.body.w > 0 && hitRect(x, y, GrenadeRadius, laser.body)) laser.body = {-10000, -10000, 0, 0};
 168  for (auto& saw : level.saws)
 169      if (saw.body.w > 0 && hitRect(x, y, GrenadeRadius, saw.body)) { saw.body = {-10000, -10000, 0, 0}; saw.range = 0; }
 170  for (auto& cannon : level.cannons)
 171      if (cannon.body.w > 0 && hitRect(x, y, GrenadeRadius, cannon.body)) cannon.body = {-10000, -10000, 0, 0};
 172  for (auto& fist : level.fists)
 173      if (fist.body.w > 0 && hitRect(x, y, GrenadeRadius, fist.body)) fist.body = {-10000, -10000, 0, 0};
 174  for (auto& falling : level.fallingSpikes)
 175      if (falling.body.w > 0 && hitRect(x, y, GrenadeRadius, falling.body)) {
 176          falling.body = {-10000, -10000, 0, 0};
 177          falling.homeY = -10000;
 178          falling.phase = FallingPhase::Idle;
```


### L182–191

速度与跳跃都先把升级数限定在 0–15，再按每级 0.618 加到底数 10。一级属性为 10.618，L317 换成约 265.45 px/s。教学关按 World.h L119 起的字段位置构造，下面逐行列出坐标。

```cpp
 182  void World::setGrowth(int speedUpgrades, int jumpUpgrades) {
 183      // 升级次数限制在 0..15；属性值完全由公式推导，避免在多个界面保存派生状态。
 184      speedStat = 10.0f + 0.618f * static_cast<float>(std::clamp(speedUpgrades, 0, 15));
 185      jumpStat = 10.0f + 0.618f * static_cast<float>(std::clamp(jumpUpgrades, 0, 15));
 188  Level Level::tutorial() {
 189      // 坐标原点在左上角，Y 向下增加。依次配置平台、尖刺、存档点与终点，
 190      // 最后配置出生位置、对应分值及地图宽度；修改数组时保持分值索引对应。
 191      return {
```


<a id="c6l192"></a>
### L192–205

- **L192**　`{{0, 550, 275, 90}, {340, 490, 155, 24}, {540, 430, 150, 24},`　前三块平台从左至右升高，每组按 x、y、宽、高给出，第一块延伸至画布底边。
- **L193**　`{735, 365, 165, 24}, {945, 425, 170, 24}, {1160, 480, 180, 24},`　接三块平台，顶面从 365 降到 480，向右逐级下坡。
- **L194**　`{1390, 415, 180, 24}, {1620, 350, 180, 24}, {1850, 420, 160, 24}, {2055, 360, 185, 24}},`　最后四块先升、后降再升，末块右缘 2055+185=2240。
- **L195**　`{{180, 526, 24, 24}, {204, 526, 24, 24}, {625, 406, 24, 24}, {649, 406, 24, 24},`　在 y=526 和 406 各放两枚相邻的 24×24 地刺，底边贴平台。
- **L196**　`{1245, 456, 24, 24}, {1269, 456, 24, 24}, {1705, 326, 24, 24}, {1729, 326, 24, 24}},`　在 y=456 和 326 再放两组，前两枚的下标 4、5 供 L201–202 联动。
- **L197**　`{{555, 386, 24, 44}}, {2170, 308, 32, 52}, 60, 522,`　先放旗帜矩形，再放终点门，玩家从 (60,522) 出发。
- **L198**　`{100, 100, 100, 100, 100, 100, 100, 100}, {0, 150, 200, 250, 200, 250, 300, 300, 300, 350}, 2240,`　八枚刺各 100 分，十个平台按下标各有分值，末项给地图宽 2240 px。

> L199　 普通倒挂尖刺放在跨越路线高处；夹击上排和下方第 4、5 号尖刺联动。

- **L200**　`{{{1040, 150, 24, 48}, TrapStyle::Ceiling}, {{1064, 150, 24, 48}, TrapStyle::Ceiling},`　在 y=150 放两枚固定倒刺，尺寸均为 24×48。
- **L201**　`{{1088, 150, 24, 48}, TrapStyle::Ceiling}, {{1245, 230, 24, 24}, TrapStyle::Crusher, 4, 120, 0},`　补第三枚倒刺，再让 x=1245 的夹击刺跟随地刺 4 伸至高 120。
- **L202**　`{{1269, 230, 24, 24}, TrapStyle::Crusher, 5, 120, 0}}`　第二枚夹击刺与地刺 5 联动，横坐标错开一枚刺宽。

> L205　 创建世界后按出生点放置角色，并准备所有尖刺组。


### L206–211

构造时把种子交给地刺随机引擎，再放置玩家。镜头想让角色中心位于屏宽 45% 处，左端不小于零，右端不超过地图宽减屏宽。地图比屏幕窄时上限也归零。

```cpp
 206  World::World(std::uint32_t seed) : spikeRandom(seed) { resetPlayer(); }
 207  float World::cameraX() const {
 208      // 让角色位于画面约 45% 处，再裁剪镜头范围；窄地图不滚动。
 209      return std::clamp(player.body.x + player.body.w / 2 - ScreenWidth * 0.45f,
 210          0.0f, std::max(0.0f, level.width - ScreenWidth));
```


<a id="c6l212"></a>
### L212–225

资格不足立即失败。回十一的特殊路径若当前不在下标 10，就重载该关；已在该关则撤销旗、清索引与回退标志，原地走复位。这里提前返回，不经过通常扣费。

```cpp
 212  bool World::respawn() {
 213      // 扣费与复位作为一次操作：连点、活着时调用或体力耗尽都不会多扣分。
 214      if (!canRespawn()) return false;
 215      if (returnToEleven) {
 216          // 从后面关卡回来是新挑战；在第十一关被击杀则保留本局失败记录。
 217          if (chapter != 10) load(10);
 218          else {
 219              checkpointActive = false;
 220              checkpointIndex = 0;
 221              returnToEleven = false;
 222              resetPlayer();
 224          return true;
```


### L226–240

闯关消耗一份体力并扣重生分，无尽把地图金币与计分器的金币记录同步恢复。两者最后都复位玩家。复位先清炮台、拳头和首领时钟，冲刺首领回门右 40，清弹丸、回满首领生命、清射击冷却并面朝右。

```cpp
 226      if (!endless) { --stamina; scoring.spendRespawn(); }
 227      else { for (auto& coin : level.coins) coin.collected = false; scoring.resetCoins(); }
 228      resetPlayer();
 229      return true;
 231  void World::resetPlayer() {
 232      // 重生恢复战斗机关，积分记录仍保留，避免靠反复重生刷分。
 233      for (auto& cannon : level.cannons) cannon.timer = 0;
 234      for (auto& fist : level.fists) fist.timer = 0;
 235      bossInterval = 2.0f;
 236      bossAttackTime = 0;
 237      lightningX = 0;
 238      if (level.bossKind == BossKind::Popcorn) level.bossBody.x = level.goal.x + 40;
 239      projectiles.clear(); bossHealth = 12; bossTimer = 0; shootCooldown = 0; facing = 1;
 240      // 重生/重开时清掉空中的手榴弹与爆炸光圈，避免上一局的弹体跨局面生效。
```


### L241–252

飞行与爆炸失效，所有断桥恢复未踩并重新获得 0.65 秒，敌人返回巡逻左界并复活，保留 avatar。随后整组重抽地刺、复位支线、回血并清死亡表现。这里没有重新建关或清空已经领取的奖励。

```cpp
 241  grenadeActive = false;
 242  explosionTimer = 0;
 243  for (auto& f : level.fragile) { f.timer = 0.65f; f.touched = false; f.collapsed = false; }
 244  for (auto& e : level.enemies) { e.body.x = e.left; e.alive = true; e.direction = 1; e.attackTimer = e.axeFlash = 0; }
 245  // 第一步：复位机关与死亡标记，保留本局累计积分和存档点。
 246  spikeActivity.reset(level.spikes, spikeRandom);
 247  resetAdventure(*this);
 248  resetBlood();
 249  dead = false;
 250  deathBurst.clear();
 251  deathReason.clear();
 252  // 第二步：重置速度和跳跃次数，在出生点或已激活的存档点放置角色。
```


<a id="c6l253"></a>
### L253–267

用新 Player 丢弃速度和跳跃窗口。只有旗已激活且索引有效才取旗底减身高，否则用关卡出生坐标。逐台比较脚底是否恰好贴面且水平交叠，允许出生第一步就按地面起跳。

```cpp
 253  player = Player{};
 254  if (checkpointActive && checkpointIndex < level.checkpoints.size()) {
 255      const Rect& start = level.checkpoints[checkpointIndex];
 256      player.body.x = start.x;
 257      player.body.y = start.bottom() - player.body.h;
 258  } else {
 259      player.body.x = level.spawnX;
 260      player.body.y = level.spawnY;
 262  // 第三步：检查脚下是否有平台，避免重生被错误识别成一次新落地得分。
 263  for (const auto& platform : level.platforms) {
 264      if (player.body.bottom() == platform.y && player.body.right() > platform.x && player.body.x < platform.right())
 265          player.grounded = true;
```


<a id="c6l268"></a>
### L268–275

或运算从左向右短路，已死、已赢、正眩晕、已有盾任一成立就不会调用账户。最后的扣药也可能失败。只有成功时设置三次抵挡，不能用来立即解除已有眩晕。

```cpp
 268  bool World::tryUsePotion(Account& wallet) {
 269      // 每次按键最多喝一瓶，正在眩晕或药效尚存时均不扣库存。
 270      if (dead || won || player.stun > 0 || player.stunShields > 0 || !wallet.usePotion()) return false;
 271      player.stunShields = 3;
 272      return true;
 275  // 接触 Claude 与封禁图片共用结算，踩头、无敌和无尽模式不触发闯关回退。
```


### L276–284

Claude 的入口先查死亡、通关和无敌。无尽只用专属提示结束生命，直接返回。闯关另写挑战、强制回十一、等待保存三项，Game.cpp L609 接手最后一项。

```cpp
 276  void World::dieFromClaude() {
 277      if (dead || won || invincible) return;
 278      die(endless ? L"你被 Claude 击中了，闯关进度不受影响" : L"Claude 封禁：退回第 11 关，历史纪录保留");
 279      if (endless) return;
 280      challenge.killedByClaude = true;
 281      returnToEleven = true;
 282      banPending = true;
```


<a id="c6l285"></a>
### L285–301

重复死亡和胜利后都不能再次结算。force 只绕过无敌。血量和盾清零，置死亡，粒子取角色中心并把高度夹在画面内，所以掉坑仍能看到。记录原因、次数和死亡分。重开时考虑强制章节，并保留无尽与隐藏首领选择。

```cpp
 285  void World::die(const wchar_t* reason, bool force) {
 286      // 已死亡或已通关不重复处理；测试无敌只屏蔽非强制死亡。
 287      if (dead || won || (invincible && !force)) return;
 288      health = 0;
 289      player.stunShields = 0;
 290      dead = true;
 291      // 深渊死亡将喷溅位置限制在画面底部，让反馈仍可见。
 292      deathBurst.emit(player.body.x + player.body.w / 2,
 293          std::clamp(player.body.y + player.body.h / 2, 8.0f, ScreenHeight - 16.0f));
 294      deathReason = reason;
 295      ++deaths;
 296      scoring.settleDeath();
 298  void World::restart() {
 299      // 根据当前模式重新构建关卡，无尽模式也会清除已生成的旧路段。
 300      load(returnToEleven ? 10 : chapter, endless, level.bossKind == BossKind::Popcorn);
```


### L302–303

输入是只读引用，dt 是一次模拟步的秒数。以下各行按实际执行顺序展开，任何提前返回都会越过后面的得分、拾取和终点检查。

```cpp
 302  void World::update(const Input& requestedInput, float dt) {
 303      // 第一步：结算后冻结世界；正常更新时保存上一步状态用于判断新得分。
```


<a id="c6l304"></a>
### L304–359

- **L304**　`if (won || dead) return;`　胜利或死亡都冻结规则，表现层还可单独推进粒子。

> L305　 眩晕仅屏蔽操作，重力和机关仍推进；暂停时不会倒计时。

- **L306**　`Input input = requestedInput;`　按值复制请求，使眩晕不污染调用者的按键记录。
- **L307**　`if (player.stun > 0) { input = Input{}; player.jumpBuffer = 0; }`　用默认输入并清掉预按，防止解晕后补跳。
- **L308**　`player.stun = std::max(0.0f, player.stun - dt);`　按秒减少眩晕，归零后不再变负。
- **L309**　`updateBlood(dt);`　交给 L405 推进受伤保护时间。
- **L310**　`extendEndless();`　检查是否需要追加道路，定义在 LevelDesign.cpp L1409。
- **L311**　`const Player before = player;`　保存移动前的玩家副本，战斗和计分要比较前后状态。
- **L312**　`elapsed += dt;`　累加模拟秒数，周期机关使用同一时钟。
- **L313**　`advanceAdventure(*this, dt);`　传当前世界引用，让移动平台先更新，见 AdventureMechanics.cpp L52。

> L314　 第二步：把方向输入转换成水平速度；只有剩余跳跃次数时才响应跳跃。


> L315　 基础速度 250 px/s 对应 10 点属性；养成后按同一比例线性放大。

- **L316**　`constexpr float Gravity = 1550;`　向下加速度 1550 px/s²。
- **L317**　`const float speed = 250.0f * (speedStat / 10.0f);`　速度属性 10 对应 250 px/s，浮点除法保留比例。
- **L318**　`player.vx = (static_cast<int>(input.right) - static_cast<int>(input.left)) * speed;`　右减左得到 1、0 或 −1，同时按抵消。
- **L319**　`updateJumpFeel(player, input, dt, jumpStat / 10.0f);`　把弹跳属性转倍率，调用 AdventureMechanics.cpp L68。

> L320　 第三步：累积重力并限制下落速度，控制每个固定步长的移动距离。

- **L321**　`player.vy = std::min(player.vy + Gravity * dt, 800.0f);`　先加速度乘秒，再把向下速度封顶为 800 px/s。

> L322　 S 在空中转为快速下落；不穿透地面，W 与 S 同时按下时优先起跳。

- **L323**　`if (input.fastFall && !player.grounded && !input.jump) player.vy = std::max(player.vy, 600.0f);`　空中没有新跳事件才快落，原本更快则保持。

> L325　 第四步：先水平移动并推出相交平台，再限制在地图范围内。

- **L326**　`player.body.x += player.vx * dt;`　水平速度乘秒换成位移，再做横向消嵌。
- **L327**　`for (std::size_t i = 0; i < level.platforms.size(); ++i) {`　遍历平台下标，供实体性判断和取矩形共用。
- **L328**　`const auto& tile = level.platforms[i];`　只读借用碰撞框，本轮不改地形。
- **L329**　`if (!platformSolid(i)) continue;`　跳过已失去实体的平台，见 LevelDesign.cpp L1478。
- **L330**　`if (!overlaps(player.body, tile)) continue;`　仅边缘相贴不进入推出逻辑。
- **L331**　`if (player.vx > 0) player.body.x = tile.x - player.body.w;`　右行撞墙，使玩家右缘等于平台左缘。
- **L332**　`else if (player.vx < 0) player.body.x = tile.right();`　左行撞墙，使玩家左缘等于平台右缘。
- **L333**　`player.vx = 0;`　撞停本步横速，下步会重新读方向。
- **L335**　`player.body.x = std::clamp(player.body.x, 0.0f, std::max(0.0f, level.width - player.body.w));`　左端不低于零，右端减去人宽，内层 max 保证合法区间。

> L336　 第五步：处理垂直移动。落地时补充跳跃次数，撞到平台底面时停止上升。

- **L337**　`const float previousBottom = player.body.bottom();`　记住移动前脚底，L354 需要判断从哪边穿过。
- **L338**　`const float landingSpeed = player.vy;`　记录碰撞前速度，L351 清零后仍可判断重落地。
- **L339**　`player.body.y += player.vy * dt;`　竖直速度乘秒更新顶点，负值上升。
- **L340**　`player.grounded = false;`　撤销上一步接地，走出边缘后不会悬空。
- **L341**　`player.standingSky = -1;`　用 −1 表示尚未找到脚下高路。
- **L342**　`for (std::size_t i = 0; i < level.platforms.size(); ++i) {`　再次按索引遍历，此时只有纵向需要校正。
- **L343**　`const auto& tile = level.platforms[i];`　读取当前平台上下边界。
- **L344**　`if (!platformSolid(i)) continue;`　坍塌平台也不能托住脚。
- **L345**　`if (!overlaps(player.body, tile)) continue;`　只有面积重叠才分辨落地还是撞头。
- **L346**　`if (player.vy > 0) {`　正速度表示下落，决定从顶部推出。
- **L347**　`player.body.y = tile.y - player.body.h;`　顶面减角色身高，让脚底贴平。
- **L348**　`player.grounded = true;`　标记落地，供 L355 和下一步起跳读取。
- **L349**　`player.jumpsLeft = 2;`　恢复地面跳与空中跳的总次数。
- **L350**　`} else if (player.vy < 0) player.body.y = tile.bottom();`　负速度撞头，把头顶放到平台底边，不补跳。
- **L351**　`player.vy = 0;`　无论落地还是撞头都消掉纵速。

> L353　 单向高路与移动平台只阻挡向下落地，随后统一恢复跳跃次数和落地动画。

- **L354**　`landOnSky(*this, previousBottom);`　用 L337 的旧脚底补查单向平台。
- **L355**　`if (player.grounded) {`　实体和单向平台共用落地反馈。
- **L356**　`player.jumpCut = 0;`　落地取消松键截速窗口。
- **L357**　`if (!before.grounded && landingSpeed > 250) player.squash = 1;`　仅刚从空中落下且超过 250 px/s 才压扁，站立时不反复触发。

<a id="c6l360"></a>
### L360–373

里程先用当前位置减出生点。爆炸可清掉后续要检查的危险物。先推进整组尖刺，再取同一时刻的外框；左右各缩 5、顶端缩 6、底边不动。依据是否多伸出一像素选原因。即便 hurt 被无敌挡住，这个 return 也会跳过余下步骤。

```cpp
 360  scoring.advanceDistance(player.body.x - level.spawnX);
 361  // 手榴弹在危险判定前推进，爆炸可以先清掉范围内的尖刺/敌人，再让玩家继续。
 362  updateGrenade(dt);
 363  // 第六步：先更新整组尖刺的动态尺寸，再用相同外框检查危险碰撞。
 364  spikeActivity.update(player.body, level.spikes, dt);
 365  for (std::size_t i = 0; i < level.spikes.size(); ++i) {
 366      const auto spike = spikeActivity.bounds(i, level.spikes[i]);
 367      // 碰撞矩形略小于绘制三角形外框，减少边缘接触造成的误伤。
 368      const Rect hit{spike.x + 5, spike.y + 6, spike.w - 10, spike.h - 6};
 369      if (overlaps(player.body, hit)) {
 370          hurt(spike.h > level.spikes[i].h + 1 ? L"你被突然伸长的尖刺刺中了" : L"你撞上了尖刺");
 371          return;
```


### L374–384

上排函数返回真表示已死，战斗和支线却是返回假时退出，极易看反。跌落按角色顶部超出屏底 80 px 判定，无敌就复位，普通情况先记挑战失败再死亡。这一步还未发放金币。

```cpp
 374  // 第七步：检查倒挂尖刺和上下夹击；上排尺寸跟随同一组进度，死亡当步不加分。
 375  for (const auto& trap : level.overheadTraps) if (hitOverheadTrap(trap, *this)) return;
 376  if (!updateCombat(*this, input, before, dt)) return;
 377  if (!finishAdventure(*this, dt)) return;
 378  // 第八步：越出底部也算死亡；无敌时原地拉回最近存档点，不扣体力也不计死亡。
 379  if (player.body.y > ScreenHeight + 80) {
 380      if (invincible) { resetPlayer(); return; }
 381      challenge.fellIntoPit = true;
 382      die(L"你坠入了深渊");
 383      return;
```


<a id="c6l385"></a>
### L385–399

存活后才用新旧玩家状态结算越障。每枚币用可写引用，未取且相交才置位并通知计分器。遍历旗帜时跳过未碰到的旗，首次命中短路绕开旧索引；以后比较真实横坐标，回头不会把复活点改到更早位置。

```cpp
 385  // 第九步：存活时更新得分，再激活存档点或触发终点。
 386  scoring.update(before, player, level);
 387  // 只有存活时接触金币才发分，死亡当步不领取；已吃金币不会因重生再出现。
 388  for (std::size_t i = 0; i < level.coins.size(); ++i) {
 389      auto& coin = level.coins[i];
 390      if (!coin.collected && overlaps(player.body, coin.body)) { coin.collected = true; scoring.collectCoin(i); }
 392  for (std::size_t i = 0; i < level.checkpoints.size(); ++i) {
 393      if (!overlaps(player.body, level.checkpoints[i])) continue;
 394      // 只向更靠后的旗帜推进，回头触碰旧旗帜不会覆盖已经取得的进度。
 395      if (!checkpointActive || level.checkpoints[i].x > level.checkpoints[checkpointIndex].x) {
 396          checkpointIndex = i;
 397          checkpointActive = true;
```


<a id="c6l400"></a>
### L400–405

到门还要求非无尽。括号内任一成立就放行，即无首领、门不受首领约束、或生命已耗尽。resetBlood 同时清保护时间，updateBlood 每步扣秒并托底为零。

```cpp
 400      // 终点判定：第 5、10 关的 BOSS 可以绕过，第 15 关必须击败 BOSS 才开门。
 401      if (!endless && overlaps(player.body, level.goal) && (!level.boss || !level.bossGate || bossHealth <= 0)) won = true;
 403  // 血量系统（原 blood.cpp 的三段逻辑并入本文件）：初始一滴血，受伤后 1 秒无敌，血量归零立即死亡。
 404  void World::resetBlood() { health = MaxHealth; hurtCooldown = 0; }
 405  void World::updateBlood(float dt) { hurtCooldown = std::max(0.0f, hurtCooldown - dt); }
```


### L406–414

已无敌、死、胜或保护期未结束就拒绝伤害。内层 max 防止负伤害加血，外层防止血量变负。即便传零也会设置一秒冷却；默认生命只有一，通常一点伤害就会转入 die。

```cpp
 406  void World::hurt(const wchar_t* reason, int damage) {
 407      // 同一次接触和同时命中的机关在无敌期内不会连续扣血；测试无敌则完全免伤。
 408      if (invincible || dead || won || hurtCooldown > 0) return;
 409      health = std::max(0, health - std::max(0, damage));
 410      hurtCooldown = 1.0f;
 411      if (health == 0) die(reason);
```


<a id="f7"></a>
## 7　src/AdventureMechanics.h · 高路和跳跃的调用接口

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/AdventureMechanics.h) · [回到路线](#route)


### L1–16

由 World.h 提供全部类型。建关传 Level 引用，重生传 World 以便读取当前时钟。advance 在输入前移动乘客，updateJumpFeel 只改 Player，省略倍率时按基础能力。landOnSky 必须传移动前脚底。finish 返回能否继续本步，skyActive 给碰撞与显示共用。

```cpp
   1  // 冒险扩展：参考 JubilWanna 的跳跃容错、移动平台、弹簧、落刺和星羽设计。
   2  // 上游来源与 MIT 许可见 THIRD_PARTY_NOTICES.md，规则层保持不依赖 EasyX。
   3  #pragma once
   4  #include "World.h"
   5  namespace game {
   6  // 加载时建立支线；重生只复位机关，不清除已经收集的星羽。
   7  void buildAdventureRoute(Level& level);
   8  void resetAdventure(World& world);
   9  // 先移动平台并带动乘客，再应用输入；物理后处理单向落地、弹簧和危险。
  10  void advanceAdventure(World& world, float dt);
  11  // jumpScale 默认 1.0；养成系统用基础 10 点属性换算出的倍率放大普通起跳。
  12  void updateJumpFeel(Player& player, const Input& input, float dt, float jumpScale = 1.0f);
  13  void landOnSky(World& world, float previousBottom);
  14  bool finishAdventure(World& world, float dt);
  15  bool skyActive(const SkyPlatform& platform, float elapsed);
```


<a id="f8"></a>
## 8　src/AdventureMechanics.cpp · 跳跃宽限、单向平台、弹簧与落刺

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/AdventureMechanics.cpp) · [回到目录](#contents) · [回到路线](#route)

[支线复位](#c8l42) · [起跳与松键](#c8l68) · [单向台面](#c8l89) · [弹簧](#c8l100) · [落刺](#c8l111)


### L1–21

非定时台直接有效，定时台按周期余数在前 75% 可站。四块高路都写初始矩形和原点，第一块上放弹簧，末块上方放奖励，后二者都用独立矩形判定。

```cpp
   1  // 模块说明：星羽支线与手感扩展。移动平台、弹簧、落刺、星羽以及土狼时间/跳跃缓冲都在这。
   2  // 落刺状态机：Idle（等待玩家靠近）→ Warning（0.45 秒预警）→ Falling（重力下落）→ Resting（1.1 秒）→ 复位。
   3  // 冒险机关与手感适配：沿用本项目的 120 Hz 物理、WASD、死亡结算和五关主题。
   4  #include "AdventureMechanics.h"
   5  #include <algorithm>
   6  #include <cmath>
   8  namespace game {
   9  bool skyActive(const SkyPlatform& p, float elapsed) {
  10      // 定时平台前三秒实体、后一秒消失；绘制也使用同一判断。
  11      return !p.timed || std::fmod(elapsed, p.period) < p.period * 0.75f;
  13  void buildAdventureRoute(Level& level) {
  14      // 第一步：出生地上方有一条可主动探索的高路，主线和存档点仍可正常到达。
  15      const int theme = level.theme;
  16      level.skyPlatforms = {{{40, 380, 100, 16}, 40, 380},
  17          {{210, 260, 85, 16}, 210, 260}, {{355, 240, 85, 16}, 355, 240},
  18          {{490, 225, 90, 16}, 490, 225}};
  19      level.springs = {{{85, 372, 28, 8}}};
  20      level.feathers = {{{530, 185, 18, 26}}};
  21      // 第二步：每一关高路的几何和机制独立配置，奖励终点可跳回原有主线。
```


### L22–30

主题 1 让第二块三秒横移往返 45，第三块抬到 215，末块降到 245，奖励跟到 205。改高度时同时写 homeY，否则下次更新就会还原。主题 2 降低第二块，第三块定时，x=390 放落刺。

```cpp
  22  if (theme == 1) {
  23      level.skyPlatforms[1].travelX = 45; level.skyPlatforms[1].period = 3;
  24      level.skyPlatforms[2].body.y = level.skyPlatforms[2].homeY = 215;
  25      level.skyPlatforms[3].body.y = level.skyPlatforms[3].homeY = 245;
  26      level.feathers[0].body.y = 205;
  27  } else if (theme == 2) {
  28      level.skyPlatforms[1].body.y = level.skyPlatforms[1].homeY = 285;
  29      level.skyPlatforms[2].timed = true;
  30      level.fallingSpikes = {{{390, 135, 24, 32}, 135}};
```


### L31–41

主题 3 的第二、四块分别上移 50 和下移 25，第三块定时。主题 4 让第二块向右 40、第三块向上 30，在 x=365 准备落刺。LevelDesign.cpp L1308 还会按关卡清理候选落刺。

```cpp
  31  } else if (theme == 3) {
  32      level.skyPlatforms[1].travelY = -50;
  33      level.skyPlatforms[2].timed = true;
  34      level.skyPlatforms[3].travelY = 25;
  35  } else if (theme == 4) {
  36      level.skyPlatforms[1].travelX = 40;
  37      level.skyPlatforms[2].travelY = -30;
  38      // 落刺放在平台左沿，右半边保留安全落脚点，允许观察预警后继续起跳。
  39      level.fallingSpikes = {{{365, 135, 24, 32}, 135}};
```


<a id="c8l42"></a>
### L42–51

复活按当前 elapsed 求余弦相位，起始为零、半周期为一、整周期回零。原点加有符号行程乘相位得到位置。清 dx/dy 避免复活时补偿整段路程。弹簧消光，落刺回原高度且停止，已取奖励不在复位列表。

```cpp
  42  void resetAdventure(World& w) {
  43      // 移动平台从当前位置对应的时间相位复原；站立引用随玩家一起清除。
  44      for (auto& p : w.level.skyPlatforms) {
  45          const float phase = 0.5f - 0.5f * std::cos(w.elapsed * 6.2831853f / p.period);
  46          p.body.x = p.homeX + p.travelX * phase; p.body.y = p.homeY + p.travelY * phase;
  47          p.dx = p.dy = 0;
  49      for (auto& s : w.level.springs) s.flash = 0;
  50      for (auto& f : w.level.fallingSpikes) { f.body.y = f.homeY; f.speed = f.timer = 0; f.phase = FallingPhase::Idle; }
```


### L52–67

正常步进用同一公式，但覆盖旧坐标前要保存差值。先排除 −1 再转无符号查界，避免把负数当大下标。有效时乘客随平台移动同样距离，消失则撤销接地和搭乘。每块弹簧的亮光倒数到零为止。

```cpp
  52  void advanceAdventure(World& w, float dt) {
  53      // 第一步：平滑往返，记录真实位移；角色站在活动平台时随平台移动。
  54      for (auto& p : w.level.skyPlatforms) {
  55          const float phase = 0.5f - 0.5f * std::cos(w.elapsed * 6.2831853f / p.period);
  56          const float x = p.homeX + p.travelX * phase, y = p.homeY + p.travelY * phase;
  57          p.dx = x - p.body.x; p.dy = y - p.body.y; p.body.x = x; p.body.y = y;
  59      const int index = w.player.standingSky;
  60      if (index >= 0 && static_cast<std::size_t>(index) < w.level.skyPlatforms.size()) {
  61          const auto& p = w.level.skyPlatforms[index];
  62          if (skyActive(p, w.elapsed)) { w.player.body.x += p.dx; w.player.body.y += p.dy; }
  63          else { w.player.grounded = false; w.player.standingSky = -1; }
  65      // 第二步：视觉反馈计时使用模拟时间，暂停和死亡时不会继续闪动。
  66      for (auto& s : w.level.springs) s.flash = std::max(0.0f, s.flash - dt);
```


<a id="c8l68"></a>
### L68–88

- **L68**　`void updateJumpFeel(Player& p, const Input& input, float dt, float jumpScale) {`　定义 updateJumpFeel，根据输入和剩余机会计算起跳速度

> L69　 第一步：参考上游的 0.1 秒土狼时间和 0.12 秒跳跃缓冲，按本项目高度适配。

- **L70**　`p.animTime += dt; p.runPhase += std::abs(p.vx) * dt * 0.055f;`　动画时钟按秒增长，跑步相位按路程增长，向左走也累加。
- **L71**　`p.squash = std::max(0.0f, p.squash - dt * 5);`　压扁强度每秒消退 5，零为下限。
- **L72**　`p.stretch = std::max(0.0f, p.stretch - dt * 5.5f);`　拉伸比压扁恢复略快，系数为每秒 5.5。
- **L73**　`p.springCooldown = std::max(0.0f, p.springCooldown - dt);`　扣减弹簧再触发等待时间。
- **L74**　`p.jumpBuffer = input.jump ? 0.12f : std::max(0.0f, p.jumpBuffer - dt);`　按下重置 120 毫秒，否则逐步过期。
- **L75**　`p.coyote = p.grounded ? 0.1f : std::max(0.0f, p.coyote - dt);`　接地刷新 100 毫秒，离边后仍短暂允许地面跳。
- **L76**　`if (!p.grounded && p.coyote <= 0 && p.jumpsLeft == 2) p.jumpsLeft = 1;`　走下平台又错过宽限时，收回没用掉的地面跳。

> L77　 第二步：优先地面/离边起跳，其次二段跳；没有剩余次数时保留缓冲等待落地。

- **L78**　`if (p.jumpBuffer > 0 && (p.grounded || p.coyote > 0 || p.jumpsLeft > 0)) {`　有按键缓存且至少一种起跳资格有效才执行。
- **L79**　`if (p.grounded || p.coyote > 0) p.jumpsLeft = 1; else --p.jumpsLeft;`　地面或宽限起跳后留一次，纯空中起跳直接扣一次。
- **L80**　`++p.jumpSerial;`　真实起跳才递增，Game.cpp L601 用它播音。

> L81　 跳跃初速随弹跳属性线性增长；弹簧仍保持固定初速，避免养成破坏机关节奏。

- **L82**　`p.vy = -540.0f * std::max(0.5f, jumpScale); p.grounded = false; p.standingSky = -1;`　负号朝上，倍率最低一半，同时脱离地面和高路。
- **L83**　`p.coyote = p.jumpBuffer = 0; p.jumpCut = 0.13f; p.stretch = 1;`　消费两种宽限，开启 130 毫秒松键窗口和起跳拉伸。

> L85　 第三步：松开 W 只截断一次上升，短按小跳；弹簧没有此截断窗口。

- **L86**　`if (!input.jumpHeld && p.jumpCut > 0 && p.vy < 0) { p.vy *= 0.45f; p.jumpCut = 0; }`　窗口内松手且仍上升时只保留 45% 速度，立即清窗防止连乘。
- **L87**　`p.jumpCut = std::max(0.0f, p.jumpCut - dt);`　未触发也会自然过期，长按后松手不会无限截速。

<a id="c8l89"></a>
### L89–99

上升直接穿过。依次排除消失平台、旧脚底已低于台面半像素以上、本步仍没落到台面、横向分离。符合就把脚放在台面、消竖速、恢复两跳并存平台编号。改正后的脚底继续参与循环，较低的台面不再满足。

```cpp
  89  void landOnSky(World& w, float previousBottom) {
  90      // 仅从上方下落时落在单向平台；从下方起跳不撞头，多个候选取最上层。
  91      if (w.player.vy < 0) return;
  92      for (std::size_t i = 0; i < w.level.skyPlatforms.size(); ++i) {
  93          const auto& p = w.level.skyPlatforms[i];
  94          if (!skyActive(p, w.elapsed) || previousBottom > p.body.y + 0.5f ||
  95              w.player.body.bottom() < p.body.y || w.player.body.x >= p.body.right() || w.player.body.right() <= p.body.x) continue;
  96          w.player.body.y = p.body.y - w.player.body.h; w.player.vy = 0;
  97          w.player.grounded = true; w.player.jumpsLeft = 2; w.player.standingSky = static_cast<int>(i);
```


<a id="c8l100"></a>
### L100–110

弹簧检查接地、冷却、两侧水平交叠、脚底与弹簧底边差小于一像素。弹起给 −820 px/s，脱离高路并留一跳。清离边和松键窗口，使弹射不被短按截速；冷却与发光都给 0.3 秒。

```cpp
 100  bool finishAdventure(World& w, float dt) {
 101      // 第一步：弹簧必须从顶面接触，弹起时补充一次空中跳跃并设置防连触冷却。
 102      for (auto& s : w.level.springs) {
 103          if (w.player.grounded && w.player.springCooldown <= 0 && w.player.body.right() > s.body.x &&
 104              w.player.body.x < s.body.right() && std::abs(w.player.body.bottom() - s.body.bottom()) < 1) {
 105              w.player.vy = -820; w.player.grounded = false; w.player.jumpsLeft = 1;
 106              w.player.standingSky = -1; w.player.coyote = w.player.jumpCut = 0;
 107              w.player.springCooldown = 0.3f; w.player.stretch = 1; s.flash = 0.3f;
 110      // 第二步：落刺先预警 0.45 秒，再下落，碰平台停留后复位，不穿越多层地形。
```


<a id="c8l111"></a>
### L111–122

闲置落刺需要水平中心差小于 48 且玩家在其下方。通常还需角色 y 小于 300，关卡开关可放开这一条。触发后先预警 0.45 秒，时间到切换下落并赋初速 160，下一次进入下落分支才移位。

```cpp
 111  for (auto& f : w.level.fallingSpikes) {
 112      if (f.phase == FallingPhase::Idle) {
 113          // 水平靠近且站在落刺下方才触发；闯关模式只在高路触发，无尽模式允许在平台正上方触发。
 114          const bool nearby = std::abs(w.player.body.x + 12 - f.body.x - 12) < 48;
 115          const bool below = w.player.body.y > f.body.bottom();
 116          const bool highRoad = w.player.body.y < 300;
 117          if (nearby && below && (highRoad || w.level.fallingSpikeGroundTrigger)) {
 118              f.phase = FallingPhase::Warning; f.timer = 0.45f;
 120      } else if (f.phase == FallingPhase::Warning) {
 121          f.timer -= dt;
 122          if (f.timer <= 0) { f.phase = FallingPhase::Falling; f.speed = 160; }
```


### L123–133

下落先记旧底边，用 1600 px/s² 加速至最多 900。水平重合且旧、新底边跨越台面时贴到台面上方并静止 1.1 秒。实体平台与激活高路都能接住；掉出画面则只等半秒。

```cpp
 123  } else if (f.phase == FallingPhase::Falling) {
 124      const float oldBottom = f.body.bottom();
 125      f.speed = std::min(900.0f, f.speed + 1600 * dt); f.body.y += f.speed * dt;
 126      const auto stopOn = [&](const Rect& p) {
 127          if (f.body.right() > p.x && f.body.x < p.right() && oldBottom <= p.y && f.body.bottom() >= p.y) {
 128              f.body.y = p.y - f.body.h; f.phase = FallingPhase::Resting; f.timer = 1.1f;
 131      for (std::size_t i = 0; i < w.level.platforms.size(); ++i) if (w.platformSolid(i)) stopOn(w.level.platforms[i]);
 132      for (const auto& p : w.level.skyPlatforms) if (skyActive(p, w.elapsed)) stopOn(p.body);
 133      if (f.body.y > ScreenHeight + 80) { f.phase = FallingPhase::Resting; f.timer = 0.5f; }
```


### L134–150

静止结束后回原位归零速度。伤害测试放在阶段分支之后，所有阶段都检查内缩矩形，真正死亡才返回 false。存活后按下标收一次探索奖励，置位和得分同一步完成，返回 true 让世界继续。

```cpp
 134      } else {
 135          f.timer -= dt;
 136          if (f.timer <= 0) { f.body.y = f.homeY; f.speed = 0; f.phase = FallingPhase::Idle; }
 138      if (overlaps(w.player.body, {f.body.x + 4, f.body.y + 4, f.body.w - 8, f.body.h - 4})) {
 139          w.hurt(L"你被预警后落下的尖刺击中了"); if (w.dead) return false;
 142  // 第三步：存活后才收集星羽；每关一枚，死亡保留，重开通过重建关卡恢复。
 143  for (std::size_t i = 0; i < w.level.feathers.size(); ++i) {
 144      auto& f = w.level.feathers[i];
 145      if (!f.collected && overlaps(w.player.body, f.body)) { f.collected = true; w.scoring.collectFeather(i); }
 147  return true;
```


<a id="f9"></a>
## 9　src/SpikeActivity.h · 成组尖刺的状态及参数

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/SpikeActivity.h) · [回到路线](#route)


### L1–20

前置声明 Rect 避免与 World.h 互相展开。枚举按一次触发的过程排布。indices 是同组各底座编号。固定组不伸长，仍可碰撞。触发距离与目标高度以像素计，速度按每秒 60 个参考步折算。

```cpp
   1  // 活动尖刺声明：相邻尖刺共用一份状态，保证整组同步伸缩。
   2  #pragma once
   3  #include <cstddef>
   4  #include <vector>
   5  #include <random>
   7  namespace game {
   8  struct Rect;
   9  // 一条命内的状态顺序：待触发 → 伸长 → 保持 → 缩回 → 已触发。
  10  enum class SpikePhase { Idle, Extending, Holding, Retracting, Spent };
  12  struct SpikeTrap {
  13      // 每个编号对应关卡中的一枚尖刺；距离和高度以像素计，时间以秒计。
  14      std::vector<std::size_t> indices;
  15      // 类型按完整分组固定，重生不改变；固定尖刺仍然有碰撞伤害。
  16      bool retractable = true;
  17      float triggerDistance = 10;
  18      float extendedHeight = 148;
  19      // 速度单位为像素/60 Hz 参考步；实际更新按秒换算，与渲染帧率无关。
  20      float extensionSpeed = 10;
```


### L21–29

默认从 24 到 148 要走 124 px，速度 600 px/s。随后保持 0.75 秒、缩回 0.35 秒。phase 确定阶段，elapsed 是触发以来的总秒数，extension 是供上下排共享的 0–1 比例。

```cpp
  21  float riseSeconds = 124.0f / 600.0f;
  22  float holdSeconds = 0.75f;
  23  float retractSeconds = 0.35f;
  24  // 运行时进度由整组共享；extension 为 0 时正常、为 1 时完全伸长。
  25  SpikePhase phase = SpikePhase::Idle;
  26  float elapsed = 0;
  27  float extension = 0;
```


### L30–49

tutorial 建组，reset 重抽，appendSeparated 只管无尽追加。groupFor 返回可为空的只读指针；update 接收角色和底座改变组，bounds 只计算当前矩形。私有反向表存编号，复制世界不依赖旧向量的地址。

```cpp
  30  class SpikeActivity {
  31  public:
  32      std::vector<SpikeTrap> traps;
  33      // 根据底座高度与水平间隙自动分组；更换关卡布局后应重新调用。
  34      static SpikeActivity tutorial(const std::vector<Rect>& bases);
  35      // 重生时复位状态；模拟时检查靠近触发并推进各组计时。
  36      void reset(const std::vector<Rect>& bases, std::mt19937& random);
  37      // 无尽模式只追加与旧组隔开的新平台；原有尖刺编号、计时和随机参数不变。
  38      void appendSeparated(const std::vector<Rect>& bases, std::mt19937& random);
  39      // 地刺与联动上排共用编号查询；未分组的编号不参与伸缩。
  40      const SpikeTrap* groupFor(std::size_t index) const;
  41      void update(const Rect& player, const std::vector<Rect>& bases, float dt);
  42      // 返回动态外框，供绘制和碰撞共同使用，保证二者一致。
  43      Rect bounds(std::size_t index, const Rect& base) const;
  44  private:
  45      // 只存组下标，复制世界或扩容时不依赖旧容器的地址。
  46      std::vector<std::size_t> groupBySpike;
  47      void groupNewBases(const std::vector<Rect>& bases);
```


<a id="f10"></a>
## 10　src/SpikeActivity.cpp · 随机分组、触发与实时外框

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/SpikeActivity.cpp) · [回到路线](#route)


### L1–29

两次独立抽 5–15 分别给触发距离和速度。取组内最大有效行程，除以速度乘 60，时间下限一毫秒避免后面除零。重置阶段、累计时间和比例。tutorial 创建空管理器后只建组，重抽要等 reset。

```cpp
   1  // 模块说明：地面尖刺分组与伸缩。相邻、同底座的尖刺会被分到同一组并共享计时器，整组同步伸缩。
   2  // 无尽模式追加新尖刺时只初始化新组，旧组的伸缩参数与进度保持不变（EconomyTests 有回归）。
   3  // 尖刺活动实现：自动寻找相邻组，通过一个共享计时器控制整组伸缩。
   4  #include "SpikeActivity.h"
   5  #include "World.h"
   6  #include <algorithm>
   7  #include <cmath>
   8  #include <utility>
  10  namespace game {
  11  namespace {
  12  void randomize(SpikeTrap& trap, const std::vector<Rect>& bases, std::mt19937& random) {
  13      // 每条命每组仅抽取一次距离和速度，全部组员共用，避免每帧阈值跳变。
  14      std::uniform_int_distribution<int> range(5, 15);
  15      trap.triggerDistance = static_cast<float>(range(random));
  16      trap.extensionSpeed = static_cast<float>(range(random));
  17      float travel = 0;
  18      for (const auto i : trap.indices) if (i < bases.size()) travel = std::max(travel, trap.extendedHeight - bases[i].h);
  19      trap.riseSeconds = std::max(0.001f, travel / (trap.extensionSpeed * 60.0f));
  20      trap.phase = SpikePhase::Idle; trap.elapsed = trap.extension = 0;
  23  SpikeActivity SpikeActivity::tutorial(const std::vector<Rect>& bases) {
  24      SpikeActivity activity;
  25      activity.groupNewBases(bases);
  26      return activity;
```

```cpp
  29  // 全图初始化从零开始，无尽追加只搜索新底座。组号表同时充当搜索时的访问标记。
```


### L30–40

反向表原长度就是第一枚新刺。无新增直接返回，用新的底座总数作不可能的有效组号。每个尚无归属的种子先记到当前待插入位置，避免它再当另一组种子。

```cpp
  30  void SpikeActivity::groupNewBases(const std::vector<Rect>& bases) {
  31      const auto first = groupBySpike.size();
  32      if (first >= bases.size()) return;
  33      const auto ungrouped = bases.size(); // 有效组号总是小于底座总数。
  34      groupBySpike.resize(bases.size(), ungrouped);
  35      for (std::size_t seed = first; seed < bases.size(); ++seed) {
  36          if (groupBySpike[seed] != ungrouped) continue;
  37          SpikeTrap group;
  38          group.indices.push_back(seed);
  39          groupBySpike[seed] = traps.size();
  40          // 第二步：逐个检查组内成员的邻居，支持连续排列和无序存储的尖刺链。
```


### L41–55

head 遍历会继续增长的编号表，因此 A 邻 B、B 邻 C 也能把三者串起来。只在新批次查未分配项，两种左右间距与零取最大值，重叠时为零。间距至多四、底边差至多一就加入并标归属。

```cpp
  41  for (std::size_t head = 0; head < group.indices.size(); ++head) {
  42      const auto& a = bases[group.indices[head]];
  43      for (std::size_t next = first; next < bases.size(); ++next) {
  44          if (groupBySpike[next] != ungrouped) continue;
  45          const auto& b = bases[next];
  46          const float gap = std::max({a.x - b.right(), b.x - a.right(), 0.0f});
  47          // 只有底座同高、水平相邻的尖刺才加入；不同平台不会错误合并。
  48          if (gap <= 4 && std::abs(a.bottom() - b.bottom()) <= 1) {
  49              group.indices.push_back(next);
  50              groupBySpike[next] = traps.size();
  54  // 第三步：保存完整分组；每组随后独立计时，组内所有成员共用进度。
  55  // 按组交替安排伸缩与固定尖刺，保证地图同时存在两种类型。
```


### L56–71

用插入前组数的奇偶决定是否可伸缩，第一组可动。移动构造交给容器。reset 对所有组重抽，append 先记旧组数，新增后从这里开始抽，旧组已消耗的阶段不受影响。

```cpp
  56          group.retractable = traps.size() % 2 == 0;
  57          traps.push_back(std::move(group));
  61  void SpikeActivity::reset(const std::vector<Rect>& bases, std::mt19937& random) {
  62      // 重生或重开时生成新的伪随机参数；固定种子可以复现整条随机序列用于回归。
  63      for (auto& trap : traps) randomize(trap, bases, random);
  65  void SpikeActivity::appendSeparated(const std::vector<Rect>& bases, std::mt19937& random) {
  66      // 沿用从左到右的抽取顺序，不重置已经触发或正在回缩的旧组。
  67      const auto first = traps.size();
  68      groupNewBases(bases);
  69      for (auto i = first; i < traps.size(); ++i) randomize(traps[i], bases, random);
```


### L72–91

非正步长或固定组不更新。闲置组逐底座判断，越界编号跳过。角色须在底边上方、脚底不高于最大伸长区再上移 48 的界线之外；横向间距也要在阈值内。任一满足就整组进入伸长。

```cpp
  72  void SpikeActivity::update(const Rect& player, const std::vector<Rect>& bases, float dt) {
  73      // 第一步：忽略无效时间；尚未启动的组检查角色是否靠近任意成员。
  74      if (dt <= 0) return;
  75      for (auto& trap : traps) {
  76          if (!trap.retractable) continue;
  77          if (trap.phase == SpikePhase::Idle) {
  78              bool nearby = false;
  79              for (const auto index : trap.indices) {
  80                  if (index >= bases.size()) continue;
  81                  const auto& base = bases[index];
  82                  const float gap = std::max({base.x - player.right(), player.x - base.right(), 0.0f});
  83                  // 同时约束高度，避免隔着平台或远离所在楼层时误触发。
  84                  const bool sameArea = player.y < base.bottom() &&
  85                      player.bottom() > base.bottom() - std::max(base.h, trap.extendedHeight) - 48;
  86                  if (gap <= trap.triggerDistance && sameArea) { nearby = true; break; }
  88              if (!nearby) continue;
  89              trap.phase = SpikePhase::Extending;
  91          // 第二步：已经完成伸缩的组本条命内不再触发，其余组累积活动时间。
```


### L92–114

Spent 本条命不会再触发。总时间累加，伸缩时长至少一毫秒，保持可为零。以三个累加界点分段，伸长用时间比，保持取一，回缩扣掉前两段后反向插值，结束归零并标记耗尽。

```cpp
  92  if (trap.phase == SpikePhase::Spent) continue;
  93  trap.elapsed += dt;
  94  const float rise = std::max(trap.riseSeconds, 0.001f);
  95  const float hold = std::max(trap.holdSeconds, 0.0f);
  96  const float retract = std::max(trap.retractSeconds, 0.001f);
  97  // 第三步：根据累计时间划分伸长、保持、缩回阶段，插值计算共同进度。
  98  if (trap.elapsed < rise) {
  99      trap.phase = SpikePhase::Extending;
 100      trap.extension = trap.elapsed / rise;
 101  } else if (trap.elapsed < rise + hold) {
 102      trap.phase = SpikePhase::Holding;
 103      trap.extension = 1;
 104  } else if (trap.elapsed < rise + hold + retract) {
 105      trap.phase = SpikePhase::Retracting;
 106      trap.extension = 1 - (trap.elapsed - rise - hold) / retract;
 107  } else {
 108      // 一个周期结束后恢复普通大小，玩家可等待后安全跨越。
 109      trap.phase = SpikePhase::Spent;
 110      trap.extension = 0;
```


### L115–127

先查底座号再查组号，失败交还空指针。固定或无组直接用原框，否则从原高度插值到不低于原高度的目标，再用底边减新高度，确保向上生长。

```cpp
 115  const SpikeTrap* SpikeActivity::groupFor(std::size_t index) const {
 116      if (index >= groupBySpike.size() || groupBySpike[index] >= traps.size()) return nullptr;
 117      return &traps[groupBySpike[index]];
 120  Rect SpikeActivity::bounds(std::size_t index, const Rect& base) const {
 121      // 用共享进度从固定底座向上伸长；固定尖刺和无效编号保留原始外框。
 122      const auto* trap = groupFor(index);
 123      if (!trap || !trap->retractable) return base;
 124      const float height = base.h + (std::max(base.h, trap->extendedHeight) - base.h) * trap->extension;
 125      return {base.x, base.bottom() - height, base.w, height};
```


<a id="f11"></a>
## 11　src/SpecialTraps.h · 上排机关的几何接口

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/SpecialTraps.h) · [回到路线](#route)


### L1–10

两个函数都借用陷阱。求外框只读世界，检测受击要改世界。注意 L8 注释所谓死亡原因实际传给 hurt；布尔返回值只表示是否死亡。

```cpp
   1  // 倒挂与夹击陷阱接口：尺寸由同一函数提供给碰撞和画面，避免视觉不一致。
   2  #pragma once
   3  #include "World.h"
   5  namespace game {
   6  // 静态倒刺保持原始尺寸，夹击倒刺读取关联地面尖刺组的伸缩比例。
   7  Rect overheadBounds(const OverheadTrap& trap, const World& world);
   8  // 统一缩小倒三角的尖端判定，命中后返回对应死亡原因。
   9  bool hitOverheadTrap(const OverheadTrap& trap, World& world);
```


<a id="f12"></a>
## 12　src/SpecialTraps.cpp · 倒刺和夹击的形状与受击

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/SpecialTraps.cpp) · [回到路线](#route)


### L1–14

复制基础框，固定型或下标无效直接交回。夹击型取下排组，用剩余可伸高度乘组比例，只增高不改 y，所以尖端向下。找不到组也保留原框。

```cpp
   1  // 特殊陷阱实现：普通倒挂尖刺与地面联动的上下夹击，共用现有关卡。
   2  #include "SpecialTraps.h"
   3  #include <algorithm>
   5  namespace game {
   6  Rect overheadBounds(const OverheadTrap& trap, const World& world) {
   7      // 第一步：普通倒刺或失效的关联编号保持原尺寸，不访问无效尖刺。
   8      Rect bounds = trap.body;
   9      if (trap.style != TrapStyle::Crusher || trap.linkedSpike >= world.level.spikes.size()) return bounds;
  10      // 第二步：读取所属地面尖刺组的统一进度，固定上方底座，向下伸长。
  11      if (const auto* group = world.spikeActivity.groupFor(trap.linkedSpike))
  12          bounds.h += std::max(0.0f, trap.extendedHeight - bounds.h) * group->extension;
  13      return bounds;
```


### L15–23

取实际外框，左右各去五像素，下尖端去六像素。未重叠直接返回假；重叠按类型传入不同提示，最终返回 dead，因此受到保护时能继续后面的战斗。

```cpp
  15  bool hitOverheadTrap(const OverheadTrap& trap, World& world) {
  16      // 先计算动态尺寸，再检查角色；危险时交给世界统一冻结并结算分数。
  17      const auto bounds = overheadBounds(trap, world);
  18      const Rect hit{bounds.x + 5, bounds.y, bounds.w - 10, bounds.h - 6};
  19      if (!overlaps(world.player.body, hit)) return false;
  20      world.hurt(trap.style == TrapStyle::Crusher ? L"你被上下夹击陷阱击中了" : L"你撞上了倒挂尖刺");
  21      return world.dead;
```


<a id="f13"></a>
## 13　src/Combat.h · 战斗更新的继续条件

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/Combat.h) · [回到路线](#route)


### L1–7

激光函数只读周期和当前秒数，返回此刻是否危险。战斗函数改当前世界，借用输入和移动前玩家快照，dt 按秒。返回 false 要求 World.cpp L376 立即停下。

```cpp
   1  // 扩展机关和战斗接口：独立于绘图，便于无窗口验证死亡与攻击。
   2  #pragma once
   3  #include "World.h"
   4  namespace game {
   5  bool laserActive(const Laser& laser, float elapsed);
   6  bool updateCombat(World& world, const Input& input, const Player& before, float dt);
```


<a id="f14"></a>
## 14　src/Combat.cpp · 断桥、敌人、首领和弹丸的处理次序

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/Combat.cpp) · [回到目录](#contents) · [回到路线](#route)

[首领时钟](#c14l18) · [断桥](#c14l58) · [锯和激光](#c14l67) · [巡逻与踩踏](#c14l80) · [近战](#c14l106) · [双星](#c14l113) · [其他远程行为](#c14l126) · [玩家射击](#c14l158) · [炮台](#c14l170) · [拳垫](#c14l179) · [弹丸运动](#c14l190) · [拦截判定](#c14l202) · [伤害与眩晕](#c14l219) · [集中清除](#c14l251)


### L1–17

激光先把全局秒数加偏移，再对周期取余。余数严格小于亮灯时长才危险，等于时已安全，所以亮灯并不一定占半周期。

```cpp
   1  // 模块说明：战斗与复合机关。updateCombat() 在一帧内依次处理：
   2  //   坍塌平台 → 锯轮/激光伤害 → 巡逻敌人（Grok 近战、GPT 字符串弹幕、Claude 封禁图片、Gemini 双子星四芒星）
   3  //   → 玩家射击 → BOSS 弹幕 → 炮台 → 隐藏拳头 → 推进子弹并结算命中。
   4  // 敌人形象用 avatar 区分：0=Claude、1=GPT、2=Grok、3=Gemini。新增敌人行为时在这里加分支，
   5  // 并在 SceneRenderer.cpp 的绘制里补对应外观。
   6  // 战斗与复合陷阱：坍塌平台、锯轮、巡逻敌人、激光和 BOSS 弹幕。
   7  #include "Combat.h"
   8  #include <algorithm>
   9  #include <cmath>
  10  #include <random>
  12  namespace game {
  13  bool laserActive(const Laser& laser, float elapsed) {
  14      // 周期前半段亮起为危险状态，其余时间提供安全通过的窗口。
  15      return std::fmod(elapsed + laser.offset, laser.period) < laser.activeSeconds;
  17  // 首领共用同一套节奏：待机 → 预警 0.6 秒 → 攻击。半血后从下一轮开始加速。
```


<a id="c14l18"></a>
### L18–23

用引用取首领矩形，后面冲刺会直接改关卡数据。没有首领或生命耗尽立即停。门右 40 是原位，玩家在其左侧至少 385 且没有进行中动作才暂停更新，已经开始的动作仍可收尾。

```cpp
  18  static void updateBoss(World& w, float dt) {
  19      Rect& boss = w.level.bossBody;
  20      if (!w.level.boss || w.bossHealth <= 0) return;
  21      const float homeX = w.level.goal.x + 40;
  22      if (w.player.body.x <= homeX - 385 && w.bossAttackTime <= 0) return;
```


### L24–33

攻击剩余倒数，轮次时钟正数。加 dt 前后各看一次蓄力状态，只在从否变是时锁玩家中心。达到间隔才清时钟，下一轮生命大于 6 用两秒，否则 1.3 秒；本次先设 0.24 秒攻击窗口。

```cpp
  24  const BossKind kind = w.level.bossKind;
  25  w.bossAttackTime = std::max(0.0f, w.bossAttackTime - dt);
  26  const bool wasCharging = w.bossCharging();
  27  w.bossTimer += dt;
  28  if (!wasCharging && w.bossCharging()) w.lightningX = w.player.body.x + w.player.body.w / 2;
  30  if (w.bossTimer >= w.bossInterval) {
  31      w.bossTimer = 0;
  32      w.bossInterval = w.bossHealth > 6 ? 2.0f : 1.3f;
  33      w.bossAttackTime = 0.24f;
```


### L34–42

布丁从脚边向左发 30×18 框，水平速率 160，寿命三秒。章鱼以左上点往下 32 为起点，取指向玩家的向量，长度至少为一防零除。归一化乘 160 后分别给纵速加 −45、0、45，三个偏移是速度差而非角度，寿命四秒。

```cpp
  34  if (kind == BossKind::Pudding) {
  35      // 焦糖王爵落地，糖浆波沿跑道向左推进，跳起即可躲过。
  36      w.projectiles.push_back({{boss.x, boss.bottom() - 18, 30, 18}, -160, 0, 3, true});
  37  } else if (kind == BossKind::Kraken) {
  38      // 墨皇保留原终关的三发扇形弹幕。
  39      const float dx = w.player.body.x - boss.x, dy = w.player.body.y - (boss.y + 32);
  40      const float length = std::max(1.0f, std::sqrt(dx * dx + dy * dy));
  41      for (float spread : {-45.0f, 0.0f, 45.0f})
  42          w.projectiles.push_back({{boss.x, boss.y + 32, 10, 10}, dx / length * 160, dy / length * 160 + spread, 4, true});
```


### L43–57

拳王把持续期改成 0.8 秒。剩余从 0.8 到 0.4 再到零，进度从零到一再到零，矩形最远左移 155 px。先查身体碰撞，云首领另要求动作时间仍为正且进入锁定电柱，预警本身不造成电击。

```cpp
  43      } else if (kind == BossKind::Popcorn) {
  44          w.bossAttackTime = 0.8f;
  47  // 拳王前半程冲刺，后半程退回原位，碰撞框与贴图一起移动。
  48  if (kind == BossKind::Popcorn) {
  49      const float progress = 1 - std::abs(w.bossAttackTime - 0.4f) / 0.4f;
  50      boss.x = homeX - 155 * progress;
  52  if (overlaps(w.player.body, boss)) w.hurt(L"你撞上了 BOSS");
  53  // 只打预警过的那一列，预警阶段本身没有伤害。
  54  if (kind == BossKind::Cloud && w.bossAttackTime > 0 && overlaps(w.player.body, w.lightningArea()))
  55      w.hurt(L"你被绯梦雷君的落雷击中了");
```


<a id="c14l58"></a>
### L58–66

断桥记录指向平台下标。接地、脚底距顶面小于 0.1 且横向有交集才置 touched。减秒放在接触判断外，所以离开也不能取消。到零调用 World.cpp L103 检查失去支撑者。

```cpp
  58  bool updateCombat(World& w, const Input& input, const Player& before, float dt) {
  59      // 第一步：踩过的断桥持续倒计时，离开桥面也不会取消坍塌。
  60      for (auto& f : w.level.fragile) {
  61          const auto& p = w.level.platforms[f.index];
  62          if (w.player.grounded && std::abs(w.player.body.bottom() - p.y) < 0.1f &&
  63              w.player.body.right() > p.x && w.player.body.x < p.right()) f.touched = true;
  64          if (f.touched && !f.collapsed) { f.timer -= dt; if (f.timer <= 0) w.collapsePlatform(f); }
  66      // 第二步：更新锯轮的位置，检查开启中的激光和锯轮是否击中角色。
```


<a id="c14l67"></a>
### L67–79

锯的横坐标每步用原位加正弦偏移求出，不累计误差。激光还须亮起才查交集。两类都先 hurt，再仅在实际死亡时写专属挑战记录并返回 false，保护期接触不算致死。

```cpp
  67  for (auto& saw : w.level.saws) {
  68      saw.body.x = saw.originX + std::sin(w.elapsed * saw.rate) * saw.range;
  69      if (overlaps(w.player.body, saw.body)) {
  70          w.hurt(L"你碰到了移动锯轮");
  71          if (w.dead) { w.challenge.killedBySaw = true; return false; }
  74  for (const auto& laser : w.level.lasers)
  75      if (laserActive(laser, w.elapsed) && overlaps(w.player.body, laser.body)) {
  76          w.hurt(L"你被激光击中了");
  77          if (w.dead) { w.challenge.killedByLaser = true; return false; }
  79  // 第三步：敌人在各自平台来回巡逻；从上往下踩中会消灭敌人并让角色弹起。
```


<a id="c14l80"></a>
### L80–90

跳过死敌。速率乘方向再乘秒得到巡逻位移，触界夹回端点并翻向。发生重叠时须正在下落且上步脚底不低于敌顶超过 6 px 才算踩中，击败后以 −360 反弹并留一跳。元素地址减连续数组首地址得到计分编号。

```cpp
  80  for (auto& enemy : w.level.enemies) {
  81      if (!enemy.alive) continue;
  82      enemy.body.x += enemy.speed * enemy.direction * dt;
  83      if (enemy.body.x <= enemy.left || enemy.body.x >= enemy.right) {
  84          enemy.body.x = std::clamp(enemy.body.x, enemy.left, enemy.right); enemy.direction *= -1;
  86      if (overlaps(w.player.body, enemy.body)) {
  87          if (w.player.vy > 0 && before.body.bottom() <= enemy.body.y + 6) {
  88              enemy.alive = false; w.player.vy = -360; w.player.jumpsLeft = 1;
  89              w.scoring.defeatEnemy(static_cast<std::size_t>(&enemy - w.level.enemies.data()));
  90          // GPT 只有远程弹幕攻击，贴身接触不会造成伤害；Claude 与 Gemini 保留接触伤害。
```


### L91–99

没踩中时只有形象 0 和 3 走这里的身体伤害，前者走特殊回退，后者普通扣血。死敌再次跳过，防止刚被踩掉还发起攻击。姿态时间先递减，dx 的正负供随后判断目标方向。

```cpp
  91      } else if (enemy.avatar == 0 || enemy.avatar == 3) {
  92          if (enemy.avatar == 0) w.dieFromClaude();
  93          else w.hurt(L"你撞上了 Gemini");
  94          if (w.dead) return false;
  97  if (!enemy.alive) continue;
  98  enemy.axeFlash = std::max(0.0f, enemy.axeFlash - dt);
  99  const float dx = w.player.body.x - enemy.body.x;
```


### L100–105

形象 0 的横、纵检测上限是 900、320，形象 3 为 520、180，其余 520、48。任一超出就跳过，因此范围外攻击时钟停住。dx 等于零时朝右。

```cpp
 100  const bool rangedBan = enemy.avatar == 0;
 101  const bool isGemini = enemy.avatar == 3;
 102  if (std::abs(dx) > (rangedBan ? 900 : 520) ||
 103      std::abs(w.player.body.y - enemy.body.y) > (rangedBan ? 320 : (isGemini ? 180 : 48))) continue;
 104  enemy.attackTimer += dt;
 105  const int direction = dx < 0 ? -1 : 1;
```


<a id="c14l106"></a>
### L106–112

Grok 必须累计至少 1.4 秒且水平差小于 64 才挥击。计时清零，显示动作 0.35 秒，实际命中取相对左上角 (−48,−12) 的 122×52 区，一次请求两点伤害。致死中断后续循环。

```cpp
 106  if (enemy.avatar == 2) {
 107      // 斧头每次挥击只判定一次，近战覆盖前后近身范围。
 108      if (enemy.attackTimer >= 1.4f && std::abs(dx) < 64) {
 109          enemy.attackTimer = 0; enemy.axeFlash = 0.35f;
 110          if (overlaps(w.player.body, {enemy.body.x - 48, enemy.body.y - 12, 122, 52})) w.hurt(L"你被 Grok 的斧头击中了", 2);
 111          if (w.dead) return false;
```


<a id="c14l113"></a>
### L113–125

Gemini 满间隔先重置时钟并亮姿态。中线取脚底减振幅再减 15。先分配一次组号再循环两色，使两个 14×14 框共用发射位置、方向、五秒寿命和中线。后续用颜色切换正弦符号。

```cpp
 113  } else if (isGemini) {
 114      // Gemini 满 2.6 秒（含 0.60 秒四芒星前摇）后，朝玩家方向发射上下交织的金粉双星。
 115      if (enemy.attackTimer >= GeminiFireInterval) {
 116          enemy.attackTimer = 0;
 117          enemy.axeFlash = 0.35f;
 118          // 抬高发射中心线，给下摆的星弹留足空间，避免刚发射就撞脚下平台。
 119          const float centerY = enemy.body.bottom() - GeminiStarAmplitude - 15;
 120          const auto volley = w.nextStarVolley++;
 121          for (int color = 0; color < 2; ++color) {
 122              w.projectiles.push_back({{enemy.body.x + 6, centerY, 14, 14},
 123                  direction * GeminiStarSpeed, 0, 5.0f, true, ShotKind::Star, L"", color, volley, centerY});
```


<a id="c14l126"></a>
### L126–146

剩余两种远程行为选择间隔，封禁风暴 0.9、常规封禁 4、文字 3 秒。未到跳过，到时清零。静态引擎跨调用保留，独立于 World 的地刺种子。默认用封禁尺寸，文字则二选一，宽按字符数乘 36 再加 6，高 40。

```cpp
 126  } else {
 127      // GPT 在射程内每 3 秒出手一次，Claude 按是否守门使用自己的间隔。
 128      const float interval = rangedBan ? (w.level.banStorm ? 0.9f : 4.0f) : 3.0f;
 129      if (enemy.attackTimer < interval) continue;
 130      enemy.attackTimer = 0;
 131      static std::mt19937 rng(std::random_device{}());
 132      // GPT 射出的是一段字符串文字，弹丸自带显示内容；Claude 仍然甩出封禁图片。
 133      static const std::wstring gptStrings[]{L"NS方程", L"局部光滑性猜想"};
 134      std::wstring text;
 135      ShotKind kind = ShotKind::Ban;
 136      float width = static_cast<float>(BanWidth);
 137      float height = static_cast<float>(BanHeight);
 138      if (enemy.avatar != 0) {
 139          text = gptStrings[std::uniform_int_distribution<int>(0,1)(rng)];
 140          kind = ShotKind::Text;
 141          // 文字按 36 号字宽估算碰撞盒子，与绘制出来的字形宽度基本一致。
 142          width = static_cast<float>(text.size()) * 36.0f + 6.0f;
 143          height = 40.0f;
 145      // Claude 出手时瞄准玩家所在方向；投掷后沿固定方向飞行，可跳跃躲开。
 146      // GPT 文字沿水平方向每秒移动 260 像素。
```


### L147–157

默认水平飞行四秒，文字速率 260。封禁分支立即覆盖初设的 130，实际沿目标方向分解 240，寿命五秒并亮动作。右行从敌右缘开始，左行先减去弹宽，纵向让弹底对齐敌顶下方 28。

```cpp
 147          float vx = (enemy.avatar == 0 ? 130.0f : 260.0f) * direction, vy = 0, life = 4;
 148          if (rangedBan) {
 149              const float dy = w.player.body.y - enemy.body.y;
 150              const float length = std::max(1.0f, std::sqrt(dx * dx + dy * dy));
 151              vx = dx / length * 240; vy = dy / length * 240; life = 5;
 152              enemy.axeFlash = 0.35f;
 154          w.projectiles.push_back({{direction > 0 ? enemy.body.right() : enemy.body.x - width, enemy.body.y - height + 28, width, height}, vx, vy, life, true, kind, text});
 157  // 第四步：J 可连续射击，朝向跟随最后一次水平移动；射击有冷却时间。
```


<a id="c14l158"></a>
### L158–169

有水平速度才更新朝向，因此站住仍能朝上次方向发射。冷却扣至零且持续按住时，右边从身宽 24 之外、左边从负弹宽开始，生成非敌对 10×5 框，水平速率 600，寿命两秒。随后至少等 0.22 秒。首领框用引用，L167 移动它后 L245 看到的是新位置。

```cpp
 158  if (w.player.vx != 0) w.facing = w.player.vx > 0 ? 1 : -1;
 159  w.shootCooldown = std::max(0.0f, w.shootCooldown - dt);
 160  if (input.shoot && w.shootCooldown <= 0) {
 161      w.projectiles.push_back({{w.player.body.x + (w.facing > 0 ? 24 : -10), w.player.body.y + 10, 10, 5},
 162          600.0f * w.facing, 0, 2, false});
 163      w.shootCooldown = 0.22f;
 165  // 第五步：进入竞技场后才开始首领计时。
 166  const Rect& boss = w.level.bossBody;
 167  updateBoss(w, dt);
 168  if (w.dead) return false;
 169  // 炮台在附近按模拟时间射击，子弹只沿 X 轴飞行；暂停时计时冻结。
```


<a id="c14l170"></a>
### L170–178

炮台距玩家横向超过 850 时暂停计时。达到周期后减去周期保留超出的零头。生成 12×8 敌方框，水平速度由方向乘 260 给出，2.5 秒后过期。

```cpp
 170  for (auto& cannon : w.level.cannons) {
 171      if (std::abs(w.player.body.x - cannon.body.x) > 850) continue;
 172      cannon.timer += dt;
 173      if (cannon.timer >= cannon.period) {
 174          cannon.timer -= cannon.period;
 175          w.projectiles.push_back({{cannon.body.x - 12, cannon.body.y + 8, 12, 8}, 260.0f * cannon.direction, 0, 2.5f, true});
 178  // 隐藏拳头只在脚踩顶面时触发，提供一次空中跳跃以便落回平台。
```


<a id="c14l179"></a>
### L179–189

拳头冷却结束且角色接地、横向交叠、两底边相差小于一像素才触发。冷却 1.5 秒，纵速改为 −900，离地并只留一跳。清高路编号、宽限、截速和预按，避免先前输入干扰强制弹起。拉伸值一通知渲染。

```cpp
 179  for (auto& fist : w.level.fists) {
 180      fist.timer = std::max(0.0f, fist.timer - dt);
 181      if (fist.timer <= 0 && w.player.grounded && w.player.body.right() > fist.body.x &&
 182          w.player.body.x < fist.body.right() && std::abs(w.player.body.bottom() - fist.body.bottom()) < 1) {
 183          fist.timer = 1.5f; w.player.vy = -900; w.player.grounded = false;
 184          w.player.jumpsLeft = 1; w.player.standingSky = -1;
 185          w.player.coyote = w.player.jumpCut = w.player.jumpBuffer = 0;
 186          w.player.stretch = 1;
 189  // 第六步：推进子弹，处理命中并删除过期对象，避免弹丸无限累积。
```


<a id="c14l190"></a>
### L190–201

所有弹丸先按速度移位、扣寿命。带组号的星体累积波形时间，以 starY 覆盖线性 y。非普通种类撞任一平台框就把寿命设零；此处没有调用 platformSolid，不能假定会忽略坍塌框。

```cpp
 190  for (auto& shot : w.projectiles) {
 191      shot.body.x += shot.vx * dt; shot.body.y += shot.vy * dt; shot.life -= dt;
 192      if (shot.kind == ShotKind::Star && shot.volley != 0) {
 193          shot.waveAge += dt;
 194          shot.body.y = shot.starY(shot.waveAge);
 196      // 大型武器弹幕碰到实体地形即消失，避免穿越整张地图封锁路线。
 197      if (shot.kind != ShotKind::Normal) {
 198          for (const auto& tile : w.level.platforms) if (overlaps(shot.body, tile)) { shot.life = 0; break; }
 201  // 先用同一帧的位置结算拦截，再处理角色受击，避免结果取决于弹丸的插入顺序。
```


<a id="c14l202"></a>
### L202–218

先选有效、非敌对、普通弹，再查活着的敌方星体。相撞同时令两者过期。只有非零同组、另一颗仍活、两星彼此重叠且子弹也覆盖另一颗才一并取消。break 结束这颗子弹的拦截搜索。整轮放在角色受击之前。

```cpp
 202  for (auto& bullet : w.projectiles) {
 203      if (bullet.hostile || bullet.kind != ShotKind::Normal || bullet.life <= 0) continue;
 204      for (auto& star : w.projectiles) {
 205          if (star.hostile && star.kind == ShotKind::Star && star.life > 0 && overlaps(bullet.body, star.body)) {
 206              bullet.life = 0;
 207              star.life = 0;
 208              // 交汇时，子弹同时覆盖同一发的另一颗星才触发双消。
 209              if (star.volley != 0) {
 210                  for (auto& twin : w.projectiles) {
 211                      if (twin.volley == star.volley && twin.life > 0 && overlaps(star.body, twin.body) &&
 212                          overlaps(bullet.body, twin.body)) twin.life = 0;
 215              break;
```


<a id="c14l219"></a>
### L219–234

跳过过期项，敌方命中先耗掉弹丸。封禁走专用死亡；未死也 continue，避免再受普通伤害。文字先记已中挑战，再优先减一次盾，没盾且当前不晕才给两秒，持续被击不会在眩晕中刷新计时。

```cpp
 219  for (auto& shot : w.projectiles) {
 220      if (shot.life <= 0) continue;
 221      if (shot.hostile && overlaps(shot.body, w.player.body)) { shot.life = 0;
 222          // 测试无敌会直接吃掉封禁弹幕，不进入封禁结算。
 223          if (shot.kind == ShotKind::Ban) {
 224              w.dieFromClaude();
 225              if (w.dead) return false;
 226              continue;
 228          // 只有 GPT 的字符串弹幕会眩晕：命中不扣血，只封锁操作 2 秒；其余敌弹照常造成伤害。
 229          // 已经被眩晕时不再延长，避免多个 GPT 连续命中把角色永久锁死。
 230          if (shot.kind == ShotKind::Text) {
 231              // 第十三关考查躲避，抗晕药水拦住眩晕仍然算命中。
 232              w.challenge.hitByGpt = true;
 233              if (w.player.stunShields > 0) --w.player.stunShields;
 234              else if (w.player.stun <= 0.0f) w.player.stun = World::GptStunSeconds;
```


### L235–250

星体与普通弹使用不同死亡描述，致死就终止。非敌对弹遍历活敌人，首个命中即消耗、按下标计分并跳出；剩余寿命仍为正才可再查存活首领。首领减一，归零才登记击败。

```cpp
 235      } else if (shot.kind == ShotKind::Star) {
 236          w.hurt(L"你被 Gemini 的四芒星击中了");
 237      } else w.hurt(L"你被敌方子弹击中了");
 238      if (w.dead) return false; }
 239  if (!shot.hostile) {
 240      for (auto& enemy : w.level.enemies)
 241          if (enemy.alive && overlaps(shot.body, enemy.body)) {
 242              enemy.alive = false; shot.life = 0;
 243              w.scoring.defeatEnemy(static_cast<std::size_t>(&enemy - w.level.enemies.data())); break;
 245      if (shot.life > 0 && w.level.boss && w.bossHealth > 0 && overlaps(shot.body, boss)) {
 246          --w.bossHealth; shot.life = 0;
 247          if (w.bossHealth == 0) w.scoring.defeatBoss();
```


<a id="c14l251"></a>
### L251–254

remove_if 把仍有效元素移到前面，erase 从新逻辑末端删至旧末端。放在遍历结束后，避免内层引用失效。此前死亡早退不会经过这一步，复活由 World.cpp L239 清空。

```cpp
 251  w.projectiles.erase(std::remove_if(w.projectiles.begin(), w.projectiles.end(), [](const auto& p) { return p.life <= 0; }), w.projectiles.end());
 252  return true;
```


<a id="f15"></a>
## 15　src/LevelDesign.cpp · 开局台阶、十五关装配、旗帜与无尽延伸

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/LevelDesign.cpp) · [回到目录](#contents) · [回到路线](#route)

[台阶字段](#c15l37) · [开局实算](#c15l68) · [十五关配置](#c15l164) · [机关定位](#c15l228) · [限高](#c15l348) · [重建起点](#c15l391) · [扩展路面](#c15l405) · [分关放置](#c15l446) · [限额裁剪](#c15l1202) · [战役装配](#c15l1281) · [载入关卡](#c15l1361) · [追加无尽地形](#c15l1409)


### L1–20

先把注释中的装配图和 L1281 起的实际顺序对读。旗帜有预选和复选两次。World 提供地图、AdventureMechanics 补高路，算法与迭代器用于筛选、随机库用于形象。avatar 的静态引擎只初始化一次，整数分布两个端点都可能抽中。

```cpp
   1  // 模块说明：关卡设计层。十五关共用同一套操作与物理，差异全部集中在下面的“身份表”与四段装配代码：
   2  //   Stages[15]            —— 每关的身份卡：关名、主题、地形卡（间距/宽度/高度）、开局起伏与宽窄、断桥位
   3  //   buildBaseLayout()     —— 按该关的台阶表重建开局地形（第 1、2 块保持教学关位置）
   4  //   addBaseHazards()      —— 开局段的招牌机关
   5  //   addCampaignHazards()  —— 扩展段的招牌机关
   6  // 装配顺序固定：铺地形 → 定终点 → 放机关 → 补怪物 → 限额裁剪与断桥终检 → 按危险权重摆旗帜与末段补威胁 → 补金币。
   7  // 旗帜后置生成：在所有平台、断桥、机关限额和巡逻怪落位后，统计全关危险权重动态选取安全实体平台，
   8  // 并对非 BOSS 关收紧终点前强制留白、消除第二面旗帜至终点门之间的真空段。修改某一关时：先找 Stages 的对应行，再找两个 add*Hazards 的 case。
   9  // 每关只保留一到三种“招牌机关”，避免十五关都变成同一种机关大杂烩。
  10  // 十五关配置与无尽地图生成：关卡共享基础操作，主题、机关和通关目标各不相同。
  11  #include "World.h"
  12  #include "AdventureMechanics.h"
  13  #include <algorithm>
  14  #include <iterator>
  15  #include <random>
  16  // 每次创建怪物独立抽签，重生保留形象（0=Claude、1=GPT、2=Grok、3=Gemini）。
  17  namespace { int avatar(int maxInclusive = 3) { static std::mt19937 rng(std::random_device{}()); return std::uniform_int_distribution<int>(0, maxInclusive)(rng); } }
  19  namespace game {
  20  namespace {
```


### L21–36

在入口偏 32、62 处各放一枚，首台另右移 68。下标大于零才安全访问前台。第三枚的左上角取间隙中点减半币宽，y 从较高台面再上移 70。无尽形象按平台下标依次开放编号 2、1–2、1–3、0–3。

```cpp
  21  void addRoadCoins(Level& level, std::size_t index) {
  22      // 在平台安全入口和跳跃弧线上放金币，追加顺序作为稳定编号供无尽模式使用。
  23      const auto& p = level.platforms[index];
  24      for (float offset : {32.0f, 62.0f}) level.coins.push_back({{p.x + offset + (index == 0 ? 68 : 0), p.y - 26, 16, 16}});
  25      if (index > 0) {
  26          const auto& previous = level.platforms[index - 1];
  27          level.coins.push_back({{(previous.right() + p.x) * 0.5f - 8, std::min(previous.y, p.y) - 70, 16, 16}});
  30  // 无尽模式的怪物形象随深度放开：开头只有近战 Grok，随后加入 GPT 与 Gemini，很远之后 Claude 也可能出现。
  31  int endlessAvatar(std::size_t index) {
  32      if (index < 6) return 2;
  33      if (index < 14) return 1 + avatar(1);
  34      if (index < 30) return 1 + avatar(2);
  35      return avatar(3);
```


<a id="c15l37"></a>
### L37–67

每个 BaseStep 给出相对前块右缘的水平空隙、绝对目标 y 和宽度。L397 会再次修正高度。StageSpec 前四项供展示与主题，三组数组按 3、3、6 循环，count 只计追加块。指针与数量成对，位图一位对应一个平台，末项控制落刺是否也能由低路触发。

```cpp
  37  // 开局段的一块平台：与上一块平台右边的间距、顶面高度、平台宽度。
  38  // 十五关各写一张这样的台阶表，地形语言完全不同：长桥、高台、窄柱、深井、连续登高、V 形谷……
  39  // 硬约束：间距不超过 205 像素、上升不超过 62 像素（单跳 94、二段跳约 180），
  40  // 否则只按“右 + 跳”的回归脚本会卡住。
  41  struct BaseStep {
  42      int gap;      // 距上一块平台右边的间距
  43      int y;        // 顶面高度（世界坐标，越小越高）
  44      int width;    // 平台宽度
  47  // 一关的身份卡。地形卡与开局卡分开描述，是为了让“起步区手感”和“后段地形”能各自拉开差异：
  48  //   gaps / widths / heights —— 扩展段（开局段之后）的间距、宽度与高度循环
  49  //   count                   —— 扩展段平台数量，长关与短关因此长度明显不同
  50  //   steps / stepCount       —— 开局台阶表：第 1 关为空，直接沿用教学关的十块平台
  51  //   fragileBase             —— 断桥位掩码（第 i 位为 1 表示第 i 块平台会坍塌）
  52  //   groundTrigger           —— 落刺是否允许在平台正上方触发（只有“头顶威胁”类关卡打开）
  53  struct StageSpec {
  54      const wchar_t* name;        // 关名后缀
  55      const wchar_t* tagline;     // 选关界面的一句话玩法
  56      const wchar_t* hint;        // 关卡内底部的操作提示
  57      int theme;                  // 背景主题 0~4
  58      float gaps[3];              // 扩展段间距循环：随关卡递增，越往后空隙越宽
  59      float widths[3];            // 扩展段宽度循环：随关卡递减，越往后落脚点越窄
  60      int heights[6];             // 扩展段高度循环（世界坐标 Y，向下变大）
  61      int count;                  // 扩展段平台数量：随关卡递增，越往后越长
```

```cpp
  62  const BaseStep* steps;      // 开局台阶表（nullptr 表示沿用教学关）
  63  int stepCount;              // 台阶数量
  64  unsigned fragileBase;       // 断桥位掩码
  65  bool groundTrigger;         // 落刺是否在平台正上方也能触发
```


<a id="c15l68"></a>
### L68–72

下面每个 Steps 数组对应原注中的章节。首个三元组对应平台下标 1，以出生台右端 275 为基准。例如 L76 第一块左端 480、右端 570，第二块间隔零，直接从 570 开始。相邻三元组的 y 越小要求跳得越高。注意这是设计表，实际高度还受 L348–359 约束。 下列各表从左到右对应该行三元组，单位都是像素。每一项给出平台下标、水平区间（含左不含右）、顶面 y、相对前一块的升降。初始 y=550。星号标出被 L348–359 或 L398 修正的数据。计算只到 L400 完成开局台阶为止，机关、断桥、后续扩展另算。

```cpp
  68  // 十五张开局台阶表：每关一种完全不同的地形语言，玩家一进关就能看出来“这是哪一关”。
  69  // 表里第一项是离上一块平台右边的间距，第二项是顶面高度（越小越高），第三项是平台宽度。
  70  // 第 2～15 关用跨度配合最多 62 像素的抬升保留开局二段跳门槛。
  71  // 第 1 关（教学）不写表，直接沿用 tutorial() 的十块平台。
```


### L73–78

**第 2 关**　这一组都能沿用表内高度和宽度。

|表中行号|生成后的平台与落差|
|---|---|
|L76|1号 [480,570) y=528 升22　／　2号 [570,750) y=495 升33　／　3号 [900,1040) y=505 降10　／　4号 [1085,1195) y=470 升35　／　5号 [1360,1550) y=498 降28|
|L77|6号 [1605,1735) y=470 升28　／　7号 [1855,2015) y=500 降30　／　8号 [2055,2165) y=475 升25　／　9号 [2255,2475) y=505 降30|

```cpp
  73  // 2 断桥危机：出门先是一道必须二段跳才够得到的断口，之后是一串又窄又高的残柱，
  74  // 落脚点窄、缺口大，脚下全是空的，一步没踩稳就得重来。
  75  const BaseStep StepsBreak[] = {
  76      {205, 528, 90}, {0, 495, 180}, {150, 505, 140}, {45, 470, 110}, {165, 498, 190},
  77      {55, 470, 130}, {120, 500, 160}, {40, 475, 110}, {90, 505, 220}};
```


### L79–87

**第 3 关**　第 7 块 y 从 336 改为 368。第 10 块 y 从 340 改为 318。

|表中行号|生成后的平台与落差|
|---|---|
|L81|1号 [439,555) y=488 升62　／　2号 [555,685) y=470 升18|
|L82|3号 [740,950) y=452 升18　／　4号 [995,1255) y=400 升52|
|L83|5号 [1313,1613) y=344 升56　／　6号 [1665,1955) y=340 升4　／　7号 [2011,2331) y=368 降28＊|
|L84|8号 [2383,2683) y=340 升28　／　9号 [2739,3019) y=346 降6　／　10号 [3071,3331) y=318 升28＊|
|L86|11号 [3387,3617) y=372 降54　／　12号 [3669,3909) y=340 升32|

```cpp
  79  // 3 敌人来袭：斜向二段跳接宽阔高台，给巡逻战斗留出空间。
  80  const BaseStep StepsPlateau[] = {
  81      {164, 488, 116}, {0, 470, 130},
  82      {55, 452, 210}, {45, 400, 260},
  83      {58, 344, 300}, {52, 340, 290}, {56, 336, 320},
  84      {52, 340, 300}, {56, 346, 280}, {52, 340, 260},
  85      // 旗台附近的人海巡逻迁往后段两块高台。
  86      {56, 372, 230}, {52, 340, 240}};
```


### L88–93

**第 4 关**　这一组都能沿用表内高度和宽度。

|表中行号|生成后的平台与落差|
|---|---|
|L90|1号 [439,549) y=488 升62　／　2号 [560,710) y=428 升60|
|L91|3号 [788,908) y=388 升40　／　4号 [1000,1110) y=452 降64　／　5号 [1196,1314) y=390 升62　／　6号 [1408,1516) y=452 降62|
|L92|7号 [1604,1724) y=392 升60　／　8号 [1816,1926) y=452 降60　／　9号 [2012,2130) y=390 升62　／　10号 [2224,2354) y=448 降58|

```cpp
  88  // 4 小心激光：二段跳落上窄柱，之后在高低交替的柱间躲避光束。
  89  const BaseStep StepsPillars[] = {
  90      {164, 488, 110}, {11, 428, 150},
  91      {78, 388, 120}, {92, 452, 110}, {86, 390, 118}, {94, 452, 108},
  92      {88, 392, 120}, {92, 452, 110}, {86, 390, 118}, {94, 448, 130}};
```


### L94–99

**第 5 关**　第 1 块宽度从 78 增至 80，后续 x 也随之右移 2。

|表中行号|生成后的平台与落差|
|---|---|
|L97|1号 [475,555) y=526 升24＊　／　2号 [562,702) y=508 升18|
|L98|3号 [757,1057) y=486 升22　／　4号 [1107,1407) y=476 升10　／　5号 [1455,1775) y=462 升14　／　6号 [1821,2121) y=452 升10|

```cpp
  94  // 5 终章：瘫坐眩晕：开局是全作最远的一道平断口（200 像素），落脚点只有 78 宽，
  95  // 过桥之后是一整条又宽又平的竞技场跑道，平台少而大。
  96  const BaseStep StepsArena[] = {
  97      {200, 526, 78}, {7, 508, 140},
  98      {55, 486, 300}, {50, 476, 300}, {48, 462, 320}, {46, 452, 300}};
```


### L100–105

**第 6 关**　第 3 块 y 从 486 改为 506。

|表中行号|生成后的平台与落差|
|---|---|
|L102|1号 [439,539) y=488 升62　／　2号 [560,690) y=478 升10|
|L103|3号 [734,1054) y=506 降28＊　／　4号 [1094,1414) y=458 升48　／　5号 [1456,1776) y=486 降28　／　6号 [1816,2136) y=458 升28|
|L104|7号 [2180,2500) y=486 降28　／　8号 [2540,2860) y=458 升28　／　9号 [2902,3222) y=486 降28|

```cpp
 100  // 6 水平弹幕：长桥分段错高，炮台沿各自桥面平射。
 101  const BaseStep StepsLongBridge[] = {
 102      {164, 488, 100}, {21, 478, 130},
 103      {44, 486, 320}, {40, 458, 320}, {42, 486, 320}, {40, 458, 320},
 104      {44, 486, 320}, {40, 458, 320}, {42, 486, 320}};
```


### L106–111

**第 7 关**　这一组都能沿用表内高度和宽度。

|表中行号|生成后的平台与落差|
|---|---|
|L108|1号 [439,560) y=488 升62　／　2号 [560,710) y=430 升58|
|L109|3号 [762,912) y=396 升34　／　4号 [960,1100) y=370 升26　／　5号 [1148,1280) y=346 升24　／　6号 [1326,1452) y=324 升22|
|L110|7号 [1496,1616) y=304 升20　／　8号 [1660,1775) y=288 升16　／　9号 [1817,1927) y=276 升12　／　10号 [1967,2087) y=264 升12|

```cpp
 106  // 7 隐藏拳头：斜跳接窄阶，隐藏拳头会把踩中地板的玩家弹起。
 107  const BaseStep StepsStairs[] = {
 108      {164, 488, 121}, {0, 430, 150},
 109      {52, 396, 150}, {48, 370, 140}, {48, 346, 132}, {46, 324, 126},
 110      {44, 304, 120}, {44, 288, 115}, {42, 276, 110}, {40, 264, 120}};
```


### L112–118

**第 8 关**　这一组都能沿用表内高度和宽度。

|表中行号|生成后的平台与落差|
|---|---|
|L115|1号 [470,558) y=524 升26　／　2号 [560,690) y=500 升24|
|L116|3号 [760,950) y=452 升48　／　4号 [1020,1200) y=402 升50　／　5号 [1272,1442) y=352 升50　／　6号 [1518,1678) y=306 升46|
|L117|7号 [1756,1926) y=352 降46　／　8号 [2002,2167) y=400 降48　／　9号 [2241,2416) y=352 升48　／　10号 [2488,2673) y=308 升44|

```cpp
 112  // 8 伏击林径：开局是一道 195 像素的宽断口（只抬 26），对面板窄 88；
 113  // 过去之后是两道山脊，先翻上去再翻回来，头顶的刺跟着地形起落。
 114  const BaseStep StepsRidges[] = {
 115      {195, 524, 88}, {2, 500, 130},
 116      {70, 452, 190}, {70, 402, 180}, {72, 352, 170}, {76, 306, 160},
 117      {78, 352, 170}, {76, 400, 165}, {74, 352, 175}, {72, 308, 185}};
```


### L119–124

**第 9 关**　第 6 块 y 从 348 改为 372。

|表中行号|生成后的平台与落差|
|---|---|
|L121|1号 [439,554) y=488 升62　／　2号 [560,690) y=462 升26|
|L122|3号 [750,920) y=404 升58　／　4号 [978,1138) y=364 升40　／　5号 [1196,1346) y=344 升20　／　6号 [1402,1552) y=372 降28＊|
|L123|7号 [1610,1765) y=364 升8　／　8号 [1823,1983) y=400 降36　／　9号 [2043,2213) y=434 降34　／　10号 [2271,2451) y=466 降32|

```cpp
 119  // 9 霓虹回廊：斜向缺口后是先升后降的小山。
 120  const BaseStep StepsHill[] = {
 121      {164, 488, 115}, {6, 462, 130},
 122      {60, 404, 170}, {58, 364, 160}, {58, 344, 150}, {56, 348, 150},
 123      {58, 364, 155}, {58, 400, 160}, {60, 434, 170}, {58, 466, 180}};
```


### L125–130

**第 10 关**　第 6 块 y 从 512 改为 488。

|表中行号|生成后的平台与落差|
|---|---|
|L127|1号 [453,545) y=516 升34　／　2号 [560,690) y=495 升21|
|L128|3号 [750,940) y=468 升27　／　4号 [1002,1182) y=496 降28　／　5号 [1246,1416) y=516 降20　／　6号 [1482,1642) y=488 升28＊|
|L129|7号 [1706,1856) y=490 降2　／　8号 [1918,2063) y=464 升26　／　9号 [2123,2263) y=436 升28　／　10号 [2321,2456) y=408 升28|

```cpp
 125  // 10 熔心终局：开局 178 像素平断口，过桥后一路沉进 V 形深谷，再爬回高处。
 126  const BaseStep StepsValley[] = {
 127      {178, 516, 92}, {15, 495, 130},
 128      {60, 468, 190}, {62, 496, 180}, {64, 516, 170}, {66, 512, 160},
 129      {64, 490, 150}, {62, 464, 145}, {60, 436, 140}, {58, 408, 135}};
```


### L131–136

**第 11 关**　这一组都能沿用表内高度和宽度。

|表中行号|生成后的平台与落差|
|---|---|
|L133|1号 [439,544) y=488 升62　／　2号 [555,705) y=432 升56|
|L134|3号 [755,905) y=396 升36　／　4号 [951,1091) y=368 升28　／　5号 [1137,1269) y=342 升26　／　6号 [1313,1439) y=318 升24|
|L135|7号 [1481,1601) y=296 升22　／　8号 [1643,1759) y=276 升20　／　9号 [1799,1911) y=258 升18　／　10号 [1951,2069) y=244 升14|

```cpp
 131  // 11 苍崖逐风：越过开局断口，再沿台阶攀崖。
 132  const BaseStep StepsClimb[] = {
 133      {164, 488, 105}, {11, 432, 150},
 134      {50, 396, 150}, {46, 368, 140}, {46, 342, 132}, {44, 318, 126},
 135      {42, 296, 120}, {42, 276, 116}, {40, 258, 112}, {40, 244, 118}};
```


### L137–142

**第 12 关**　第 4 块 y 从 496 改为 506。第 6 块 y 从 524 改为 486。第 9 块 y 从 500 改为 480。

|表中行号|生成后的平台与落差|
|---|---|
|L139|1号 [465,550) y=518 升32　／　2号 [560,690) y=500 升18|
|L140|3号 [760,950) y=478 升22　／　4号 [1016,1196) y=506 降28＊　／　5号 [1266,1456) y=514 降8　／　6号 [1522,1702) y=486 升28＊|
|L141|7号 [1772,1962) y=516 降30　／　8号 [2028,2208) y=508 升8　／　9号 [2278,2468) y=480 升28＊　／　10号 [2528,2768) y=492 降12|

```cpp
 137  // 12 残桥悬梯：开局 190 像素断口，之后是下坠的残梯，落脚板一块比一块低，脚下全是空的。
 138  const BaseStep StepsFracture[] = {
 139      {190, 518, 85}, {10, 500, 130},
 140      {70, 478, 190}, {66, 496, 180}, {70, 514, 190}, {66, 524, 180},
 141      {70, 516, 190}, {66, 508, 180}, {70, 500, 190}, {60, 492, 240}};
```


### L143–148

**第 13 关**　这一组都能沿用表内高度和宽度。

|表中行号|生成后的平台与落差|
|---|---|
|L145|1号 [439,547) y=488 升62　／　2号 [560,690) y=470 升18|
|L146|3号 [748,978) y=430 升40　／　4号 [1062,1158) y=470 降40　／　5号 [1216,1456) y=414 升56　／　6号 [1544,1636) y=468 降54|
|L147|7号 [1694,1924) y=412 升56　／　8号 [2008,2104) y=470 降58　／　9号 [2162,2412) y=412 升58　／　10号 [2492,2612) y=462 降50|

```cpp
 143  // 13 暗林猎场：斜跳过桥，随后宽台与窄柱交替。
 144  const BaseStep StepsMixed[] = {
 145      {164, 488, 108}, {13, 470, 130},
 146      {58, 430, 230}, {84, 470, 96}, {58, 414, 240}, {88, 468, 92},
 147      {58, 412, 230}, {84, 470, 96}, {58, 412, 250}, {80, 462, 120}};
```


### L149–154

**第 14 关**　第 8 块 y 从 524 改为 496。

|表中行号|生成后的平台与落差|
|---|---|
|L151|1号 [439,558) y=488 升62　／　2号 [558,708) y=436 升52|
|L152|3号 [770,960) y=458 降22　／　4号 [1024,1204) y=480 降22　／　5号 [1270,1445) y=500 降20　／　6号 [1513,1683) y=514 降14|
|L153|7号 [1749,1914) y=524 降10　／　8号 [1978,2148) y=496 升28＊　／　9号 [2210,2385) y=518 降22　／　10号 [2445,2645) y=520 降2|

```cpp
 149  // 14 光栅深井：二段跳上井沿，后半段沿井底行进。
 150  const BaseStep StepsWell[] = {
 151      {164, 488, 119}, {0, 436, 150},
 152      {62, 458, 190}, {64, 480, 180}, {66, 500, 175}, {68, 514, 170},
 153      {66, 524, 165}, {64, 524, 170}, {62, 518, 175}, {60, 520, 200}};
```


### L155–160

**第 15 关**　这一组都能沿用表内高度和宽度。

|表中行号|生成后的平台与落差|
|---|---|
|L157|1号 [439,557) y=488 升62　／　2号 [558,708) y=432 升56|
|L158|3号 [768,1008) y=400 升32　／　4号 [1060,1280) y=360 升40　／　5号 [1330,1530) y=320 升40　／　6号 [1584,1774) y=356 降36|
|L159|7号 [1830,2030) y=400 降44　／　8号 [2084,2294) y=444 降44　／　9号 [2346,2566) y=484 降40　／　10号 [2616,2846) y=512 降28|

```cpp
 155  // 15 终焉：斜跳接高台，沿连续起伏的地形抵达王座。
 156  const BaseStep StepsFinale[] = {
 157      {164, 488, 118}, {1, 432, 150},
 158      {60, 400, 240}, {52, 360, 220}, {50, 320, 200}, {54, 356, 190},
 159      {56, 400, 200}, {54, 444, 210}, {52, 484, 220}, {50, 512, 230}};
```


### L161–163

原注概括全程难度。核对单关时先找到下方卡片，再看 L405–428 取余选到哪一项。注中的概括不等于每一项都单调变化。

```cpp
 161  // 十五张身份卡，同时是一张难度阶梯：间距 62→106、宽度 225→135、段数 6→13、怪物 6→12。
 162  // 第 1 关是教学基准（从 tutorial() 读取平台与机关），从第 2 关起整张开局台阶表都被替换，
 163  // 平台数量、宽窄、坡度走向都不一样，相邻平台依然保证单跳或二段跳能上去。
```


<a id="c15l164"></a>
### L164–165

下面十五张卡每三行一组。第一行给名称、短介绍、局内提示与主题；第二行依次给扩展间距、宽度、目标顶面和数量；第三行接台阶表和长度、断桥掩码、落刺范围。L172 的 3、5、7 是位号，对应从出生台算起的第 4、6、8 块。取实际布局还要结合 L378 和 L405。

```cpp
 164  const StageSpec Stages[15] = {
 165      // 1 小试牛刀：教学基准，不参与难度递增。
```


### L166–227

- **L166**　`{L"小试牛刀", L"缓坡入门 / 地面尖刺", L"", 0,`　设定关名、选关简介、局内提示，末项选择背景主题  0
- **L167**　`{68.0f, 62.0f, 68.0f}, {210.0f, 195.0f, 225.0f}, {360, 415, 455, 415, 360, 330}, 6,`　三组数依次循环决定间隔、落脚宽度和顶面 y，末尾指定追加  6 块平台
- **L168**　`nullptr, 0, 0u, false},`　开局取 教学地形，断桥下标 无，关闭站在平台上触发落刺

> L169　 2 断桥危机：整条路线都是断桥，踩上去就塌，只能不停地往前跳。

- **L170**　`{L"断桥危机", L"二段跳过断口 / 窄残柱", L"", 1,`　设定关名、选关简介、局内提示，末项选择背景主题  1
- **L171**　`{72.0f, 66.0f, 72.0f}, {205.0f, 192.0f, 218.0f}, {380, 345, 310, 345, 380, 415}, 10,`　三组数依次循环决定间隔、落脚宽度和顶面 y，末尾指定追加  10 块平台
- **L172**　`StepsBreak, static_cast<int>(std::size(StepsBreak)), (1u << 3) | (1u << 5) | (1u << 7), false},`　开局取 StepsBreak，断桥下标 3、5、7，关闭站在平台上触发落刺

> L173　 3 敌人来袭：开局斜跳上台，宽平台上的巡逻战中穿插断桥和地刺。

- **L174**　`{L"敌人来袭", L"Grok 登场 / 巡逻战", L"", 2,`　设定关名、选关简介、局内提示，末项选择背景主题  2
- **L175**　`{76.0f, 70.0f, 76.0f}, {200.0f, 188.0f, 212.0f}, {385, 345, 305, 345, 385, 425}, 9,`　三组数依次循环决定间隔、落脚宽度和顶面 y，末尾指定追加  9 块平台
- **L176**　`StepsPlateau, static_cast<int>(std::size(StepsPlateau)), 1u << 7, false},`　开局取 StepsPlateau，断桥下标 7，关闭站在平台上触发落刺

> L177　 4 小心激光：开局要斜跳上高崖，之后穿插断桥和地刺，节奏全在“亮起/熄灭”的窗口上。

- **L178**　`{L"小心激光", L"斜跳高崖 / 错峰光栅", L"", 3,`　设定关名、选关简介、局内提示，末项选择背景主题  3
- **L179**　`{80.0f, 74.0f, 80.0f}, {195.0f, 184.0f, 206.0f}, {380, 310, 350, 390, 430, 400}, 7,`　三组数依次循环决定间隔、落脚宽度和顶面 y，末尾指定追加  7 块平台
- **L180**　`StepsPillars, static_cast<int>(std::size(StepsPillars)), 1u << 9, false},`　开局取 StepsPillars，断桥下标 9，关闭站在平台上触发落刺

> L181　 5 终章：瘫坐眩晕：开局是全作最远的平断口，之后平台加宽成竞技场，结尾可选挑战 BOSS。

- **L182**　`{L"终章：瘫坐眩晕", L"GPT 登场 / 焦糖王爵", L"", 4,`　设定关名、选关简介、局内提示，末项选择背景主题  4
- **L183**　`{84.0f, 78.0f, 84.0f}, {190.0f, 180.0f, 200.0f}, {370, 340, 370, 410, 450, 410}, 11,`　三组数依次循环决定间隔、落脚宽度和顶面 y，末尾指定追加  11 块平台
- **L184**　`StepsArena, static_cast<int>(std::size(StepsArena)), 1u << 4, false},`　开局取 StepsArena，断桥下标 4，关闭站在平台上触发落刺

> L185　 6 水平弹幕：开局斜跳下补一段，桥面连成一条，炮台按固定周期平射，考验贴地冲刺。

- **L186**　`{L"水平弹幕", L"斜跳落桥 / 长桥炮阵", L"", 3,`　设定关名、选关简介、局内提示，末项选择背景主题  3
- **L187**　`{88.0f, 80.0f, 88.0f}, {185.0f, 176.0f, 195.0f}, {400, 372, 390, 418, 390, 362}, 8,`　三组数依次循环决定间隔、落脚宽度和顶面 y，末尾指定追加  8 块平台
- **L188**　`StepsLongBridge, static_cast<int>(std::size(StepsLongBridge)), 1u << 3, false},`　开局取 StepsLongBridge，断桥下标 3，关闭站在平台上触发落刺

> L189　 7 隐藏拳头：开局是竖井斜跳，之后平台收窄，主要靠地板里的拳头把角色弹过去。

- **L190**　`{L"隐藏拳头", L"竖井斜跳 / 拳台弹射", L"", 0,`　设定关名、选关简介、局内提示，末项选择背景主题  0
- **L191**　`{90.0f, 82.0f, 90.0f}, {180.0f, 172.0f, 190.0f}, {330, 300, 330, 370, 410, 370}, 9,`　三组数依次循环决定间隔、落脚宽度和顶面 y，末尾指定追加  9 块平台
- **L192**　`StepsStairs, static_cast<int>(std::size(StepsStairs)), 1u << 3, false},`　开局取 StepsStairs，断桥下标 3，关闭站在平台上触发落刺

> L193　 8 伏击林径：开局一道宽断口，之后要同时留意脚下的断桥和头顶的落刺。

- **L194**　`{L"伏击林径", L"宽断口 / 头顶威胁", L"", 4,`　设定关名、选关简介、局内提示，末项选择背景主题  4
- **L195**　`{92.0f, 84.0f, 92.0f}, {176.0f, 168.0f, 186.0f}, {420, 380, 340, 300, 340, 380}, 9,`　三组数依次循环决定间隔、落脚宽度和顶面 y，末尾指定追加  9 块平台
- **L196**　`StepsRidges, static_cast<int>(std::size(StepsRidges)), 1u << 7, true},`　开局取 StepsRidges，断桥下标 7，允许站在平台上触发落刺

> L197　 9 霓虹回廊：开局是斜跳里最高的一段，之后窄柱走廊，锯轮与光柱交替把路线切开。

- **L198**　`{L"霓虹回廊", L"高斜跳 / 锯轮配光柱", L"", 1,`　设定关名、选关简介、局内提示，末项选择背景主题  1
- **L199**　`{94.0f, 86.0f, 94.0f}, {172.0f, 164.0f, 182.0f}, {340, 380, 340, 300, 340, 380}, 10,`　三组数依次循环决定间隔、落脚宽度和顶面 y，末尾指定追加  10 块平台
- **L200**　`StepsHill, static_cast<int>(std::size(StepsHill)), 0u, false},`　开局取 StepsHill，断桥下标 无，关闭站在平台上触发落刺

> L201　 10 熔心终局：开局平断口，落差最大，先一路下探再爬回高处，拉开锯轮、炮台和巡逻队之间的距离。

- **L202**　`{L"熔心终局", L"Gemini 登场 / 绯梦雷君", L"", 2,`　设定关名、选关简介、局内提示，末项选择背景主题  2
- **L203**　`{96.0f, 88.0f, 96.0f}, {168.0f, 160.0f, 178.0f}, {470, 430, 390, 350, 390, 430}, 15,`　三组数依次循环决定间隔、落脚宽度和顶面 y，末尾指定追加  15 块平台
- **L204**　`StepsValley, static_cast<int>(std::size(StepsValley)), 0u, false},`　开局取 StepsValley，断桥下标 无，关闭站在平台上触发落刺

> L205　 11 苍崖逐风：开局斜跳上崖，之后每块平台都比前一块高，一路向上攀崖，崖壁不断掉落尖刺。

- **L206**　`{L"苍崖逐风", L"Claude 登场 / 连续登高", L"躲开 Claude 的封禁图，别撞上她！被击杀将退回第 11 关。", 4,`　设定关名、选关简介、局内提示，末项选择背景主题  4
- **L207**　`{98.0f, 90.0f, 98.0f}, {164.0f, 156.0f, 174.0f}, {420, 380, 340, 300, 260, 290}, 11,`　三组数依次循环决定间隔、落脚宽度和顶面 y，末尾指定追加  11 块平台
- **L208**　`StepsClimb, static_cast<int>(std::size(StepsClimb)), 0u, false},`　开局取 StepsClimb，断桥下标 无，关闭站在平台上触发落刺

> L209　 12 残桥悬梯：开局平断口，一路向下再回环，脆板与落刺同时逼你保持移动。

- **L210**　`{L"残桥悬梯", L"断口残梯 / 脆板下坠", L"", 3,`　设定关名、选关简介、局内提示，末项选择背景主题  3
- **L211**　`{100.0f, 92.0f, 100.0f}, {160.0f, 152.0f, 170.0f}, {520, 470, 420, 380, 420, 470}, 16,`　三组数依次循环决定间隔、落脚宽度和顶面 y，末尾指定追加  16 块平台
- **L212**　`StepsFracture, static_cast<int>(std::size(StepsFracture)), (1u << 3) | (1u << 5) | (1u << 7), true},`　开局取 StepsFracture，断桥下标 3、5、7，允许站在平台上触发落刺

> L213　 13 暗林猎场：开局斜跳，敌人与三种陷阱混编，是终焉前的综合演练。

- **L214**　`{L"暗林猎场", L"斜跳过林 / 敌人与陷阱", L"", 0,`　设定关名、选关简介、局内提示，末项选择背景主题  0
- **L215**　`{102.0f, 94.0f, 102.0f}, {156.0f, 148.0f, 166.0f}, {390, 350, 390, 430, 390, 350}, 12,`　三组数依次循环决定间隔、落脚宽度和顶面 y，末尾指定追加  12 块平台
- **L216**　`StepsMixed, static_cast<int>(std::size(StepsMixed)), 0u, false},`　开局取 StepsMixed，断桥下标 无，关闭站在平台上触发落刺

> L217　 14 光栅深井：开局斜跳上井沿，井形地形配双列错峰光栅，是全作对时机要求最苛刻的一关。

- **L218**　`{L"光栅深井", L"斜跳井沿 / 双列错峰", L"", 1,`　设定关名、选关简介、局内提示，末项选择背景主题  1
- **L219**　`{104.0f, 96.0f, 104.0f}, {150.0f, 142.0f, 160.0f}, {360, 400, 440, 480, 440, 400}, 12,`　三组数依次循环决定间隔、落脚宽度和顶面 y，末尾指定追加  12 块平台
- **L220**　`StepsWell, static_cast<int>(std::size(StepsWell)), 0u, false},`　开局取 StepsWell，断桥下标 无，关闭站在平台上触发落刺

> L221　 15 终焉：封禁王座：开局最后一道斜跳，五类机关综合 + BOSS 门 + 守门 Claude，难度最高。

- **L222**　`{L"终焉：封禁王座", L"斜跳开篇 / BOSS 守门", L"", 2,`　设定关名、选关简介、局内提示，末项选择背景主题  2
- **L223**　`{106.0f, 98.0f, 106.0f}, {145.0f, 135.0f, 155.0f}, {400, 360, 320, 360, 400, 440}, 13,`　三组数依次循环决定间隔、落脚宽度和顶面 y，末尾指定追加  13 块平台
- **L224**　`StepsFinale, static_cast<int>(std::size(StepsFinale)), 0u, false},`　开局取 StepsFinale，断桥下标 无，关闭站在平台上触发落刺

> L227　 平台顶面高度；索引越界时返回 500，避免机关被放到屏幕之外。


<a id="c15l228"></a>
### L228–243

越界查询给备用高度 500，但放置函数会先拒绝无效平台。横坐标由平台左端加偏移，纵坐标从台顶减刺高，两个 24 方框紧邻。每插入一枚都追加同下标分值，供 system.cpp L32 使用。

```cpp
 228  float platformTop(const Level& level, std::size_t index) {
 229      return index < level.platforms.size() ? level.platforms[index].y : 500.0f;
 232  // 在某块平台顶面放一组（两枚）缩地刺：底座贴着平台，整组会随接近伸缩。
 233  void addSpikePair(Level& level, std::size_t index, float offset, int points = 100) {
 234      if (index >= level.platforms.size()) return;
 235      const float x = level.platforms[index].x + offset;
 236      const float y = platformTop(level, index) - 24.0f;
 237      level.spikes.push_back({x, y, 24, 24});
 238      level.spikes.push_back({x + 24.0f, y, 24, 24});
 239      level.spikeScores.push_back(points);
 240      level.spikeScores.push_back(points);
 243  // 在平台上方挂一排倒挂尖刺：数量决定这一组有多宽，固定不会下落。
```


### L244–260

以下函数的前两步都是检查下标并将局部偏移换成世界 x。固定倒刺离台顶 170、每隔 24 放一枚，高 42，最后参数写分数。落刺从台顶上方 185 出发，额外保存同一高度作复位点。

```cpp
 244  void addCeilingGroup(Level& level, std::size_t index, float offset, int count, int points = 120) {
 245      if (index >= level.platforms.size()) return;
 246      const float x = level.platforms[index].x + offset;
 247      const float y = platformTop(level, index) - 170.0f;
 248      for (int k = 0; k < count; ++k)
 249          level.overheadTraps.push_back({{x + k * 24.0f, y, 24, 42}, TrapStyle::Ceiling, 0, 120.0f, points});
 252  // 预警落刺：平时挂在板上方，角色走到下方后先预警再砸下来。
 253  void addFallingSpike(Level& level, std::size_t index, float offset) {
 254      if (index >= level.platforms.size()) return;
 255      const float x = level.platforms[index].x + offset;
 256      const float y = platformTop(level, index) - 185.0f;
 257      level.fallingSpikes.push_back({{x, y, 22, 28}, y});
 260  // 定时光柱：period 为一个完整周期，active 为亮起的秒数，phase 让相邻光柱错峰。
```


### L261–287

激光宽十高 120，后面三数为周期、亮时、相位秒数。锯框 22 见方，初始 x 又存作振荡中心，后两数给振幅与角速度。炮台贴地，方向 −1 朝左，末项给射击间隔。拳头只有四像素高，底边与台面重合才能由踩踏触发。

```cpp
 261  void addLaser(Level& level, std::size_t index, float offset, float period, float active, float phase) {
 262      if (index >= level.platforms.size()) return;
 263      const float x = level.platforms[index].x + offset;
 264      level.lasers.push_back({{x, platformTop(level, index) - 120.0f, 10, 120}, period, active, phase});
 267  // 水平锯轮：在 originX 附近按正弦往返，range 是往返半径。
 268  void addSaw(Level& level, std::size_t index, float offset, float range, float rate) {
 269      if (index >= level.platforms.size()) return;
 270      const float x = level.platforms[index].x + offset;
 271      level.saws.push_back({{x, platformTop(level, index) - 85.0f, 22, 22}, x, range, rate});
 274  // 水平炮台：架在平台右端，按 period 平射一发。
 275  void addCannon(Level& level, std::size_t index, float offset, float period) {
 276      if (index >= level.platforms.size()) return;
 277      const float x = level.platforms[index].x + offset;
 278      level.cannons.push_back({{x, platformTop(level, index) - 24.0f, 24, 24}, -1, period});
 281  // 隐藏拳头：埋在地板接缝里，踩上去把角色弹到高处。
 282  void addFist(Level& level, std::size_t index, float offset) {
 283      if (index >= level.platforms.size()) return;
 284      level.fists.push_back({{level.platforms[index].x + offset, platformTop(level, index) - 4.0f, 32, 4}});
 287  // 初始站位与巡逻两端共用同一个构造入口，供放置、迁移与射界预检使用。
```


### L288–306

巡逻左界右移 20，右界从右端退 40，不得小于左界。把要求的出生 x 夹入区间，人物高度 28 贴地。addPatrol 先查索引才追加。isFragileIndex 问的是在不在断桥名单，与当前是否已经坍塌不同。

```cpp
 288  Enemy patrolOn(const Rect& platform, float offset) {
 289      const float left = platform.x + 20.0f;
 290      const float right = std::max(left, platform.right() - 40.0f);
 291      const float x = std::clamp(platform.x + offset, left, right);
 292      return {{x, platform.y - 28.0f, 26, 28}, left, right};
 295  void addPatrol(Level& level, std::size_t index, float offset) {
 296      if (index < level.platforms.size()) level.enemies.push_back(patrolOn(level.platforms[index], offset));
 299  // 某块平台是不是断桥（踩上去会坍塌）。断桥上不允许摆放任何东西。
 300  bool isFragileIndex(const Level& level, std::size_t index) {
 301      for (const auto& piece : level.fragile)
 302          if (piece.index == index) return true;
 303      return false;
 306  // 判断某个矩形是否压在断桥上：水平范围相交，且垂直方向处在桥面或桥面上方的机关高度内。
```


### L307–318

对每条有效断桥记录取平台。水平投影重叠且物件与台面上方 300 至下方 4 的带状区域有交集就返回真，故悬空机关也可能被清掉。没有匹配才返回假。

```cpp
 307  bool standsOnFragile(const Level& level, const Rect& body) {
 308      for (const auto& piece : level.fragile) {
 309          if (piece.index >= level.platforms.size()) continue;
 310          const Rect& bridge = level.platforms[piece.index];
 311          const bool overBridge = body.right() > bridge.x && body.x < bridge.right();
 312          if (overBridge && body.y < bridge.y + 4.0f && body.bottom() > bridge.y - 300.0f) return true;
 314      return false;
 317  // 断桥清理：门、旗帜、怪物、各类机关与金币都不能落在会坍塌的平台上；
 318  // 最后一个平台承载终点门，必须保持实体，因此也从断桥名单里剔除。
```


### L319–347

删除末台及越界断桥，保证终点支撑。泛型 purge 以 body 调 L307，remove_if 先移动要保留的项，erase 真正缩短容器。敌、激光、锯、炮、拳、落刺、上排、币各执行一次。旗本身是 Rect，故单独写谓词。holdsCampaignFlag 只比较水平投影。

```cpp
 319  void sanitizeFragile(Level& level) {
 320      level.fragile.erase(std::remove_if(level.fragile.begin(), level.fragile.end(),
 321          [&](const FragilePlatform& piece) { return piece.index + 1 >= level.platforms.size(); }),
 322          level.fragile.end());
 323      auto purge = [&](auto& props) {
 324          props.erase(std::remove_if(props.begin(), props.end(),
 325              [&](const auto& prop) { return standsOnFragile(level, prop.body); }), props.end());
 327      purge(level.enemies);
 328      purge(level.lasers);
 329      purge(level.saws);
 330      purge(level.cannons);
 331      purge(level.fists);
 332      purge(level.fallingSpikes);
 333      purge(level.overheadTraps);
 334      purge(level.coins);
 335      // 旗帜已经在挑选阶段跳过断桥，这里只需处理意外落到桥面上的矩形。
 336      level.checkpoints.erase(std::remove_if(level.checkpoints.begin(), level.checkpoints.end(),
 337          [&](const Rect& flag) { return standsOnFragile(level, flag); }), level.checkpoints.end());
 340  // 判断某块平台是否已有存档旗帜：供旗帜生成后的末段威胁补齐跳过旗帜同台，避免新增威胁压住重生点。
 341  bool holdsCampaignFlag(const Level& level, const Rect& platform) {
 342      for (const auto& flag : level.checkpoints)
 343          if (flag.right() > platform.x && flag.x < platform.right()) return true;
 344      return false;
```

```cpp
 347  // 从已定型的前两块推算下一块顶面。触及视口边界时反向修正，不消耗随机数。
```


<a id="c15l348"></a>
### L348–362

用前一块 y 生成允许范围，上升最多 62、下降最多 65，同时守住 240–528。先夹目标。尚无三块时直接返回。否则三块高差至少 24 才能沿用，竞技场入口另需与前块差至少 24。不够就朝与上一段相反方向试 28，超界再换方向。

```cpp
 348  float nextRoadHeight(const std::vector<Rect>& platforms, std::size_t index, float wanted, bool arenaEntry = false) {
 349      const float last = platforms[index - 1].y;
 350      const float low = std::max(240.0f, last - 62.0f);
 351      const float high = std::min(528.0f, last + 65.0f);
 352      const float y = std::clamp(wanted, low, high);
 353      if (index < 2) return y;
 354      const float earlier = platforms[index - 2].y;
 355      if (std::max({earlier, last, y}) - std::min({earlier, last, y}) >= 24.0f &&
 356          (!arenaEntry || std::abs(y - last) >= 24.0f)) return y;
 357      const float step = last >= earlier ? -28.0f : 28.0f;
 358      const float alternate = last + step;
 359      return alternate >= low && alternate <= high ? alternate : last - step;
 362  // 教学关预置了绝对坐标的尖刺与顶部机关，其余机关和敌人在台面定型后才按台面生成。
```


### L363–390

教学台面改变高度时，按物件左端是否落在台宽内移动地刺和上排。位图只扫描低十位。空台阶指针走教学分支，从第二块起逐块限高，先用新旧差移动附属物再覆盖台面 y。

```cpp
 363  void snapBaseProps(Level& level, const Rect& platform, float offsetY) {
 364      if (offsetY == 0) return;
 365      auto followPlatform = [&](Rect& body) {
 366          if (body.x >= platform.x && body.x < platform.right()) body.y += offsetY;
 368      for (auto& spike : level.spikes) followPlatform(spike);
 369      for (auto& trap : level.overheadTraps) followPlatform(trap.body);
 372  // 套用身份卡：先登记断桥位，再把第 1 块起的开局平台整体换成这张台阶表。
 373  // 只有第 0 块出生台保持教学关的位置（弹簧与高路的入口正好压在它上面），
 374  // 从第 1 块落脚板开始全部由台阶表决定：起跳距离、抬升高度、板面宽窄逐关不同，
 375  // 玩家一进关跳的第一下就和别的关不一样。
 376  // 台阶表的第 1、2 项固定是“第一块落脚板”和“第二块板”，它们必须给 x≈560~660 留出落脚面，
 377  // 星羽支线从高路右沿跳下来就落在那一段上。
 378  void buildBaseLayout(Level& level, const StageSpec& spec) {
 379      for (std::size_t index = 0; index < 10; ++index)
 380          if (spec.fragileBase & (1u << index)) level.fragile.push_back({index});
 381      // 教学关保留原台面的水平位置，并将旧机关吸附到修正后的台面。
 382      if (spec.steps == nullptr) {
 383          for (std::size_t i = 1; i < level.platforms.size(); ++i) {
 384              Rect& p = level.platforms[i];
 385              const float y = nextRoadHeight(level.platforms, i, p.y);
 386              snapBaseProps(level, p, y - p.y);
 387              p.y = y;
 389          return;
```


<a id="c15l391"></a>
### L391–404

有台阶表时平台和分数都只留第一项。按表从上一块右缘累计 x，y 走限高，宽度至少 80。每块厚 24、分值 200。与文件开头注释对照，实际 resize(1) 并没有保留第二块原台。

```cpp
 391      level.platforms.resize(1);
 392      level.platformScores.resize(1);
 393      for (int i = 0; i < spec.stepCount; ++i) {
 394          const BaseStep& step = spec.steps[i];
 395          const Rect& previous = level.platforms.back();
 396          const float x = previous.right() + static_cast<float>(step.gap);
 397          const float y = nextRoadHeight(level.platforms, level.platforms.size(), static_cast<float>(step.y));
 398          const float w = std::max(80.0f, static_cast<float>(step.width));
 399          level.platforms.push_back({x, y, w, 24});
 400          level.platformScores.push_back(200);
 404  // 扩展段只负责铺路：先生成全部平台与断桥标记，机关、巡逻怪与后置动态旗帜随后分阶段独立装配。
```


<a id="c15l405"></a>
### L405–423

每逢章节号是五的倍数，末三块作为竞技场。间距和宽度按余三取，通常高度按余六。进入跑道那块改用末项的高度序号且启用特殊高差约束，再后两块继承 y。每块 250 分。

```cpp
 405  void buildCampaignExpansion(Level& level, const StageSpec& spec, int stage) {
 406      const bool arena = (stage + 1) % 5 == 0;
 407      const int arenaStart = spec.count - 3;
 408      for (int i = 0; i < spec.count; ++i) {
 409          const float spacing = spec.gaps[i % 3];
 410          const float x = level.platforms.back().right() + spacing;
 411          // 跑道入口预留一次真实高差，只有最后三块彼此之间可以全平。
 412          float y = level.platforms.back().y;
 413          if (!arena || i <= arenaStart) {
 414              const bool enteringRunway = arena && i == arenaStart;
 415              const int heightStep = enteringRunway ? spec.count - 1 : i;
 416              y = nextRoadHeight(level.platforms, level.platforms.size(),
 417                  static_cast<float>(spec.heights[heightStep % 6]), enteringRunway);
 419          const float width = spec.widths[i % 3];
 420          level.platforms.push_back({x, y, width, 24});
 421          level.platformScores.push_back(250);
 422          // 断桥类关卡在扩展段掺入踩踏后坍塌的平台；它们在挑选旗帜之前加入，
 423          // 让第二面旗帜自动避开这些会消失的落脚点。最后一块平台承载终点门，永远保持实体。
```


### L424–445

第二关每三块取余二，第十二关取余零，末块例外。写入的是刚追加平台的全局下标。末台宽至少 220。机关偏移以宽的 35% 为下限候选并夹在 64–96，右端尽量留 44，窄台也保证 clamp 上界不低于下界。

```cpp
 424          const bool brittleStage = stage == 1 || stage == 11;
 425          const bool brittleSlot = stage == 1 ? (i % 3 == 2) : (i % 3 == 0);
 426          if (brittleStage && brittleSlot && i + 1 < spec.count) level.fragile.push_back({level.platforms.size() - 1});
 428      // 终点平台统一加宽，保证“终点门 + 可选 BOSS + 收尾落脚点”放得下。
 429      level.platforms.back().w = std::max(level.platforms.back().w, 220.0f);
 432  // 机关在平台上的横向落点：既要避开“从左边起跳后约 30~40 像素的落地区”，
 433  // 又要给撤退留出余地，所以按平台宽度的比例摆放，再夹进安全区间。
 434  // 宽平台上机关落在中间，窄平台上贴着右端，落点永远在玩家脚下之外。
 435  float hazardOffset(const Level& level, std::size_t index, float fraction) {
 436      if (index >= level.platforms.size()) return 0.0f;
 437      const float w = level.platforms[index].w;
 438      const float low = std::min(96.0f, std::max(64.0f, w * 0.35f));
 439      const float high = std::max(low, w - 44.0f);
 440      return std::clamp(w * fraction, low, high);
 443  // 开局段机关：每关只摆自己的一两种招牌机关，数量与位置都贴合该关的主题。
 444  // 平台宽窄逐关不同，所以机关的横向落点一律用 hazardOffset() 按比例算，避免压住落地区。
 445  // difficulty 是 1~5 的难度档：第 4 档起追加光柱，第 5 档再加一排倒挂尖刺，让后段关卡从起步区就施压。
```


<a id="c15l446"></a>
### L446–462

下列 case 以关卡下标分派，break 只结束本关选择。每个 add 调用依次给关卡、平台下标、局部偏移，尾参按 L233–296 的图例读。第一关无新增，第二关只在 8 加一对，第三关 4 放刺，1、3、6、9 先放巡逻者。

```cpp
 446  void addBaseHazards(Level& level, int stage, int difficulty) {
 447      switch (stage) {
 448      case 0:
 449          // 小试牛刀：只保留地面尖刺，给新手留出观察和起跳的空间。
 450          break;
 451      case 1:
 452          // 断桥危机：专注跳过断桥，地刺只放在实体平台。
 453          addSpikePair(level, 8, hazardOffset(level, 8, 0.55f));
 454          break;
 455      case 2:
 456          // 敌人来袭：高台平原，宽平台容纳正面战斗，断桥让玩家无法一直停在原处。
 457          addSpikePair(level, 4, hazardOffset(level, 4, 0.62f));
 458          addPatrol(level, 1, 55.0f);
 459          addPatrol(level, 3, hazardOffset(level, 3, 0.45f));
 460          addPatrol(level, 6, hazardOffset(level, 6, 0.45f));
 461          addPatrol(level, 9, hazardOffset(level, 9, 0.42f));
 462          break;
```


### L463–475

第四关四束激光使用不同偏移时间，第一束 t=0 时亮，第二束 1.8 已超出 1.3 的亮窗。第 3 台另有人。第五关第 6 台的光束周期四秒亮一秒，另一人放第 3 台。

```cpp
 463  case 3:
 464      // 小心激光：锯齿窄柱，四束错峰光柱插在柱间，第一束固定在 x=430 作为教学窗口。
 465      addLaser(level, 1, 90.0f, 3.4f, 1.2f, 0.0f);
 466      addLaser(level, 4, hazardOffset(level, 4, 0.5f), 3.8f, 1.3f, 1.8f);
 467      addLaser(level, 6, hazardOffset(level, 6, 0.5f), 3.6f, 1.2f, 0.7f);
 468      addLaser(level, 8, hazardOffset(level, 8, 0.5f), 3.8f, 1.1f, 2.0f);
 469      addPatrol(level, 3, hazardOffset(level, 3, 0.4f));
 470      break;
 471  case 4:
 472      // 终章：瘫坐眩晕：竞技场前的宽跑道，用上一关的激光热身。
 473      addLaser(level, 6, hazardOffset(level, 6, 0.72f), 4.0f, 1.0f, 2.0f);
 474      addPatrol(level, 3, hazardOffset(level, 3, 0.45f));
 475      break;
```


### L476–498

第六关 2、5、8 放炮，间隔依次 2.6、2.8、2.4 秒，6 上方两枚固定刺。第七关把同三处换成拳头，6 放巡逻者。第八关 2、5 各三枚倒刺，4、6 落刺，8 巡逻，9 激光。

```cpp
 476  case 5:
 477      // 水平弹幕：一条分段错高的长桥，三门炮台按周期平射，考验贴地冲刺。
 478      addCannon(level, 2, 90.0f, 2.6f);
 479      addCannon(level, 5, 150.0f, 2.8f);
 480      addCannon(level, 8, 130.0f, 2.4f);
 481      addCeilingGroup(level, 6, 120.0f, 2);
 482      break;
 483  case 6:
 484      // 隐藏拳头：一级级往上抬的窄台阶，地板里的拳头把角色直接弹到更高一层。
 485      addFist(level, 2, 104.0f);
 486      addFist(level, 5, hazardOffset(level, 5, 0.72f));
 487      addFist(level, 8, hazardOffset(level, 8, 0.72f));
 488      addPatrol(level, 6, hazardOffset(level, 6, 0.4f));
 489      break;
 490  case 7:
 491      // 伏击林径：两道山脊，在断桥前安排倒挂尖刺与预警落刺。
 492      addCeilingGroup(level, 2, 112.0f, 3);
 493      addCeilingGroup(level, 5, hazardOffset(level, 5, 0.55f), 3);
 494      addFallingSpike(level, 4, hazardOffset(level, 4, 0.4f));
 495      addFallingSpike(level, 6, hazardOffset(level, 6, 0.45f));
 496      addPatrol(level, 8, hazardOffset(level, 8, 0.45f));
 497      addLaser(level, 9, hazardOffset(level, 9, 0.55f), 3.6f, 1.0f, 1.4f);
 498      break;
```


### L499–526

第九关 3、7 亮灭光束配合 5、8 横移锯，4 弹起、9 落刺。第十关 4 的锯左右各走 44，8 每 3.6 秒开炮，6 为巡逻候选。第十一关 4 至 6 连续落刺，第十二关只保留 4 与 6，两关都在 8 铺双刺。

```cpp
 499  case 8:
 500      // 霓虹回廊：中间一座小山，窄台上锯轮与光柱交替，先在起步区体会一次完整节奏。
 501      addLaser(level, 3, hazardOffset(level, 3, 0.35f), 3.4f, 1.0f, 0.5f);
 502      addSaw(level, 5, 30.0f, 30.0f, 1.6f);
 503      addLaser(level, 7, hazardOffset(level, 7, 0.35f), 3.8f, 0.9f, 1.6f);
 504      addSaw(level, 8, 24.0f, 32.0f, 1.3f);
 505      addFist(level, 4, hazardOffset(level, 4, 0.65f));
 506      addFallingSpike(level, 9, hazardOffset(level, 9, 0.55f));
 507      break;
 508  case 9:
 509      // 熔心终局：V 形深谷，落差最大，用锯轮与炮台填住谷底。
 510      addSaw(level, 4, 32.0f, 44.0f, 1.2f);
 511      addCannon(level, 8, hazardOffset(level, 8, 0.6f), 3.6f);
 512      addPatrol(level, 6, hazardOffset(level, 6, 0.45f));
 513      break;
 514  case 10:
 515      // 苍崖逐风：八级连续登高，崖壁不断落刺；平台已经很窄，只在低处布机关。
 516      addFallingSpike(level, 4, hazardOffset(level, 4, 0.35f));
 517      addFallingSpike(level, 5, hazardOffset(level, 5, 0.35f));
 518      addFallingSpike(level, 6, hazardOffset(level, 6, 0.35f));
 519      addSpikePair(level, 8, hazardOffset(level, 8, 0.6f));
 520      break;
 521  case 11:
```

```cpp
 522  // 残桥悬梯：下坠的残梯，脆板与落刺同时逼你保持移动。
 523  addFallingSpike(level, 4, hazardOffset(level, 4, 0.4f));
 524  addFallingSpike(level, 6, hazardOffset(level, 6, 0.4f));
 525  addSpikePair(level, 8, hazardOffset(level, 8, 0.6f));
 526  break;
```


### L527–558

第十三关 3、5、6 顺次锯、光、落刺，2、7 巡逻。第十四关 3 和 7 各有左右两束，组内相位差 1.6 秒，4 巡逻。末关按 3、5、7、8 放炮、光、锯、落刺。难度达到四额外尝试 6 的激光，五再尝试 3 的倒刺，后续可能被限额裁掉。

```cpp
 527  case 12:
 528      // 暗林猎场：宽台与窄杵交替，敌人 + 三种陷阱混编，开局就给出“先清再走”的提示。
 529      addSaw(level, 3, hazardOffset(level, 3, 0.5f), 24.0f, 1.5f);
 530      addLaser(level, 5, hazardOffset(level, 5, 0.5f), 3.6f, 1.0f, 1.0f);
 531      addFallingSpike(level, 6, hazardOffset(level, 6, 0.45f));
 532      addPatrol(level, 2, hazardOffset(level, 2, 0.35f));
 533      addPatrol(level, 7, hazardOffset(level, 7, 0.35f));
 534      break;
 535  case 13:
 536      // 光栅深井：整段沉进井里，两对光栅相位彼此错开，只能等同一个窗口。
 537      addLaser(level, 3, hazardOffset(level, 3, 0.3f), 3.2f, 0.9f, 0.0f);
 538      addLaser(level, 3, hazardOffset(level, 3, 0.72f), 3.2f, 0.9f, 1.6f);
 539      addLaser(level, 7, hazardOffset(level, 7, 0.3f), 3.6f, 0.8f, 0.8f);
 540      addLaser(level, 7, hazardOffset(level, 7, 0.72f), 3.6f, 0.8f, 2.4f);
 541      addPatrol(level, 4, hazardOffset(level, 4, 0.4f));
 542      break;
 543  default:
 544      // 终焉：封禁王座：开局段把五类机关各摆一次，作为最终综合考验的预告。
 545      addCannon(level, 3, hazardOffset(level, 3, 0.55f), 2.8f);
 546      addLaser(level, 5, hazardOffset(level, 5, 0.35f), 3.8f, 1.0f, 1.0f);
 547      addSaw(level, 7, 30.0f, 40.0f, 1.4f);
 548      addFallingSpike(level, 8, hazardOffset(level, 8, 0.5f));
 549      break;
```

```cpp
 551      // 难度递进：第 4 档起在开局段补一束光柱，第 5 档再加一排倒挂尖刺。
 552      // 前 3 档（第 1~9 关）保持各自的招牌机关，不加额外压力，教学节奏不变。
 553      if (difficulty >= 4) addLaser(level, 6, hazardOffset(level, 6, 0.55f), 3.6f, 1.1f, 1.2f);
 554      if (difficulty >= 5) addCeilingGroup(level, 3, hazardOffset(level, 3, 0.4f), 3);
 557  // 扩展段机关：新机关优先演示，已学过的机关穿插在其他平台上。
 558  // difficulty 是 1~5 的难度档：第 4 档起在中段补光柱，第 5 档把光柱加密一倍。
```


### L559–586

从 first 起遍历扩展台，排除断桥、末块、进入终点前安全距离的块。首领留 420，其余 180。局部编号 i 由全局下标减 first。第一关偶数位放 120 分双刺，第二关每三块余一放双刺，第三关同余放刺，其余未预留位置放巡逻。总装 L1328 先清过旗，reserved 取决于当时布局。

```cpp
 559  void addCampaignHazards(Level& level, int stage, int difficulty, std::size_t first) {
 560      // 非 BOSS 关将终点门前强制安全区从 420 像素收紧至 180 像素，避免末段出现长距离无威胁真空；
 561      // BOSS 关仍保留 420 像素竞技场缓冲，防止常规炮台或光柱干扰终局 BOSS 对决。
 562      const float goalSafeMargin = level.boss ? 420.0f : 180.0f;
 563      // 扩展段从开局台阶表之后开始（first 由 campaign() 按实际块数算好）；
 564      // i 用于让机关按“段序”错开摆放，不依赖绝对下标。
 565      for (std::size_t index = first; index < level.platforms.size(); ++index) {
 566          // 断桥上什么都不能有：整段跳过，连怪物密度也不往这里补。
 567          if (isFragileIndex(level, index)) continue;
 568          const Rect platform = level.platforms[index];
 569          // 终点平台以及终点前安全留白内不摆常规机关，保证进门结算落脚区干净。
 570          if (index + 1 >= level.platforms.size() || platform.right() > level.goal.x - goalSafeMargin) continue;
 571          const std::size_t i = index - first;
 572          const bool reserved = holdsCampaignFlag(level, platform);
 573          switch (stage) {
 574          case 0:
 575              // 小试牛刀：每两段一组缩地刺，节奏放到最慢。
 576              if (i % 2 == 0) addSpikePair(level, index, 90.0f, 120);
 577              break;
 578          case 1:
 579              // 断桥危机：在相隔较远的实体台上放地刺。
 580              if (i % 3 == 1) addSpikePair(level, index, 90.0f);
 581              break;
```

```cpp
 582  case 2:
 583      // 敌人来袭：在巡逻战之间安排地刺，给玩家留出起跳距离。
 584      if (i % 3 == 1) addSpikePair(level, index, platform.w * 0.55f);
 585      else if (!reserved) addPatrol(level, index, platform.w * 0.35f);
 586      break;
```


### L587–611

第四关偶数位放错相激光，余四为一放刺；第五关余四为零放刺、为二放光。第六关多条 if 可同时生效，偶数炮、余三为一双倒刺，编号 3 加光、5 加刺。第七关用互斥分支，偶数拳，1、3、5 为刺、光、炮。

```cpp
 587  case 3:
 588      // 小心激光：每两段一束光柱，相位逐段推进，形成连续的光门节奏。
 589      if (i % 2 == 0) addLaser(level, index, platform.w * 0.5f, 3.4f, 1.0f, static_cast<float>(i) * 0.6f);
 590      else if (i % 4 == 1) addSpikePair(level, index, platform.w * 0.55f);
 591      break;
 592  case 4:
 593      // 瘫坐眩晕：地刺与激光之间留一块缓冲台，便于躲开文字。
 594      if (i % 4 == 0) addSpikePair(level, index, platform.w * 0.55f);
 595      if (i % 4 == 2) addLaser(level, index, platform.w * 0.55f, 3.8f, 1.0f, i * 0.5f);
 596      break;
 597  case 5:
 598      // 水平弹幕：长桥上每隔一段架一门炮台，需要卡着炮击间隔冲刺。
 599      if (!reserved && i % 2 == 0) addCannon(level, index, platform.w - 44.0f, 2.6f);
 600      if (i % 3 == 1) addCeilingGroup(level, index, platform.w * 0.5f, 2);
 601      if (i == 3) addLaser(level, index, platform.w * 0.55f, 3.6f, 1.0f, 1.2f);
 602      if (i == 5) addSpikePair(level, index, platform.w * 0.55f);
 603      break;
 604  case 6:
 605      // 隐藏拳头：每两段埋一个拳头，踩中直接飞过下一段间距，落点靠空中修正。
 606      // 拳头必须避开落点（平台左端约 25~50 像素），否则玩家每次落地都会被弹飞。
 607      if (i % 2 == 0) addFist(level, index, std::max(84.0f, platform.w * 0.6f));
 608      else if (i == 1) addSpikePair(level, index, platform.w * 0.55f);
 609      else if (i == 3) addLaser(level, index, platform.w * 0.55f, 3.6f, 1.0f, 0.6f);
```

```cpp
 610  else if (i == 5) addCannon(level, index, platform.w - 44.0f, 3.0f);
 611  break;
```


### L612–639

第八关偶数三倒刺，余三为二另放落刺，1、3、7 单独加刺、拳、炮。第九关偶数光与奇数锯交替。第十关只在 1、5 补锯和炮。第十一关奇数落刺，三的倍数双倒刺。第十二关余三为一落刺、为二双地刺。

```cpp
 612  case 7:
 613      // 伏击林径：头顶机关的空档穿插地面机关。
 614      if (i % 2 == 0) addCeilingGroup(level, index, platform.w * 0.4f, 3);
 615      if (i % 3 == 2) addFallingSpike(level, index, platform.w * 0.6f);
 616      if (i == 1) addSpikePair(level, index, platform.w * 0.55f);
 617      if (i == 3) addFist(level, index, platform.w * 0.6f);
 618      if (i == 7) addCannon(level, index, platform.w - 44.0f, 3.0f);
 619      break;
 620  case 8:
 621      // 霓虹回廊：窄台上锯轮与光柱交替出现，站位必须精确。
 622      if (i % 2 == 0) addLaser(level, index, platform.w * 0.6f, 3.6f, 0.8f, static_cast<float>(i) * 0.5f);
 623      else addSaw(level, index, platform.w * 0.5f, 26.0f, 1.7f);
 624      break;
 625  case 9:
 626      // 熔心终局：锯轮和炮台隔开四块台面，后方留出调整落点和还击的空间。
 627      if (i == 1) addSaw(level, index, platform.w - 60.0f, 30.0f, 1.4f);
 628      if (i == 5) addCannon(level, index, platform.w - 44.0f, 3.6f);
 629      break;
 630  case 10:
 631      // 苍崖逐风：连续登高的崖壁上落刺不断，越往上越密。
 632      if (i % 2 == 1) addFallingSpike(level, index, platform.w * 0.5f);
 633      if (i % 3 == 0) addCeilingGroup(level, index, platform.w - 70.0f, 2);
 634      break;
```

```cpp
 635  case 11:
 636      // 残桥悬梯：一路下坠的残梯中夹着落刺，踩上脆板要立刻起跳。
 637      if (i % 3 == 1) addFallingSpike(level, index, platform.w * 0.4f);
 638      if (i % 3 == 2) addSpikePair(level, index, platform.w * 0.55f, 120);
 639      break;
```


### L640–663

十三关按余二、三、四独立决定倒刺、落刺和巡逻。十四关偶数位在台宽 30%、70% 放双光，相差半周期。末关三块一轮炮、光、锯，奇数还加落刺。

```cpp
 640      case 12:
 641          // 暗林猎场：巡逻者、树冠倒刺与落刺混合的狩猎场。
 642          if (i % 2 == 0) addCeilingGroup(level, index, platform.w * 0.45f, 2);
 643          if (i % 3 == 1) addFallingSpike(level, index, platform.w * 0.3f);
 644          if (i % 4 == 2 && !reserved) addPatrol(level, index, platform.w * 0.5f);
 645          break;
 646      case 13:
 647          // 光栅深井：井底的双列光栅，只有在两束同时熄灭的瞬间才能穿过。
 648          if (i % 2 == 0) {
 649              addLaser(level, index, platform.w * 0.3f, 3.0f, 0.9f, static_cast<float>(i) * 0.4f);
 650              addLaser(level, index, platform.w * 0.7f, 3.0f, 0.9f, static_cast<float>(i) * 0.4f + 1.5f);
 652          break;
 653      default:
 654          // 终焉：王座台阶把前面用过的机关各取一点，作为最后的综合考验。
 655          if (i % 3 == 0) addCannon(level, index, platform.w - 44.0f, 2.8f);
 656          else if (i % 3 == 1) addLaser(level, index, platform.w * 0.45f, 3.8f, 1.0f, static_cast<float>(i) * 0.3f);
 657          else addSaw(level, index, platform.w * 0.55f, 30.0f, 1.5f);
 658          if (i % 2 == 1) addFallingSpike(level, index, platform.w * 0.75f);
 659          break;
 662  // 难度递进：第 4 档起在扩展段每隔一段补一束光柱，第 5 档再加密一倍，
 663  // 让后段关卡的中段变成连续的“光门”，前段关卡完全不受影响。
```


### L664–675

难度四以上再扫一次相同的有效扩展台。四档每三块余一、五档每两块余一在 35% 处放光，相位随 i 增长。不能只看第一轮推断最终机关数。

```cpp
 664      if (difficulty < 4) return;
 665      for (std::size_t index = first; index < level.platforms.size(); ++index) {
 666          if (isFragileIndex(level, index)) continue;
 667          const Rect platform = level.platforms[index];
 668          if (index + 1 >= level.platforms.size() || platform.right() > level.goal.x - goalSafeMargin) continue;
 669          const std::size_t i = index - first;
 670          const bool wanted = difficulty >= 5 ? (i % 2 == 1) : (i % 3 == 1);
 671          if (wanted) addLaser(level, index, platform.w * 0.35f, 3.4f, 1.0f, static_cast<float>(i) * 0.35f + 0.9f);
 675  // 旗台与左右各一台组成禁放区；其外还要检查弹道是否可能从任意巡逻位置穿过旗帜。
```


### L676–686

旗保护区存旗 x、地面高度和左右邻区边界。威胁水平覆盖邻区直接拒绝。更远时检查 x−650 到 x+686 与地面上 56、下 16 范围，超出则放行。否则无方向限制的敌人算威胁，炮还要看朝向是否可能打到旗。

```cpp
 676  struct FlagZone {
 677      float x, ground, leftEdge, rightEdge;
 679      bool threatenedBy(float left, float right, const Rect& body, int direction = 0) const {
 680          if (right > leftEdge && left < rightEdge) return true;
 681          // 旗帜与角色宽 24、炮口左偏 12，右侧放宽到 +686 以覆盖整段 650 像素射程与旗面宽度。
 682          if (right < x - 650.0f || left > x + 686.0f ||
 683              body.bottom() < ground - 56.0f || body.y > ground + 16.0f) return false;
 684          return direction == 0 || (direction > 0 ? left <= x + 24.0f : right >= x);
```


### L687–721

敌人取实际身体与整个巡逻区的并集，炮取固定身体与方向。保护区向两边各扩一平台，在首尾截住下标。对每面旗找到水平完全包含它的平台就停止内层搜索。模板 safeForFlags 用 none_of 要求没有任何旗判危险。

```cpp
 687      bool unsafe(const Enemy& enemy) const {
 688          return threatenedBy(std::min(enemy.left, enemy.body.x),
 689              std::max(enemy.right + enemy.body.w, enemy.body.right()), enemy.body);
 692      bool unsafe(const HorizontalCannon& cannon) const {
 693          return threatenedBy(cannon.body.x, cannon.body.right(), cannon.body, cannon.direction);
 697  FlagZone flagZone(const Level& level, std::size_t i, float x) {
 698      return {x, level.platforms[i].y, level.platforms[i == 0 ? 0 : i - 1].x,
 699          level.platforms[std::min(i + 1, level.platforms.size() - 1)].right()};
 702  std::vector<FlagZone> checkpointZones(const Level& level) {
 703      std::vector<FlagZone> zones;
 704      for (const Rect& flag : level.checkpoints) {
 705          for (std::size_t i = 0; i < level.platforms.size(); ++i) {
 706              const Rect& p = level.platforms[i];
 707              if (flag.x >= p.x && flag.right() <= p.right()) {
 708                  zones.push_back(flagZone(level, i, flag.x));
 709                  break;
 713      return zones;
 716  template<class Threat>
 717  bool safeForFlags(const std::vector<FlagZone>& zones, const Threat& threat) {
 718      return std::none_of(zones.begin(), zones.end(), [&](const FlagZone& z) { return z.unsafe(threat); });
 721  // 用出生点和终点作为两端边界，按候选落点到最近巡逻中心的距离选址。
```


### L722–747

候选点在台宽 55%，先取距出生点和门的较小值，再与每个巡逻区中心距离取小。max_element 挑“最近邻也最远”的位置。恢复区从前台左端到本台右端，若含锯中心或炮台就算占用，调用时下标必须大于零。

```cpp
 722  auto mostIsolatedPlatform(const Level& level, const std::vector<std::size_t>& candidates) {
 723      auto spacing = [&](std::size_t index) {
 724          const Rect& p = level.platforms[index];
 725          const float x = p.x + p.w * 0.55f;
 726          float gap = std::min(x - level.spawnX, level.goal.x - x);
 727          for (const auto& enemy : level.enemies)
 728              gap = std::min(gap, std::abs(x - (enemy.left + enemy.right + enemy.body.w) * 0.5f));
 729          return gap;
 731      return std::max_element(candidates.begin(), candidates.end(),
 732          [&](auto a, auto b) { return spacing(a) < spacing(b); });
 735  // 第十关每处锯轮或炮台都留出本台和下一台，补怪与旗帜迁移时同时避开。
 736  bool inRecoveryZone(const Level& level, std::size_t index) {
 737      const float left = level.platforms[index - 1].x;
 738      const float right = level.platforms[index].right();
 739      for (const auto& saw : level.saws)
 740          if (saw.originX >= left && saw.originX < right) return true;
 741      for (const auto& cannon : level.cannons)
 742          if (cannon.body.x >= left && cannon.body.x < right) return true;
 743      return false;
 746  // 数量兜底：沿主路中段向后均匀补足到目标怪物数。
 747  // 出生区与星羽支线回落平台（前 3 块平台）留出安全区，断桥不摆巡逻者；非 BOSS 关终点前安全区收紧至 180 像素。
```


### L748–765

已达目标就跳过。候选从下标 3 到倒数第二，拒绝断桥、第十关恢复区、窄于 96、距出生不足 300、离门太近、持旗或威胁旗的点。再剔除当前已有敌身横向交叠的位置。

```cpp
 748  void ensureEnemyCount(Level& level, int stage, int target, const std::vector<FlagZone>& zones) {
 749      if (static_cast<int>(level.enemies.size()) >= target) return;
 750      const float goalSafeMargin = level.boss ? 420.0f : 180.0f;
 751      std::vector<std::size_t> candidates;
 752      for (std::size_t index = 3; index + 1 < level.platforms.size(); ++index) {
 753          if (isFragileIndex(level, index)) continue;
 754          const Rect& platform = level.platforms[index];
 755          if (stage == 9 && inRecoveryZone(level, index)) continue;
 756          if (platform.w < 96.0f) continue;
 757          if (platform.x < level.spawnX + 300.0f) continue;
 758          if (platform.right() > level.goal.x - goalSafeMargin) continue;
 759          if (holdsCampaignFlag(level, platform) || !safeForFlags(zones, patrolOn(platform, platform.w * 0.55f))) continue;
 760          const bool occupied = std::any_of(level.enemies.begin(), level.enemies.end(), [&](const Enemy& enemy) {
 761              return enemy.body.x < platform.right() && enemy.body.x + enemy.body.w > platform.x;
 762          });
 763          if (!occupied) candidates.push_back(index);
 765      // 每次把下一只补到离已有巡逻中心最远的空台，按实际横距兼顾宽台和长断口。
```


### L766–783

每次重新评估最疏位置，放入后擦掉该候选。候选耗尽也会结束，所以 target 是目标而非保证。前四关形象固定为 2，第五到九在 1、2 间抽。第十一到十五抽到 0 的阈值从 60% 到 80%，未中以及第十关在 1、3 间抽。

```cpp
 766      while (!candidates.empty() && static_cast<int>(level.enemies.size()) < target) {
 767          const auto best = mostIsolatedPlatform(level, candidates);
 768          const std::size_t index = *best;
 769          addPatrol(level, index, level.platforms[index].w * 0.55f);
 770          candidates.erase(best);
 774  // 这里用玩家看到的关号，避免把第十关写成第十一关。前两关不会调用补怪。
 775  int rollStageAvatar(int stage) {
 776      const int number = stage + 1;
 777      if (number < 5) return 2;                          // 只有 Grok
 778      if (number < 10) return 1 + avatar(1);            // GPT、Grok
 779      if (number >= 11 && avatar(99) < 60 + (number - 11) * 5) return 0;
 780      return avatar(1) == 0 ? 1 : 3;                    // 第十关开始不再投放 Grok
 783  // 迁移、补怪后再保底，避免随机抽签让新角色或星级目标整关缺席。
```


### L784–796

非空才改首项。第 5、13、15 强制 1，第 10 强制 3，第 11、12 强制 0，最终分布不能只看随机函数。邻台判定要求水平交叠且纵向覆盖台顶上 300 到台底下 4 的范围。

```cpp
 784  void ensureFeaturedEnemies(Level& level, int number) {
 785      if (level.enemies.empty()) return;
 786      if (number == 5 || number == 13 || number == 15) level.enemies.front().avatar = 1;
 787      if (number == 10) level.enemies.front().avatar = 3;
 788      if (number == 11 || number == 12) level.enemies.front().avatar = 0;
 791  bool nearPlatformSurface(const Rect& surface, const Rect& hazard) {
 792      return hazard.right() > surface.x && hazard.x < surface.right() &&
 793          hazard.bottom() >= surface.y - 300.0f && hazard.y <= surface.bottom() + 4.0f;
 796  // 统计某块主路平台当前已占用的危险机关名额（上限 2），用于判断纯净度及末段补机关时不超预算。
```


### L797–816

空间限额按组计。遍历组内有效底座并并入其联动上排，只要其中一个靠近目标台就占一格。独立倒刺按枚计。锯按整个行程从中心减振幅至右缘加振幅计。

```cpp
 797  int countPlatformHazardSlots(const Level& level, std::size_t platformIndex, const SpikeActivity& groups) {
 798      if (platformIndex >= level.platforms.size()) return 0;
 799      const Rect& p = level.platforms[platformIndex];
 800      int total = 0;
 801      for (const auto& group : groups.traps) {
 802          bool present = false;
 803          for (auto idx : group.indices) {
 804              if (level.spikes[idx].w <= 0) continue;
 805              present |= nearPlatformSurface(p, level.spikes[idx]);
 806              for (const auto& trap : level.overheadTraps)
 807                  if (trap.style == TrapStyle::Crusher && trap.linkedSpike == idx && trap.body.w > 0)
 808                      present |= nearPlatformSurface(p, trap.body);
 810          total += present ? 1 : 0;
 812      for (const auto& trap : level.overheadTraps)
 813          if (trap.style == TrapStyle::Ceiling && trap.body.w > 0) total += nearPlatformSurface(p, trap.body) ? 1 : 0;
 814      for (const auto& saw : level.saws)
 815          if (saw.body.w > 0)
 816              total += nearPlatformSurface(p, {saw.originX - saw.range, saw.body.y, saw.body.w + 2.0f * saw.range, saw.body.h}) ? 1 : 0;
```


### L817–846

同一泛型循环统计激光、炮、拳和落刺，宽度无效的不算。新增物件可能横跨多台，因此逐台检查，碰到断桥或已有两格就拒绝。高路另查有效落刺与普通倒刺，达到二也拒绝。

```cpp
 817      auto countList = [&](const auto& items) {
 818          for (const auto& item : items)
 819              if (item.body.w > 0) total += nearPlatformSurface(p, item.body) ? 1 : 0;
 821      countList(level.lasers);
 822      countList(level.cannons);
 823      countList(level.fists);
 824      countList(level.fallingSpikes);
 825      return total;
 828  // 判断新增一个机关包围盒后，是否会让任何主路平台或高路平台超过单台 2 机关的预算（断桥预算为 0）。
 829  bool fitsHazardBudgetEverywhere(const Level& level, const Rect& candidateFootprint, const SpikeActivity& groups) {
 830      for (std::size_t i = 0; i < level.platforms.size(); ++i) {
 831          if (!nearPlatformSurface(level.platforms[i], candidateFootprint)) continue;
 832          if (isFragileIndex(level, i) || countPlatformHazardSlots(level, i, groups) >= 2) return false;
 834      for (const auto& sky : level.skyPlatforms) {
 835          if (!nearPlatformSurface(sky.body, candidateFootprint)) continue;
 836          int skyCount = 0;
 837          for (const auto& fs : level.fallingSpikes)
 838              if (fs.body.w > 0 && nearPlatformSurface(sky.body, fs.body)) ++skyCount;
 839          for (const auto& trap : level.overheadTraps)
 840              if (trap.style == TrapStyle::Ceiling && trap.body.w > 0 && nearPlatformSurface(sky.body, trap.body)) ++skyCount;
 841          if (skyCount >= 2) return false;
 843      return true;
 846  // 判断某块主路平台上是否已有巡逻敌人（含完整巡逻往返区间），有敌人的平台不立存档旗帜。
```


### L847–869

忽略死亡和空宽对象，横向取巡逻全程与当前身体并集，纵向只查台面附近。选旗排除末台、断桥、有敌台，左留 10，右留旗宽 24 加 10，并与调用者给的区间相交。空区间直接失败。

```cpp
 847  bool platformHasEnemy(const Level& level, std::size_t platformIndex) {
 848      if (platformIndex >= level.platforms.size()) return false;
 849      const Rect& p = level.platforms[platformIndex];
 850      for (const auto& enemy : level.enemies) {
 851          if (!enemy.alive || enemy.body.w <= 0) continue;
 852          const float left = std::min(enemy.left, enemy.body.x);
 853          const float right = std::max(enemy.right + enemy.body.w, enemy.body.right());
 854          if (right > p.x && left < p.right() && enemy.body.bottom() >= p.y - 36.0f && enemy.body.y <= p.bottom() + 4.0f)
 855              return true;
 857      return false;
 860  // 在候选实体平台上寻找无重叠机关/敌人的安全旗帜横坐标：避开伸缩刺随机触发圈、落刺下落柱、锯轮扫掠区与各类贴地机关。
 861  bool findSafeFlagX(const Level& level, std::size_t platformIndex, float preferredX, float minAllowedX, float maxAllowedX, float& outX, bool requireClear) {
 862      if (platformIndex + 1 >= level.platforms.size()) return false;
 863      if (isFragileIndex(level, platformIndex) || platformHasEnemy(level, platformIndex)) return false;
 864      const Rect& p = level.platforms[platformIndex];
 865      const float low = std::max(p.x + 10.0f, minAllowedX);
 866      const float high = std::min(p.right() - 34.0f, maxAllowedX);
 867      if (low > high) return false;
 869      // 单个威胁在同一高度的禁放范围是连续区间；若它覆盖两端，整台都无需逐点试探。
```


### L870–883

严格模式先用区间两端排查同时挡住两端的敌人或炮，再为具体位置重算保护区。即使放宽 requireClear，下面的局部几何检查仍然执行。

```cpp
 870  if (requireClear) {
 871      const auto left = flagZone(level, platformIndex, low);
 872      const auto right = flagZone(level, platformIndex, high);
 873      auto blocksPlatform = [&](const auto& threat) { return left.unsafe(threat) && right.unsafe(threat); };
 874      if (std::any_of(level.enemies.begin(), level.enemies.end(), blocksPlatform) ||
 875          std::any_of(level.cannons.begin(), level.cannons.end(), blocksPlatform)) return false;
 878  auto spotSafe = [&](float fx) {
 879      if (requireClear) {
 880          const FlagZone zone = flagZone(level, platformIndex, fx);
 881          for (const auto& e : level.enemies) if (zone.unsafe(e)) return false;
 882          for (const auto& c : level.cannons) if (zone.unsafe(c)) return false;
```


### L884–900

旗框 24×44 贴地。刺用宽 64 高 152 的保护框，激光左右各留 8，炮各留 12，拳各留 6 并只查脚边。锯按全行程再向四边扩大 4，避免复活瞬间安全但下一刻被扫过。

```cpp
 884  const Rect flag{fx, p.y - 44.0f, 24.0f, 44.0f};
 885  // 伸缩地刺最大随机触发半径为 15 像素，留出 20 像素安全余量保证重生不诱发尖刺。
 886  const Rect spikeGuard{fx - 20.0f, p.y - 152.0f, 64.0f, 152.0f};
 887  for (const auto& spike : level.spikes)
 888      if (spike.w > 0 && overlaps(spikeGuard, spike)) return false;
 889  for (const auto& laser : level.lasers)
 890      if (laser.body.w > 0 && overlaps({fx - 8.0f, flag.y, 40.0f, flag.h}, laser.body)) return false;
 891  for (const auto& cannon : level.cannons)
 892      if (cannon.body.w > 0 && overlaps({fx - 12.0f, flag.y, 48.0f, flag.h}, cannon.body)) return false;
 893  for (const auto& fist : level.fists)
 894      if (fist.body.w > 0 && overlaps({fx - 6.0f, p.y - 32.0f, 36.0f, 36.0f}, fist.body)) return false;
 895  for (const auto& saw : level.saws) {
 896      if (saw.body.w <= 0) continue;
 897      const Rect swept{saw.originX - saw.range - 4.0f, saw.body.y - 4.0f,
 898          saw.body.w + 2.0f * saw.range + 8.0f, saw.body.h + 8.0f};
 899      if (overlaps(flag, swept)) return false;
```


### L901–917

上排夹击取最大伸高，左右各扩 4；落刺从 homeY 一直查到台面且不短于自身，左右各扩 8。最后检查活敌人当下身体。全部未相交才是可接受的点。

```cpp
 901  for (const auto& trap : level.overheadTraps) {
 902      if (trap.body.w <= 0) continue;
 903      const float h = trap.style == TrapStyle::Crusher ? std::max(trap.body.h, trap.extendedHeight) : trap.body.h;
 904      if (overlaps(flag, {trap.body.x - 4.0f, trap.body.y, trap.body.w + 8.0f, h})) return false;
 906  // 落刺严格垂直下落，避开其垂直下落轨迹并留出 8 像素横向余量即可保证站在旗帜处绝不会被砸中。
 907  constexpr float FallMargin = 8.0f;
 908  for (const auto& fs : level.fallingSpikes) {
 909      if (fs.body.w <= 0) continue;
 910      const float dropH = std::max(fs.body.h, p.y - fs.homeY);
 911      if (overlaps(flag, {fs.body.x - FallMargin, fs.homeY, fs.body.w + 2.0f * FallMargin, dropH})) return false;
 913  for (const auto& enemy : level.enemies)
 914      if (enemy.alive && enemy.body.w > 0 && overlaps({fx - 8.0f, flag.y, 40.0f, flag.h}, enemy.body)) return false;
 915  return true;
```


### L918–933

先试夹进范围的理想点。失败则从左界每 4 px 扫一次，0.01 是浮点比较容差。用到原偏好点的距离选最近，严格小于才更新，同距保留更早项。成功才写出引用参数。

```cpp
 918      const float clamped = std::clamp(preferredX, low, high);
 919      if (spotSafe(clamped)) { outX = clamped; return true; }
 920      float bestX = low;
 921      float bestDist = 1.0e9f;
 922      bool found = false;
 923      for (float fx = low; fx <= high + 0.01f; fx += 4.0f) {
 924          const float candidate = std::min(fx, high);
 925          if (!spotSafe(candidate)) continue;
 926          const float dist = std::abs(candidate - preferredX);
 927          if (dist < bestDist) { bestDist = dist; bestX = candidate; found = true; }
 929      if (found) outX = bestX;
 930      return found;
 933  // 危险权重条目：记录每个平台、机关与巡逻敌人的中心横坐标及分值，用于计算累计危险比例。
```


### L934–948

危险节点有位置、权重和归属。reserve 只预留空间。每块台中心记一项，普通权一、断桥权二，下标用于 L1061；机关用 −1，不会被误判为候选台本身。

```cpp
 934  struct DangerNode {
 935      float x;
 936      int score;
 937      int platformOwner; // 平台自身条目记为对应下标，机关与敌人记为 -1
 940  // 汇总全关危险权重：实体平台 1 分，断桥 2 分，每个危险机关 +3 分，普通巡逻怪 +3 分，Claude 敌人 +5 分。
 941  std::vector<DangerNode> collectDangerNodes(const Level& level, const SpikeActivity& groups) {
 942      std::vector<DangerNode> nodes;
 943      nodes.reserve(level.platforms.size() + level.enemies.size() + groups.traps.size() + level.overheadTraps.size() +
 944          level.lasers.size() + level.saws.size() + level.cannons.size() + level.fists.size() + level.fallingSpikes.size());
 945      for (std::size_t i = 0; i < level.platforms.size(); ++i) {
 946          const Rect& p = level.platforms[i];
 947          nodes.push_back({p.x + p.w * 0.5f, isFragileIndex(level, i) ? 2 : 1, static_cast<int>(i)});
```


### L949–989

以极大左界、极小右界开始，逐项扩到有效底座和关联夹击范围。有效组只在合并中心记一次权三。独立倒刺、光、锯、炮、拳、落刺分别取中心记三，锯以原点而非瞬时位置计算。活敌取巡逻覆盖中心，形象 0 权五，其余三。

```cpp
 949  for (const auto& group : groups.traps) {
 950      float left = 1.0e9f, right = -1.0e9f;
 951      bool valid = false;
 952      for (auto idx : group.indices) {
 953          if (level.spikes[idx].w <= 0) continue;
 954          left = std::min(left, level.spikes[idx].x);
 955          right = std::max(right, level.spikes[idx].right());
 956          valid = true;
 957          for (const auto& trap : level.overheadTraps) {
 958              if (trap.style == TrapStyle::Crusher && trap.linkedSpike == idx && trap.body.w > 0) {
 959                  left = std::min(left, trap.body.x);
 960                  right = std::max(right, trap.body.right());
 964      if (valid) nodes.push_back({(left + right) * 0.5f, 3, -1});
 966  for (const auto& trap : level.overheadTraps)
 967      if (trap.style == TrapStyle::Ceiling && trap.body.w > 0)
 968          nodes.push_back({trap.body.x + trap.body.w * 0.5f, 3, -1});
 969  for (const auto& laser : level.lasers)
 970      if (laser.body.w > 0) nodes.push_back({laser.body.x + laser.body.w * 0.5f, 3, -1});
 971  for (const auto& saw : level.saws)
 972      if (saw.body.w > 0) nodes.push_back({saw.originX + saw.body.w * 0.5f, 3, -1});
 973  for (const auto& cannon : level.cannons)
 974      if (cannon.body.w > 0) nodes.push_back({cannon.body.x + cannon.body.w * 0.5f, 3, -1});
 975  for (const auto& fist : level.fists)
```

```cpp
 976          if (fist.body.w > 0) nodes.push_back({fist.body.x + fist.body.w * 0.5f, 3, -1});
 977      for (const auto& fs : level.fallingSpikes)
 978          if (fs.body.w > 0) nodes.push_back({fs.body.x + fs.body.w * 0.5f, 3, -1});
 979      for (const auto& enemy : level.enemies) {
 980          if (!enemy.alive || enemy.body.w <= 0) continue;
 981          const float cx = (std::min(enemy.left, enemy.body.x) + std::max(enemy.right + enemy.body.w, enemy.body.right())) * 0.5f;
 982          nodes.push_back({cx, enemy.avatar == 0 ? 5 : 3, -1});
 984      return nodes;
 987  // 在平台、断桥、机关与怪物全部就位后动态摆放两面存档旗帜：
 988  // 第一面保持在出生区安全实体平台；非 BOSS 关第二面按首旗至次旗累计危险分最接近全关总危险分的 55%～60% 选点；
 989  // BOSS 关第二面精准放置在 BOSS 警戒触发区（bossBody.x - 385）左侧最近且距终点至少 600 像素的安全实体平台上。
```


### L990–1013

先清旧旗，第一旗偏好 x=555。先严格再放宽，跳过出生台和最后一台，台左端超过 850 即结束；候选还须在门前至少 600。记录到偏好点的最小距离，严格轮找到就不放宽。

```cpp
 990  std::size_t placeCampaignCheckpoints(Level& level) {
 991      level.checkpoints.clear();
 992      constexpr float WantedFirstX = 555.0f;
 993      std::size_t firstPlatform = 0;
 994      float firstX = level.spawnX;
 995      float bestFirstDist = 1.0e9f;
 996      bool foundFirst = false;
 997      for (bool requireClear : {true, false}) {
 998          for (std::size_t i = 0; i + 1 < level.platforms.size(); ++i) {
 999              const Rect& p = level.platforms[i];
1000              if (p.x > 850.0f) break;
1001              if (i == 0) continue;
1002              float candidateX = 0.0f;
1003              if (!findSafeFlagX(level, i, WantedFirstX, 0.0f, level.goal.x - 600.0f, candidateX, requireClear)) continue;
1004              const float dist = std::abs(candidateX - WantedFirstX);
1005              if (dist < bestFirstDist) {
1006                  bestFirstDist = dist;
1007                  firstPlatform = i;
1008                  firstX = candidateX;
1009                  foundFirst = true;
1012          if (foundFirst) break;
```


### L1014–1030

找不到就夹在出生台边距内。旗高 44、宽 24。第二旗初始沿用第一旗位置但 found 为假。首领关不构造危险表，其他关求总权，最低取一防止除零。

```cpp
1014  if (!foundFirst) {
1015      firstPlatform = 0;
1016      firstX = std::clamp(WantedFirstX, level.platforms[0].x + 10.0f, level.platforms[0].right() - 34.0f);
1018  level.checkpoints.push_back({firstX, level.platforms[firstPlatform].y - 44.0f, 24.0f, 44.0f});
1020  std::size_t secondPlatform = firstPlatform;
1021  float secondX = firstX;
1022  bool foundSecond = false;
1024  // 同一次选址中地形不变，严格筛选与迁移兜底共用分组及权重。BOSS 关只看警戒线。
1025  const auto groups = level.boss ? SpikeActivity{} : SpikeActivity::tutorial(level.spikes);
1026  const auto nodes = level.boss ? std::vector<DangerNode>{} : collectDangerNodes(level, groups);
1027  int totalDanger = 0;
1028  for (const auto& node : nodes) totalDanger += node.score;
1029  totalDanger = std::max(1, totalDanger);
```


### L1031–1045

首领关从右往左找，至少比第一旗远 450，还要同时避开首领触发线加角色宽度以及门前 601 的距离。略过末台，第一个能放的位置即结束该轮。

```cpp
1031  for (bool requireClear : {true, false}) {
1032      if (level.boss) {
1033          // BOSS 警戒触发线为 bossBody.x - 385，同时满足距终点不少于 600 像素（严格小于 goal.x - 600 兼容既有回归边界）。
1034          const float bossTriggerLeft = level.bossBody.x - 385.0f - 24.0f;
1035          const float maxAllowedX = std::min(bossTriggerLeft, level.goal.x - 601.0f);
1036          const float minAllowedX = firstX + 450.0f;
1037          for (std::size_t i = level.platforms.size() - 1; i > firstPlatform; --i) {
1038              if (i + 1 >= level.platforms.size()) continue;
1039              float candidateX = 0.0f;
1040              if (!findSafeFlagX(level, i, maxAllowedX, minAllowedX, maxAllowedX, candidateX, requireClear)) continue;
1041              secondPlatform = i;
1042              secondX = candidateX;
1043              foundSecond = true;
1044              break;
```


### L1046–1066

普通关距首旗至少 450，门前至少 360，候选之后还要有四块。优先用台宽的 35%。统计两旗中心间左开右闭的危险权重，候选平台自身即使中心偏右也通过单独分支计入，避免漏算或双计。

```cpp
1046  } else {
1047      const float firstCenter = firstX + 12.0f;
1048      const float minAllowedX = firstX + 450.0f;
1049      const float maxAllowedX = level.goal.x - 360.0f;
1050      float bestCost = 1.0e9f;
1052      // 与终点所在平台之间至少间隔 3 块平台，即候选下标 i 满足 i + 5 <= platforms.size()。
1053      for (std::size_t i = firstPlatform + 1; i + 5 <= level.platforms.size(); ++i) {
1054          const Rect& p = level.platforms[i];
1055          float candidateX = 0.0f;
1056          if (!findSafeFlagX(level, i, p.x + p.w * 0.35f, minAllowedX, maxAllowedX, candidateX, requireClear)) continue;
1058          const float secondCenter = candidateX + 12.0f;
1059          int segmentDanger = 0;
1060          for (const auto& node : nodes) {
1061              if (node.platformOwner == static_cast<int>(i)) {
1062                  segmentDanger += node.score;
1063              } else if (node.x > firstCenter && node.x <= secondCenter) {
1064                  segmentDanger += node.score;
```


### L1067–1089

浮点相除得到占比。55%–60% 内带外罚值为零，再加离 57.5% 的距离乘 0.05。cleanBonus 实际是有机关时增加 0.005 成本。取最小值并优先严格轮。找到才插第二旗，函数返回下标不能单独证明已经插入。

```cpp
1067                  const float ratio = static_cast<float>(segmentDanger) / static_cast<float>(totalDanger);
1068                  const float bandDist = ratio < 0.55f ? (0.55f - ratio) : (ratio > 0.60f ? (ratio - 0.60f) : 0.0f);
1069                  const float midDist = std::abs(ratio - 0.575f);
1070                  const float cleanBonus = countPlatformHazardSlots(level, i, groups) == 0 ? 0.0f : 0.005f;
1071                  const float cost = bandDist + midDist * 0.05f + cleanBonus;
1072                  if (cost < bestCost) {
1073                      bestCost = cost;
1074                      secondPlatform = i;
1075                      secondX = candidateX;
1076                      foundSecond = true;
1080          if (foundSecond) break;
1083      if (foundSecond) {
1084          level.checkpoints.push_back({secondX, level.platforms[secondPlatform].y - 44.0f, 24.0f, 44.0f});
1086      return secondPlatform;
1089  // 统计第二面旗帜右侧到终点门之间的保守有效威胁数（敌人与致命/伤害型机关，隐藏弹射拳头不充当有效威胁）。
```


### L1090–1108

末段统计用严格开区间，活敌按当前中心计一个，地刺合并有效组的最左和最右后按中点计一个。此处是数量，区别于上面的权重和。

```cpp
1090  int countEffectiveTailThreats(const Level& level, float afterX, float beforeX) {
1091      int threats = 0;
1092      const auto inSpan = [&](float cx) { return cx > afterX && cx < beforeX; };
1093      for (const auto& enemy : level.enemies) {
1094          if (!enemy.alive || enemy.body.w <= 0) continue;
1095          if (inSpan(enemy.body.x + enemy.body.w * 0.5f)) ++threats;
1097      const auto groups = SpikeActivity::tutorial(level.spikes);
1098      for (const auto& group : groups.traps) {
1099          float left = 1.0e9f, right = -1.0e9f;
1100          bool valid = false;
1101          for (auto idx : group.indices) {
1102              if (level.spikes[idx].w <= 0) continue;
1103              left = std::min(left, level.spikes[idx].x);
1104              right = std::max(right, level.spikes[idx].right());
1105              valid = true;
1107          if (valid && inSpan((left + right) * 0.5f)) ++threats;
```


### L1109–1129

光、锯、炮、落刺各按有效中心计，锯取原始中心。倒刺只计普通型，按遍历次序若与已见最右端相距超过八才开新组。这里未单独计拳头。

```cpp
1109      for (const auto& laser : level.lasers)
1110          if (laser.body.w > 0 && inSpan(laser.body.x + laser.body.w * 0.5f)) ++threats;
1111      for (const auto& saw : level.saws)
1112          if (saw.body.w > 0 && inSpan(saw.originX + saw.body.w * 0.5f)) ++threats;
1113      for (const auto& cannon : level.cannons)
1114          if (cannon.body.w > 0 && inSpan(cannon.body.x + cannon.body.w * 0.5f)) ++threats;
1115      for (const auto& fs : level.fallingSpikes)
1116          if (fs.body.w > 0 && inSpan(fs.body.x + fs.body.w * 0.5f)) ++threats;
1117      // 同平台的多枚倒挂尖刺保守合算为 1 处有效威胁，避免单组倒刺虚增计数导致末段仍偏空。
1118      float lastCeilingRight = -1.0e9f;
1119      for (const auto& trap : level.overheadTraps) {
1120          if (trap.style != TrapStyle::Ceiling || trap.body.w <= 0) continue;
1121          if (!inSpan(trap.body.x + trap.body.w * 0.5f)) continue;
1122          if (trap.body.x > lastCeilingRight + 8.0f) ++threats;
1123          lastCeilingRight = std::max(lastCeilingRight, trap.body.right());
1125      return threats;
1128  // 消除非 BOSS 关末段真空：若第二面旗帜到终点门之间的有效威胁不足 2 个，
1129  // 自动在第二面旗帜之后、终点之前的非断桥实体平台上补充 1～2 个巡逻怪或本关适配机关（不与旗帜同台、单台最多 2 机关）。
```


### L1130–1153

首领关或不足两旗直接跳过。其余从第二旗右端到门前若不足两项就找候选，排除桥、旗、窄台、离门近、有敌或威胁旗的位置。第三关起优先在最疏处补巡逻者并抽形象，然后重新统计。

```cpp
1130  void ensureTailThreats(Level& level, int stage, std::size_t secondFlagPlatform, const std::vector<FlagZone>& zones) {
1131      if (level.boss || level.checkpoints.size() < 2) return;
1132      const float afterX = level.checkpoints[1].right();
1133      const float beforeX = level.goal.x;
1135      while (countEffectiveTailThreats(level, afterX, beforeX) < 2) {
1136          bool added = false;
1137          std::vector<std::size_t> candidates;
1138          // 优先在旗帜之后、无旗帜且无敌人的安全实体平台上补充巡逻怪，贴合原有战斗密度且不挤占机关预算。
1139          for (std::size_t idx = secondFlagPlatform + 1; idx + 1 < level.platforms.size(); ++idx) {
1140              if (isFragileIndex(level, idx) || holdsCampaignFlag(level, level.platforms[idx])) continue;
1141              const Rect& p = level.platforms[idx];
1142              if (p.w < 96.0f || p.right() > level.goal.x - 180.0f) continue;
1143              if (platformHasEnemy(level, idx) || !safeForFlags(zones, patrolOn(p, p.w * 0.55f))) continue;
1144              candidates.push_back(idx);
1146          if (stage >= 2 && !candidates.empty()) {
1147              const auto idx = *mostIsolatedPlatform(level, candidates);
1148              addPatrol(level, idx, level.platforms[idx].w * 0.55f);
1149              level.enemies.back().avatar = rollStageAvatar(stage);
1150              continue;
1153          // 若所有候选平台均已有巡逻怪或偏窄，则在未满 2 机关预算的安全实体平台上补 1 处适配机关。
```


### L1154–1181

不补敌时重建地刺组并筛有余量的平台。前三关和第十二关先用 48×24 验证双刺，过关才放。第六关同时检查炮的旗帜安全性和空间。其余用激光框验证。一次添加后重新计数，没有可加之处则退出防止死循环。

```cpp
1154          const auto groups = SpikeActivity::tutorial(level.spikes);
1155          for (std::size_t idx = secondFlagPlatform + 1; idx + 1 < level.platforms.size(); ++idx) {
1156              if (isFragileIndex(level, idx) || holdsCampaignFlag(level, level.platforms[idx])) continue;
1157              const Rect& p = level.platforms[idx];
1158              if (p.right() > level.goal.x - 180.0f || countPlatformHazardSlots(level, idx, groups) >= 2) continue;
1159              if (stage <= 2 || stage == 11) {
1160                  const float offset = hazardOffset(level, idx, 0.55f);
1161                  if (!fitsHazardBudgetEverywhere(level, {p.x + offset, p.y - 24.0f, 48.0f, 24.0f}, groups)) continue;
1162                  addSpikePair(level, idx, offset, 120);
1163              } else if (stage == 5) {
1164                  const float offset = std::max(64.0f, p.w - 44.0f);
1165                  const HorizontalCannon cannon{{p.x + offset, p.y - 24.0f, 24, 24}, -1, 2.6f};
1166                  if (!safeForFlags(zones, cannon) || !fitsHazardBudgetEverywhere(level, cannon.body, groups)) continue;
1167                  addCannon(level, idx, offset, 2.6f);
1168              } else {
1169                  const float offset = hazardOffset(level, idx, 0.5f);
1170                  if (!fitsHazardBudgetEverywhere(level, {p.x + offset, p.y - 120.0f, 10.0f, 120.0f}, groups)) continue;
1171                  addLaser(level, idx, offset, 3.4f, 1.0f, 0.8f);
1173              added = true;
1174              break;
1176          if (!added) break;
1181  // 每关的展示信息：选关界面与关卡内提示都从这里取，避免关名与玩法说明各写一份。
```


### L1182–1201

显示信息只用卡片前四项。两接口都夹到下标 0–14，难度按整数除法取整，只有末关达到五档。限额前先按锯扫过的横向范围抬高锯，y 越小越高，每个相关平台都要满足净空。

```cpp
1182  LevelInfo levelInfo(int chapter) {
1183      const auto& stage = Stages[std::clamp(chapter, 0, 14)];
1184      return {stage.name, stage.tagline, stage.hint, stage.theme};
1187  // 难度档（1~5）：按关卡序号线性递增，选关界面用它画出星级。
1188  // 对应关系：第 1~5 关 1 档、第 6~9 关 2 档、第 10~11 关 3 档、第 12~14 关 4 档、第 15 关 5 档。
1189  int levelDifficulty(int chapter) {
1190      return 1 + (std::clamp(chapter, 0, 14) * 4) / 14;
1193  // 在生成阶段一次性分配名额。跨平台的机关必须在所有关联平台上都有空位。
1194  void Level::limitPlatformHazards(int stage) {
1195      // 齿尖距主路台面至少 80 像素；检查整段水平往返扫过的范围，包括相邻高台。
1196      for (auto& saw : saws) {
1197          for (const auto& p : platforms) {
1198              if (saw.originX + saw.range + 29 > p.x && saw.originX - saw.range - 5 < p.right())
1199                  saw.body.y = std::min(saw.body.y, p.y - 80.0f - 29.0f);
```


<a id="c15l1202"></a>
### L1202–1219

实体台和高路连成表，每个先给两格，断桥对应格归零。reserve 收集所有被覆盖的台号，任何一个没有余额就整体失败。全部通过后才统一扣一，不会出现只扣了前半的情况。

```cpp
1202  std::vector<Rect> surfaces = platforms;
1203  for (const auto& sky : skyPlatforms) surfaces.push_back(sky.body);
1204  std::vector<int> remaining(surfaces.size(), 2);
1205  for (const auto& bridge : fragile) remaining.at(bridge.index) = 0;
1207  auto reserve = [&](const Rect& footprint) {
1208      std::vector<std::size_t> owners;
1209      for (std::size_t i = 0; i < surfaces.size(); ++i) {
1210          const auto& p = surfaces[i];
1211          // 覆盖悬在上方的危险区，以及紧贴平台底面悬挂的机关。
1212          if (footprint.right() <= p.x || footprint.x >= p.right() ||
1213              footprint.bottom() < p.y - 300 || footprint.y > p.bottom() + 4) continue;
1214          if (remaining[i] == 0) return false;
1215          owners.push_back(i);
1217      for (auto i : owners) --remaining[i];
1218      return true;
```


### L1220–1235

trim 通过 remove_if 删除申请失败者。下标 3、8、13 优先激光，5 优先炮，6 优先拳。其余在地刺后再处理。先建地刺组和保留位表，用第一枚作为合并起点。

```cpp
1220  auto trim = [&](auto& hazards) {
1221      hazards.erase(std::remove_if(hazards.begin(), hazards.end(),
1222          [&](const auto& hazard) { return !reserve(hazard.body); }), hazards.end());
1225  // 标志性机制先取名额；同类机关保持原有摆放顺序。
1226  const bool laserStage = stage == 3 || stage == 8 || stage == 13;
1227  if (laserStage) trim(lasers);
1228  if (stage == 5) trim(cannons);
1229  if (stage == 6) trim(fists);
1231  // 沿用实战中的相邻地刺分组，把所有联动上排纳入同一个包围范围。
1232  const auto groups = SpikeActivity::tutorial(spikes);
1233  std::vector<bool> keep(spikes.size());
1234  for (const auto& group : groups.traps) {
1235      Rect bounds = spikes[group.indices.front()];
```


### L1236–1253

合并前先存最右最下，再更新左上，最后反推宽高。整组地刺连同链接到组内任一编号的夹击共同申请一次，成败写给组内每一枚。

```cpp
1236      auto include = [&](const Rect& r) {
1237          const float right = std::max(bounds.right(), r.right());
1238          const float bottom = std::max(bounds.bottom(), r.bottom());
1239          bounds.x = std::min(bounds.x, r.x);
1240          bounds.y = std::min(bounds.y, r.y);
1241          bounds.w = right - bounds.x;
1242          bounds.h = bottom - bounds.y;
1244      for (auto index : group.indices) include(spikes[index]);
1245      for (const auto& upper : overheadTraps)
1246          if (upper.style == TrapStyle::Crusher &&
1247              std::find(group.indices.begin(), group.indices.end(), upper.linkedSpike) != group.indices.end())
1248              include(upper.body);
1249      const bool accepted = reserve(bounds);
1250      for (auto index : group.indices) keep[index] = accepted;
1253  // 同步压紧分数表，修正上排引用；夹击被裁时上下两排一并消失。
```


### L1254–1269

用 count 把保留项原地向前挪，remap 记旧号变新号。分数只复制原有项，另用 scored 计长度。最后缩短两个数组。用条件避开已优先申请的三类，再裁落刺。

```cpp
1254  std::vector<std::size_t> remap(spikes.size());
1255  std::size_t count = 0, scored = 0;
1256  for (std::size_t i = 0; i < spikes.size(); ++i) {
1257      if (!keep[i]) continue;
1258      remap[i] = count;
1259      spikes[count] = spikes[i];
1260      if (i < spikeScores.size()) spikeScores[scored++] = spikeScores[i];
1261      ++count;
1263  spikes.resize(count);
1264  spikeScores.resize(scored);
1265  if (!laserStage) trim(lasers);
1266  if (stage != 5) trim(cannons);
1267  if (stage != 6) trim(fists);
1268  trim(fallingSpikes);
1269  // 锯轮按整个水平运动范围占位。
```


### L1270–1280

锯按完整摆动带申请。独立倒刺自己申请，夹击只检查旧号是否有效且下排是否保留，因为前面已合算过。最后才把幸存夹击的下标映射成新号。

```cpp
1270  saws.erase(std::remove_if(saws.begin(), saws.end(), [&](const Saw& saw) {
1271      return !reserve({saw.originX - saw.range, saw.body.y, saw.body.w + 2 * saw.range, saw.body.h});
1272  }), saws.end());
1273  overheadTraps.erase(std::remove_if(overheadTraps.begin(), overheadTraps.end(), [&](const OverheadTrap& trap) {
1274      if (trap.style == TrapStyle::Ceiling) return !reserve(trap.body);
1275      return trap.linkedSpike >= keep.size() || !keep[trap.linkedSpike];
1276  }), overheadTraps.end());
1277  for (auto& trap : overheadTraps)
1278      if (trap.style == TrapStyle::Crusher) trap.linkedSpike = remap[trap.linkedSpike];
```


<a id="c15l1281"></a>
### L1281–1304

夹关号、取卡、复制教学关，界面标题加一。只有非首关才清地刺与分表，但上排和其他列出的机关对所有关都清。触发策略取卡片末项。前两关目标零，第三关覆盖为十，其余按整数公式计算。

```cpp
1281  Level Level::campaign(int index) {
1282      // 第一步：取本关身份卡，复用教学关的十块基础平台，再清空它自带的全部机关。
1283      const int stage = std::clamp(index, 0, 14);
1284      const StageSpec& spec = Stages[stage];
1285      const LevelInfo info = levelInfo(stage);
1286      Level result = tutorial();
1287      result.theme = spec.theme;
1288      result.name = L"第" + std::to_wstring(stage + 1) + L"关 · " + info.name;
1289      // 第一关直接沿用教学关的机关布局：它的机关位置与分值就是整个游戏的教学基准，
1290      // 后续关卡才把这些机关清空，再按各自的身份卡重建。
1291      if (stage != 0) {
1292          result.spikes.clear(); result.spikeScores.clear();
1294      result.overheadTraps.clear();
1295      result.lasers.clear(); result.saws.clear(); result.cannons.clear(); result.fists.clear();
1296      result.enemies.clear(); result.fallingSpikes.clear(); result.fragile.clear();
1297      result.fallingSpikeGroundTrigger = spec.groundTrigger;
1298      // 难度档与怪物目标都由关卡序号推出：难度 1~5（选关页显示），第三关起怪物 6~12 只，逐关递增。
1299      const int difficulty = levelDifficulty(stage);
1300      int enemyTarget = stage < 2 ? 0 : 6 + (stage * 6) / 14;
1301      // 第三关原有十名 Grok，地刺占用的巡逻位置由补怪逻辑重新分配。
1302      if (stage == 2) enemyTarget = 10;
1303      // 第二步：套用身份卡（起伏、宽窄、断桥），再铺高路与扩展段。
1304      // 顺序不能换：宽度会影响扩展段的起点，断桥要在挑旗帜之前确定。
```


### L1305–1327

先铺基台再铺高路，前七关清掉高路带入的落刺。记录实际基台数后才扩展。门宽 32 高 52，离末台左端至多 130 且保留末侧空间。第 5、10、15 关加宽 80 并重算地图，门右 40 放首领；只有普通第十五关锁门。

```cpp
1305  buildBaseLayout(result, spec);
1306  buildAdventureRoute(result);
1307  // 高路跟随主题生成，不能让相同背景提前带入第八关的落刺。
1308  if (stage < 7) result.fallingSpikes.clear();
1309  // 开局台阶表的块数逐关不同（9~12 块），扩展段从“开局段之后”开始，所以下标要现算。
1310  const std::size_t baseCount = result.platforms.size();
1311  buildCampaignExpansion(result, spec, stage);
1312  const auto end = result.platforms.back();
1313  // 后段落脚面较窄，门与守门怪均需落在最后一块平台以内。
1314  result.goal = {end.x + std::min(130.0f, end.w - 46.0f), end.y - 52, 32, 52};
1315  result.width = end.right();
1316  // 第三步：BOSS 关把终点平台向右加长，站得下 BOSS（第 5、10 关可绕过，第 15 关必须击败）。
1317  if (stage == 4 || stage == 9 || stage == 14) {
1318      result.boss = true;
1319      if (stage == 9) result.bossKind = BossKind::Cloud;
1320      if (stage == 14) result.bossKind = BossKind::Kraken;
1321      result.platforms.back().w += 80.0f;
1322      result.width = result.platforms.back().right();
1323      result.bossBody = {result.goal.x + 40.0f, result.goal.y + result.goal.h - 72.0f, 56, 72};
1324      result.bossGate = stage == 14;
1326  // 第四步：先清空教学关默认旗帜，依次铺设开局与扩展段机关、补充巡逻敌人、分配形象，
1327  // 再执行单平台最多 2 机关限额裁剪与断桥清理；终焉关的守门 Claude 一并在此阶段就位。
```


### L1328–1343

清旧旗、铺前后机关、初选旗、按保护区补敌、分配形象，再执行限额与桥面清理。第十五关启用风暴并在门右 100 加入左右界相同、速度零的 0 号敌人。

```cpp
1328  result.checkpoints.clear();
1329  addBaseHazards(result, stage, difficulty);
1330  addCampaignHazards(result, stage, difficulty, baseCount);
1331  // 先预留两块可放旗帜的落脚台，补怪后再根据最终危险分重新选旗。
1332  placeCampaignCheckpoints(result);
1333  ensureEnemyCount(result, stage, enemyTarget, checkpointZones(result));
1334  for (auto& enemy : result.enemies) enemy.avatar = rollStageAvatar(stage);
1335  result.limitPlatformHazards(stage);
1336  sanitizeFragile(result);
1337  if (stage == 14) {
1338      result.banStorm = true;
1339      result.enemies.push_back({{result.goal.x + 100.0f, result.goal.y + result.goal.h - 28.0f, 26, 28},
1340          result.goal.x + 100.0f, result.goal.x + 100.0f, 0.0f, 1, true, 0});
1342  // 第五步：在地形、断桥、机关与怪物全部确定后，按动态危险权重或 BOSS 警戒线定位两面存档旗帜，
1343  // 并检查非 BOSS 关第二面旗帜至终点门之间的有效威胁数，不足 2 个时自动在安全实体平台上补齐。
```


### L1344–1360

第二次选旗以清理后的危险分布为准。对会威胁新旗的敌人先记形象再删，炮台直接删。目标取原定数量加风暴补位与清理前数量中较大者。补上者优先恢复被移走的形象，多余名额才重抽。

```cpp
1344  const std::size_t secondFlagPlatform = placeCampaignCheckpoints(result);
1345  const auto zones = checkpointZones(result);
1346  // 只有没有天然净空候选时才需要迁移。迁移时沿用原形象，补怪位置同样检查两面旗。
1347  std::vector<int> displaced;
1348  result.enemies.erase(std::remove_if(result.enemies.begin(), result.enemies.end(), [&](const Enemy& e) {
1349      if (safeForFlags(zones, e)) return false;
1350      displaced.push_back(e.avatar);
1351      return true;
1352  }), result.enemies.end());
1353  result.cannons.erase(std::remove_if(result.cannons.begin(), result.cannons.end(),
1354      [&](const HorizontalCannon& c) { return !safeForFlags(zones, c); }), result.cannons.end());
1355  const auto kept = result.enemies.size();
1356  const int target = std::max(enemyTarget + (result.banStorm ? 1 : 0), static_cast<int>(kept + displaced.size()));
1357  ensureEnemyCount(result, stage, target, zones);
1358  for (std::size_t i = kept; i < result.enemies.size(); ++i) {
1359      result.enemies[i].avatar = i - kept < displaced.size() ? displaced[i - kept] : rollStageAvatar(stage);
```


<a id="c15l1361"></a>
### L1361–1383

末段补完再指定代表形象，最后仅给非桥台加金币。load 夹下标、设模式并把两项属性归十，Game 会按账户再同步。普通关调用 campaign；第五关若开启隐藏标志改拳王、锁门并换标题，这也是通关条件的例外。

```cpp
1361      ensureTailThreats(result, stage, secondFlagPlatform, zones);
1362      ensureFeaturedEnemies(result, stage + 1);
1363      // 第六步：金币最后统一补齐；断桥上的金币会随桥面消失，所以直接跳过。
1364      for (std::size_t i = 0; i < result.platforms.size(); ++i)
1365          if (!isFragileIndex(result, i)) addRoadCoins(result, i);
1366      return result;
1368  void World::load(int index, bool endlessMode, bool hiddenBoss) {
1369      // 加载模式时清除上一局状态；继续游戏不调用这里，因此不会丢失进度。
1370      chapter = std::clamp(index, 0, 14);
1371      endless = endlessMode;
1372      // 读档或换关时先回到基础属性；正式闯关随后由 Game::applyGrowth 应用账户成长。
1373      speedStat = 10.0f;
1374      jumpStat = 10.0f;
1375      // 两种模式独立构造，避免进入无尽时先生成并丢弃整张闯关地图。
1376      if (!endless) {
1377          level = Level::campaign(chapter);
1378          // 隐藏挑战借用第五关地图；只有主动选择才换成拳王并锁住终点。
1379          if (chapter == 4 && hiddenBoss) {
1380              level.bossKind = BossKind::Popcorn;
1381              level.bossGate = true;
1382              level.name = L"第5关 · 隐藏挑战：爆米花拳王";
```


### L1384–1401

无尽从空 Level 放一块出生台，分值零。出生脚底 550，门移到远处，宽度先取 275。允许地面触发落刺并先发首台金币。随后两种模式统一清旗、胜利、时间、死亡、挑战和封禁状态。

```cpp
1384  } else {
1385      // 无尽模式从安全起点开始，前方按固定规则生成，永远没有终点判定。
1386      level = Level{};
1387      level.name = L"无尽模式";
1388      level.theme = 5;
1389      level.platforms = {{0, 550, 275, 90}};
1390      level.platformScores = {0};
1391      level.spawnX = 60; level.spawnY = 522;
1392      level.checkpoints.clear(); level.goal = {-1000, 0, 1, 1};
1393      level.width = 275;
1394      // 无尽模式没有高路平台，允许落刺在角色正上方直接进入预警。
1395      level.fallingSpikeGroundTrigger = true;
1396      addRoadCoins(level, 0);
1398  checkpointActive = false; checkpointIndex = 0; won = false; elapsed = 0; deaths = 0;
1399  challenge = {};
1400  banPending = false;
1401  returnToEleven = false;
```


### L1402–1408

恢复体力，先清积分再设置仅里程，顺序反了会被 reset 覆盖。重建分组后复位玩家，最后才以新位置延伸无尽路。

```cpp
1402  stamina = InitialStamina;
1403  scoring.reset();
1404  scoring.distanceOnly = endless;
1405  spikeActivity = SpikeActivity::tutorial(level.spikes);
1406  resetPlayer();
1407  if (endless) extendEndless();
```


<a id="c15l1409"></a>
### L1409–1426

已有至少 1440 px 前路就不建。循环每轮取当前平台数作新下标。七高度与五宽度的循环起点不同，间距每四块一次 80，其余 60。高度仍走共同限幅。追加台、分值和币，再复制新台到临时小关卡。

```cpp
1409  void World::extendEndless() {
1410      // 保持角色前方至少一屏半有地形；旧平台不改编号，积分可稳定防止重复领取。
1411      if (!endless || level.width >= player.body.x + 1440) return;
1412      while (level.width < player.body.x + 1440) {
1413          const std::size_t index = level.platforms.size();
1414          // 第一步：平台高低起伏、宽窄交替，间距保持固定，保证每一段都还能跳过去。
1415          const float heights[]{500, 440, 400, 460, 520, 430, 480};
1416          const float widths[]{180, 210, 200, 170, 220};
1417          const float x = level.platforms.back().right() + (index % 4 == 0 ? 80 : 60);
1418          const float y = nextRoadHeight(level.platforms, index, heights[(index - 1) % 7]);
1419          const float width = widths[index % 5];
1420          level.platforms.push_back({x, y, width, 24});
1421          level.platformScores.push_back(100);
1422          addRoadCoins(level, index);
1423          // 只检查新段，旧段的活动计时、数组编号与已结算的分数均保留。
1424          Level segment{};
1425          segment.platforms.push_back(level.platforms.back());
1426          // 第二步：每三段设置一组伸缩尖刺，平台落脚区留出引诱机关的安全位置。
```


### L1427–1441

下标三的倍数加两枚 24 刺和两个 100 分条目。下标大于四且余五为二另尝试落刺。大于三且不是三的倍数才按余七分配。余零为桥，全局用 index，局部只有一块所以用零。

```cpp
1427  if (index % 3 == 0) {
1428      segment.spikes.push_back({x + 90, y - 24, 24, 24});
1429      segment.spikes.push_back({x + 114, y - 24, 24, 24});
1430      segment.spikeScores.push_back(100); segment.spikeScores.push_back(100);
1432  // 第三步：部分平台在正上方布置预警落刺，跑过去要迅速，长时间停留会被砸中。
1433  if (index > 4 && index % 5 == 2) segment.fallingSpikes.push_back({{x + 140, y - 200, 22, 28}, y - 200});
1434  // 第四步：分段组合避免每个平台同时堆叠机关；首段留作熟悉操作。
1435  if (index > 3 && index % 3 != 0) {
1436      // 用 index % 7 轮换机关类型：它与平台的“每三段一组”错开，保证七种都真的会出现。
1437      switch (index % 7) {
1438      case 0:
1439          level.fragile.push_back({index});
1440          segment.fragile.push_back({0});
1441          break;
```


### L1442–1455

余一不加机关，二放光、三放锯、四倒刺、五左向炮、六落刺。巡逻独立按余 21 的 8 或 18 生成，左右各留 30。下标至少 30 时再次抽形象覆盖首次结果，额外消耗一次随机选择。

```cpp
1442      case 1: break; // 敌人按独立间隔投放。
1443      case 2: segment.lasers.push_back({{x + 135, y - 120, 10, 120}, 4.4f, 0.9f, 1.5f}); break;
1444      case 3: segment.saws.push_back({{x + 140, y - 100, 20, 20}, x + 140, 22, 1.4f}); break;
1445      case 4: segment.overheadTraps.push_back({{x + 115, y - 190, 24, 40}, TrapStyle::Ceiling}); break;
1446      case 5: segment.cannons.push_back({{x + width - 40, y - 24, 24, 24}, -1, 2.6f}); break;
1447      default: segment.fallingSpikes.push_back({{x + 70, y - 190, 22, 28}, y - 190}); break;
1450  // 每 21 段安排两名巡逻者，间隔交替为 10、11 段，避开断桥。
1451  if (index % 21 == 8 || index % 21 == 18) {
1452      const float left = x + 30, right = x + width - 30;
1453      level.enemies.push_back({{x + width * 0.5f, y - 28, 26, 28}, left, right, 65, 1, true, endlessAvatar(index)});
1454      if (index >= 30) level.enemies.back().avatar = endlessAvatar(index);
```


### L1456–1465

临时段用 −1 走无专属优先的裁剪，append 向全局容器末尾复制。夹击编号必须在追加前加旧地刺总数。新增底座后只为新增组随机化，旧组不会重新触发。

```cpp
1456  segment.limitPlatformHazards(-1);
1457  auto append = [](auto& target, const auto& additions) {
1458      target.insert(target.end(), additions.begin(), additions.end());
1460  // 局部地刺编号转换成整张无尽地图上的编号。
1461  for (auto& trap : segment.overheadTraps)
1462      if (trap.style == TrapStyle::Crusher) trap.linkedSpike += level.spikes.size();
1463  append(level.spikes, segment.spikes);
1464  // 平台间距至少 60 像素，大于地刺合组间隙 4 像素；只需处理这一台新增的底座。
1465  if (!segment.spikes.empty()) spikeActivity.appendSeparated(level.spikes, spikeRandom);
```


### L1466–1484

同步分值，再逐类拼接机关。用新台右端更新总宽，保证外层循环能结束。第八块起每八块切一次主题，六主题循环。platformSolid 只对名单内已塌的下标返回假，并不替调用者检查数组边界。

```cpp
1466          append(level.spikeScores, segment.spikeScores);
1467          append(level.lasers, segment.lasers);
1468          append(level.saws, segment.saws);
1469          append(level.cannons, segment.cannons);
1470          append(level.fists, segment.fists);
1471          append(level.overheadTraps, segment.overheadTraps);
1472          append(level.fallingSpikes, segment.fallingSpikes);
1473          level.width = x + width;
1474          // 第五步：每八段切换一次背景主题，让无尽长跑沿途风景不断变化。
1475          if (index >= 8) level.theme = static_cast<int>((index / 8) % 6);
1478  bool World::platformSolid(std::size_t index) const {
1479      // 坍塌平台保留原编号，只跳过碰撞和绘制，不挤动其余计分索引。
1480      for (const auto& fragile : level.fragile) if (fragile.index == index && fragile.collapsed) return false;
1481      return true;
```


<a id="f16"></a>
## 16　src/system.h · 积分账本与死亡界面接口

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/system.h) · [回到路线](#route)


### L1–21

这里只在接口中借用角色、关卡与世界，前置声明就够。死亡界面输出动作而不执行。金币面值 50、闯关复活扣 100。计数、登记、扣费、仅清金币是不同入口。

```cpp
   1  // 积分与死亡界面的公共接口，具体实现位于 system.cpp。
   2  #pragma once
   3  #include <cstddef>
   4  #include <vector>
   6  namespace game {
   7  struct Player;
   8  struct Level;
   9  class World;
  10  // 将按钮点击转换为动作，实际重生或重开交给游戏主循环执行。
  11  enum class DeathAction { None, Respawn, Restart };
  13  class ScoreSystem {
  14  public:
  15      static constexpr int CoinPoints = 50;
  16      static constexpr int RespawnCost = 100;
  17      int coinsCollected() const { return coinCount; }
  18      void collectCoin(std::size_t index);
  19      // 分数最多扣到零，不清除已领奖编号，防止重生刷金币或重复奖励。
  20      void spendRespawn();
  21      void resetCoins();
```


### L22–35

实时分和冻结分分开，距离模式保留最远整数米。cleared 从奖励总数扣掉金币数，所以还可能包含击败和探索。update 必须同时拿到上步与本步才能识别刚越过。settleDeath 留快照，reset 才会清整本账。

```cpp
  22  // 查询实时总分、已计分障碍数和死亡时冻结的分数。
  23  int total() const { return score; }
  24  // 无尽只按最远前进距离计分，回头和重生不会重复刷分。
  25  bool distanceOnly = false;
  26  int distanceMeters = 0;
  27  void advanceDistance(float pixels);
  28  // 金币单独显示计数，不混入 HUD 的障碍奖励数量。
  29  int cleared() const { return static_cast<int>(awarded.size()) - coinCount; }
  30  int deathScore() const { return finalScore; }
  31  // 比较一步前后的玩家位置，只对新越过或落上的障碍计分。
  32  void update(const Player& before, const Player& after, const Level& level);
  33  // 死亡保存分数快照，重新开始才清除分数与防重复记录。
  34  void settleDeath();
  35  void reset();
```


### L36–57

敌、首领、奖励物各有登记入口，查询击败情况供判星。私有向量存已领编号，award 是去重关口。死亡画面只借世界，点击函数接逻辑坐标，默认允许复活，主循环会显式传资格。

```cpp
  36      // 战斗奖励也按稳定编号只发放一次，死亡重生后重复击败不重复刷分。
  37      void defeatEnemy(std::size_t index);
  38      void defeatBoss();
  39      // 从一次性奖励记录查询击杀，死亡重生不丢失，重新挑战会清除。
  40      int defeatedEnemyCount() const;
  41      bool hasDefeatedBoss() const;
  42      // 星羽为额外探索奖励，与普通障碍编号分开，重生后不重复发分。
  43      void collectFeather(std::size_t index);
  44  private:
  45      // awarded 存储已发分的障碍编号，重生时保留以防重复刷分。
  46      int score = 0;
  47      int finalScore = 0;
  48      int coinCount = 0;
  49      std::vector<std::size_t> awarded;
  50      // 统一检查分值及障碍编号，再累计一次奖励。
  51      void award(std::size_t id, int points);
  54  // 结算绘制与按钮命中区域共用 system.cpp 中的布局，避免显示和点击错位。
  55  void drawDeathScreen(const World& world);
  56  DeathAction deathScreenClick(int x, int y, bool canRespawn = true);
```


<a id="f17"></a>
## 17　src/system.cpp · 事件去重、里程、复活成本和死亡页

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/system.cpp) · [回到路线](#route)


### L1–24

积分与死亡绘制同文件。award 先拒绝非正分与旧编号，再记编号。无尽也记编号用于统计，但不会加事件分。

```cpp
   1  // 模块说明：积分与死亡结算。所有加分都走一次性编号，保证同一金币/尖刺/敌人不会重复计分。
   2  // 死亡时冻结当前得分，重生按规则扣分；drawDeathScreen() 绘制死亡页与重生按钮。
   3  // 积分与结算实现：发放一次性奖励、冻结死亡分数，并绘制可点击的结算界面。
   4  #include "system.h"
   5  #include "World.h"
   6  #include "DisplayLayout.h"
   7  #include "RetroUI.h"
   8  // 仅在第三方 EasyX 头文件范围内关闭匿名结构体警告，不影响项目自身检查。
   9  #pragma warning(push)
  10  #pragma warning(disable: 4201)
  11  #include <graphics.h>
  12  #pragma warning(pop)
  13  #include <algorithm>
  14  #include <cmath>
  15  #include <string>
  17  namespace game {
  18  void ScoreSystem::award(std::size_t id, int points) {
  19      // 先拒绝无分值或已计分的障碍，再登记编号并累加奖励。
  20      if (points <= 0 || std::find(awarded.begin(), awarded.end(), id) != awarded.end()) return;
  21      awarded.push_back(id);
  22      if (!distanceOnly) score += points;
```


### L25–47

从左向右越过尖刺右边缘时按角色左缘比较，脚不能比刺底低。分表缺项退回 100。平台要求空中变接地、横向交叠且脚距顶小于 0.1，缺分默认零。编号加 2 的 30 次方与地刺区分。

```cpp
  25  void ScoreSystem::update(const Player& before, const Player& after, const Level& level) {
  26      // 第一步：逐枚检测尖刺的向右跨越，分值按原始尖刺索引读取。
  27      for (std::size_t i = 0; i < level.spikes.size(); ++i) {
  28          const auto& spike = level.spikes[i];
  29          // 玩家左边缘跨过尖刺右边缘才算整个人通过；从底座下方经过不计分。
  30          if (before.body.x < spike.right() && after.body.x >= spike.right() &&
  31              after.body.bottom() <= spike.bottom()) {
  32              const int points = i < level.spikeScores.size() ? level.spikeScores[i] : 100;
  33              award(i, points);
  36      // 第二步：检测由空中进入落地的瞬间，避免站在平台上每帧重复得分。
  37      for (std::size_t i = 0; i < level.platforms.size(); ++i) {
  38          const auto& platform = level.platforms[i];
  39          // 确认脚底确实落到这个平台，再使用与尖刺不重叠的编号发分。
  40          if (!before.grounded && after.grounded && after.body.right() > platform.x &&
  41              after.body.x < platform.right() && std::abs(after.body.bottom() - platform.y) < 0.1f) {
  42              const int points = i < level.platformScores.size() ? level.platformScores[i] : 0;
  43              // 使用固定编号区间，无尽模式新增尖刺时不会改变旧平台的奖励编号。
  44              award((std::size_t{1} << 30) + i, points);
  47      // 第三步：安全从倒挂尖刺下方穿过同样获得奖励，夹击上排与地面合并计分。
```


### L48–62

倒刺要求玩家顶部在其底边下方并刚越过右端，编号偏移 2 的 31 次方。死亡只复制当前分。reset 还清币、距离、模式和已领列表。金币号以十六进制 E 开头，登记前后表长有增长才增加币数。

```cpp
  48      for (std::size_t i = 0; i < level.overheadTraps.size(); ++i) {
  49          const auto& trap = level.overheadTraps[i];
  50          if (before.body.x < trap.body.right() && after.body.x >= trap.body.right() && after.body.y >= trap.body.bottom())
  51              award((std::size_t{1} << 31) + i, trap.points);
  54  // 死亡冻结显示分数；只有重新开始才同时清除累计分数和已计分记录。
  55  void ScoreSystem::settleDeath() { finalScore = score; }
  56  void ScoreSystem::reset() { score = 0; finalScore = 0; coinCount = 0; distanceMeters = 0; distanceOnly = false; awarded.clear(); }
  57  void ScoreSystem::collectCoin(std::size_t index) {
  58      // 金币使用独立编号，重复触碰或错误的重复调用都不能发第二次奖励。
  59      const auto before = awarded.size();
  60      award(std::size_t{0xE0000000} + index, CoinPoints);
  61      if (awarded.size() > before) ++coinCount;
```


### L63–73

里程模式先把负距离归零，每十像素折一米，截掉小数后取历史较大值，再乘二十算分。无尽复活只擦 E 到 F 之间左闭右开的币号并清计数。普通复活减费最低到零。

```cpp
  63  void ScoreSystem::advanceDistance(float pixels) {
  64      if (!distanceOnly) return;
  65      distanceMeters = std::max(distanceMeters, static_cast<int>(std::max(0.0f, pixels) / 10));
  66      score = distanceMeters * 20;
  68  void ScoreSystem::resetCoins() {
  69      // 重生只清理金币奖励编号，保持距离分数。
  70      awarded.erase(std::remove_if(awarded.begin(), awarded.end(), [](std::size_t id) { return id >= 0xE0000000 && id < 0xF0000000; }), awarded.end());
  71      coinCount = 0;
  73  void ScoreSystem::spendRespawn() { score = std::max(0, score - RespawnCost); }
```


### L74–95

C 段每敌 200，统计时只数 C 到 D 前。首领使用专用号 FFFFFFFE，查询和奖励一千共用它。D 段每份探索奖励五百。死亡按钮同宽同高，y 相差 70，命中左上包含、右下排除。

```cpp
  74  void ScoreSystem::defeatEnemy(std::size_t index) { award(std::size_t{0xC0000000} + index, 200); }
  75  int ScoreSystem::defeatedEnemyCount() const {
  76      // 按已发奖的敌人编号计数，重生后重复击败同一只不会多算。
  77      int count = 0;
  78      for (auto id : awarded) if (id >= 0xC0000000 && id < 0xD0000000) ++count;
  79      return count;
  81  bool ScoreSystem::hasDefeatedBoss() const {
  82      return std::find(awarded.begin(), awarded.end(), std::size_t{0xFFFFFFFE}) != awarded.end();
  84  void ScoreSystem::defeatBoss() { award(std::size_t{0xFFFFFFFE}, 1000); }
  85  void ScoreSystem::collectFeather(std::size_t index) { award(std::size_t{0xD0000000} + index, 500); }
  87  namespace {
  88  // 绘制和鼠标命中共用两块按钮区域；坐标属于屏幕，不受镜头影响。
  89  constexpr Rect RespawnButton{280, 342, 400, 54};
  90  constexpr Rect RestartButton{280, 412, 400, 54};
  91  bool contains(const Rect& r, int x, int y) {
  92      // 检查屏幕鼠标坐标是否位于按钮内部。
  93      return x >= r.x && x < r.right() && y >= r.y && y < r.bottom();
  95  // 复用点击区域和窗口缩放后的鼠标坐标，悬停时切换成绿色木牌。
```


### L96–110

启用且包含鼠标才高亮。依据矩形位置区分复活与重开底色。点击同一矩形时只有复活额外查资格，空白返回 None。是否实际执行由 Game.cpp L571 再审封禁状态。

```cpp
  96  void button(const Rect& r, const wchar_t* text, POINT mouse, bool enabled = true) {
  97      const bool hover = enabled && contains(r, mouse.x, mouse.y);
  98      COLORREF body = r.y == RespawnButton.y ? RGB(53, 124, 80) : RGB(110, 70, 60);
  99      DrawRetroButton(static_cast<int>(r.x), static_cast<int>(r.y), static_cast<int>(r.w),
 100          static_cast<int>(r.h), text, hover, enabled, hover ? RGB(42, 108, 69) : body);
 104  DeathAction deathScreenClick(int x, int y, bool canRespawn) {
 105      // 按命中区域返回动作，点击按钮外的地方不改变游戏状态。
 106      if (canRespawn && contains(RespawnButton, x, y)) return DeathAction::Respawn;
 107      if (contains(RestartButton, x, y)) return DeathAction::Restart;
 108      return DeathAction::None;
```


### L111–137

暗红遮罩上放结算卡，四星左右成对。标题优先回退，其次看能否复活。原因来自 die，分数取死亡瞬间的副本。第三行把本局金币、无限或剩余体力、死亡次数拼成一行。

```cpp
 111  void drawDeathScreen(const World& world) {
 112      // 先叠加暗红色遮罩，再绘制羊皮纸结算卡。
 113      DrawScreenTint(RGB(80, 25, 30), 95);
 115      // 第二步：中央羊皮纸面板，色号/边框/四角装饰与菜单相同
 116      DrawRetroPanel(170, 90, 620, 460);
 118      // 第三步：标题 + 像素星星 + 分隔线（复用菜单装饰）
 119      DrawPixelStar(300, 124, 10, RGB(255, 120, 190));
 120      DrawPixelStar(336, 120, 8, RGB(255, 205, 90));
 121      DrawPixelStar(660, 124, 10, RGB(255, 120, 190));
 122      DrawPixelStar(624, 120, 8, RGB(255, 205, 90));
 123      DrawRetroTextCentered(480, 106,
 124          world.returnToEleven ? L"封禁命中" : world.canRespawn() ? L"你死了！" : L"体力耗尽",
 125          46, RGB(50, 30, 20), true);
 126      DrawDivider(300, 660, 182);
 128      // 第四步：死亡原因、冻结分数、金币/体力/死亡次数（深棕为主，分数用金色）
 129      DrawRetroTextCentered(480, 206, world.deathReason, 20, RGB(120, 90, 60), true);
 130      DrawRetroTextCentered(480, 250, L"分数：" + std::to_wstring(world.scoring.deathScore()),
 131                            30, RGB(137, 82, 25), true);
 132      DrawRetroTextCentered(480, 300,
 133          L"金币 " + std::to_wstring(world.scoring.coinsCollected()) +
 134          (world.endless ? L"    无限重生    死亡 " : L"    体力 " + std::to_wstring(world.stamina) + L" / 10    死亡 ") +
 135          std::to_wstring(world.deaths),
 136          18, RGB(120, 90, 60), true);
```


### L138–160

先把桌面指针转客户区，再按客户区有效尺寸反算画布。无效点保留 −1。强制回十一时两按钮都等保存完成才可用，专用说明后立即返回。否则按无尽、可复活、体力耗尽三种情况选择费用与重置提示。

```cpp
 138  // 鼠标坐标从窗口映射到逻辑画布。
 139  POINT mouse{};
 140  GetCursorPos(&mouse);
 141  ScreenToClient(GetHWnd(), &mouse);
 142  // 窗口可缩放，按钮布局仍使用 960×640 逻辑坐标。
 143  RECT client{};
 144  GetClientRect(GetHWnd(), &client);
 145  int logicalX = -1, logicalY = -1;
 146  if (client.right > 0 && client.bottom > 0)
 147      fitViewport(client.right, client.bottom).mapPoint(mouse.x, mouse.y, logicalX, logicalY);
 148  mouse.x = logicalX; mouse.y = logicalY;
 149  if (world.returnToEleven) {
 150      button(RespawnButton, world.banPending ? L"正在保存进度…" : L"回到第 11 关起点  [Enter / R]", mouse, !world.banPending);
 151      button(RestartButton, L"重新挑战第 11 关  [Shift + R]", mouse, !world.banPending);
 152      DrawRetroTextCentered(480, 491, L"历史星级、最高分、金币和背包已保留", 17, RGB(110, 78, 48));
 153      return;
 155  button(RespawnButton, world.endless ? L"免费重生  [Enter / R]" : (world.canRespawn() ? L"重生  -1 体力 / -100 分  [Enter / R]" : L"体力不足，无法重生"), mouse, world.canRespawn());
 156  button(RestartButton, L"重新开始  [Shift + R]", mouse);
 157  DrawRetroTextCentered(480, 491, world.endless ? L"最远距离每米 20 分 · 回头不重复计分 · 金币不加分" : (world.canRespawn() ? L"重生扣分最低为 0 · 已吃金币不刷新 · 保留存档点" : L"本次挑战结束，请重新开始本关"), 17, RGB(110, 78, 48));
 158  DrawRetroTextCentered(480, 520, world.endless ? L"重新开始：距离和分数清零、金币恢复" : L"重新开始：分数清零、金币恢复、体力重置为 10", 17, RGB(110, 78, 48));
```


<a id="f18"></a>
## 18　src/StarSystem.h · 挑战指标和通关操作类型

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/StarSystem.h) · [回到路线](#route)


### L1–22

规则只存秒数与金币数。结果用三个独立布尔值加总数，初始全假零星。动作分下一关、重玩、回家及无操作。文字、计算、绘制、点击分开，默认动画时间三秒适合静态显示。选关绘制用历史值，回归入口另列。

```cpp
   1  // 星级结算接口：集中配置每关目标，计算独立星级条件，绘制通关页面。
   2  #pragma once
   3  #include <array>
   4  #include <string>
   6  namespace game {
   7  class World;
   8  struct StarRules { int timeLimit; int coinTarget; };
   9  struct StarResult {
  10      std::array<bool, 3> achieved{};
  11      int count = 0;
  13  enum class VictoryAction { None, Next, Restart, Home };
  14  StarRules starRules(int chapter);
  15  std::wstring firstStarGoal(int chapter);
  16  StarResult evaluateStars(const World& world);
  17  void drawVictoryScreen(const World& world, float age = 3);
  18  VictoryAction victoryScreenClick(int x, int y);
  19  // 选关卡片上的三颗小星：earned 为历史最高星数，其余画成空轮廓。
  20  void drawLevelStars(int x, int y, int earned);
  21  void runStarTests();
```


<a id="f19"></a>
## 19　src/StarSystem.cpp · 按关判星和绘制结算

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/StarSystem.cpp) · [回到路线](#route)


### L1–20

规则数组以章节下标索引，每项先时间秒数再金币枚数。第一星有特殊条件时不使用表中秒数，第三星始终看后一项。逐项如下。

```cpp
   1  // 模块说明：星级与通关结算。星级只看“是否通关 + 三个独立条件”，不因重生或重玩回退，并且多次重玩星级取最高。
   2  // drawLevelStars() 供选关卡片复用；drawVictoryScreen() 负责结算页与“下一关”按钮。
   3  // 独立星级模块：第一星按关卡判断；白饭与金币各占一星。
   4  #include "StarSystem.h"
   5  #include "World.h"
   6  #include "RetroUI.h"
   7  #pragma warning(push)
   8  #pragma warning(disable: 4201)
   9  #include <graphics.h>
  10  #pragma warning(pop)
  11  #include <algorithm>
  12  #include <cmath>
  13  #include <string>
  15  namespace game {
  16  // 每行是本关的秒数和金币目标，非计时关只使用金币目标。
  17  StarRules starRules(int chapter) {
  18     // 定义十五组星级评价规则
  19      constexpr StarRules rules[]{
  20          // 第一阶段：新手适应
```


### L21–39

- **L21**　`{ 60, 12},   // 第1关`　配置时间参数 60 秒，第三星至少捡 12 枚金币。第一星是否使用限时以 L56 起的分支为准。。原注　第1关
- **L22**　`{120, 14},   // 第2关`　配置时间参数 120 秒，第三星至少捡 14 枚金币。第一星是否使用限时以 L56 起的分支为准。。原注　第2关
- **L23**　`{135, 18},   // 第3关`　配置时间参数 135 秒，第三星至少捡 18 枚金币。第一星是否使用限时以 L56 起的分支为准。。原注　第3关
- **L24**　`{150, 18},   // 第4关：躲激光`　配置时间参数 150 秒，第三星至少捡 18 枚金币。第一星是否使用限时以 L56 起的分支为准。。原注　第4关：躲激光
- **L25**　`{180, 20},   // 第5关：BOSS星`　配置时间参数 180 秒，第三星至少捡 20 枚金币。第一星是否使用限时以 L56 起的分支为准。。原注　第5关：BOSS星

> L27　 第二阶段：进阶挑战

- **L28**　`{ 90, 20},   // 第6关`　配置时间参数 90 秒，第三星至少捡 20 枚金币。第一星是否使用限时以 L56 起的分支为准。。原注　第6关
- **L29**　`{ 85, 22},   // 第7关`　配置时间参数 85 秒，第三星至少捡 22 枚金币。第一星是否使用限时以 L56 起的分支为准。。原注　第7关
- **L30**　`{100, 24},   // 第8关`　配置时间参数 100 秒，第三星至少捡 24 枚金币。第一星是否使用限时以 L56 起的分支为准。。原注　第8关
- **L31**　`{180, 27},   // 第9关：躲齿轮`　配置时间参数 180 秒，第三星至少捡 27 枚金币。第一星是否使用限时以 L56 起的分支为准。。原注　第9关：躲齿轮
- **L32**　`{210, 24},   // 第10关：BOSS星`　配置时间参数 210 秒，第三星至少捡 24 枚金币。第一星是否使用限时以 L56 起的分支为准。。原注　第10关：BOSS星

> L34　 第三阶段：极限试炼

- **L35**　`{165, 26},   // 第11关`　配置时间参数 165 秒，第三星至少捡 26 枚金币。第一星是否使用限时以 L56 起的分支为准。。原注　第11关
- **L36**　`{210, 24},   // 第12关：地图最长，断桥较多`　配置时间参数 210 秒，第三星至少捡 24 枚金币。第一星是否使用限时以 L56 起的分支为准。。原注　第12关：地图最长，断桥较多
- **L37**　`{180, 28},   // 第13关`　配置时间参数 180 秒，第三星至少捡 28 枚金币。第一星是否使用限时以 L56 起的分支为准。。原注　第13关
- **L38**　`{ 75, 30},   // 第14关：三命速通`　配置时间参数 75 秒，第三星至少捡 30 枚金币。第一星是否使用限时以 L56 起的分支为准。。原注　第14关：三命速通
- **L39**　`{240, 28}    // 第15关：最终BOSS星`　配置时间参数 240 秒，第三星至少捡 28 枚金币。第一星是否使用限时以 L56 起的分支为准。。原注　第15关：最终BOSS星

### L40–61

先把负号归零，大于 14 的收至 14，最后返回副本。判第一星时改用人读的章节号。第二不坠坑、第三击败至少三个不同编号、第四不死于激光，第 5、10、15 关必须有首领击败记录，即使允许绕过也不能自动得星。

```cpp
  41      if (chapter < 0) {
  42          chapter = 0;
  45      if (chapter > 14) {
  46          chapter = 14;
  48      // 获取对应的评价规则
  49      StarRules result = rules[chapter];
  51      // 返回结果
  52      return result;
  55  // 这里按实际关号写规则，和选关卡片上的数字一致。第 1、6、7、8 关沿用限时。
  56  static bool earnedFirstStar(const World& w, int limit) {
  57      switch (w.chapter + 1) {
  58      case 2:  return !w.challenge.fellIntoPit;
  59      case 3:  return w.scoring.defeatedEnemyCount() >= 3;
  60      case 4:  return !w.challenge.killedByLaser;
  61      case 5: case 10: case 15: return w.scoring.hasDefeatedBoss();
```


### L62–71

第九和十一分别检查未死于锯和 Claude，十二要求直接炸中，十三连盾挡也算中，十四要死亡少于三且不超时。其余才只查限时，恰好到限也可。

```cpp
  62      case 9:  return !w.challenge.killedBySaw;
  63      case 11: return !w.challenge.killedByClaude;
  64      case 12: return w.challenge.blastedClaude;
  65      case 13: return !w.challenge.hitByGpt;
  66      case 14: return w.deaths < 3 && w.elapsed <= limit;
  67      default: return w.elapsed <= limit;
  71  // 选关与结算使用同一份目标文字，秒数从上方表格读取。
```


### L72–87

这里按同一章节分派生成界面描述。第二、三、四、五十十五、九、十一至十四分别对照 L58–66。提前拼好限时文本，十四再追加死亡限制。改文案本身不会改达成条件。

```cpp
  72  std::wstring firstStarGoal(int chapter) {
  73      const std::wstring timed = std::to_wstring(starRules(chapter).timeLimit) + L" 秒内通关";
  74      switch (chapter + 1) {
  75      case 2:  return L"全程不坠入深渊";
  76      case 3:  return L"击败至少 3 名不同的敌人";
  77      case 4:  return L"不被激光击杀";
  78      case 5: case 10: case 15: return L"击败本关 BOSS";
  79      case 9:  return L"不被齿轮击杀";
  80      case 11: return L"不被 Claude 击杀";
  81      case 12: return L"用手榴弹直接炸死一名 Claude";
  82      case 13: return L"全程不被 GPT 文字击中（抵挡也算命中）";
  83      case 14: return L"三命速通：" + timed + L"，最多死亡 2 次";
  84      default: return timed;
```


### L88–92

先构造全空结果，未赢、已死、无尽直接交回。取本关阈值后逐项独立判定。

```cpp
  88  StarResult evaluateStars(const World& world) {
  89      // 只在闯关成功后授星，无尽、死亡和未通关状态都不提前结算。
  90      StarResult result;
  91      if (!world.won || world.dead || world.endless) return result;
  92      const auto rules = starRules(world.chapter);
```


### L93–99

- **L93**　`result.achieved[0] = earnedFirstStar(world, rules.timeLimit);`　第一项交给本关挑战函数，传入限时，但有些关另查行为记录。
- **L94**　`result.achieved[1] = std::any_of(world.level.feathers.begin(), world.level.feathers.end(),`　第二项扫描奖励列表，只需找到一项符合下面的谓词。
- **L95**　`[](const auto& rice) { return rice.collected; });`　逐项读 collected，空列表时 any_of 为假。
- **L96**　`result.achieved[2] = world.scoring.coinsCollected() >= rules.coinTarget;`　第三项比较本局拾取数与关卡目标，恰好相等也算达成。
- **L97**　`for (bool achieved : result.achieved) if (achieved) ++result.count;`　遍历三项独立布尔值，每个真值贡献一星。
- **L98**　`return result;`　按值送回明细和总数，Game.cpp L626 读取 count。

### L100–122

三个按钮共享同一排。星形用十顶点、内外交替半径，从上方起绕一圈。填充和轮廓区分是否得星。选关把历史星数夹到 0–3，缩为 0.16 倍，水平每 20 px 一颗。

```cpp
 100  namespace {
 101  // 按钮与命中共用逻辑坐标，全屏与窗口缩放沿用主循环的坐标转换。
 102  constexpr Rect buttons[]{{160, 506, 200, 54}, {380, 506, 200, 54}, {600, 506, 200, 54}};
 103  void star(int x, int y, bool filled, double scale = 1) {
 104      // 外半径与内半径交替构成十个顶点；未获得时仅画边，不填充内部。
 105      POINT points[10];
 106      for (int i = 0; i < 10; ++i) {
 107          const double angle = -1.57079632679 + i * 3.14159265359 / 5;
 108          const double radius = (i % 2 == 0 ? 43 : 19) * scale;
 109          points[i] = {static_cast<LONG>(x + std::cos(angle) * radius), static_cast<LONG>(y + std::sin(angle) * radius)};
 111      setlinecolor(filled ? RGB(164, 99, 25) : RGB(152, 123, 81));
 112      setlinestyle(PS_SOLID, 3);
 113      if (filled) { setfillcolor(RGB(255, 202, 70)); fillpolygon(points, 10); }
 114      else polygon(points, 10);
 115      setlinestyle(PS_SOLID, 1);
 118  void drawLevelStars(int x, int y, int earned) {
 119      // 选关卡片沿用结算页的星形：亮星为历史最高星数，空星提示还有目标未达成。
 120      const int filled = std::clamp(earned, 0, 3);
 121      for (int i = 0; i < 3; ++i) star(x + i * 20, y, i < filled, 0.16);
```


### L123–139

按左上含、右下不含查三块，依序返回下一关、重开、主页。末关第一块仍给 Next，由 Game.cpp 转回主页。画面取本次成绩和规则，先压暗再铺面板与关名。

```cpp
 123  VictoryAction victoryScreenClick(int x, int y) {
 124      // 点击按钮外不执行操作，末关的“下一步”由主循环改为返回首页。
 125      for (int i = 0; i < 3; ++i) {
 126          const auto& r = buttons[i];
 127          if (x >= r.x && x < r.right() && y >= r.y && y < r.bottom())
 128              return i == 0 ? VictoryAction::Next : (i == 1 ? VictoryAction::Restart : VictoryAction::Home);
 130      return VictoryAction::None;
 132  void drawVictoryScreen(const World& world, float age) {
 133      // 第一步：覆盖游戏场景，展示关卡标题、总星数、最终分数与实际用时。
 134      const auto result = evaluateStars(world);
 135      const auto rules = starRules(world.chapter);
 136      DrawScreenTint(RGB(34, 22, 14), 112);
 137      DrawRetroPanel(90, 42, 780, 558);
 138      DrawRetroTextCentered(480, 62, L"挑战完成 / " + world.level.name, 28, RGB(71, 44, 27));
 139      // 依次揭晓星级，保留原有回弹动画与闪光。
```


### L140–152

每颗先画空轮廓，延迟 0.25 秒起、相邻错开 0.45 秒。按总数从左点亮，0.15 秒长到 1.35 倍再用衰减余弦回弹。前 0.65 秒十个闪点每隔一成圆周，半径外扩而点自身缩小。

```cpp
 140  for (int i = 0; i < 3; ++i) {
 141      const float t = age - 0.25f - i * 0.45f;
 142      star(360 + i * 120, 164, false);
 143      if (i >= result.count || t < 0) continue;
 144      const double scale = t < 0.15f ? t / 0.15f * 1.35 : 1 + 0.35 * std::exp(-(t - 0.15) * 9) * std::cos((t - 0.15) * 15);
 145      star(360 + i * 120, 164, true, scale);
 146      if (t < 0.65f) for (int ray = 0; ray < 10; ++ray) {
 147          const double angle = ray * 0.62831853;
 148          setfillcolor(RGB(255, 220, 110));
 149          solidcircle(360 + i * 120 + static_cast<int>(std::cos(angle) * (45 + t * 65)),
 150              164 + static_cast<int>(std::sin(angle) * (45 + t * 65)), std::max(1, static_cast<int>(4 * (1 - t / 0.65f))));
```


### L153–164

总分旁显示总星数，耗时向上取整，日常顶栏则向零截断。目标列表第一项取关卡文字，第二项固定白饭，第三项把实得金币和门槛并列。逐项看 achieved 选文字和颜色，故只拿第三星时仍点亮左边第一颗大星。

```cpp
 153  DrawRetroTextCentered(480, 220, std::to_wstring(result.count) + L" / 3 星     得分 " + std::to_wstring(world.scoring.total()), 28, RGB(139, 80, 20));
 154  DrawRetroTextCentered(480, 261, L"用时 " + std::to_wstring(static_cast<int>(std::ceil(world.elapsed))) + L" 秒    死亡 " +
 155      std::to_wstring(world.deaths) + L" 次", 20, RGB(110, 78, 48));
 156  DrawDivider(185, 775, 295);
 157  // 第二步：逐项显示获星原因，独立达成任意一项都加一星，无需按顺序领取。
 158  const std::wstring first = firstStarGoal(world.chapter);
 159  const std::wstring objectives[]{first, L"探索目标：吃到本关白饭", L"金币目标：" +
 160      std::to_wstring(world.scoring.coinsCollected()) + L" / " + std::to_wstring(rules.coinTarget) + L" 枚"};
 161  for (int i = 0; i < 3; ++i)
 162      DrawRetroText(175, 310 + i * 48, (result.achieved[i] ? L"已达成   " : L"未达成   ") + objectives[i], 20,
 163          result.achieved[i] ? RGB(34, 105, 66) : RGB(138, 71, 52));
 164  // 第三步：保留快捷键，同时提供可点击的下一关、重玩与首页按钮。
```


### L165–172

末关把第一个按钮改写为返回首页，另外两项仍为重玩与主页。循环复用点击矩形，只有首项传入高亮。

```cpp
 165  const wchar_t* labels[]{world.chapter < 14 ? L"下一关  Enter" : L"返回首页  Enter", L"重玩本关  R", L"主页面  Esc"};
 166  for (int i = 0; i < 3; ++i) {
 167      const auto& r = buttons[i];
 168      DrawRetroButton(static_cast<int>(r.x), static_cast<int>(r.y), static_cast<int>(r.w),
 169          static_cast<int>(r.h), labels[i], i == 0);
```


<a id="f20"></a>
## 20　src/DisplayLayout.h · 逻辑画布与实际窗口之间的映射

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/DisplayLayout.h) · [回到路线](#route)


### L1–14

Viewport 前两项是居中后的左上角，后两项是内容宽高。mapPoint 在边缘用左闭右开，点中黑边直接返回假且不写输出。先减偏移再乘逻辑尺寸并整除实际尺寸，若先做整除，大多数点会变成零。

```cpp
   1  // 显示坐标换算：不同屏幕比例下居中显示 3:2 画面，黑边不能触发菜单按钮。
   2  #pragma once
   3  #include <algorithm>
   4  namespace game {
   5  struct Viewport {
   6      int x, y, width, height;
   7      bool mapPoint(int px, int py, int& logicalX, int& logicalY) const {
   8          // 先排除画布外的鼠标，再按实际内容区域映射到 960×640。
   9          if (px < x || py < y || px >= x + width || py >= y + height) return false;
  10          logicalX = (px - x) * 960 / width;
  11          logicalY = (py - y) * 640 / height;
  12          return true;
```


### L15–20

以宽除三和高除二中的较小值当单位，至少一，宽高乘回后剩下的空间各分一半。以 1920×1080 为例，单位 540，内容 1620×1080，左边留 150，客户区中心映到 (480,320)。

```cpp
  15  inline Viewport fitViewport(int clientWidth, int clientHeight) {
  16      // 使用整数 3:2 单元，保持角色和按钮比例一致，剩余区域留作居中边框。
  17      const int unit = std::max(1, std::min(clientWidth / 3, clientHeight / 2));
  18      return {(clientWidth - unit * 3) / 2, (clientHeight - unit * 2) / 2, unit * 3, unit * 2};
```


<a id="f21"></a>
## 21　src/SceneRenderer.h · 场景绘制入口

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/SceneRenderer.h) · [回到路线](#route)


### L1–12

所有场景入口只读世界。主路与高路分两层，背景和战斗另调。drawLandscape 多接四个目标矩形参数，菜单可借它画小预览，省略 camera 时从静止原点看。Game.cpp L741、765–766、802 决定层序。

```cpp
   1  // 场景绘制接口：不同关卡的背景与特殊机关，全部在逻辑画布上绘制。
   2  #pragma once
   3  #include "World.h"
   4  namespace game {
   5  // 地形按主题绘制纹理；高路机关显示运动轨迹、预警和星羽位置。
   6  void drawTerrain(const World& world);
   7  void drawAdventureScene(const World& world);
   8  // 菜单预览和关卡使用同一套像素风景，镜头只影响远近景的滚动。
   9  void drawLandscape(int x, int y, int width, int height, int theme, float camera = 0);
  10  void drawBackground(const World& world);
  11  void drawCombatScene(const World& world);
```


<a id="f22"></a>
## 22　src/SceneRenderer.cpp · 远景、地形、机关和战斗图层

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/SceneRenderer.cpp) · [回到路线](#route)


### L1–30

本文件从 World 读实体并用 EasyX 输出，fill 接收两角。text 先设置字体，以字号决定描边偏移为一或二像素，深色偏移字先画、正色盖中心，避免浅字淹没在天空上。

```cpp
   1  // 模块说明：场景绘制。按主题（0–4 闯关、5 无尽星空）画背景、平台、机关、敌人与 BOSS。
   2  // 所有绘制都换算到逻辑画布坐标，与碰撞使用同一套矩形，避免“看着碰到却没判到”。
   3  // 新增机关外观时在这里加绘制分支，尺寸直接取规则层结构体的 body。
   4  // 六种主题背景与战斗画面：五个闯关主题加无尽星空，不依赖外部素材文件。
   5  #include "SceneRenderer.h"
   6  #include "CharacterRenderer.h"
   7  #include "Combat.h"
   8  #include "AdventureMechanics.h"
   9  #pragma warning(push)
  10  #pragma warning(disable: 4201)
  11  #include <graphics.h>
  12  #pragma warning(pop)
  13  #include <algorithm>
  14  #include <cmath>
  16  namespace game {
  17  namespace {
  18  void fill(int x, int y, int r, int b, COLORREF color) { setfillcolor(color); solidrectangle(x, y, r, b); }
  19  // 深色描边让浅色敌人名、预警和文字弹幕在天空与地形上都可辨认。
  20  void text(int x, int y, const std::wstring& value, COLORREF color, int size = 18) {
  21      settextstyle(size, 0, L"Microsoft YaHei");
  22      settextcolor(RGB(49, 38, 52));
  23      int border = size >= 30 ? 2 : 1;
  24      outtextxy(x + border, y, value.c_str());
```

```cpp
  25  outtextxy(x - border, y, value.c_str());
  26  outtextxy(x, y + border, value.c_str());
  27  outtextxy(x, y - border, value.c_str());
  28  settextcolor(color);
  29  outtextxy(x, y, value.c_str());
```


### L31–54

拖尾时长不能超过已飞时间，刚生成没有历史就返回。先减镜头求当下中心，从最大滞后逐步采到现在。x 用速度反推，y 调与规则相同的 starY 并加半身高。首点只作起始，之后按 lag 降低远端亮度，连成渐亮曲线。

```cpp
  31  // 从星弹的当前位置沿已飞过的曲线回采，拖尾只参与绘制。
  32  void drawStarTrail(const Projectile& shot, float cameraX) {
  33      constexpr float duration = 0.8f;
  34      constexpr int segments = 32;
  35      const float age = shot.waveAge;
  36      const float span = std::min(age, duration);
  37      if (span <= 0) return;
  38      const float headX = shot.body.x + shot.body.w * 0.5f - cameraX;
  39      POINT previous{};
  40      for (int i = 0; i <= segments; ++i) {
  41          const float lag = span * (segments - i) / segments;
  42          POINT point{std::lround(headX - shot.vx * lag),
  43              std::lround(shot.starY(age - lag) + shot.body.h * 0.5f)};
  44          if (i > 0) {
  45              const float strength = 1 - lag / duration;
  46              const float light = 0.28f + strength * 0.62f;
  47              setlinecolor(RGB(255 * light, (shot.accent ? 118 : 224) * light,
  48                  (shot.accent ? 198 : 96) * light));
  49              setlinestyle(PS_SOLID, 1 + static_cast<int>(3 * strength));
  50              line(previous.x, previous.y, point.x, point.y);
  52          previous = point;
```


### L55–79

八个点每次转 π/4，偶点外半径、奇点内半径，交替得四尖。用传入角度整体旋转，先填外轮，再把两种半径缩到 45% 画星核。旋转不改变弹体的矩形。

```cpp
  55  // 发光四芒星绘制：用于 Gemini 前摇预警和金/粉双子星弹幕。
  56  void drawFourPointStar(int cx, int cy, float outerR, float innerR, float angle, COLORREF fillCol, COLORREF coreCol) {
  57      POINT pts[8];
  58      for (int i = 0; i < 8; ++i) {
  59          const float a = angle + i * 0.78539816f;
  60          const float r = (i % 2 == 0) ? outerR : innerR;
  61          pts[i].x = cx + static_cast<LONG>(std::round(std::cos(a) * r));
  62          pts[i].y = cy + static_cast<LONG>(std::round(std::sin(a) * r));
  64      setlinestyle(PS_SOLID, 1);
  65      setlinecolor(RGB(93, 51, 77));
  66      setfillcolor(fillCol);
  67      fillpolygon(pts, 8);
  68      POINT core[8];
  69      for (int i = 0; i < 8; ++i) {
  70          const float a = angle + i * 0.78539816f;
  71          const float r = (i % 2 == 0) ? outerR * 0.45f : innerR * 0.45f;
  72          core[i].x = cx + static_cast<LONG>(std::round(std::cos(a) * r));
  73          core[i].y = cy + static_cast<LONG>(std::round(std::sin(a) * r));
  75      setfillcolor(coreCol);
  76      solidpolygon(core, 8);
  79  namespace {
```


### L80–92

每行八个十六进制值按天空、地平线、日月、云、山脊、坡、中景、近丘写入像素缓冲。L85–90 依次对应主题 0–5。这里按 RRGGBB 直接处理，不能把 EasyX 的 COLORREF 无转换地当成这组字节。

```cpp
  80  // 像素缓冲区直接使用 0xRRGGBB。各层从远到近逐渐变深，留出角色和弹幕的对比度。
  81  struct LandscapeColors {
  82      DWORD sky, horizon, sun, cloud, ridge, slope, middle, nearHill;
  84  constexpr LandscapeColors scenes[]{
  85      {0x579bcc, 0xffe7bc, 0xffefab, 0xfff2d9, 0x91adbb, 0x7796ab, 0x608e88, 0x396963}, // 晴空山谷
  86      {0xb77273, 0xffcf91, 0xffebad, 0xf1b789, 0xc8836e, 0xb36c61, 0x975860, 0x653f50}, // 夕照峡谷
  87      {0x407881, 0xc0d6ae, 0xffefbc, 0xbad6bd, 0x719d93, 0x59888a, 0x417274, 0x27525b}, // 雾林
  88      {0x3c416d, 0xe3a6ad, 0xffd3a4, 0xac89aa, 0x8f7699, 0x786991, 0x57557e, 0x363e63}, // 霓虹城
  89      {0x723c50, 0xf59a68, 0xffce86, 0xdc8063, 0xb46055, 0x904752, 0x70374a, 0x472b40}, // 熔岩要塞
  90      {0x202d57, 0x9879a0, 0xffebc0, 0x716997, 0x665d88, 0x565583, 0x434971, 0x293859}  // 无尽星夜
```


### L93–101

block 先求横向与小画布的交集，空就退出；纵向同样裁剪，每行以行号乘宽再加列号定位。山体从负 x 开始画也不会写到前一行。

```cpp
  93  // 以小画布的像素为单位画色块，超出画面的山峰、云层在这里统一裁切。
  94  constexpr int sceneW = 320, sceneH = 214;
  95  void block(DWORD* pixels, int x, int y, int w, int h, DWORD color) {
  96      const int left = std::max(0, x), right = std::min(sceneW, x + w);
  97      if (left >= right) return;
  98      for (int row = std::max(0, y); row < std::min(sceneH, y + h); ++row)
  99          std::fill(pixels + row * sceneW + left, pixels + row * sceneW + right, color);
```


### L102–111

y=136 以下先铺地平线色，上面 17 条各高 8。用位移 16、8、0 取出红绿蓝，按 band/17 做整数插值再移回、按位或合成。末带只到 16/17，纯地平线色由 L104 补齐。

```cpp
 102  // 天空分段过渡，仅在夜景加入稀疏的星光。日月保持固定，云随远景缓慢移动。
 103  void drawSky(DWORD* pixels, const LandscapeColors& c, int theme, int scroll) {
 104      block(pixels, 0, 136, sceneW, sceneH - 136, c.horizon);
 105      for (int band = 0; band < 17; ++band) {
 106          auto mix = [&](int shift) {
 107              int a = (c.sky >> shift) & 255, b = (c.horizon >> shift) & 255;
 108              return a + (b - a) * band / 17;
 110          block(pixels, 0, band * 8, sceneW, 8, (mix(16) << 16) | (mix(8) << 8) | mix(0));
```

|源码行|本行的作用与核对要点|
|---|---|
|L103|传入目标像素、主题色表和远景滚动量。|
|L104|铺满136以下，防渐变末端露底。|
|L105|17段各八像素正好覆盖上方136行。|
|L106|局部函数借用本带号，三通道共用算法。|
|L107|移位再取低八位得到天空与地平线对应通道。|
|L108|整数插值从天空逼近地平线，最后一带只到十七分之十六。|
|L110|红绿蓝移回原位合成一条横带。|


### L112–121

只在 5、3 两个主题画 55 个星点。x 以画布宽度取余，y 限在 12–88。坐标由编号决定，画面不会随机抖动。编号为八的倍数时再画一横一竖各三像素的十字。

```cpp
 112  if (theme == 5 || theme == 3) {
 113      for (int i = 0; i < 55; ++i) {
 114          int x = (47 * i + i * i) % sceneW, y = 12 + (i * 37) % 77;
 115          block(pixels, x, y, 1, 1, c.sun);
 116          if (i % 8 == 0) {
 117              block(pixels, x - 1, y, 3, 1, c.sun);
 118              block(pixels, x, y - 1, 1, 3, c.sun);
```

|源码行|本行的作用与核对要点|
|---|---|
|L112|仅两种夜景加星。|
|L113|固定55次避免每帧随机变化。|
|L114|横向按宽回卷，纵向限制在12到88。|
|L115|用日月色点一个像素。|
|L116|每八个编号强调一次。|
|L117|左右各延一形成横芒。|
|L118|上下各延一补竖芒。|


### L122–126

从 y=44 到 76 逐行求半宽，左缘总是 250−half，右缘由 edge 控制。主题 5 把右缘截短，保留左侧月牙，截到宽度非正就跳过。日月不读滚动量，位置始终固定。

```cpp
 122  for (int dy = -16; dy <= 16; ++dy) {
 123      int half = static_cast<int>(std::sqrt(272 - dy * dy));
 124      int edge = theme == 5 ? std::min(half, 9 - half + dy / 3) : half;
 125      if (edge > -half) block(pixels, 250 - half, 60 + dy, half + edge, 1, c.sun);
```

|源码行|本行的作用与核对要点|
|---|---|
|L122|遍历日月中心上、下各16行。|
|L123|圆方程求该行半宽，取整成阶梯。|
|L124|主题5向左收右边界形成月牙，其余保留整圆。|
|L125|只画正宽切片，中心固定在250、60。|


### L127–138

六朵云错开 73，横坐标按 438 回卷再向左偏 86，云边缘可在画布外消失。高度与缩放由编号分别取余。五条 block 先铺底带、再垒三层逐渐收窄的云顶，最后在右下添一条细带。

```cpp
 127  for (int i = 0; i < 6; ++i) {
 128      int x = (i * 73 + 438 - scroll % 438) % 438 - 86;
 129      int y = 42 + (i * 23) % 52;
 130      int size = 6 + (i * 3) % 5;
 131      block(pixels, x, y, size * 7, 3, c.cloud);
 132      block(pixels, x + size, y - 4, size * 5, 5, c.cloud);
 133      block(pixels, x + size * 2, y - 9, size * 2, 6, c.cloud);
 134      block(pixels, x + size * 2 + 4, y - 11, size, 3, c.cloud);
 135      block(pixels, x + size * 5, y + 5, size * 3, 1, c.cloud);
```

|源码行|本行的作用与核对要点|
|---|---|
|L127|生成六朵云。|
|L128|按73错开并向左卷动，负偏移避免云在边缘突然出现。|
|L129|高度在42至93内错落。|
|L130|尺寸取6到10让轮廓有别。|
|L131|七倍宽作云底。|
|L132|内移一单位向上盖第二层。|
|L133|收窄为两单位构成云肩。|
|L134|再上抬两像素点最高处。|
|L135|右下另铺细线作飘散尾部。|


### L139–152

每列横坐标加三分之一滚动，按 122 分段，以到中点的距离定斜度。段号改变峰高，小余数添加台阶。主题 1 用平顶断崖，主题 0 在峰顶附近加浅色。以世界位置取样，镜头平移时地貌保持连续。

```cpp
 139  // 按世界坐标计算山脊，滚动时保持每个山峰、松树和楼塔的位置稳定。
 140  void drawHills(DWORD* pixels, const LandscapeColors& c, int theme, int scroll) {
 141      for (int x = 0; x < sceneW; ++x) {
 142          int u = x + scroll / 3;
 143          int side = u % 122 - 61;
 144          int distance = std::abs(side);
 145          int peak = 75 + (u / 122 * 13) % 25;
 146          int top = peak + distance * 4 / 5 + (u % 11) / 4;
 147          if (theme == 1) top = peak + std::max(0, distance - 17) / 5 * 7;
 148          block(pixels, x, top, 1, sceneH, side < 0 ? c.ridge : c.slope);
 149          if (theme == 0 && distance < 19)
 150              block(pixels, x, top, 1, (19 - distance) / 2 + (u % 7) / 2,
 151                    side < 0 ? 0xfff3dc : 0xc0d1d6);
```

|源码行|本行的作用与核对要点|
|---|---|
|L140|复用主题色和卷动量画山，叠在天空上。|
|L141|逐屏幕列算轮廓。|
|L142|加三分之一滚动量使远山移动慢。|
|L143|每122一峰，减61分左右坡。|
|L144|取绝对值让两侧共享高度算法。|
|L145|按峰号改变基准高度避免等高。|
|L146|距离决定坡度，余数添小台阶。|
|L147|主题1中心17范围保平，外侧每五列跳七格。|
|L148|一列填到底，左右分色产生明暗面。|
|L149|仅主题零在距峰19以内铺雪。|
|L150|越靠近峰顶雪越厚，余数打散边沿。|
|L151|按坡向换冷暖雪色，与山体明暗一致。|


### L153–159

两层分别用 middle 和 nearHill，x 从屏左外 30 开始。位置分别叠加一倍与两倍滚动，近层更快。基准 y 为 146 和 179，两个振幅 12、6 的正弦相加使坡度有长短变化。整列填到画布底部。

```cpp
 153  // 中景和近景分别滚动。先画山坡，再补上各主题的轮廓。
 154  for (int layer = 1; layer <= 2; ++layer) {
 155      DWORD color = layer == 1 ? c.middle : c.nearHill;
 156      for (int x = -30; x < sceneW; ++x) {
 157          int u = x + 96 + scroll * layer;
 158          int top = 113 + layer * 33 + static_cast<int>(12 * std::sin(u * 0.035) + 6 * std::sin(u * 0.077));
 159          block(pixels, x, top, 1, sceneH, color);
```

|源码行|本行的作用与核对要点|
|---|---|
|L154|先中景后近景，近景覆盖山脚。|
|L155|按层选择不同轮廓色。|
|L156|左边多算30列容纳部分入屏建筑。|
|L157|层号乘滚动量，近层移动两倍快。|
|L158|基准每层下移33，两种频率叠成起伏。|
|L159|按当前列高度向下填坡。|


### L160–173

主题 3、4 每隔 21 个单位生成楼体，其他列跳到下个 x。屋顶相对山坡抬高 22 到 56。主题 3 加上小顶、天线、四层宽窄交替的窗。主题 4 则在 0、7、14 三个偏移画垛口，下面一点亮色作窄窗。

```cpp
 160  if (theme == 3 || theme == 4) {
 161      if (u % 21 != 0) continue;
 162      int roof = top - 22 - (u / 21 * 17) % 35;
 163      block(pixels, x, roof, 18, 82, color);
 164      if (theme == 3) {
 165          block(pixels, x + 5, roof - 5, 9, 6, color);
 166          block(pixels, x + 9, roof - 14, 1, 10, color);
 167          for (int j = 0; j < 4; ++j)
 168              block(pixels, x + 3, roof + 5 + 6 * j, j % 2 ? 4 : 10, 2, c.ridge);
 169      } else {
 170          for (int dx = 0; dx <= 14; dx += 7)
 171              block(pixels, x + dx, roof - 4, 4, 4, color);
 172          block(pixels, x + 8, roof + 9, 2, 6, c.cloud);
```

|源码行|本行的作用与核对要点|
|---|---|
|L160|两种建筑主题走塔楼分支。|
|L161|每21列才起楼，其他列仍已铺坡。|
|L162|按楼号向上偏22至56。|
|L163|固定宽18、高82保证接入坡面。|
|L164|主题3画有天线的楼顶。|
|L165|顶部收窄一层。|
|L166|细竖线高出屋顶。|
|L167|按四层重复窗口。|
|L168|间隔六，奇偶层交替窄宽。|
|L169|另一主题改用城垛。|
|L170|偏移0、7、14三处。|
|L171|各画四像素方块作垛口。|
|L172|中间亮色窄窗区分墙身。|


### L174–191

主题 1 每隔 38 柱画一块宽 27 的台体，上盖再向两侧各宽两像素。余下主题每十列生成树冠，主题 2 基准尺寸 10，其余 4。三层半宽各多二，行内 d 每增一，两边各宽一、向下走二，得到实心阶梯三角。

```cpp
 174  } else if (theme == 1) {
 175      if (u % 38 == 0) {
 176          block(pixels, x, top - 21, 27, 44, color);
 177          block(pixels, x - 2, top - 22, 31, 4, color);
 179  } else if (u % 10 == 0) {
 180      int size = (theme == 2 ? 10 : 4) + (u / 10 * 7) % 8;
 181      for (int step = 0; step < 3; ++step) {
 182          int radius = size / 3 + step * 2;
 183          for (int d = 0; d <= radius; ++d)
 184              block(pixels, x - d, top - size * 2 + step * size / 2 + d * 2, 2 * d + 1, 2, color);
```

|源码行|本行的作用与核对要点|
|---|---|
|L174|主题1单独走平顶轮廓。|
|L175|每38单位放一处。|
|L176|向山坡上方突出21。|
|L177|顶盖左右各多出二形成檐口。|
|L179|剩余主题每十列一棵树。|
|L180|主题2基准尺寸增六，编号取余产生变化。|
|L181|每棵分三层树冠。|
|L182|越往下每层半宽多二。|
|L183|从单点逐行扩到整层。|
|L184|左右各扩d，宽为两倍加一保证奇数居中。|


### L192–211

静态小图与上次主题、滚动量跨帧保存。镜头每约 18 px 改一格；只有缓存键改变才取像素、重绘天空山丘、更新键。源图始终要缩放复制到当前工作目标，菜单与全屏可共用。drawBackground 传整个逻辑画布。

```cpp
 192  // 用最近邻放大像素画，静止镜头直接复用上一帧。所有画面仅使用显示坐标。
 193  void drawLandscape(int x, int y, int width, int height, int theme, float camera) {
 194      static IMAGE landscape(sceneW, sceneH);
 195      static int lastTheme = -1, lastScroll = -1;
 196      int scroll = static_cast<int>(camera / 18);
 197      if (theme != lastTheme || scroll != lastScroll) {
 198          const auto& colors = scenes[theme];
 199          DWORD* pixels = GetImageBuffer(&landscape);
 200          drawSky(pixels, colors, theme, scroll / 6);
 201          drawHills(pixels, colors, theme, scroll);
 202          lastTheme = theme;
 203          lastScroll = scroll;
 205      HDC canvas = GetImageHDC(GetWorkingImage());
 206      SetStretchBltMode(canvas, COLORONCOLOR);
 207      StretchBlt(canvas, x, y, width, height, GetImageHDC(&landscape), 0, 0, sceneW, sceneH, SRCCOPY);
 209  void drawBackground(const World& w) {
 210      drawLandscape(0, 0, ScreenWidth, ScreenHeight, w.level.theme, w.cameraX());
```


### L212–225

两组六色分别管台身和顶面，均用主题下标。按平台号先排除坍塌项，横坐标两端减镜头，纵坐标不动，完全离屏就跳过。L223 按平台号找断桥记录。断桥换棕底，踩过再换红顶，右下各减一避免越过物理范围。

```cpp
 212  void drawTerrain(const World& w) {
 213      // 第一步：每种主题提供独立顶面和底材，不改变真实地形外框。
 214      const COLORREF base[]{RGB(124, 82, 57), RGB(114, 76, 64), RGB(44, 74, 65), RGB(46, 49, 79), RGB(72, 43, 49), RGB(46, 56, 89)};
 215      const COLORREF top[]{RGB(153, 202, 91), RGB(224, 167, 110), RGB(106, 191, 143), RGB(107, 211, 230), RGB(231, 137, 82), RGB(148, 159, 239)};
 216      for (std::size_t i = 0; i < w.level.platforms.size(); ++i) {
 217          if (!w.platformSolid(i)) continue;
 218          const auto& p = w.level.platforms[i];
 219          const int x = static_cast<int>(p.x - w.cameraX()), y = static_cast<int>(p.y);
 220          const int right = static_cast<int>(p.right() - w.cameraX()), bottom = static_cast<int>(p.bottom());
 221          if (right < 0 || x > ScreenWidth) continue;
 222          bool fragile = false, touched = false;
 223          for (const auto& f : w.level.fragile) if (f.index == i) { fragile = true; touched = f.touched; }
 224          fill(x, y, right - 1, bottom - 1, fragile ? RGB(135, 94, 69) : base[w.level.theme]);
 225          fill(x, y, right - 1, y + 4, touched ? RGB(255, 116, 75) : top[w.level.theme]);
```

|源码行|本行的作用与核对要点|
|---|---|
|L212|只读世界取得平台与镜头。|
|L214|六种台身色与主题编号对齐。|
|L215|同顺序顶色突出可落脚边缘。|
|L216|用下标关联平台和断桥表。|
|L217|已塌不画，保持视觉与碰撞一致。|
|L218|只读引用避免复制平台。|
|L219|左端减镜头，顶面原高取整。|
|L220|右端也减镜头，底面保持原高。|
|L221|完全离屏就跳过后续细节。|
|L222|默认当作未踩的普通台。|
|L223|同编号才取脆弱及已踩状态。|
|L224|断桥换棕色，右下减一防多画边界。|
|L225|踩后顶条变红，提示倒计时已开始。|


### L226–234

实体石台把底色的 RGB 三通道分别加 34、27、18 得砖面亮色。在顶面下沿和底边各铺三像素暗条，第一处亮块从左偏 24 起，每隔 30 重复，末块右缘限制在平台内。

```cpp
 226  // 用深色外缘和浅色砖面把平台从远山中分离出来。
 227  if (!fragile) {
 228      const COLORREF stone = base[w.level.theme];
 229      const COLORREF edge = RGB(GetRValue(stone) + 34, GetGValue(stone) + 27, GetBValue(stone) + 18);
 230      fill(x, y + 5, right - 1, y + 7, RGB(53, 44, 46));
 231      fill(x, bottom - 3, right - 1, bottom - 1, RGB(53, 44, 46));
 232      for (int tx = x + 24; tx < right - 3; tx += 30)
 233          fill(tx, y + 9, std::min(tx + 12, right - 1), y + 10, edge);
```

|源码行|本行的作用与核对要点|
|---|---|
|L227|仅普通石台有砖面高光。|
|L228|复用当前台身底色。|
|L229|三个通道不同幅度提亮得到砖纹。|
|L230|顶条下压三像素暗边。|
|L231|底部三行同色收边。|
|L232|从左偏24开始每30一块。|
|L233|高光右端裁到平台内防悬出。|


### L235–246

纹路起点比上面的亮块早 4 px。断桥先向左下再折回，实体台用垂直接缝和稍向右的短横。主题 0 和 2 再每隔 17 像素添两根草叶。草尖虽在台面上方，World.cpp L347 仍按原始 y 落脚。

```cpp
 235  // 第二步：石块接缝、桥面裂纹与草沿区分可站立表面和危险机关。
 236  setlinecolor(RGB(38, 42, 49));
 237  for (int tx = x + 20; tx < right; tx += 30) {
 238      if (fragile) { line(tx, y + 5, tx - 7, y + 12); line(tx - 7, y + 12, tx - 2, bottom - 1); }
 239      else { line(tx, y + 7, tx, bottom - 1); line(tx + 2, y + 13, std::min(tx + 15, right - 1), y + 13); }
 241  if (w.level.theme == 0 || w.level.theme == 2) {
 242      setlinecolor(top[w.level.theme]);
 243      for (int tx = x + 8; tx < right - 4; tx += 17) { line(tx, y, tx - 2, y - 4); line(tx, y, tx + 3, y - 3); }
```

|源码行|本行的作用与核对要点|
|---|---|
|L236|切换深线区分材质接缝。|
|L237|每30像素放一组纹路，起点比高光早四。|
|L238|断桥折向左下再回右下形成裂口。|
|L239|石台用竖缝和截短横缝表示砖块。|
|L241|仅草地和森林主题生草。|
|L242|沿用顶面色连接草根。|
|L243|每17像素左右各伸一叶，不改变站立高度。|


### L247–259

只画未收取金币。16×16 矩形各加 8 取中心，横向保留 12 的屏边余量。外圆、内缘和细线都以此中心对齐。局部 rect 函数把接下来的世界矩形统一换到屏幕。

```cpp
 247  void drawAdventureScene(const World& w) {
 248      // 金币沿主线和跳跃弧线分布；已收集后隐藏，金币中心与拾取碰撞盒一致。
 249      for (const auto& coin : w.level.coins) if (!coin.collected) {
 250          const int x = static_cast<int>(coin.body.x + 8 - w.cameraX()), y = static_cast<int>(coin.body.y + 8);
 251          if (x < -12 || x > ScreenWidth + 12) continue;
 252          setfillcolor(RGB(154, 100, 29)); solidcircle(x, y, 9);
 253          setfillcolor(RGB(255, 207, 65)); solidcircle(x, y, 7);
 254          setlinecolor(RGB(255, 245, 169)); line(x, y - 4, x, y + 4);
 255          setfillcolor(RGB(255, 250, 193)); solidcircle(x - 3, y - 3, 2);
 257      // 第一步：高路用蓝色单向台面，与普通实体平台区分；移动轨迹在背后以虚线绘制。
 258      const auto rect = [&](const Rect& r, COLORREF c) { fill(static_cast<int>(r.x - w.cameraX()), static_cast<int>(r.y),
 259          static_cast<int>(r.right() - w.cameraX()), static_cast<int>(r.bottom()), c); };
```

|源码行|本行的作用与核对要点|
|---|---|
|L247|单独绘制主路金币和高路道具。|
|L249|已收的币跳过，避免重复显示。|
|L250|宽高各16，偏8取圆心并减镜头。|
|L251|两侧留12像素使贴边圆仍可见。|
|L252|九像素棕色外圈勾边。|
|L253|七像素金色内芯保留两像素深边。|
|L254|中央竖线表现币面。|
|L255|左上亮点表现反光。|
|L258|封装矩形转换，左端减镜头后取整。|
|L259|右端同减镜头，底边与颜色原样用于后续填充。|


### L260–274

只在行程非零时画轨迹，两端取平台原点与终点各加半宽、下移 8。点线画完改回实线。有效时画深底、顶条和间距 12 的小纹理，定时用紫、普通用青。无效时只留虚框，再次复原线型。

```cpp
 260  for (const auto& p : w.level.skyPlatforms) {
 261      const int x = static_cast<int>(p.body.x - w.cameraX()), y = static_cast<int>(p.body.y);
 262      if (p.travelX != 0 || p.travelY != 0) {
 263          setlinestyle(PS_DOT, 1); setlinecolor(RGB(103, 143, 160));
 264          line(static_cast<int>(p.homeX + p.body.w / 2 - w.cameraX()), static_cast<int>(p.homeY + 8),
 265              static_cast<int>(p.homeX + p.travelX + p.body.w / 2 - w.cameraX()), static_cast<int>(p.homeY + p.travelY + 8));
 266          setlinestyle(PS_SOLID, 1);
 268      if (skyActive(p, w.elapsed)) {
 269          rect(p.body, RGB(49, 87, 105)); rect({p.body.x, p.body.y, p.body.w, 4}, p.timed ? RGB(204, 159, 245) : RGB(120, 225, 224));
 270          for (int tx = x + 8; tx < x + p.body.w - 4; tx += 12) fill(tx, y + 8, tx + 4, y + 10, RGB(100, 143, 162));
 271      } else {
 272          setlinecolor(RGB(151, 124, 190)); setlinestyle(PS_DOT, 1);
 273          rectangle(x, y, static_cast<int>(x + p.body.w), static_cast<int>(y + p.body.h)); setlinestyle(PS_SOLID, 1);
```

|源码行|本行的作用与核对要点|
|---|---|
|L260|每块高路独立判断运动与定时。|
|L261|取本步台面左上，不能拿原点代替。|
|L262|任一轴有行程才画路线。|
|L263|临时切青灰点线区别实体台。|
|L264|起点用原台水平中心和下移八的高度。|
|L265|终点叠加两轴总行程，横向同减镜头。|
|L266|恢复实线防后画轮廓断开。|
|L268|与落地逻辑共用当前有效性。|
|L269|深底配四高顶条，紫色标定时、青色标常驻。|
|L270|每12像素加短纹突出可站表面。|
|L271|无效阶段保留位置提示。|
|L272|切紫灰虚线标示空位。|
|L273|只描边并立即恢复实线。|


### L275–280

定时台的 elapsed 对周期取余，再除周期得到相位，宽度乘一减相位，从满到空。AdventureMechanics.cpp L11 在 75% 时就关闭台面，因此条剩四分之一时已不能站，最后四分之一仍画条。

```cpp
 275  // 定时台面上方的进度条让玩家看得见即将消失的时机。
 276  if (p.timed) {
 277      const float phase = std::fmod(w.elapsed, p.period) / p.period;
 278      rect({p.body.x, p.body.y - 7, p.body.w * (1 - phase), 2}, RGB(214, 172, 255));
```

|源码行|本行的作用与核对要点|
|---|---|
|L276|只有定时台需要倒计时。|
|L277|周期余数归一化到零至一之间。|
|L278|上方七像素画剩余周期宽度，剩四分之一时已经失效。|


### L281–296

弹簧闪光倒数为正时底座变亮，两侧各缩四且上移五画顶盖。落刺三个顶点形成宽 24 高 32 的倒三角，Warning 阶段才改黄、画叹号并从尖端下三像素连虚线到固定 y=300。它未预测真实落点。

```cpp
 281  // 第二步：弹簧橙色顶盖，落刺预警显示感叹号和下落方向线。
 282  for (const auto& s : w.level.springs) {
 283      rect(s.body, s.flash > 0 ? RGB(255, 244, 173) : RGB(255, 170, 69));
 284      rect({s.body.x + 4, s.body.y - 5, s.body.w - 8, 4}, RGB(250, 217, 123));
 286  for (const auto& f : w.level.fallingSpikes) {
 287      const int x = static_cast<int>(f.body.x - w.cameraX()), y = static_cast<int>(f.body.y);
 288      POINT points[]{{x, y}, {x + 24, y}, {x + 12, y + 32}};
 289      setlinecolor(RGB(99, 45, 69));
 290      setfillcolor(f.phase == FallingPhase::Warning ? RGB(255, 209, 98) : RGB(234, 112, 148));
 291      fillpolygon(points, 3);
 292      if (f.phase == FallingPhase::Warning) {
 293          text(x + 5, y - 24, L"!", RGB(255, 228, 120));
 294          setlinestyle(PS_DOT, 1); setlinecolor(RGB(241, 186, 97)); line(x + 12, y + 35, x + 12, 300); setlinestyle(PS_SOLID, 1);
```

|源码行|本行的作用与核对要点|
|---|---|
|L282|遍历全部弹簧。|
|L283|触发后闪亮，未触发用橙色。|
|L284|两侧缩四、上移五画独立顶盖。|
|L286|按当前阶段逐枚画落刺。|
|L287|用实时位置而非复位高度。|
|L288|顶边24，尖端位于中心下方32。|
|L289|深色描边与背景区隔。|
|L290|预警用黄，其余用粉。|
|L291|按三个顶点填成倒三角。|
|L292|只有预警时额外提示。|
|L293|上移24放感叹号不遮刺体。|
|L294|沿中心画至固定高度300，结束复原线型。|


### L297–303

只画没收集的白饭。x 固定偏 9 后减镜头，y 偏 13 再以每秒 3 弧度上下摆动 3 px，碰撞框不动。有高路时才在世界 x=45 放引导字，镜头向右后会离开屏幕。

```cpp
 297  // 第三步：米饭悬浮发光，碰撞区域固定，收集后不再绘制。
 298  for (const auto& f : w.level.feathers) if (!f.collected) {
 299      const int x = static_cast<int>(f.body.x + 9 - w.cameraX()), y = static_cast<int>(f.body.y + 13 + std::sin(w.elapsed * 3) * 3);
 300      drawRiceBowl(static_cast<float>(x), static_cast<float>(y));
 302  if (!w.level.skyPlatforms.empty()) text(static_cast<int>(45 - w.cameraX()), 338, L"↑ 米饭高路", RGB(213, 234, 203));
```

|源码行|本行的作用与核对要点|
|---|---|
|L298|收取后隐藏白饭。|
|L299|横偏九，纵偏十三并随时间摆动正负三。|
|L300|传浮点中心给共用饭碗绘图函数。|
|L302|确有高路才在世界横坐标45标入口。|


### L304–323

四套图按 BossKind 顺序对应资源 102–105，各项两个切点分隔三帧，名字供血条使用。静态图片与已加载标记按下标成对缓存。尝试读取后即记为已加载，所以失败时会走后面的替代画法。

```cpp
 304  // 每个首领只在第一次见到时读取 PNG。切线来自原图的透明间隙，不能直接三等分。
 305  static void drawBoss(const World& w, float camera) {
 306      struct Sheet {
 307          int resource, cut1, cut2;
 308          const wchar_t* name;
 310      static const Sheet sheets[]{
 311          {102, 722, 1428, L"焦糖王爵"}, {103, 700, 1448, L"绯梦雷君"},
 312          {104, 690, 1448, L"深渊墨皇"}, {105, 726, 1448, L"爆米花拳王"}
 314      const int index = static_cast<int>(w.level.bossKind);
 315      const Sheet& sheet = sheets[index];
 316      static IMAGE images[4];
 317      static bool loaded[4]{};
 318      IMAGE& image = images[index];
 319      if (!loaded[index]) {
 320          loadimage(&image, L"PNG", MAKEINTRESOURCE(sheet.resource));
 321          loaded[index] = true;
```


### L324–334

动作时间非零选帧 2，否则预警选 1，待机 0。相邻切点相减求源宽。横向以首领中心减 48，纵向以脚底减 90，布丁蓄力再上移 12。只有图幅符合 2172×724 才直接索引。

```cpp
 324  // 按首领脚底对齐，缩小时只取一个像素，保留像素画的硬边。
 325  const Rect& body = w.level.bossBody;
 326  const int frame = w.bossAttackTime > 0 ? 2 : (w.bossCharging() ? 1 : 0);
 327  const int cuts[]{0, sheet.cut1, sheet.cut2, 2172};
 328  const int width = cuts[frame + 1] - cuts[frame];
 329  const int left = static_cast<int>(body.x + body.w / 2 - camera) - 48;
 330  int top = static_cast<int>(body.bottom()) - 90;
 331  if (w.level.bossKind == BossKind::Pudding && frame == 1) top -= 12;
 332  if (image.getwidth() == 2172 && image.getheight() == 724) {
 333      const DWORD* pixels = GetImageBuffer(&image);
 334      DWORD* canvas = GetImageBuffer(GetWorkingImage());
```


### L335–347

目标遍历 96×96，先查行列屏界，再把目标位置按比例还原到源行和当前帧源列。高字节透明度至少 128 才覆盖画布，否则保留背景。缺图则改画可见的替代实体。

```cpp
 335      for (int y = 0; y < 96; ++y) {
 336          if (top + y < 0 || top + y >= ScreenHeight) continue;
 337          const int row = (y * 724 / 96) * 2172;
 338          for (int x = 0; x < 96; ++x) {
 339              if (left + x < 0 || left + x >= ScreenWidth) continue;
 340              const DWORD color = pixels[row + cuts[frame] + x * width / 96];
 341              if ((color >> 24) >= 128) canvas[(top + y) * ScreenWidth + left + x] = color;
 344  } else {
 345      // 素材意外缺失时仍能看清有伤害的实体。
 346      fill(left + 20, top + 18, left + 76, top + 90, RGB(180, 50, 70));
```


### L348–364

云首领的虚线和实际电柱读取同一 lightningArea。预警每 16 像素画一段，攻击改成实心亮带。血条与名字独立于贴图，长度按剩余生命缩放。

```cpp
 348  if (w.level.bossKind == BossKind::Cloud && frame != 0) {
 349      const Rect zone = w.lightningArea();
 350      const int x = static_cast<int>(zone.x - camera), bottom = static_cast<int>(zone.bottom());
 351      if (frame == 1) {
 352          for (int y = 112; y < bottom; y += 16) fill(x + 14, y, x + 18, y + 8, RGB(100, 219, 255));
 353          fill(x, bottom - 4, x + 32, bottom, RGB(100, 219, 255));
 354      } else {
 355          fill(x, 112, x + 32, bottom, RGB(64, 202, 250));
 356          fill(x + 9, 112, x + 23, bottom, RGB(240, 255, 255));
 359  fill(330, 120, 630, 134, RGB(68, 27, 36));
 360  fill(330, 120, 330 + w.bossHealth * 25, 134, RGB(233, 75, 91));
 361  text(345, 140, std::wstring(sheet.name) + L"    " + std::to_wstring(w.bossHealth) + L" / 12" +
 362      (w.level.bossGate ? L"" : L"（可绕过）"), RGB(255, 214, 183));
```


### L365–380

先缓存镜头供矩形转换。只遍历活敌，屏幕两侧预留 48 px。avatar 限到 0–3，前三个变图集号 3–5，最后用 8，传给 CharacterRenderer。超出范围只省略绘制，Combat 仍推进世界。

```cpp
 365  void drawCombatScene(const World& w) {
 366      // 第一步：将敌人、锯轮与子弹的世界坐标转换到屏幕，使用与碰撞相同的外框。
 367      const float camera = w.cameraX();
 368      const auto box = [camera](const Rect& r, COLORREF c) {
 369          fill(static_cast<int>(r.x - camera), static_cast<int>(r.y), static_cast<int>(r.right() - camera), static_cast<int>(r.bottom()), c);
 371      for (const auto& enemy : w.level.enemies) if (enemy.alive) {
 372          // 只跳过屏幕外的绘制，世界里的敌人仍正常行动。
 373          if (enemy.body.right() < camera - 48 || enemy.body.x > camera + ScreenWidth + 48) continue;
 374          // AI 形象与碰撞盒分离，名字标识怪物种类；Gemini 使用独立 8 号图集并在出招时展示跃姿。
 375          const int avatar = std::clamp(enemy.avatar, 0, 3);
 376          const int palette = avatar == 3 ? 8 : 3 + avatar;
 377          const bool gemCast = avatar == 3 && enemy.axeFlash > 0;
 378          const bool gemRun = avatar == 3 && enemy.speed > 0 && !gemCast;
 379          drawWhaleGirl(enemy.body.x + 13 - camera, enemy.body.y + 14, 0.75f, enemy.direction,
 380              palette, w.elapsed, w.elapsed * 2.5f, gemCast, 0, 0, gemRun);
```


### L381–403

双星敌人在间隔末 0.60 秒把蓄力时间归一化，头顶中心取身宽一半再上移 24；两种亮色和脉动尺度预告下一发。锯只在近屏处画，以本步外框偏移 12 定中心，八齿等分一圈加时间乘五产生旋转。

```cpp
 381      // Gemini 攻击前 0.60 秒在头顶亮起脉冲四芒星，提示玩家准备躲避交织双星。
 382      if (avatar == 3 && enemy.attackTimer >= GeminiFireInterval - GeminiChargeSeconds) {
 383          const float charge = (enemy.attackTimer - (GeminiFireInterval - GeminiChargeSeconds)) / GeminiChargeSeconds;
 384          const int sx = static_cast<int>(enemy.body.x + 13 - camera);
 385          const int sy = static_cast<int>(enemy.body.y - 24);
 386          const bool pink = static_cast<int>(w.elapsed * 16.0f) % 2 == 1;
 387          drawFourPointStar(sx, sy, 6.0f + charge * 6.0f, 2.5f + charge * 2.0f, w.elapsed * 5.0f,
 388              pink ? RGB(255, 118, 198) : RGB(255, 224, 96), RGB(255, 252, 230));
 390      const wchar_t* names[]{L"Claude", L"GPT", L"Grok", L"Gemini"};
 391      text(static_cast<int>(enemy.body.x - camera), static_cast<int>(enemy.body.y - 18),
 392           names[avatar], avatar == 3 ? RGB(226, 204, 255) : RGB(255, 232, 193), 13);
 394  for (const auto& saw : w.level.saws) {
 395      if (saw.body.right() < camera - 8 || saw.body.x > camera + ScreenWidth + 8) continue;
 396      const int x = static_cast<int>(saw.body.x + 12 - camera), y = static_cast<int>(saw.body.y + 12);
 397      setfillcolor(RGB(179, 197, 207)); solidcircle(x, y, 12);
 398      setlinecolor(RGB(240, 246, 255));
 399      for (int i = 0; i < 8; ++i) {
 400          const float angle = i * 0.7854f + w.elapsed * 5;
 401          line(x, y, x + static_cast<int>(std::cos(angle) * 17), y + static_cast<int>(std::sin(angle) * 17));
```


### L404–430

激光与碰撞共同调用 laserActive，亮时画柱，冷却分段画细线。首领还须有生命且满足接近或动作条件才绘制。炮台从累计时间接近周期判断亮口，拳头平时只留缝，剩余时间大于 1.15 才显示弹出。

```cpp
 404  // 第二步：激光开启时画实体亮柱，冷却时画暗色虚线，帮助玩家判断通行时机。
 405  for (const auto& laser : w.level.lasers) {
 406      box({laser.body.x - 6, laser.body.y - 10, 24, 10}, RGB(100, 116, 149));
 407      if (laserActive(laser, w.elapsed)) {
 408          box(laser.body, RGB(255, 63, 128));
 409          box({laser.body.x + 4, laser.body.y, 4, laser.body.h}, RGB(255, 227, 239));
 410      } else {
 411          for (float y = laser.body.y; y < laser.body.bottom(); y += 16)
 412              box({laser.body.x + 5, y, 2, 6}, RGB(97, 88, 131));
 415  // 第三步：BOSS 显示身体与独立血条，生命归零后开放终点。
 416  // 进入竞技场后才显示血条，避免遮住前半段高路的落刺预警。
 417  if (w.level.boss && w.bossHealth > 0 && (w.player.body.x > w.level.goal.x + 40 - 385 || w.bossAttackTime > 0))
 418      drawBoss(w, camera);
 419  // 炮口在发射前亮起，拳头只在踩踏后短暂伸出，平时仅显示地板接缝。
 420  for (const auto& cannon : w.level.cannons) {
 421      box(cannon.body, RGB(75, 90, 110));
 422      box({cannon.body.x - 8, cannon.body.y + 6, 12, 12}, cannon.timer > cannon.period - 0.5f ? RGB(255, 115, 70) : RGB(140, 160, 180));
 424  for (const auto& fist : w.level.fists) {
 425      box(fist.body, RGB(65, 70, 78));
 426      if (fist.timer > 1.15f) {
 427          box({fist.body.x + 12, fist.body.y - 38, 8, 38}, RGB(190, 200, 210));
 428          box({fist.body.x, fist.body.y - 54, 32, 22}, RGB(245, 115, 80));
```


### L431–447

封禁图从资源 101 读取并缓存。形象 2 的附属图案按朝向落在左右侧。保存旧线型和颜色，先为所有带组号的星画拖尾，再还原画笔，避免后画的拖尾盖住前一颗星。

```cpp
 431  // 图片直接从嵌入资源读取，单独分发 EXE 也能显示用户提供的素材。
 432  static IMAGE banImage;
 433  static bool loaded = false;
 434  if (!loaded) { loadimage(&banImage, L"PNG", MAKEINTRESOURCE(101), BanWidth, BanHeight); loaded = true; }
 435  for (const auto& enemy : w.level.enemies) if (enemy.alive && enemy.avatar == 2) {
 436      const float x = enemy.body.x + (enemy.direction > 0 ? 28 : -18);
 437      box({x, enemy.body.y - 8, 5, 36}, RGB(160,105,65));
 438      box({x - 8, enemy.body.y - 8, enemy.axeFlash > 0 ? 34.0f : 20.0f, 18}, RGB(210,220,235));
 440  // 先画全体拖尾，再画弹体，交点处两颗星依然清晰。
 441  LINESTYLE oldStyle;
 442  getlinestyle(&oldStyle);
 443  const COLORREF oldColor = getlinecolor();
 444  for (const auto& shot : w.projectiles)
 445      if (shot.kind == ShotKind::Star && shot.volley) drawStarTrail(shot, camera);
 446  setlinestyle(&oldStyle);
 447  setlinecolor(oldColor);
```


### L448–468

Ban 贴图，Text 读弹丸自身字符串以 36 号字画。Star 用外框中心、accent 选金或粉的外内色，按时间旋转。布丁宽 30 的敌对波单独画亮边，剩余普通弹按阵营分红和黄。

```cpp
 448  for (const auto& shot : w.projectiles) {
 449      if (shot.kind == ShotKind::Ban) putimage(static_cast<int>(shot.body.x - camera), static_cast<int>(shot.body.y), &banImage);
 450      else if (shot.kind == ShotKind::Text) {
 451          // 字符串弹幕按弹丸自带的文字绘制，内容与碰撞盒宽度一起由发射方决定。
 452          text(static_cast<int>(shot.body.x - camera), static_cast<int>(shot.body.y),
 453               shot.text, RGB(255, 222, 111), 36);
 454      } else if (shot.kind == ShotKind::Star) {
 455          // Gemini 金/粉双色旋转四芒星弹幕，尺寸略大于碰撞中心以突出视觉轮廓。
 456          const int sx = static_cast<int>(shot.body.x + shot.body.w * 0.5f - camera);
 457          const int sy = static_cast<int>(shot.body.y + shot.body.h * 0.5f);
 458          const COLORREF outer = shot.accent == 1 ? RGB(255, 118, 198) : RGB(255, 224, 96);
 459          const COLORREF inner = shot.accent == 1 ? RGB(255, 232, 248) : RGB(255, 252, 220);
 460          drawFourPointStar(sx, sy, 10.5f, 3.8f, w.elapsed * 6.0f + shot.accent * 0.785f, outer, inner);
 461      } else if (shot.hostile && shot.body.w == 30 && w.level.bossKind == BossKind::Pudding) {
 462          box(shot.body, RGB(207, 105, 36));
 463          box({shot.body.x + 3, shot.body.y, 24, 5}, RGB(255, 205, 95));
 464      } else box(shot.body, shot.hostile ? RGB(255,98,99) : RGB(255,231,102));
```


<a id="f23"></a>
## 23　src/CharacterRenderer.h · 角色与成长条接口

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/CharacterRenderer.h) · [回到路线](#route)


### L1–13

图标以中心和半径定位。角色接口把位置、缩放、左右、配色与运动状态分开，time 用于待机，runPhase 用于步态，空中状态再区分下落；最后两项省略适合菜单站姿。饭碗默认缩放 0.65。drawPlayer 从当前世界读动作，不改碰撞。

```cpp
   1  // 像素鲸鱼娘及碗装米饭接口：待机、跑步、起跳、下落共用内嵌图集。
   2  #pragma once
   3  #include "World.h"
   4  namespace game {
   5  // 商店和战斗共用的手榴弹图标。
   6  void drawGrenadeIcon(int x,int y,int r);
   7  // 角色碰撞盒仍为 24×28；头发、鲸鱼尾与头饰仅为装饰。
   8  void drawWhaleGirl(float centerX, float centerY, float scale, int facing, int palette,
   9      float time, float runPhase, bool airborne, float squash, float stretch,
  10      bool running = false, bool falling = false);
  11  void drawRiceBowl(float centerX, float centerY, float scale = 0.65f);
  12  void drawPlayer(const World& world, int palette);
```


<a id="f24"></a>
## 24　src/CharacterRenderer.cpp · 逐像素取色、转向、拉伸和道具图标

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/CharacterRenderer.cpp) · [回到路线](#route)


### L1–14

角色、敌人与独立 Gemini 图集在编译期引入。图标调用以中心和半径作基准，先画主体色、再加刻线和顶部像素细节。这里的线与块只是识别标记，实际触碰由 World.cpp 里的圆矩形距离决定。

```cpp
   1  // 像素鲸鱼娘与米饭绘制：使用内嵌图集，运行时无需外部图片文件。
   2  #include "CharacterRenderer.h"
   3  #include "CharacterSprites.h"
   4  #include "AiSprites.h"
   5  #include "GeminiSprites.h"
   6  #pragma warning(push)
   7  #pragma warning(disable: 4201)
   8  #include <graphics.h>
   9  #pragma warning(pop)
  10  #include <algorithm>
  11  #include <cmath>
  13  namespace game {
  14  // 小号手榴弹像素图标：橄榄绿弹体、菠萝纹、木柄和引线，手持/飞行共用。
```


### L15–21

图标以 (x,y) 为圆心。半径 r+2 的深色圆留下两像素外框，半径 r 的绿色圆覆盖内部。高光向左上偏 r/3，半径至少一，避免小图标的高光被整数除法抹掉。

```cpp
  15  void drawGrenadeIcon(int x, int y, int r) {
  16      setfillcolor(RGB(24, 38, 27));
  17      solidcircle(x, y, r + 2);
  18      setfillcolor(RGB(64,112,70));
  19      solidcircle(x, y, r);
  20      setfillcolor(RGB(102, 154, 96));
  21      solidcircle(x - r / 3, y - r / 3, std::max(1, r / 3));
```

|源码行|本行的作用与核对要点|
|---|---|
|L15|入口按中心和半径绘制游戏图标。|
|L16|选深绿作外轮廓。|
|L17|半径增加两像素留边。|
|L18|切主体绿色覆盖内区。|
|L19|按指定半径填主体。|
|L20|换浅绿准备高光。|
|L21|向左上偏三分之一半径，小尺寸仍至少一点。|


### L22–38

画笔宽至少一，按半径的十四分之一增长。两条横线和两条竖线在中心两侧各偏 r/3，端点向内缩三像素。随后矩形跨到底边外，右上的斜线终点再点亮。只改变图形状态，不影响 World 中的碰撞范围。

```cpp
  22      // 弹体刻线：让图标一眼区别于普通圆球。
  23      setlinecolor(RGB(37, 65, 36));
  24      setlinestyle(PS_SOLID, std::max(1, r / 14));
  25      line(x - r + 3, y - r / 3, x + r - 3, y - r / 3);
  26      line(x - r + 3, y + r / 3, x + r - 3, y + r / 3);
  27      line(x - r / 3, y - r + 3, x - r / 3, y + r - 3);
  28      line(x + r / 3, y - r + 3, x + r / 3, y + r - 3);
  29      setfillcolor(RGB(70, 58, 38));
  30      solidrectangle(x - r / 3, y + r - 2, x + r / 3, y + r + 3);
  31      setlinecolor(RGB(44, 38, 28));
  32      setlinestyle(PS_SOLID, 2);
  33      line(x + r / 2, y - r / 3, x + r, y - r);
  34      setfillcolor(RGB(236, 186, 76));
  35      solidcircle(x + r, y - r, 2);
  38  namespace {
```

|源码行|本行的作用与核对要点|
|---|---|
|L23|换深色线让刻纹可见。|
|L24|线宽随半径增长且至少一。|
|L25|上横纹距中心三分之一半径。|
|L26|下横纹镜像，两端内收三。|
|L27|左竖纹上下留三。|
|L28|右竖纹补成网格。|
|L29|棕色区分下端附件。|
|L30|跨圆底的矩形保留外露部分。|
|L31|选深色画右上短线。|
|L32|固定两像素宽保持醒目。|
|L33|从圆内连到右上角。|
|L34|切亮金作端点。|
|L35|半径二的圆标出线尾。|
|L38|开启匿名命名空间，让下方贴图辅助函数只在本文件可见。|


### L39–49

遍历 64 行 64 列，先按 spriteSet 选字符来源，再统一用 sprites::index 解码，0 跳过。非零必须从对应图集的 Palette 取色。红、绿、蓝分别右移 16、8、0 位并保留低八位。

```cpp
  39  // 最近邻绘制保留像素边缘；镜像、形变与配色仅改变外观。
  40  // spriteSet: 0=鲸鱼娘与米饭，1=Claude/GPT/Grok，2=Gemini。
  41  void drawSprite(int frame, float cx, float bottom, float sx, float sy, int facing, int palette, int spriteSet = 0) {
  42      for (int y = 0; y < 64; ++y) for (int x = 0; x < 64; ++x) {
  43          const char ch = spriteSet == 2 ? geminiSprites::Frames[frame][y][x]
  44              : (spriteSet == 1 ? aiSprites::Frames[frame][y][x] : sprites::Frames[frame][y][x]);
  45          const int index = sprites::index(ch);
  46          if (!index) continue;
  47          const auto color = spriteSet == 2 ? geminiSprites::Palette[index]
  48              : (spriteSet == 1 ? aiSprites::Palette[index] : sprites::Palette[index]);
  49          int r = (color >> 16) & 255, g = (color >> 8) & 255, b = color & 255;
```


### L50–59

只有主图集、非默认配色且蓝色显著高于另两色时才重染。购买色用原通道平均值保明暗，红提至 1.5 倍，金色和玫瑰色分别调整绿蓝。青色提升绿，紫色提升红，各自用上下限避免通道越界。

```cpp
  50  // 只染蓝色区域。商店配色按原像素亮度保留发丝和衣褶的阴影。
  51  if (spriteSet == 0 && palette && b > r + 25 && b > g + 10) {
  52      if (palette == 6 || palette == 7) {
  53          int light = (r + g + b) / 3;
  54          r = std::min(255, light * 3 / 2);
  55          g = palette == 6 ? light : light * 2 / 3;
  56          b = palette == 6 ? light / 3 : light * 9 / 10;
  57      } else if (palette == 1) { g = std::min(255, g + 55); b = std::max(g, b - 10); }
  58      else { r = std::min(255, r + 45); }
```


### L60–70

负朝向用 63−x 水平镜像。以第 32 列和第 58 行作锚，分别对当前像素与相邻边界缩放取整。若两条边映到同一点就跳过；这样缩小时不会凭空多画一列，放大时邻块又能拼接。

```cpp
  60  const int px = facing >= 0 ? x : 63 - x;
  61  const int left = static_cast<int>(std::round(cx + (px - 32) * sx));
  62  const int top = static_cast<int>(std::round(bottom + (y - 58) * sy));
  63  const int right = static_cast<int>(std::round(cx + (px - 31) * sx));
  64  const int lower = static_cast<int>(std::round(bottom + (y - 57) * sy));
  65  if (right <= left || lower <= top) continue;
  66  setfillcolor(RGB(r, g, b));
  67  solidrectangle(left, top, right - 1, lower - 1);
```


### L71–87

配色号 8 直接选 Gemini 三姿；3–5 减三得到敌人序号 0–2，待机直接用序号，跑动加 3，空中加 6。例如配色 4 对应待机帧 1、奔跑帧 4、跳跃帧 7。空中优先跳姿，地面跑动与待机分别按路程相位或时间轻微浮动。两条分支绘完就返回，避免再画主角。

```cpp
  71  void drawWhaleGirl(float cx, float cy, float scale, int facing, int palette,
  72      float time, float runPhase, bool airborne, float squash, float stretch, bool running, bool falling) {
  73      // Gemini 使用独立 64×64 三姿图集（0 待机、1 奔跑、2 跳跃）。
  74      if (palette == 8) {
  75          const float bob = airborne ? 0 : std::sin(running ? runPhase * 4 : time * 3) * scale;
  76          drawSprite(airborne ? 2 : (running ? 1 : 0), cx, cy + 29 * scale + bob,
  77              scale * (1 + squash * 0.16f), scale * (1 - squash * 0.14f + stretch * 0.08f), facing, 0, 2);
  78          return;
  80      // AI 娘分别使用待机、奔跑、跳跃三组图，空中统一使用跳跃姿势。
  81      if (palette >= 3 && palette <= 5) {
  82          const int role = std::clamp(palette - 3, 0, 2);
  83          const float bob = airborne ? 0 : std::sin(running ? runPhase * 4 : time * 3) * scale;
  84          drawSprite(role + (airborne ? 6 : (running ? 3 : 0)), cx, cy + 29 * scale + bob,
  85              scale * (1 + squash * 0.16f), scale * (1 - squash * 0.14f + stretch * 0.08f), facing, 0, 1);
  86          return;
```


### L88–99

主角空中升 3 落 4；地面待机 0，奔跑取相位整数低位在 1、2 间切换。压扁增宽 16% 减高 14%，拉伸减宽 4% 增高 8%，都乘当前权重。饭碗固定第 5 帧，用独立垂直锚点。

```cpp
  88      // 待机轻微呼吸；跑步交替两帧，空中区分上升和下落姿势。
  89      const int frame = airborne ? (falling ? 4 : 3) : (running ? 1 + (static_cast<int>(runPhase * 2) & 1) : 0);
  90      const float bob = airborne ? 0 : std::sin(running ? runPhase * 4 : time * 3) * scale;
  91      drawSprite(frame, cx, cy + 29 * scale + bob,
  92          scale * (1 + squash * 0.16f - stretch * 0.04f),
  93          scale * (1 - squash * 0.14f + stretch * 0.08f), facing, palette);
  95  void drawRiceBowl(float cx, float cy, float scale) {
  96      // 碗的内容是白米饭；与角色共用像素图集，悬浮位置由场景层提供。
  97      drawSprite(5, cx, cy + 23 * scale, scale, scale, 1, 0);
  99  namespace {
```


### L100–112

从 (x−1,y−1) 到 (x+length+1,y+6) 先留深边，内层恢复传入颜色。L109–110 对 RGB 三个通道分别加 55、封顶 255，避免亮色溢出后反而变暗。最后只沿最上面一行画亮边。

```cpp
 100  // 头顶属性条：速度在下、弹跳在上；长度以角色碰撞盒宽度为基准按属性线性增长。
 101  // 图标使用与条同色的简化剪影，保证 960×640 逻辑分辨率下仍能辨认。
 102  void drawGrowthBar(int x, int y, int length, COLORREF color, bool jump) {
 103      // 深色底框让蓝色/红色条在任意背景上都清晰。
 104      setfillcolor(RGB(18, 27, 38));
 105      solidrectangle(x - 1, y - 1, x + length + 1, y + 6);
 106      setfillcolor(color);
 107      solidrectangle(x, y, x + length, y + 5);
 108      // 顶部高光只提亮 1 px，避免属性条看起来像实心色块。
 109      setlinecolor(RGB(std::min(255, GetRValue(color) + 55),
 110          std::min(255, GetGValue(color) + 55), std::min(255, GetBValue(color) + 55)));
 111      line(x, y, x + length, y);
```

|源码行|本行的作用与核对要点|
|---|---|
|L102|条长由属性决定，布尔值区分两种图标。|
|L104|先选深底，与场景分开。|
|L105|各边多出一像素作框。|
|L106|切回调用者的属性色。|
|L107|从起点铺满实际长度。|
|L109|红通道加55并限幅防溢出。|
|L110|绿蓝同样增亮，组合为高光色。|
|L111|只沿上边画亮线，不改变条长。|


### L113–127

图标原点放在条左方 18、上方 7，让高 14 的图形跨过条中线。线色和填色都用属性色。速度依次连六点画闪电，弹跳先连三点画箭头，再用 y 偏移 7 至 14 的矩形与头部搭接。

```cpp
 113  // 图标位于条的最前方；移速用闪电，弹跳用向上箭头，1× 状态下也能一眼区分。
 114  const int ix = x - 18, iy = y - 7;
 115  setfillcolor(color); setlinecolor(color);
 116  if (!jump) {
 117      // 神速：小闪电。折线轮廓比靴子更简洁，也更容易在 14 像素内看清。
 118      POINT bolt[]{{ix + 8, iy + 1}, {ix + 3, iy + 8}, {ix + 7, iy + 8},
 119          {ix + 5, iy + 14}, {ix + 12, iy + 6}, {ix + 8, iy + 6}};
 120      solidpolygon(bolt, 6);
 121  } else {
 122      // 跳跳：向上箭头。粗箭杆 + 三角箭头，和“弹跳”语义直接对应。
 123      POINT head[]{{ix + 8, iy + 1}, {ix + 3, iy + 8}, {ix + 13, iy + 8}};
 124      solidpolygon(head, 3);
 125      solidrectangle(ix + 6, iy + 7, ix + 10, iy + 14);
```

|源码行|本行的作用与核对要点|
|---|---|
|L114|左移18上移7给图标留位。|
|L115|线与填充同步属性色。|
|L116|速度走闪电分支。|
|L118|前三点形成闪电上半段和内折。|
|L119|后三点勾出下尖与右折。|
|L120|按六点闭合填充。|
|L121|弹跳走箭头分支。|
|L123|尖顶与两个底角定箭头。|
|L124|只用三点填头部。|
|L125|杆部向上搭接，防头杆分离。|


### L128–155

两条都以玩家屏幕中心对齐，长度按身宽乘属性除十取整，最低 24。速度在头顶上 42，弹跳再上 11。接地时额外画脚影。人物缩放 0.85，先从脚底反推中心，再传速度绝对值大于一与纵速向下两种状态，最后覆盖属性条。

```cpp
 128  void drawGrowthBars(const World& w) {
 129      const Player& p = w.player;
 130      const int cx = static_cast<int>(std::round(p.body.x + p.body.w / 2 - w.cameraX()));
 131      const int speedLength = std::max(24, static_cast<int>(std::round(p.body.w * w.speedStat / 10.0f)));
 132      const int jumpLength = std::max(24, static_cast<int>(std::round(p.body.w * w.jumpStat / 10.0f)));
 133      const int speedY = static_cast<int>(p.body.y) - 42;
 134      const int jumpY = speedY - 11;
 135      drawGrowthBar(cx - speedLength / 2, speedY, speedLength, RGB(76, 154, 255), false);
 136      drawGrowthBar(cx - jumpLength / 2, jumpY, jumpLength, RGB(255, 86, 94), true);
 140  void drawPlayer(const World& w, int palette) {
 141      // 脚底与原碰撞盒对齐，长发与鲸鱼尾巴不扩大受伤范围。
 142      const auto& p = w.player;
 143      const float cx = p.body.x + p.body.w / 2 - w.cameraX();
 144      if (p.grounded) {
 145          setfillcolor(RGB(25, 31, 39));
 146          solidellipse(static_cast<int>(cx - 14), static_cast<int>(p.body.bottom() - 3),
 147              static_cast<int>(cx + 14), static_cast<int>(p.body.bottom() + 2));
 149      constexpr float scale = 0.85f;
 150      drawWhaleGirl(cx, p.body.bottom() - 29 * scale, scale, w.facing, palette,
 151          p.animTime, p.runPhase, !p.grounded, p.squash, p.stretch, std::abs(p.vx) > 1, p.vy > 0);
 152      // 属性条跟随头顶，死亡闪烁时随整只角色一起隐藏。
 153      drawGrowthBars(w);
```


<a id="f25"></a>
## 25　src/CharacterSprites.h · 主角图集的索引规则

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/CharacterSprites.h) · [回到路线](#route)


### L1–467

主角图集的每一帧由 64 行字符组成，调色板首项为零。CharacterRenderer.cpp L42–49 先查帧、行、列，再查这里的颜色。帧 0 待机、1–2 跑、3–4 升降、5 饭碗。

```cpp
   1  // 经用户确认的鲸鱼娘与米饭像素图集；每帧 64×64，索引 0 为透明。
   2  #pragma once
   3  #include <cstdint>
   4  namespace game::sprites {
   5  inline constexpr std::uint32_t Palette[] = {0,
  70  inline constexpr const char* Frames[6][64] = {
```


### L468–475


> L468　 将紧凑字符索引还原为调色板编号。

- **L469**　`inline int index(char c) {`　输入一个图集字符，输出调色板下标
- **L470**　`if (c >= 'A' && c <= 'Z') return c - 'A';`　大写字母连续映射到 0–25，A 透明
- **L471**　`if (c >= 'a' && c <= 'z') return c - 'a' + 26;`　小写字母接在后面，得到 26–51
- **L472**　`if (c >= '0' && c <= '9') return c - '0' + 52;`　数字字符减去字符零再偏移，得到 52–61
- **L473**　`return c == '+' ? 62 : 63;`　加号取 62，其余一律取 63，没有非法字符报错

<a id="f26"></a>
## 26　src/AiSprites.h · 三类敌人图集的索引规则

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/AiSprites.h) · [回到路线](#route)


### L1–665

敌人三种角色各有三种姿态，第一维九帧，第二维六十四行。调色板是本图集自己的，字符编码和主角图集相同。CharacterRenderer.cpp L45 实际调用的是 sprites::index，不能由这里有同名函数推断一定调用了它。

```cpp
   1  // 经用户确认的Claude、GPT、Grok AI 娘像素图集；每帧 64×64，索引 0 为透明。
   2  #pragma once
   3  #include <cstdint>
   4  namespace game::aiSprites {
   5  inline constexpr std::uint32_t Palette[] = {0,
  70  inline constexpr const char* Frames[9][64] = {
```


### L666–673


> L666　 将紧凑字符索引还原为调色板编号。

- **L667**　`inline int index(char c) {`　输入一个图集字符，输出调色板下标
- **L668**　`if (c >= 'A' && c <= 'Z') return c - 'A';`　大写字母连续映射到 0–25，A 透明
- **L669**　`if (c >= 'a' && c <= 'z') return c - 'a' + 26;`　小写字母接在后面，得到 26–51
- **L670**　`if (c >= '0' && c <= '9') return c - '0' + 52;`　数字字符减去字符零再偏移，得到 52–61
- **L671**　`return c == '+' ? 62 : 63;`　加号取 62，其余一律取 63，没有非法字符报错

<a id="f27"></a>
## 27　src/GeminiSprites.h · Gemini 图集的索引规则

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/GeminiSprites.h) · [回到路线](#route)


### L1–270

三帧依次待机、跑动、跳跃。每格为指向一行字符的指针，索引零透明。这里没有另写 index，CharacterRenderer.cpp L43 选择此表，L45 借用主角字符解码，L47 回到本表取颜色。资产区已省略。

```cpp
   1  // 经用户确认的 Gemini 娘像素图集；每帧 64×64，依次为待机、奔跑、跳跃，索引 0 为透明。
   2  #pragma once
   3  #include <cstdint>
   4  namespace game::geminiSprites {
   5  inline constexpr std::uint32_t Palette[] = {0,
  70  inline constexpr const char* Frames[3][64] = {
```


<a id="f28"></a>
## 28　src/Feedback.h · 反馈动画及采样生成

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/Feedback.h) · [回到路线](#route)


### L1–23

每粒记录坐标、速度、寿命和半径。emit 先清旧粒子和时钟，再按编号确定 48 个不同角度与速度，正余弦分出两轴，纵速再减 150 形成向上偏移。寿命按余九、半径按余三变化，不动关卡随机流。

```cpp
   1  // 反馈数据与音色合成：不依赖窗口或音频设备，便于无窗口验证。
   2  #pragma once
   3  #include <algorithm>
   4  #include <cmath>
   5  #include <cstdint>
   6  #include <vector>
   8  namespace game {
   9  struct BloodDrop { float x, y, vx, vy, life, radius; };
  10  class DeathBurst {
  11  public:
  12      std::vector<BloodDrop> drops;
  13      float age = 0;
  14      // 每次死亡只创建一批固定数量的血滴，不干扰游戏使用的随机数。
  15      void emit(float x, float y) {
  16          clear();
  17          for (int i = 0; i < 48; ++i) {
  18              const float angle = i * 2.399963f;
  19              const float speed = 90.0f + (i * 37 % 190);
  20              drops.push_back({x, y, std::cos(angle) * speed,
  21                  std::sin(angle) * speed - 150, 0.7f + (i % 9) * 0.08f, 2.0f + i % 3});
```


### L24–38

即使规则已冻结，age 还会按表现帧推进。横向匀速，纵向位移为旧速度乘秒加半个重力乘秒平方，故 360 对应加速度 720。寿命归零的粒子批量移除，clear 还归零面板等待时间。

```cpp
  24  // 仅推进表现计时；世界死亡后仍可播放，重生立即清理。
  25  void update(float dt) {
  26      age += dt;
  27      for (auto& p : drops) {
  28          p.x += p.vx * dt;
  29          p.y += p.vy * dt + 360 * dt * dt;
  30          p.vy += 720 * dt;
  31          p.life -= dt;
  33      drops.erase(std::remove_if(drops.begin(), drops.end(),
  34          [](const BloodDrop& p) { return p.life <= 0; }), drops.end());
  36  void clear() { drops.clear(); age = 0; }
```


### L39–49

短音采用 22050 Hz，死亡半秒、跳跃七分之一秒。数组先留 44 字节头再为每样本留两字节。put 每次右移八位写低字节在前，tag 固定复制四字符，不附终止符。

```cpp
  39  // 生成单声道 16 位 PCM WAV：跳跃上扬，死亡低沉下滑并叠加短促噪声。
  40  inline std::vector<unsigned char> synthesizeSound(bool death) {
  41      constexpr int rate = 22050;
  42      const int samples = death ? rate / 2 : rate / 7;
  43      std::vector<unsigned char> wav(44 + samples * 2, 0);
  44      const auto put = [&](int at, std::uint32_t value, int bytes) {
  45          for (int i = 0; i < bytes; ++i) wav[at + i] = static_cast<unsigned char>(value >> (i * 8));
  47      const auto tag = [&](int at, const char* value) {
  48          for (int i = 0; i < 4; ++i) wav[at + i] = value[i];
```


### L50–53

RIFF 长度扣去前八字节，WAVE 标类型，fmt 指定十六字节格式、PCM 和单声道。随后写采样率、字节率、块对齐与位深，data 长度仅含声音数据。

```cpp
  50  tag(0, "RIFF"); put(4, 36 + samples * 2, 4); tag(8, "WAVE");
  51  tag(12, "fmt "); put(16, 16, 4); put(20, 1, 2); put(22, 1, 2);
  52  put(24, rate, 4); put(28, rate * 2, 4); put(32, 2, 2); put(34, 16, 2);
  53  tag(36, "data"); put(40, samples * 2, 4);
```


### L54–68

时间归一化除以样本数减一让末样本恰为一。死亡音频率从 180 降到 45，跳跃从 380 升到 940。独立乘加种子产生嘶声，只有死亡音混入。起音渐强、末端平方淡出，乘 14000 后以 16 位位型写在头之后。

```cpp
  54  double phase = 0;
  55  std::uint32_t noise = 1234567;
  56  for (int i = 0; i < samples; ++i) {
  57      const double t = static_cast<double>(i) / (samples - 1);
  58      phase += 6.283185307179586 * (death ? 180 - 135 * t : 380 + 560 * t) / rate;
  59      noise = noise * 1664525u + 1013904223u;
  60      const double hiss = static_cast<double>(noise >> 16) / 32767.5 - 1;
  61      const double envelope = std::min(1.0, t * 40) * (1 - t) * (1 - t);
  62      const double tone = death ? 0.7 * std::sin(phase) + 0.3 * hiss * (1 - t) : std::sin(phase);
  63      const auto pcm = static_cast<std::int16_t>(tone * envelope * 14000);
  64      put(44 + i * 2, static_cast<std::uint16_t>(pcm), 2);
  66  return wav;
```


<a id="f29"></a>
## 29　src/RetroUI.h · 通用界面部件参数

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/RetroUI.h) · [回到路线](#route)


### L1–23

graphics.h 提供颜色与透明度类型，警告设置压栈、局部关闭、再弹栈，不污染调用方。三个文字入口共用字号、颜色、默认粗体和零阴影，首项分别是左端、中心、右端，调用时要先选对锚点。

```cpp
   1  #pragma once
   2  // RetroUI.h —— 复古 RPG / 羊皮纸像素风通用控件
   3  // 供菜单、设置、选关、死亡结算、游戏内 HUD 共用，保证全项目风格一致。
   4  // 颜色基准：
   5  //   羊皮纸底 RGB(245,235,210) / 深棕边框 RGB(80,50,30)
   6  //   松绿焦点、胡桃色木纹和琥珀色镶边
   8  #pragma warning(push)
   9  #pragma warning(disable: 4201)
  10  #include <graphics.h>
  11  #pragma warning(pop)
  12  #include <string>
  14  namespace game {
  16  // ---------- 文字 ----------
  17  void DrawRetroText(int x, int y, const std::wstring& text, int size,
  18                     COLORREF color, bool bold = true, int shadow = 0);
  19  void DrawRetroTextCentered(int centerX, int y, const std::wstring& text, int size,
  20                             COLORREF color, bool bold = true, int shadow = 0);
  21  void DrawRetroTextRight(int rightX, int y, const std::wstring& text, int size,
  22                          COLORREF color, bool bold = true, int shadow = 0);
```


### L24–46

实心面板用宽高，半透明版额外允许改底色、透明度和边色。默认 alpha 150 会透出背景。按钮三个重载依次增加是否可用和自定义主体色，选中不一定可执行。

```cpp
  24  // ---------- 面板 ----------
  25  // 米黄底 + 深棕多层边框 + 四角像素小方块。
  26  void DrawRetroPanel(int x, int y, int width, int height);
  28  // 半透明底板：用于 HUD，不遮挡核心玩法；fill 默认羊皮纸色，alpha 越大越不透明。
  29  void DrawTranslucentPanel(int x, int y, int width, int height,
  30                            COLORREF fill = RGB(245, 235, 210),
  31                            BYTE alpha = 150,
  32                            COLORREF border = RGB(80, 50, 30));
  34  // ---------- 按钮 ----------
  35  // 外框 + 内底色 + 居中文字；isSelected=true 时边框加粗/变色。
  36  void DrawRetroButton(int x, int y, int width, int height,
  37                       const std::wstring& text, bool isSelected);
  39  // 扩展重载：菜单里需要指定“开始=绿 / 退出=棕 / 商店=金”时用这个版本。
  40  void DrawRetroButton(int x, int y, int width, int height,
  41                       const std::wstring& text, bool isSelected, bool enabled);
  43  void DrawRetroButton(int x, int y, int width, int height,
  44                       const std::wstring& text, bool isSelected, bool enabled,
  45                       COLORREF body);
```


### L47–54

星以中心和臂长定位，分隔线给左右端和共同 y。色罩只接颜色和透明度，覆盖整个逻辑画布，供暂停和结算复用。

```cpp
  47  // ---------- 装饰 ----------
  48  void DrawPixelStar(int cx, int cy, int arm, COLORREF color);
  49  void DrawDivider(int x1, int x2, int y);
  51  // 整屏半透明色罩：color=RGB(0,0,0) 即菜单用的黑幕；death 页用暗红。
  52  void DrawScreenTint(COLORREF color, BYTE alpha);
  54  } // namespace game
```


<a id="f30"></a>
## 30　src/RetroUI.cpp · 字体、对齐、面板、按钮与透明混色

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/RetroUI.cpp) · [回到路线](#route)


### L1–20

EasyX 管字体与图形，AlphaBlend 依赖系统图形库。先指定字号字重，再用同一字体测宽和输出。内部填矩形取两角，供外层控件按宽高自行换算。

```cpp
   1  // RetroUI.cpp —— 复古 RPG / 羊皮纸像素风通用控件实现
   2  // 依赖：EasyX + Msimg32.lib（AlphaBlend 用）
   4  #include "RetroUI.h"
   5  #include <algorithm>
   7  #pragma comment(lib, "Msimg32.lib")
   9  namespace game {
  10  namespace {
  12  void SetRetroFont(int size, bool bold) {
  13      settextstyle(size, 0, L"Microsoft YaHei", 0, 0, bold ? FW_BOLD : FW_NORMAL, false, false, false);
  16  void FillRetroRect(int x, int y, int right, int bottom, COLORREF color) {
  17      setfillcolor(color);
  18      solidrectangle(x, y, right, bottom);
```


### L21–39

空尺寸或完全透明不做工作。目标取当前工作图像，源创建兼容上下文，失败直接返回。只建一个 1×1 像素位图，选入源并保存原对象，写纯色，把整块透明度交给 AlphaBlend 拉伸覆盖目标。先选回原对象才能删位图，最后释放源上下文。

```cpp
  21  // 通用 GDI 透明混合：把一块纯色按 alpha 混到当前 EasyX 画布的指定区域。
  22  void BlendSolidColor(int x, int y, int w, int h, COLORREF color, BYTE alpha) {
  23      if (w <= 0 || h <= 0 || alpha == 0) return;
  24      // 在逻辑画布上混合纯色，用单个像素铺满区域，避免每帧分配整屏位图。
  25      HDC dest = GetImageHDC(GetWorkingImage());
  26      HDC src = CreateCompatibleDC(dest);
  27      if (!src) return;
  28      HBITMAP pixel = CreateCompatibleBitmap(dest, 1, 1);
  29      if (pixel) {
  30          HGDIOBJ previous = SelectObject(src, pixel);
  31          SetPixelV(src, 0, 0, color);
  32          BLENDFUNCTION blend{AC_SRC_OVER, 0, alpha, 0};
  33          AlphaBlend(dest, x, y, w, h, src, 0, 0, 1, 1, blend);
  34          SelectObject(src, previous);
  35          DeleteObject(pixel);
  37      DeleteDC(src);
```


### L40–71

打印函数按需先偏移画阴影再覆盖正文。左对齐直接传 x；居中先设字体再量宽减一半，右对齐减整宽。若测量和输出字体不同会产生漂移。

```cpp
  40  // 测宽和输出共用已经设置的字体，居中和右对齐无需重复设置。
  41  void PrintText(int x, int y, const std::wstring& text, COLORREF color, int shadow) {
  42      setbkmode(TRANSPARENT);
  43      if (shadow) {
  44          settextcolor(RGB(70, 45, 28));
  45          outtextxy(x + shadow, y + shadow, text.c_str());
  47      settextcolor(color);
  48      outtextxy(x, y, text.c_str());
  50  } // namespace
  52  void DrawRetroText(int x, int y, const std::wstring& text, int size,
  53                     COLORREF color, bool bold, int shadow) {
  54      SetRetroFont(size, bold);
  55      PrintText(x, y, text, color, shadow);
  58  void DrawRetroTextCentered(int centerX, int y, const std::wstring& text, int size,
  59                             COLORREF color, bool bold, int shadow) {
  60      SetRetroFont(size, bold);
  61      const int x = centerX - textwidth(text.c_str()) / 2;
  62      PrintText(x, y, text, color, shadow);
  65  void DrawRetroTextRight(int rightX, int y, const std::wstring& text, int size,
  66                          COLORREF color, bool bold, int shadow) {
  67      SetRetroFont(size, bold);
  68      const int x = rightX - textwidth(text.c_str());
  69      PrintText(x, y, text, color, shadow);
```


### L72–87

线宽先复原为一。右下由左上加宽高得到。向右下偏 8 的深块在底层形成阴影，两层木色各向外多留 4 和 1，最后按原尺寸盖上纸面。内缩 14 后按行距 7、列距 9 扫描，坐标式整除 11 才点纸纹，位置不依赖帧数。

```cpp
  72  // 复古面板
  73  void DrawRetroPanel(int x, int y, int width, int height) {
  74      setlinestyle(PS_SOLID, 1);
  75      const int right = x + width, bottom = y + height;
  77      // 投影 + 多层木框（深棕 → 浅棕 → 羊皮纸）
  78      FillRetroRect(x + 8, y + 8, right + 8, bottom + 8, RGB(28, 18, 12));
  79      FillRetroRect(x - 4, y - 4, right + 4, bottom + 4, RGB(58, 36, 22));
  80      FillRetroRect(x - 1, y - 1, right + 1, bottom + 1, RGB(120, 82, 48));
  81      FillRetroRect(x, y, right, bottom, RGB(245, 235, 210));
  83      // 轻微纸纹（确定性图案，不会每帧闪烁）
  84      for (int j = y + 14; j < bottom - 14; j += 7)
  85          for (int i = x + 14; i < right - 14; i += 9)
  86              if ((i * 13 + j * 7) % 11 == 0) putpixel(i, j, RGB(226, 212, 182));
```

|源码行|本行的作用与核对要点|
|---|---|
|L73|接受左上与宽高供各页共用。|
|L74|清除前一控件虚线状态。|
|L75|换算成右下角供画框。|
|L78|向右下偏八画投影。|
|L79|向外扩四铺最暗木框。|
|L80|外扩一覆盖内侧成浅木边。|
|L81|纸面盖中央，保留边缘。|
|L84|上下避开14，每七像素取一行。|
|L85|左右避开14，每九像素取一点。|
|L86|坐标取余筛出固定纸纹，避免闪动。|


### L88–105

从零到 12 每隔四像素向内描一圈，暗、亮、暗、浅四种颜色模拟边框。L96–99 以左上、右上、左下、右下为序在距边四像素处画深色角件，L100–103 在相同次序中嵌入小亮块。右侧和下侧要从 right、bottom 做减法才能保持对称。

```cpp
  88  // 多层 rectangle 模拟像素木框 / 纸边
  89  setlinecolor(RGB(80, 50, 30));    rectangle(x,      y,      right,      bottom);
  90  setlinecolor(RGB(160, 125, 75));  rectangle(x + 4,  y + 4,  right - 4,  bottom - 4);
  91  setlinecolor(RGB(80, 50, 30));    rectangle(x + 8,  y + 8,  right - 8,  bottom - 8);
  92  setlinecolor(RGB(205, 185, 145)); rectangle(x + 12, y + 12, right - 12, bottom - 12);
  94  // 四角像素小方块 + 铆钉
  95  const int s = 10;
  96  FillRetroRect(x + 4, y + 4, x + 4 + s, y + 4 + s, RGB(80, 50, 30));
  97  FillRetroRect(right - 4 - s, y + 4, right - 4, y + 4 + s, RGB(80, 50, 30));
  98  FillRetroRect(x + 4, bottom - 4 - s, x + 4 + s, bottom - 4, RGB(80, 50, 30));
  99  FillRetroRect(right - 4 - s, bottom - 4 - s, right - 4, bottom - 4, RGB(80, 50, 30));
 100  FillRetroRect(x + 7, y + 7, x + 10, y + 10, RGB(218, 198, 150));
 101  FillRetroRect(right - 10, y + 7, right - 7, y + 10, RGB(218, 198, 150));
 102  FillRetroRect(x + 7, bottom - 10, x + 10, bottom - 7, RGB(218, 198, 150));
 103  FillRetroRect(right - 10, bottom - 10, right - 7, bottom - 7, RGB(218, 198, 150));
```

|源码行|本行的作用与核对要点|
|---|---|
|L89|暗线定最外界。|
|L90|内收四画亮棕凸边。|
|L91|内收八重画暗线。|
|L92|内收十二标纸面边。|
|L95|统一四角件尺寸。|
|L96|左上深底距边四。|
|L97|从右缘反推右上深底。|
|L98|从底边反推左下深底。|
|L99|两轴镜像定位右下深底。|
|L100|左上叠亮钉。|
|L101|右上亮钉左右镜像。|
|L102|左下亮钉上下镜像。|
|L103|右下亮钉两轴镜像。|


### L106–115

透明小面板先选细实线，计算外框，再用传入宽高及 alpha 混底。外框取参数颜色，内框向内收两像素用固定铜色。描线在混色之后，文字和轮廓不会被半透明底覆盖。

```cpp
 106  // 半透明小底板：HUD 专用，不遮挡核心玩法
 107  void DrawTranslucentPanel(int x, int y, int width, int height,
 108                            COLORREF fill, BYTE alpha, COLORREF border) {
 109      setlinestyle(PS_SOLID, 1);
 110      const int right = x + width, bottom = y + height;
 111      BlendSolidColor(x, y, width, height, fill, alpha);
 112      setlinecolor(border);              rectangle(x, y, right, bottom);
 113      setlinecolor(RGB(160, 125, 75));   rectangle(x + 2, y + 2, right - 2, bottom - 2);
```


### L116–137

完整按钮接口由可用与选中共同决定焦点。禁用覆盖主体色。board 内缩量控制边宽，纵偏移用于投影，两矩形交叉留出切角。先影再边后底，选中时中间多一层琥珀。

```cpp
 116  // 木牌采用切角轮廓和低对比度木纹，选中时用琥珀色镶边提示焦点。
 117  void DrawRetroButton(int x, int y, int width, int height,
 118                       const std::wstring& text, bool isSelected, bool enabled,
 119                       COLORREF body) {
 120      setlinestyle(PS_SOLID, 1);
 121      const int right = x + width, bottom = y + height;
 123      const bool focus = enabled && isSelected;
 124      if (!enabled) body = RGB(203, 189, 163);
 126      // 两个交叠的矩形形成像素切角，不做亮白倒角和黑色厚底。
 127      auto board = [&](int inset, int offset, COLORREF color) {
 128          int l = x + inset, t = y + inset + offset;
 129          int r = right - inset, b = bottom - inset + offset;
 130          FillRetroRect(l + 4, t, r - 4, b, color);
 131          FillRetroRect(l, t + 4, r, b - 4, color);
 133      board(0, 2, RGB(145, 112, 79));
 134      board(0, 0, enabled ? RGB(84, 55, 36) : RGB(151, 128, 102));
 135      if (focus) board(2, 0, RGB(239, 180, 76));
 136      board(focus ? 4 : 2, 0, body);
```


### L138–144

从按钮底色稍微提亮得到木纹色，第一行距顶七像素，每隔六像素一行。行号与按钮 y 决定首笔错位，水平每隔 59 重复。右端用 min 为边框留九像素，焦点改变时木纹位置不动。

```cpp
 138  // 每行木纹长短不同，随按钮位置固定，移动光标时不会闪动。
 139  const COLORREF grain = RGB(GetRValue(body) + 9, GetGValue(body) + 7, GetBValue(body) + 4);
 140  for (int row = 0; row * 6 + 14 < height; ++row) {
 141      int top = y + 7 + row * 6;
 142      for (int left = x + 9 + (row * 23 + y) % 47; left < right - 12; left += 59)
 143          FillRetroRect(left, top, std::min(left + 12 + (left + row) % 22, right - 9), top, grain);
```

|源码行|本行的作用与核对要点|
|---|---|
|L139|主色略提亮形成低反差木纹。|
|L140|底部留白，容得下才加一行。|
|L141|首笔下移七，行距六。|
|L142|行号和纵坐标错位，每59重复。|
|L143|右端裁至边内九，防木纹越界。|


### L145–156

仅有焦点且宽至少 160 时才在离左右边各 17 处画十字。中心高度取一半，两条矩形长短互换。可用状态用亮字和一像素阴影，禁用去阴影用深字。高度小于 40 选 16 号，其余 20 号，文字按剩余空间居中。

```cpp
 145  if (focus && width >= 160) {
 146      for (int cx : {x + 17, right - 17}) {
 147          int cy = y + height / 2;
 148          FillRetroRect(cx - 4, cy - 1, cx + 4, cy + 1, RGB(255, 215, 128));
 149          FillRetroRect(cx - 2, cy - 4, cx + 2, cy + 4, RGB(255, 215, 128));
 152  const COLORREF fg = enabled ? RGB(255, 247, 220) : RGB(84, 69, 55);
 153  const int size = height < 40 ? 16 : 20;
 154  DrawRetroTextCentered(x + width / 2, y + (height - size) / 2, text, size, fg, true, enabled ? 1 : 0);
```

|源码行|本行的作用与核对要点|
|---|---|
|L145|焦点且宽够160才装饰。|
|L146|左右各内收17留文字空间。|
|L147|按按钮中线定位。|
|L148|横块形成短臂。|
|L149|竖块叠成亮十字。|
|L152|禁用换暗字，明确不可操作。|
|L153|矮按钮用16号避免挤压。|
|L154|水平垂直居中，启用才加阴影。|


### L157–167

七参数版由选中位选绿或棕，交八参数版画。六参数版补 enabled=true 后调用七参数版。每次调用都增加一个参数，所以不会无限递归。

```cpp
 157  void DrawRetroButton(int x, int y, int width, int height,
 158                       const std::wstring& text, bool isSelected, bool enabled) {
 159      const COLORREF body = isSelected ? RGB(44, 101, 80) : RGB(128, 81, 51); // 绿 / 木头棕
 160      DrawRetroButton(x, y, width, height, text, isSelected, enabled, body);
 163  void DrawRetroButton(int x, int y, int width, int height,
 164                       const std::wstring& text, bool isSelected) {
 165      DrawRetroButton(x, y, width, height, text, isSelected, true);
```

|源码行|本行的作用与核对要点|
|---|---|
|L157|七参入口保留位置尺寸。|
|L158|传入标题、选中与可用状态。|
|L159|选中用绿，普通用木棕。|
|L160|转八参共用全部绘制细节。|
|L163|六参入口供普通按钮。|
|L164|只需标题与选中位。|
|L165|补默认可用转七参，避免重复画法。|


### L168–178

先画星心，再按上、下、左、右四个方向把细臂延到 arm，最后叠上半臂尺度的中心方块。这里的颜色由调用者提供，与结算页按条件点亮的星数无关。

```cpp
 168  // 装饰与色罩
 169  void DrawPixelStar(int cx, int cy, int arm, COLORREF color) {
 170      setfillcolor(color);
 171      solidrectangle(cx - 2, cy - 2, cx + 1, cy + 1);
 172      solidrectangle(cx - 1, cy - arm, cx, cy - 3);
 173      solidrectangle(cx - 1, cy + 3, cx, cy + arm);
 174      solidrectangle(cx - arm, cy - 1, cx - 3, cy);
 175      solidrectangle(cx + 3, cy - 1, cx + arm, cy);
 176      solidrectangle(cx - arm / 2, cy - arm / 2, cx + arm / 2 - 1, cy + arm / 2 - 1);
```

|源码行|本行的作用与核对要点|
|---|---|
|L169|以中心、臂长、色值定义装饰星。|
|L170|一次设色供所有星块。|
|L171|先填中心密实区域。|
|L172|上臂延至负纵向端点。|
|L173|下臂镜像延伸。|
|L174|左臂沿负横向延伸。|
|L175|右臂补齐横轴。|
|L176|按半臂长加粗星心，连接四臂。|


### L179–191

分隔线在 y 和 y+1 各画一条，深浅形成凹槽。两端横坐标平均取整定位中央方块，先深后浅。色罩从原点铺满当前工作图像，用 getwidth 和 getheight，切换绘制目标时会随之改变范围。

```cpp
 179  void DrawDivider(int x1, int x2, int y) {
 180      setlinecolor(RGB(150, 120, 80));  line(x1, y, x2, y);
 181      setlinecolor(RGB(215, 195, 155)); line(x1, y + 1, x2, y + 1);
 182      const int cx = (x1 + x2) / 2;
 183      setfillcolor(RGB(150, 120, 80));   solidrectangle(cx - 4, y - 2, cx + 3, y + 4);
 184      setfillcolor(RGB(215, 195, 155));  solidrectangle(cx - 2, y, cx + 1, y + 2);
 187  void DrawScreenTint(COLORREF color, BYTE alpha) {
 188      BlendSolidColor(0, 0, getwidth(), getheight(), color, alpha);
 191  } // namespace game
```

|源码行|本行的作用与核对要点|
|---|---|
|L179|以两横端和纵坐标指定分隔位置。|
|L180|第一条暗线定边。|
|L181|下移一画亮线显层次。|
|L182|取两端均值定位中央装饰。|
|L183|深色小块盖住中间线段。|
|L184|内嵌浅色形成亮芯。|
|L187|罩色与透明度由场景调用者决定。|
|L188|取当前绘制目标全宽高，统一混色。|
|L191|结束 game 命名空间，后续定义不再自动属于游戏模块。|


<a id="f31"></a>
## 31　src/Menu.h · 页面状态、登录结果和菜单操作

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/Menu.h) · [回到路线](#route)


### L1–24

Page 是持续显示的页面，MenuAction 是一次操作交给 Game 的信号，LoginResult 用于登录专属循环。设置把音频偏好、写入错误与设备错误分开，操作提示默认开启，配色零，目标帧率 120，窗口下标 3 为无边框。

```cpp
   1  // 主页面状态与设置：负责登录名牌、主菜单导航和选项，游戏规则仍由 World 负责。
   2  #pragma once
   3  #include "Account.h"
   4  #include "AudioSettings.h"
   5  #include <filesystem>
   6  #include <string>
   7  #include <vector>
   9  namespace game {
  10  enum class Page { Home, Modes, Levels, Settings, Skins, Shop, Playing };
  11  enum class MenuAction { None, Start, Continue, Exit, Owned, Denied };
  12  // 登录界面提交结果：区分继续等待、登录成功、主动退出、空昵称拦截与存储目录不可写/损坏错误。
  13  enum class LoginResult { Pending, LoggedIn, Exit, RejectedEmpty, RejectedStorage };
  14  struct GameSettings {
  15      // 音频开关按本机用户保存，角色配色随昵称保存，其他设置只在本次运行生效。
  16      AudioSettings audio;
  17      bool audioSaveFailed = false;
  18      bool musicUnavailable = false;
  19      bool showHints = true;
  20      int playerPalette = 0;
  21      int frameLimit = 120;
  22      // 第四档为默认无边框全屏，前三档仍可从设置或 F11 切回窗口。
  23      int windowSize = 3;
```


### L25–35

hasSession 仅标记本次运行的无尽局。selected 是当前焦点，chosenLevel 是已确认关卡，切页时不要混用。商店提示、弹窗是否存在和是否同意是三个状态，首次弹出默认取消。

```cpp
  25  class Menu {
  26  public:
  27      Page page = Page::Home;
  28      // 仅表示本次运行中是否存在可恢复的无尽世界。
  29      bool hasSession = false;
  30      int selected = 0;
  31      int chosenLevel = 0;
  32      bool endlessMode = false;
  33      GameSettings settings;
  34      std::wstring shopMessage;
  35      bool shopModal = false, confirmPurchase = false;
```


### L36–47

登录输入和读取结果单独存，避免试输入就覆盖当前玩家。焦点默认开始键，悬停和按压用 −1 表示无。动画按秒。重置、整体替换与逐字编辑都可指定测试目录。

```cpp
  36  // 像素风冒险者名牌登录状态：输入缓存、只读存档预览、错误提示、按钮焦点/悬停/按压与动画时钟。
  37  std::wstring loginInput;
  38  LoginPreview loginPreview;
  39  std::wstring loginError;
  40  int loginFocusButton = 0;
  41  int loginHoverButton = -1;
  42  int loginPressedButton = -1;
  43  float loginAnimTime = 0.0f;
  44  // 登录界面纯逻辑交互接口（不依赖窗口句柄，供主循环与无窗口自测共用）。
  45  void resetLogin(const std::vector<std::filesystem::path>& customDirs = {});
  46  void loginSetInput(const std::wstring& value, const std::vector<std::filesystem::path>& customDirs = {});
  47  bool loginTypeChar(wchar_t ch, const std::vector<std::filesystem::path>& customDirs = {});
```


### L48–61

按钮和输入框分别命中。移动只变悬停，按下记住起点，松开才拿账户引用提交。显示配色与徽章文字从预览取值。普通菜单把数量、是否可用与显示文字拆开，绘制和输入查同一组数据。

```cpp
  48  void loginMoveFocus(int delta);
  49  int loginHitButton(int x, int y) const;
  50  bool loginHitInput(int x, int y) const;
  51  void loginHover(int x, int y);
  52  void loginMouseDown(int x, int y);
  53  LoginResult loginMouseUp(int x, int y, Account& targetAccount, const std::vector<std::filesystem::path>& customDirs = {});
  54  LoginResult submitLogin(Account& targetAccount, const std::vector<std::filesystem::path>& customDirs = {});
  55  int loginDisplayPalette() const;
  56  std::wstring loginBadgeText() const;
  57  void renderLogin() const;
  58  // 按当前页面列出按钮，禁用没有游戏进度时的“继续游戏”。
  59  int itemCount() const;
  60  bool enabled(int index) const;
  61  std::wstring itemText(int index) const;
```


### L62–77

键盘与鼠标共享 activate。局内打开商店要额外记来源，home 和 back 用于不同层次返回。公开 render 按当前页分派，私有 hit 只算逻辑下标，不直接发奖励。

```cpp
  62      // 鼠标与键盘共用同一导航和执行入口，保证两种操作结果一致。
  63      void move(int direction);
  64      void hover(int x, int y);
  65      MenuAction click(int x, int y);
  66      MenuAction activate();
  67      void openPlayShop();
  68      void home();
  69      void back();
  70      // 绘制主页面、模式页、十五关选择页和设置页，不推进世界计时。
  71      void render() const;
  72  private:
  73      bool shopFromPlay = false;
  74      void renderShop() const;
  75      int hit(int x, int y) const;
```


<a id="f32"></a>
## 32　src/Menu.cpp · 选项导航、商店确认、昵称输入与展示

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/Menu.cpp) · [回到目录](#contents) · [回到路线](#route)

[菜单项](#c32l69) · [命中测试](#c32l134) · [激活](#c32l193) · [商店绘制](#c32l266) · [通用页面](#c32l339) · [登录状态](#c32l545) · [登录提交](#c32l608) · [登录绘制](#c32l651)


### L1–30

菜单依赖账户、界面绘图、关卡与星级显示。先看选择与执行 L69–264，再回来看绘制。普通项共享横向尺寸；设置首行上移、间距缩至 54，才能排下七项。fill 的后两数是右下边界，不是宽高。

```cpp
   1  // 模块说明：菜单与设置页。Menu 只负责导航状态，游戏规则仍由 World/Account 提供。
   2  // 页面：首页 → 模式选择 → 选关（十五张卡片，显示关名、最高星、锁图标）→ 设置/商店。
   3  // 选关卡片每次进入都从 account.bestStars 读取历史最高星，因此只会越玩越亮。
   4  // 主页面实现：独立维护菜单状态，使用 EasyX 绘制可交互的游戏入口。
   5  #include "Menu.h"
   6  #include "Account.h"
   7  #include "CharacterRenderer.h"
   8  #include "StarSystem.h"
   9  #include "World.h"
  10  #include "RetroUI.h"
  11  #include "SceneRenderer.h"
  12  #pragma warning(push)
  13  #pragma warning(disable: 4201)
  14  #include <graphics.h>
  15  #pragma warning(pop)
  16  #include <algorithm>
  17  #include <cmath>
  18  #include <iterator>
  20  namespace game {
  21  namespace {
  22  // 统一按钮位置，命中检测和绘制共用，避免显示与点击区域错位。
  23  constexpr int ButtonX = 64, ButtonWidth = 350, ButtonHeight = 46;
  24  // 设置页有七项，适当收紧行距，仍为衣橱、首页保留原坐标。
```

```cpp
  25  int buttonTop(Page page) { return page == Page::Settings ? 216 : 242; }
  26  int buttonStep(Page page) { return page == Page::Settings ? 54 : 58; }
  27  void fill(int x, int y, int right, int bottom, COLORREF color) {
  28      setfillcolor(color);
  29      solidrectangle(x, y, right, bottom);
```


### L31–42

卡片从 x=54 起、每 216 一张，宽 204 留 12 空隙。顶栏返回另有矩形。名称、说明、价格按同一下标读，前二是永久配色，后二是库存。owned 只查低两位，必须先确保输入非负。弹窗 y 区间相同，左右分别返回 0 和 1，中间返回 −1。

```cpp
  31  // 商品排列与点击区域共享同一组尺寸，返回入口位于顶栏。
  32  constexpr int cardStart = 54, cardStep = 216, cardWidth = 204, cardTop = 135, cardHeight = 295;
  33  constexpr int shopBackX = 790, shopBackY = 34, shopBackW = 128, shopBackH = 48;
  34  const wchar_t* productNames[]{L"暖阳金配色", L"玫瑰红配色", L"手榴弹", L"咖啡因浓缩剂"};
  35  const wchar_t* descriptions[]{L"将角色外观换成暖阳金。", L"将角色外观换成玫瑰红。", L"按 3 取出，点击鼠标投掷，对爆炸范围内的敌人造成伤害。", L"按 4 使用，抵挡接下来 3 次 GPT 眩晕弹幕，次数用完后可再喝。最多携带 2 瓶。"};
  36  constexpr int prices[]{30,50,20,Account::PotionPrice};
  37  bool owned(int i) { return i < 2 && (account.owned & (1 << i)); }
  38  int dialogButton(int x,int y) {
  39      if (y < 350 || y >= 402) return -1;
  40      if (x >= 290 && x < 468) return 0;
  41      return x >= 492 && x < 670 ? 1 : -1;
```


### L43–68

两圈和中线组成货币图标。衣橱跳过敌人图集，焦点第 4、5 项对应配色 6、7，再减六映射所有权位。调用者只应传 skinIds 内元素。嵌板通过逐层缩小填色产生边沿，背景先铺在所有菜单后面。

```cpp
  43  void shopCoin(int x,int y) {
  44      setfillcolor(RGB(245,180,57)); solidcircle(x,y,10);
  45      setlinecolor(RGB(255,231,150)); circle(x,y,7); line(x,y-4,x,y+4);
  47  // 3～5 是敌人的图集编号，衣橱只列出玩家配色。
  48  constexpr int skinIds[]{0, 1, 2, 6, 7};
  49  constexpr int skinCount = static_cast<int>(std::size(skinIds));
  50  const wchar_t* paletteDisplayName(int palette);
  51  bool skinUnlocked(int palette) {
  52      return palette < 3 || owned(palette - 6);
  55  // 内嵌小卡片（右侧说明区 / 商店信息条共用）
  56  void drawInsetCard(int x, int y, int w, int h) {
  57      fill(x + 3, y + 3, x + w + 3, y + h + 3, RGB(60, 40, 26));
  58      fill(x, y, x + w, y + h, RGB(232, 221, 194));
  59      setlinecolor(RGB(110, 78, 48));   rectangle(x, y, x + w, y + h);
  60      setlinecolor(RGB(205, 185, 145)); rectangle(x + 3, y + 3, x + w - 3, y + h - 3);
  63  // 菜单共用的像素山景，画在羊皮纸面板底层。
  64  void drawBackdrop() {
  65      setlinestyle(PS_SOLID, 1);
  66      drawLandscape(0, 0, ScreenWidth, ScreenHeight, 0);
```


<a id="c32l69"></a>
### L69–88

每页项数含返回键，Playing 无菜单项。enabled 先检查页内范围，选关前 15 项受进度限制，第 16 项返回始终可选。首页第二项必须有无尽记录。itemText 同样先拦截越界再读标签。

```cpp
  69  int Menu::itemCount() const {
  70      if (page == Page::Skins) return skinCount + 1;
  71      if (page == Page::Home) return 6;
  72      if (page == Page::Settings) return 7;
  73      if (page == Page::Shop) return 5;
  74      if (page == Page::Levels) return 16;
  75      if (page == Page::Modes) return 3;
  76      return 0;
  78  bool Menu::enabled(int index) const {
  79      return index >= 0 && index < itemCount() && !(page == Page::Levels && index < 15 && index >= account.unlocked) && !(page == Page::Home && index == 1 && !hasSession);
  81  std::wstring Menu::itemText(int index) const {
  82      // 先检查索引，避免无效选项访问页面名称数组。
  83      if (index < 0 || index >= itemCount()) return L"";
  84      // 为每种页面生成实际状态文字；设置按钮直接显示当前值。
  85      if (page == Page::Home) {
  86          const wchar_t* items[]{L"开始游戏", L"继续无尽模式", L"游戏模式", L"设置", L"退出游戏", L"游戏商店"};
  87          return index >= 0 && index < 6 ? items[index] : L"";
```


### L89–111

商店从高下标往前分派，药水、返回、投掷品提前返回，剩下两项才可索引配色名并查位图。模式按固定名，关卡显示加一而下标 15 返回。衣橱先排除返回项，再读配色，已装备优于未解锁提示。

```cpp
  89  if (page == Page::Shop) {
  90      if (index == 3) return L"咖啡因浓缩剂 ×1    12 金币";
  91      if (index == 4) return shopFromPlay ? L"返回游戏" : L"返回主页面";
  92      if (index == 2) return L"手榴弹 ×1    20 金币";
  93      const wchar_t* names[]{L"暖阳金配色", L"玫瑰红配色"};
  94      return std::wstring(names[index]) + ((account.owned & (1 << index)) ? L"  已拥有 / 装备" : (index == 0 ? L"  30 金币" : L"  50 金币"));
  96  if (page == Page::Modes) {
  97      const wchar_t* items[]{L"闯关模式", L"无尽模式", L"返回主页面"};
  98      return items[index];
 100  if (page == Page::Levels) {
 101      // 十五张卡片动态生成短标题，返回按钮独立处理。
 102      return index == 15 ? L"返回游戏模式" : std::to_wstring(index + 1) + L" 关";
 104  if (page == Page::Skins) {
 105      if (index == skinCount) return L"返回设置";
 106      int palette = skinIds[index];
 107      std::wstring name = paletteDisplayName(palette);
 108      if (settings.playerPalette == palette) return name + L"    已装备";
 109      if (!skinUnlocked(palette)) return name + L"    未解锁";
 110      return name;
```


### L112–133

设置前六项直接拼即时状态，末项返回。移动时弹窗只翻转确认，不移动商品；普通导航清旧提示，空页防止模零，加总数再取余支持从首项向上绕回，直到遇到可用项。

```cpp
 112      if (page == Page::Settings) {
 113          if (index == 0) return std::wstring(L"操作提示   ") + (settings.showHints ? L"开启" : L"关闭");
 114          if (index == 1) return std::wstring(L"DeepSeek 娘皮肤   ") + paletteDisplayName(settings.playerPalette);
 115          if (index == 2) return L"帧率上限   " + std::to_wstring(settings.frameLimit) + L" FPS";
 116          if (index == 3) {
 117              const wchar_t* sizes[]{L"960 × 640", L"1200 × 800", L"1440 × 960", L"全屏（无边框）"};
 118              return std::wstring(L"显示模式   ") + sizes[settings.windowSize];
 120          if (index == 4) return std::wstring(L"背景音乐   ") + (settings.audio.music ? L"开启" : L"关闭");
 121          if (index == 5) return std::wstring(L"游戏音效   ") + (settings.audio.effects ? L"开启" : L"关闭");
 122          return L"返回主页面";
 124      return L"";
 126  void Menu::move(int direction) {
 127      // 循环选择并跳过禁用项，让无进度时的键盘操作跳过继续按钮。
 128      if (shopModal) { confirmPurchase = !confirmPurchase; return; }
 129      shopMessage.clear();
 130      const int count = itemCount();
 131      if (count == 0) return;
 132      do { selected = (selected + direction + count) % count; } while (!enabled(selected));
```


<a id="c32l134"></a>
### L134–150

商店先查独立返回矩形，再按卡片起点和宽高判定，卡间不响应。选关先排除左上区域防止负除法，再用步距 170、108 求列和行；余数必须都小于 96，行乘五加列才是卡号。

```cpp
 134  int Menu::hit(int x, int y) const {
 135      // 间隔区域不算点击，按钮最右和最下边缘也不越界到下一项。
 136      // 正方形卡片的鼠标命中与显示位置一致。
 137      if (page == Page::Shop) {
 138          if (x >= shopBackX && x < shopBackX + shopBackW && y >= shopBackY && y < shopBackY + shopBackH) return 4;
 139          for (int i=0;i<4;++i) {
 140              int left=cardStart+i*cardStep;
 141              if (x>=left && x<left+cardWidth && y>=cardTop && y<cardTop+cardHeight) return i;
 143          return -1;
 145      if (page == Page::Levels) {
 146          if (x >= 64 && x < 250 && y >= 550 && y < 590) return 15;
 147          if (x < 64 || y < 210) return -1;
 148          int col = (x - 64) / 170, row = (y - 210) / 108;
 149          return col < 5 && row < 3 && (x - 64) % 170 < 96 && (y - 210) % 108 < 96 ? row * 5 + col : -1;
```


### L151–171

普通页用距首行的纵向差除行距求项，余数排掉缝隙。悬停弹窗只选左右，不提交。常规悬停需可用且项有变化。点击弹窗外无动作，命中先改变确认位；普通点击也先设下标，最后都走 activate。

```cpp
 151      const int offset = y - buttonTop(page);
 152      if (x < ButtonX || x >= ButtonX + ButtonWidth || offset < 0) return -1;
 153      const int index = offset / buttonStep(page);
 154      return index < itemCount() && offset % buttonStep(page) < ButtonHeight ? index : -1;
 156  void Menu::hover(int x, int y) {
 157      if (shopModal) { int button=dialogButton(x,y); if(button>=0) confirmPurchase=button==0; return; }
 158      const int index = hit(x, y);
 159      if (enabled(index) && index != selected) {
 160          shopMessage.clear();
 161          selected = index;
 164  MenuAction Menu::click(int x, int y) {
 165      if (shopModal) { int button=dialogButton(x,y); if(button<0) return MenuAction::None; confirmPurchase=button==0; return activate(); }
 166      // 鼠标点击先检查命中与可用性，再复用键盘确认流程。
 167      const int index = hit(x, y);
 168      if (!enabled(index)) return MenuAction::None;
 169      selected = index;
 170      return activate();
```


### L172–192

局内商店记录来处、选首项并清旧窗口和提示。home 按是否有无尽会话选继续或首项。back 优先关闭确认框，局内商店回游戏，衣橱回设置的配色行，选关回模式，其余回首页。

```cpp
 172  // 记录局内商店的返回位置，取消购买时仍留在商店。
 173  void Menu::openPlayShop() {
 174      page = Page::Shop;
 175      selected = 0;
 176      shopFromPlay = true;
 177      shopModal = false;
 178      shopMessage.clear();
 180  void Menu::home() { page = Page::Home; selected = hasSession ? 1 : 0; }
 181  void Menu::back() {
 182      if (shopModal) { shopModal=false; return; }
 183      shopMessage.clear();
 184      if (page == Page::Shop && shopFromPlay) {
 185          shopFromPlay = false;
 186          page = Page::Playing;
 187          return;
 189      if (page == Page::Skins) { page = Page::Settings; selected = 1; return; }
 190      // 选关返回模式页，其余菜单返回首页，保留正在进行的游戏。
 191      if (page == Page::Levels) { page = Page::Modes; selected = 0; } else home();
```


<a id="c32l193"></a>
### L193–209

激活前再次检查禁用。首页 1 继续无尽、4 退出、5 商店、3 设置，其他转模式。模式 0 到选关，1 新开无尽并留下会话标记。选关小于 15 才写 chosenLevel 并以普通模式发 Start，否则只是返回。

```cpp
 193  MenuAction Menu::activate() {
 194      // 第一步：禁止禁用项执行，主页面决定打开子页面还是启动游戏。
 195      if (!enabled(selected)) return MenuAction::None;
 196      if (page == Page::Home) {
 197          if (selected == 1) { endlessMode = true; page = Page::Playing; return MenuAction::Continue; }
 198          if (selected == 4) return MenuAction::Exit;
 199          page = selected == 5 ? Page::Shop : (selected == 3 ? Page::Settings : Page::Modes);
 200          selected = 0;
 201      } else if (page == Page::Modes) {
 202          // 模式选择是唯一入口，闯关才进入选关，无尽直接生成新地图。
 203          if (selected == 0) { page = Page::Levels; selected = 0; }
 204          else if (selected == 1) { endlessMode = true; hasSession = true; page = Page::Playing; return MenuAction::Start; }
 205          else home();
 206      } else if (page == Page::Levels) {
 207          // 十五关按进度解锁；通关后还可在游戏内按 Enter 顺序进入下一关。
 208          if (selected < 15) { chosenLevel = selected; endlessMode = false; page = Page::Playing; return MenuAction::Start; }
 209          back();
```


### L210–220

已弹窗时先关窗，取消直接返回，确认才按 3、2、其余分别调用买药、补充投掷品、买配色。失败给拒绝信号，成功配色才同步外观。无弹窗先查药水上限再处理返回，防止用返回下标访问价格表。

```cpp
 210  } else if (page == Page::Shop) {
 211      // 模态期间锁定商品，只有二次确认才调用账户购买事务。
 212      if (shopModal) {
 213          shopModal=false;
 214          if (!confirmPurchase) return MenuAction::None;
 215          bool ok = selected==3 ? account.buyPotion() : selected==2 ? account.buyGrenade() : account.buy(selected);
 216          if (!ok) { shopMessage=L"购买失败，请检查余额或存档"; return MenuAction::Denied; }
 217          if (selected < 2) settings.playerPalette = account.equippedPalette;
 218          shopMessage=selected==3 ? L"购买成功，药水已入库" : selected==2 ? L"购买成功，库存已增加 1 枚" : L"购买成功，已装备";
 219      } else if (selected==3 && account.potions >= Account::PotionLimit) { shopMessage=L"已达上限"; return MenuAction::Denied; }
 220      else if (selected==4) back();
```


### L221–247

已有配色走装备而不付第二次费，账户成功才同步。余额不足显示差价，充足才清消息、开框且默认不买。衣橱返回和锁定项不写账户，合法配色仍需写入成功才改变设置。

```cpp
 221      else if (owned(selected)) {
 222          if (!account.equipPalette(6 + selected)) {
 223              shopMessage = L"装备失败，请检查存档";
 224              return MenuAction::Denied;
 226          settings.playerPalette = account.equippedPalette;
 227          shopMessage = L"已拥有，已装备";
 228          return MenuAction::Owned;
 230      else if (account.coins<prices[selected]) { shopMessage=L"金币不足，还差 " + std::to_wstring(prices[selected]-account.coins) + L" 金币"; return MenuAction::Denied; }
 231      else { shopMessage.clear(); shopModal=true; confirmPurchase=false; }
 232  } else if (page == Page::Skins) {
 233      // 预览不写入账户。确认时只允许换装，锁定款必须在商店完成购买。
 234      if (selected == skinCount) { back(); return MenuAction::None; }
 235      int palette = skinIds[selected];
 236      if (!skinUnlocked(palette)) {
 237          shopMessage = L"请先在游戏商店解锁这款皮肤";
 238          return MenuAction::Denied;
 240      if (!account.equipPalette(palette)) {
 241          shopMessage = L"装备失败，请检查存档";
 242          return MenuAction::Denied;
 244      settings.playerPalette = palette;
 245      shopMessage.clear();
 246      return MenuAction::Owned;
 247  } else if (page == Page::Settings) {
```


### L248–265

提示直接翻转；进入衣橱找当前配色对应的列表项，不能直接以配色号为列表下标。帧率在 60、120 间切换，档位模四。音乐和短音分别取反，Game.cpp L467 比对并写盘。只切页或改设置时返回 None。

```cpp
 248      // 第三步：修改可立即生效的设置，设置页面自身不改变世界状态。
 249      if (selected == 0) settings.showHints = !settings.showHints;
 250      // 打开衣橱时让光标落在当前装备的皮肤上。
 251      else if (selected == 1) {
 252          page = Page::Skins;
 253          shopMessage.clear();
 254          selected = 0;
 255          for (int i = 0; i < skinCount; ++i)
 256              if (skinIds[i] == settings.playerPalette) selected = i;
 258      else if (selected == 2) settings.frameLimit = settings.frameLimit == 120 ? 60 : 120;
 259      else if (selected == 3) settings.windowSize = (settings.windowSize + 1) % 4;
 260      else if (selected == 4) settings.audio.music = !settings.audio.music;
 261      else if (selected == 5) settings.audio.effects = !settings.audio.effects;
 262      else home();
 264  return MenuAction::None;
```


<a id="c32l266"></a>
### L266–278

正文、弱化提示、成功、价格和不足状态各有颜色。先铺背景，再叠黑色透明度 70 的遮罩和距左 20、顶 14 的面板。标题与余额都在分隔线上方，金额直接取账户。返回键占下标 4，选中时用与下方卡片共用的游标显示焦点。

```cpp
 266  void Menu::renderShop() const {
 267      // 使用现有的商品卡片与返回按钮坐标，保证鼠标和键盘选中同一项。
 268      const COLORREF ink = RGB(70, 43, 25), muted = RGB(106, 78, 54);
 269      const COLORREF green = RGB(36, 104, 72), gold = RGB(134, 78, 14), red = RGB(164, 50, 38);
 270      drawBackdrop();
 271      DrawScreenTint(RGB(0, 0, 0), 70);
 272      DrawRetroPanel(20, 14, 920, 606);
 273      DrawRetroText(54, 45, L"游戏商店", 34, ink);
 274      shopCoin(578, 62);
 275      DrawRetroText(600, 49, std::to_wstring(account.coins), 23, gold);
 276      DrawRetroButton(shopBackX, shopBackY, shopBackW, shopBackH, L"返回  Esc", selected == 4);
 277      DrawDivider(54, 906, 106);
```

|源码行|本行的作用与核对要点|
|---|---|
|L266|只读菜单状态绘商店，交易由激活函数处理。|
|L268|深墨给正文，浅棕给次要说明。|
|L269|绿表状态，金表金额，红表余额不足。|
|L270|先铺共用背景防上一页残影。|
|L271|低透明度黑罩降低背景亮度。|
|L272|四周留边安放主面板。|
|L273|左上以34号字标明页面。|
|L274|在余额左侧画币标识单位。|
|L275|实时把账户余额转宽字符串显示。|
|L276|下标4时返回键高亮，位置和点击共用常量。|
|L277|横线把标题区和商品区隔开。|


### L279–294

循环只遍历四个商品，左端用卡距计算，中心再加半宽。嵌入卡内缩 7 到 y=296 放样图。药瓶先画窄颈、宽身，再盖浅色内层和从 214 起的深色液体，最后加金色瓶塞。编号 2 传中心和半径 28，编号 0、1 则对应角色色号 6、7，缩放两倍且不播放跑跳。

```cpp
 279  for (int i = 0; i < 4; ++i) {
 280      const int x = cardStart + i * cardStep, cx = x + cardWidth / 2;
 281      drawInsetCard(x, cardTop, cardWidth, cardHeight);
 282      fill(x + 7, cardTop + 7, x + cardWidth - 7, 296, RGB(251, 242, 218));
 283      if (i == 3) {
 284          // 玻璃瓶与青色药液沿用原商店的像素造型。
 285          fill(cx - 9, 177, cx + 9, 201, muted);
 286          fill(cx - 20, 198, cx + 20, 238, ink);
 287          fill(cx - 16, 202, cx + 16, 234, RGB(201, 241, 235));
 288          fill(cx - 16, 214, cx + 16, 234, RGB(50, 184, 188));
 289          fill(cx - 11, 174, cx + 11, 182, gold);
 290      } else if (i == 2) {
 291          drawGrenadeIcon(cx, 211, 28);
 292      } else {
 293          drawWhaleGirl(static_cast<float>(cx), 201, 2, 1, 6 + i, 0, 0, false, 0, 0);
```

|源码行|本行的作用与核对要点|
|---|---|
|L279|只遍历四种商品，返回不占卡。|
|L280|用固定步距求左端，加半宽定中心。|
|L281|先画整卡底框。|
|L282|内缩七填浅底展示区至296。|
|L283|末卡使用独立药瓶图案。|
|L285|用窄棕块画瓶颈。|
|L286|加宽深色瓶身包住内层。|
|L287|内缩四铺浅青玻璃。|
|L288|从214开始覆盖下半瓶作药液。|
|L289|金色短条压在瓶颈顶作塞。|
|L290|第三卡改用库存物品图标。|
|L291|以卡中心和半径28放样图。|
|L292|只剩两个外观商品。|
|L293|按六加编号试穿，放大两倍面右且静止。|


### L295–298

名字以卡中心对齐，币图偏左 18，价格在中心起笔，余额不足才用红。分隔线下面先写配色所有权。

```cpp
 295  DrawRetroTextCentered(cx, 264, productNames[i], 20, ink);
 296  shopCoin(cx - 18, 326);
 297  DrawRetroText(cx, 312, std::to_wstring(prices[i]), 24, account.coins < prices[i] ? red : gold);
 298  DrawDivider(x + 22, x + cardWidth - 22, 356);
```

|源码行|本行的作用与核对要点|
|---|---|
|L295|卡中央下方标品名。|
|L296|价格左侧点出币种。|
|L297|余额小于价格才变红，刚好够仍金色。|
|L298|两侧留22分隔价格和状态。|


### L299–311

投掷物显示库存，药水比较上限后显示已满或数量比。两种库存即使为零也按绿色画，配色则要拥有才变绿。选中时改四像素绿框，结束恢复一像素，避免影响后一张。

```cpp
 299  std::wstring state = owned(i) ? L"已拥有" : L"未拥有";
 300  if (i == 2) state = L"库存 × " + std::to_wstring(account.grenades);
 301  if (i == 3) state = account.potions >= Account::PotionLimit ? L"已达上限" :
 302      L"库存 " + std::to_wstring(account.potions) + L" / " + std::to_wstring(Account::PotionLimit);
 303  DrawRetroTextCentered(cx, 377, state, 20, owned(i) || i >= 2 ? green : muted);
 304  if (selected == i) {
 305      setlinestyle(PS_SOLID, 4);
 306      setlinecolor(green);
 307      rectangle(x, cardTop, x + cardWidth, cardTop + cardHeight);
 308      setlinestyle(PS_SOLID, 1);
```

|源码行|本行的作用与核对要点|
|---|---|
|L299|先按拥有位生成配色文案。|
|L300|第三卡覆盖成投掷库存，允许多件。|
|L301|第四卡先判断药水是否已满。|
|L302|未满显示当前数和容量，避免误解可无限购买。|
|L303|已拥有或库存卡用绿，未购配色弱化。|
|L304|只有游标对应卡画外框。|
|L305|线宽改四以突出焦点。|
|L306|选绿色描边。|
|L307|沿完整卡片边界描出选择范围。|
|L308|立即还原细线，避免影响下一卡。|


### L312–326

详情卡始终保留。selected 小于 4 才能索引名称、说明和价格。默认按键提示依次可能被余额不足、已拥有、药水已满及最后一次操作的消息覆盖。返回项只按 shopFromPlay 选择目的地说明，不读商品数组。

```cpp
 312  // 详情栏优先显示购买结果，库存和余额由账户实时提供。
 313  drawInsetCard(54, 460, 852, 126);
 314  if (selected < 4) {
 315      DrawRetroText(78, 474, productNames[selected], 24, ink);
 316      DrawRetroText(78, 513, descriptions[selected], 17, muted);
 317      std::wstring prompt = L"方向键选择 · Enter 或点击购买";
 318      if (account.coins < prices[selected]) prompt = L"金币不足";
 319      if (owned(selected)) prompt = L"已拥有 · Enter 装备";
 320      if (selected == 3 && account.potions >= Account::PotionLimit) prompt = L"已达上限";
 321      if (!shopMessage.empty()) prompt = shopMessage;
 322      DrawRetroText(78, 549, prompt, 18, green);
 323  } else {
 324      DrawRetroText(78, 509, shopFromPlay ? L"Enter 返回游戏" : L"Enter 返回主页面", 22, ink);
```

|源码行|本行的作用与核对要点|
|---|---|
|L313|在四卡下另开详情区域。|
|L314|先排除返回项，防越界读商品表。|
|L315|显示当前品名作为详情标题。|
|L316|同下标取说明并用弱色显示。|
|L317|默认提示两种购买操作。|
|L318|不够支付时改为余额提醒。|
|L319|已有外观可直接装备，覆盖缺钱提示。|
|L320|满药水时容量限制优先。|
|L321|最后的操作反馈拥有最高显示优先级。|
|L322|统一输出前面选出的唯一提示。|
|L323|返回项改显示去向。|
|L324|按局内进入与否区分返回游戏或主页。|


### L327–338

没开确认框直接结束。确认时把下层压暗，在 x=480 对齐商品和价格，左右按钮分别绑定同一布尔量及其取反。实际交易由 L210 一带执行。通用 render 检测商店后绘制即返回，避免通用背景覆盖商店。

```cpp
 327      // 购买框放在暗色遮罩上，两个按钮与 dialogButton 的判定范围一致。
 328      if (!shopModal) return;
 329      DrawScreenTint(RGB(23, 14, 8), 160);
 330      DrawRetroPanel(234, 211, 492, 220);
 331      DrawRetroTextCentered(480, 242, std::wstring(L"是否购买 ") + productNames[selected] + L"？", 28, ink);
 332      DrawRetroTextCentered(480, 299, L"消耗 " + std::to_wstring(prices[selected]) + L" 金币", 21, gold);
 333      DrawRetroButton(290, 350, 178, 52, L"确认购买", confirmPurchase);
 334      DrawRetroButton(492, 350, 178, 52, L"取消", !confirmPurchase);
 337  void Menu::render() const {
 338      if (page == Page::Shop) { renderShop(); return; }
```

|源码行|本行的作用与核对要点|
|---|---|
|L328|非确认状态就此结束，避免画遮罩。|
|L329|用更深遮罩让卡片退到背景。|
|L330|居中铺购买对话框。|
|L331|把选中品名拼到问句，防确认对象不明。|
|L332|用同一商品下标显示本次花费。|
|L333|左按钮随确认位点亮。|
|L334|右按钮用反值，始终只有一个焦点。|


<a id="c32l339"></a>
### L339–374

先绘背景和共用外框。依据选关当前项或已选关确定预览，标题、副标题按页面替换。焦点色优先于商店强调色和返回色。这里的颜色函数不改变 enabled。

```cpp
 339  // 主菜单、模式、设置、选关共用背景和纸张边框。
 340  drawBackdrop();
 341  DrawScreenTint(RGB(0, 0, 0), 70);
 343  DrawRetroPanel(36, 24, 888, 590);
 345  // 选关显示当前卡片的玩法与难度，其余页面预览上次选择的关卡。
 346  const int chapter = std::clamp(page == Page::Levels && selected < 15 ? selected : chosenLevel, 0, 14);
 347  const LevelInfo info = levelInfo(chapter);
 348  const wchar_t* title = page == Page::Home ? L"极限试炼" : page == Page::Modes ? L"游戏模式" :
 349      page == Page::Levels ? L"选择关卡" : page == Page::Skins ? L"角色衣橱" : L"游戏设置";
 350  DrawRetroText(64, 46, L"冒险者  " + (account.nickname.empty() ? L"I WANNA" : account.nickname), 17, RGB(80, 50, 30));
 351  DrawRetroTextRight(896, 46, L"金币  " + std::to_wstring(account.coins), 17, RGB(133, 84, 24));
 352  DrawPixelStar(332, 105, 10, RGB(206, 91, 132));
 353  DrawPixelStar(360, 99, 7, RGB(224, 159, 44));
 354  DrawPixelStar(628, 105, 10, RGB(206, 91, 132));
 355  DrawPixelStar(600, 99, 7, RGB(224, 159, 44));
 356  DrawRetroTextCentered(480, 77, title, 46, RGB(63, 37, 22));
 357  std::wstring sub = L"每一次重来，都离终点更近。";
 358  if (page == Page::Levels)
 359      sub = std::to_wstring(chapter + 1) + L" 关 · " + info.name + L"    " + info.tagline +
 360          L"    难度 " + std::wstring(levelDifficulty(chapter), L'★');
 361  if (page == Page::Modes) sub = L"挑战十五关，或在无尽模式刷新距离纪录。";
 362  if (page == Page::Settings) sub = L"设置即时生效，窗口大小自动适配屏幕。";
 363  if (page == Page::Skins) sub = L"移动光标试穿，点击或按 Enter 装备。";
```

```cpp
 364  DrawRetroTextCentered(480, 141, sub, 17, RGB(106, 72, 45));
 365  DrawDivider(300, 660, 177);
 367  // 常规木牌使用胡桃色，松绿只标识当前焦点。
 368  auto bodyColor = [&](int i) -> COLORREF {
 369      if (selected == i) return RGB(43, 101, 80);
 370      if (page == Page::Home && i == 5) return RGB(146, 92, 33);
 371      if (page == Page::Home ? i == 4 : i == itemCount() - 1) return RGB(124, 68, 57);
 372      return RGB(132, 87, 55);
```


### L375–407

下标余五是列，除五取行，位置要与 L149 一致。每张以是否解锁和是否选中决定卡面、边框与文字，历史星取账户对应槽。返回键独立绘制，只有有效关卡才显示关联信息。

```cpp
 375  // 选关页：五列三行羊皮纸小卡片，坐标与 hit() 完全一致
 376  if (page == Page::Levels) {
 377      for (int i = 0; i < 15; ++i) {
 378          int x = 64 + i % 5 * 170, y = 210 + i / 5 * 108;
 379          const bool active = enabled(i), focused = (i == selected && active);
 380          fill(x + 4, y + 4, x + 100, y + 100, RGB(60, 40, 26));
 381          fill(x, y, x + 96, y + 96, focused ? RGB(255, 239, 174) : active ? RGB(238, 226, 198) : RGB(208, 198, 176));
 382          setlinestyle(PS_SOLID, focused ? 4 : 1);
 383          setlinecolor(focused ? RGB(49, 117, 77) : RGB(110, 78, 48));
 384          rectangle(x, y, x + 96, y + 96);
 385          setlinestyle(PS_SOLID, 1);
 386          setlinecolor(RGB(205, 185, 145));
 387          rectangle(x + 3, y + 3, x + 93, y + 93);
 389          DrawRetroTextCentered(x + 48, y + 14, itemText(i), 21,
 390                                active ? RGB(50, 30, 20) : RGB(120, 110, 96), true);
 391          if (active) {
 392              drawLevelStars(x + 28, y + 54, account.bestStars[i]);
 393              DrawRetroTextCentered(x + 48, y + 72, L"挑战", 15, RGB(120, 90, 60), true);
 394          } else {
 395              const int cx = x + 48, top = y + 54;
 396              setlinecolor(RGB(120, 100, 80)); setfillcolor(RGB(150, 135, 110));
 397              arc(cx - 12, top, cx + 12, top + 26, 0, 3.14159265);
 398              solidrectangle(cx - 15, top + 12, cx + 15, top + 30);
```

```cpp
 401  DrawRetroButton(64, 550, 186, 40, L"返回游戏模式", selected == 15);
 402  if (selected < 15 && enabled(selected))
 403      DrawRetroText(288, 544, L"★  " + firstStarGoal(chapter), 18, RGB(119, 74, 19));
 404  DrawRetroText(288, 573, L"W / S 选择 · Enter 确认 · Esc 返回", 15, RGB(110, 80, 52));
 405  return;
```


### L408–435

常规木牌用 buttonTop 加下标乘 buttonStep 排行，继续无记录要加说明。设置和衣橱分开求实际配色与光标试穿配色，只改局部变量不会写档。音频行切换右侧预览内容。

```cpp
 408  // 首页、模式和设置复用原来的键盘选择和鼠标命中区域。
 409  for (int i = 0; i < itemCount(); ++i) {
 410      const bool focused = selected == i && enabled(i);
 411      std::wstring label = itemText(i);
 412      if (page == Page::Home && i == 1 && !hasSession) label += L"（暂无进度）";
 413      DrawRetroButton(ButtonX, buttonTop(page) + i * buttonStep(page), ButtonWidth, ButtonHeight,
 414                      label, focused, enabled(i), bodyColor(i));
 417  // 设置展示实际装备，衣橱单独预览光标下的颜色，不影响游戏角色。
 418  const bool wardrobe = page == Page::Skins || page == Page::Settings;
 419  const bool endless = (page == Page::Modes || page == Page::Home) && selected == 1;
 420  int palette = settings.playerPalette;
 421  if (page == Page::Skins && selected < skinCount) palette = skinIds[selected];
 422  drawInsetCard(492, 206, 400, 330);
 423  std::wstring heading = endless ? L"无尽模式" : info.name;
 424  std::wstring caption = endless ? L"持续生成 / 距离与积分挑战" : info.tagline;
 425  const bool audioRow = page == Page::Settings && (selected == 4 || selected == 5);
 426  if (audioRow) {
 427      heading = selected == 4 ? L"云端启程" : L"游戏音效";
 428      caption = selected == 4 ? L"8-bit 冒险主题曲  ·  126 BPM" : L"跳跃、死亡和菜单反馈";
 429  } else if (wardrobe) {
 430      heading = L"DeepSeek 娘";
 431      caption = paletteDisplayName(palette);
 433  DrawRetroTextCentered(692, 226, heading, 25, RGB(65, 37, 20));
```

```cpp
 434  DrawRetroTextCentered(692, 262, caption, 18, RGB(110, 78, 48));
```


### L436–466

风景、台面、重复土块、角色依次叠放。音频说明首先看保存错误，再看播放设备。外观说明则依次区分设置页、上次操作消息、尚需购买、正在试穿。价格下标由付费配色减六取得。

```cpp
 436  // 预览与关卡复用同一张风景，角色站在像素草台上。
 437  fill(522, 295, 861, 470, RGB(103, 70, 43));
 438  drawLandscape(524, 297, 336, 172, endless ? 5 : info.theme);
 439  fill(612, 448, 771, 468, RGB(107, 70, 51));
 440  fill(612, 448, 771, 453, RGB(149, 191, 90));
 441  fill(612, 454, 771, 457, RGB(76, 126, 72));
 442  for (int x = 619; x < 768; x += 26) fill(x, 460, x + 12, 463, RGB(148, 94, 60));
 443  drawWhaleGirl(692, 379, 2.4f, 1, palette, 0, 0, false, 0, 0);
 444  if (audioRow) {
 445      // 音乐和音效分别开关，设置写入失败时保留本次选择并提示玩家。
 446      std::wstring tip = selected == 4 ? L"重新开启时从暂停位置继续" : L"开启时会播放一声跳跃音效";
 447      bool warning = settings.audioSaveFailed || (selected == 4 && settings.musicUnavailable);
 448      if (settings.audioSaveFailed) tip = L"保存失败，设置仅本次生效";
 449      else if (warning) tip = L"音乐设备不可用，请重新开启试试";
 450      DrawRetroTextCentered(692, 490, tip, 17, warning ? RGB(151, 64, 41) : RGB(40, 93, 70));
 451  } else if (wardrobe) {
 452      std::wstring status = L"当前已装备";
 453      if (page == Page::Settings) status = L"选择左侧「DeepSeek 娘皮肤」更换外观";
 454      else if (!shopMessage.empty()) status = shopMessage;
 455      else if (!skinUnlocked(palette)) status = L"商店解锁  ·  " + std::to_wstring(prices[palette - 6]) + L" 金币";
 456      else if (palette != settings.playerPalette) status = L"试穿中  ·  Enter 装备";
 457      DrawRetroTextCentered(692, 490, status, 17, skinUnlocked(palette) && shopMessage.empty() ?
 458                            RGB(40, 93, 70) : RGB(151, 64, 41));
```

```cpp
 459      } else if (chapter == 10 && settings.showHints && !endless)
 460          DrawRetroTextCentered(692, 488, info.hint, 13, RGB(145, 60, 42));
 461      else
 462          DrawRetroTextCentered(692, 488, std::wstring(L"DeepSeek 娘  ·  ") + paletteDisplayName(palette), 16, RGB(110, 78, 48));
 463      DrawRetroTextCentered(692, 560, L"W / S 选择 · Enter 确认 · Esc 返回 · F11 全屏", 15, RGB(100, 68, 40));
 466  namespace {
```


### L467–487

登录面板、输入槽、起始和退出按钮用相同几何常数定义。pxBox 遇非正尺寸不画，闭区间右下各减一；pxText 选字号、字重与文字颜色再输出宽字符串。

```cpp
 467  // 登录界面统一几何常量（960×640 逻辑画布）：绘制与鼠标命中严格共用同一组边界，保证任意缩放比例下命中精准。
 468  constexpr int LoginGroundY = 524;
 469  constexpr int LoginDialogX = 280, LoginDialogY = 66, LoginDialogW = 588, LoginDialogH = 420;
 470  constexpr int LoginInputX = 446, LoginInputY = 212, LoginInputW = 384, LoginInputH = 50;
 471  constexpr int LoginBtnY = 380, LoginBtnW = 246, LoginBtnH = 52;
 472  constexpr int LoginStartBtnX = 316, LoginExitBtnX = 586;
 474  // 精确像素块填充（宽高制）：规避 EasyX solidrectangle 右下闭区间带来的 1 像素外溢，确保像素阶梯与铆钉边缘锐利。
 475  void pxBox(int x, int y, int w, int h, COLORREF color) {
 476      if (w <= 0 || h <= 0) return;
 477      setfillcolor(color);
 478      solidrectangle(x, y, x + w - 1, y + h - 1);
 481  // 像素风格加粗文字输出，可指定字重以增强复古 RPG 名牌的可读性。
 482  void pxText(int x, int y, const std::wstring& value, int size, COLORREF color, int weight = FW_BOLD) {
 483      settextstyle(size, 0, L"Microsoft YaHei", 0, 0, weight, false, false, false);
 484      settextcolor(color);
 485      outtextxy(x, y, value.c_str());
```


### L488–510

星芒按 unit 缩放，通过横竖长条、中间宽块和亮心构成，pulse 调整亮度或形态。云按传入倍数把几个相对矩形拼成顶亮底暗的整体。每行 pxBox 顺序均是左、上、宽、高、颜色。

```cpp
 488  // 绘制像素阶梯四芒星图标（完全由整数像素块对称拼合）：用于“极限试炼”大标题两侧的金、粉双色星徽点缀。
 489  void drawPixelFourStar(int cx, int cy, int unit, COLORREF outer, COLORREF core, bool pulse) {
 490      const int reach = (pulse ? 5 : 4) * unit;
 491      const int arm = std::max(1, unit / 2);
 492      // 实心对称十字长芒与菱形中腹。
 493      pxBox(cx - reach, cy - arm, reach * 2 + 1, arm * 2 + 1, outer);
 494      pxBox(cx - arm, cy - reach, arm * 2 + 1, reach * 2 + 1, outer);
 495      pxBox(cx - 2 * unit, cy - unit, 4 * unit + 1, 2 * unit + 1, outer);
 496      pxBox(cx - unit, cy - 2 * unit, 2 * unit + 1, 4 * unit + 1, outer);
 497      // 实心亮色星核。
 498      pxBox(cx - unit, cy - arm, 2 * unit + 1, arm * 2 + 1, core);
 499      pxBox(cx - arm, cy - unit, arm * 2 + 1, 2 * unit + 1, core);
 502  // 绘制像素云朵：全部对齐 4px 像素网格，包含顶光、云体与平底暗部。
 503  void drawPixelCloud(int x, int y, int scale) {
 504      const int u = 4 * scale;
 505      pxBox(x + 2 * u, y, 5 * u, u, RGB(255, 255, 255));
 506      pxBox(x + u, y + u, 8 * u, 2 * u, RGB(245, 251, 255));
 507      pxBox(x, y + 2 * u, 10 * u, 2 * u, RGB(236, 246, 255));
 508      pxBox(x + u, y + 4 * u, 8 * u, u, RGB(194, 220, 244));
```


### L511–544

山按四像素一行由顶往下扩大半宽，左右两侧分色，上四分之一再盖雪。铆钉由深外框和浅色角组成。名称函数为 1、2、6、7 提供独立文案，零与未知编号走默认。

```cpp
 511  // 绘制阶梯状像素远山：以 4px 台阶逐层收窄，左侧受光、山巅覆雪。
 512  void drawPixelMountain(int peakX, int peakY, int height, COLORREF shadow, COLORREF lit, COLORREF snow) {
 513      for (int row = 0; row < height; row += 4) {
 514          const int half = (row * 11) / 10 + 4;
 515          const int y = peakY + row;
 516          pxBox(peakX - half, y, half, 4, lit);
 517          pxBox(peakX, y, half, 4, shadow);
 518          if (row < height / 4) {
 519              const int snowHalf = std::max(4, half - (row % 8 == 0 ? 0 : 4));
 520              pxBox(peakX - snowHalf, y, snowHalf + snowHalf / 2, 4, snow);
 525  // 绘制四角像素铜铆钉（8×8 像素）。
 526  void drawPixelRivet(int x, int y) {
 527      pxBox(x, y, 8, 8, RGB(74, 52, 38));
 528      pxBox(x + 1, y + 1, 6, 6, RGB(198, 154, 78));
 529      pxBox(x + 1, y + 1, 2, 2, RGB(255, 238, 172));
 530      pxBox(x + 5, y + 5, 2, 2, RGB(128, 92, 46));
 533  // 返回配色编号对应的中文名称，供左侧鲸鱼娘站台名牌同步展示。
 534  const wchar_t* paletteDisplayName(int palette) {
 535      switch (palette) {
 536      case 1: return L"海盐青";
 537      case 2: return L"暮光紫";
 538      case 6: return L"暖阳金";
 539      case 7: return L"玫瑰红";
```

```cpp
 540  default: return L"深海蓝";
```


<a id="c32l545"></a>
### L545–564

重置清昵称和错误，恢复开始焦点，撤销悬停、按下并归零动画。整体替换逐宽字符过滤控制字符和 127，只保留前二十个。两条路径都仅更新预览，目录为空走默认链。

```cpp
 545  void Menu::resetLogin(const std::vector<std::filesystem::path>& customDirs) {
 546      loginInput.clear();
 547      loginError.clear();
 548      loginFocusButton = 0;
 549      loginHoverButton = -1;
 550      loginPressedButton = -1;
 551      loginAnimTime = 0.0f;
 552      loginPreview = customDirs.empty() ? Account::preview(loginInput) : Account::previewInDirectories(loginInput, customDirs);
 555  void Menu::loginSetInput(const std::wstring& value, const std::vector<std::filesystem::path>& customDirs) {
 556      std::wstring filtered;
 557      for (wchar_t ch : value) {
 558          if (ch >= 32 && ch != 127 && filtered.size() < 20) filtered.push_back(ch);
 560      loginInput = filtered;
 561      loginError.clear();
 562      loginPreview = customDirs.empty() ? Account::preview(loginInput) : Account::previewInDirectories(loginInput, customDirs);
```


### L565–584

退格先防空再删末项；普通字符满二十拒绝，控制字符也拒绝。只有编辑成功才清错误并重新查档。L582 正负分支都加一，因为只有两个按钮，任意非零移动都会交换焦点。

```cpp
 565  bool Menu::loginTypeChar(wchar_t ch, const std::vector<std::filesystem::path>& customDirs) {
 566      if (ch == L'\b') {
 567          if (loginInput.empty()) return false;
 568          loginInput.pop_back();
 569      } else if (ch >= 32 && ch != 127) {
 570          if (loginInput.size() >= 20) return false;
 571          loginInput.push_back(ch);
 572      } else {
 573          return false;
 575      loginError.clear();
 576      loginPreview = customDirs.empty() ? Account::preview(loginInput) : Account::previewInDirectories(loginInput, customDirs);
 577      return true;
 580  void Menu::loginMoveFocus(int delta) {
 581      if (delta == 0) return;
 582      loginFocusButton = (loginFocusButton + (delta > 0 ? 1 : 1)) % 2;
```


### L585–607

先查共同高度，再分左右半开区间。输入框独立判断。悬停到按钮会更新键盘焦点，离开不会抹掉焦点。按下存起始按钮，点输入框则重选开始并清错误。

```cpp
 585  int Menu::loginHitButton(int x, int y) const {
 586      if (y < LoginBtnY || y >= LoginBtnY + LoginBtnH) return -1;
 587      if (x >= LoginStartBtnX && x < LoginStartBtnX + LoginBtnW) return 0;
 588      if (x >= LoginExitBtnX && x < LoginExitBtnX + LoginBtnW) return 1;
 589      return -1;
 592  bool Menu::loginHitInput(int x, int y) const {
 593      return x >= LoginInputX && x < LoginInputX + LoginInputW && y >= LoginInputY && y < LoginInputY + LoginInputH;
 596  void Menu::loginHover(int x, int y) {
 597      loginHoverButton = loginHitButton(x, y);
 598      if (loginHoverButton >= 0) loginFocusButton = loginHoverButton;
 601  void Menu::loginMouseDown(int x, int y) {
 602      const int btn = loginHitButton(x, y);
 603      loginPressedButton = btn;
 604      if (btn >= 0) loginFocusButton = btn;
 605      else if (loginHitInput(x, y)) { loginFocusButton = 0; loginError.clear(); }
```


<a id="c32l608"></a>
### L608–625

取旧按压后马上清掉。没有起点或松开在别处都返回 Pending，退出键不接触账户。有效开始键调用提交。提交时重新预览，避免沿用编辑前结果。空白或非法名字先拒绝，之后才按目录链登录。

```cpp
 608  LoginResult Menu::loginMouseUp(int x, int y, Account& targetAccount, const std::vector<std::filesystem::path>& customDirs) {
 609      const int pressed = loginPressedButton;
 610      loginPressedButton = -1;
 611      if (pressed < 0) return LoginResult::Pending;
 612      const int released = loginHitButton(x, y);
 613      if (released != pressed) return LoginResult::Pending;
 614      if (released == 1) return LoginResult::Exit;
 615      return submitLogin(targetAccount, customDirs);
 618  LoginResult Menu::submitLogin(Account& targetAccount, const std::vector<std::filesystem::path>& customDirs) {
 619      loginPreview = customDirs.empty() ? Account::preview(loginInput) : Account::previewInDirectories(loginInput, customDirs);
 620      if (loginPreview.empty || !loginPreview.validName) {
 621          loginError = L"昵称不能为空，请输入 1–20 字代号后再开始试炼！";
 622          return LoginResult::RejectedEmpty;
 624      const bool ok = customDirs.empty() ? targetAccount.login(loginInput)
 625          : targetAccount.loginInDirectories(loginInput, customDirs);
```


### L626–650

登录失败按预览损坏位区分格式与存储问题。成功才清错误并同步装备。预览已有档显示配色、通关数和累计星等统计，其余依次区分空输入、损坏和新玩家。

```cpp
 626      if (!ok) {
 627          loginError = loginPreview.corrupted
 628              ? L"该代号的本地存档已损坏，无法读取，请检查档案或更换代号！"
 629              : L"存档目录不可写或读取失败，请检查磁盘权限后重试！";
 630          return LoginResult::RejectedStorage;
 632      loginError.clear();
 633      settings.playerPalette = targetAccount.equippedPalette;
 634      return LoginResult::LoggedIn;
 637  int Menu::loginDisplayPalette() const {
 638      return loginPreview.exists ? loginPreview.palette : 0;
 641  std::wstring Menu::loginBadgeText() const {
 642      if (loginPreview.exists) {
 643          return L"已通关 " + std::to_wstring(loginPreview.clearedLevels) + L"/15 关  |  累计 ★" +
 644              std::to_wstring(loginPreview.totalStars) + L"  |  金币 " + std::to_wstring(loginPreview.coins);
 646      if (loginPreview.empty) return L"请输入 1–20 字昵称";
 647      if (loginPreview.corrupted) return L"档案异常 · 该昵称存档无法解析";
 648      return L"新冒险者档案 · 从第一关启程";
```


<a id="c32l651"></a>
### L651–674

文字背景透明。六条带各高 88，从深蓝过渡到浅色，最后覆盖到 y=527。只有第二条起才能访问上一带。每八像素交错覆盖 4×4 色块，编号奇偶让相邻过渡带错开。太阳先画方形，再叠横向与纵向长块切出阶梯边，中心盖浅黄亮面。

```cpp
 651  void Menu::renderLogin() const {
 652      setbkmode(TRANSPARENT);
 653      // 第一步：分段像素蓝天 + 4×4 棋盘像素抖动过渡带 + 左上暖阳。
 654      const COLORREF skyBands[]{
 655          RGB(86, 162, 228), RGB(104, 178, 236), RGB(126, 194, 244),
 656          RGB(150, 210, 248), RGB(176, 225, 252), RGB(198, 236, 252)
 658      constexpr int bandH = 88;
 659      for (int b = 0; b < 6; ++b) {
 660          const int top = b * bandH;
 661          pxBox(0, top, ScreenWidth, bandH, skyBands[b]);
 662          if (b > 0) {
 663              for (int x = 0; x < ScreenWidth; x += 8) {
 664                  pxBox(x + ((b & 1) ? 4 : 0), top, 4, 4, skyBands[b - 1]);
 665                  pxBox(x + ((b & 1) ? 0 : 4), top - 4, 4, 4, skyBands[b]);
 669      // 像素阶梯暖阳。
 670      pxBox(88, 52, 56, 56, RGB(255, 238, 158));
 671      pxBox(80, 60, 72, 40, RGB(255, 238, 158));
 672      pxBox(96, 44, 40, 72, RGB(255, 238, 158));
 673      pxBox(96, 60, 40, 40, RGB(255, 250, 212));
```

|源码行|本行的作用与核对要点|
|---|---|
|L651|登录页绘制只读当前预览和动画时钟。|
|L652|透明文字背景避免遮住像素图。|
|L654|六色数组供从上到下取色。|
|L655|前三带从深蓝逐渐提亮。|
|L656|后三带接近地平线浅蓝。|
|L658|每带88高，共覆盖528像素。|
|L659|按六个有效色号遍历。|
|L660|带号乘固定高度确定顶端。|
|L661|先铺满整带，交错点后画。|
|L662|首带没有上一色，必须跳过。|
|L663|每八像素放一对四像素块。|
|L664|把上一色压到当前带顶，奇偶带错开四。|
|L665|当前色反向伸进上一带，补交错另一半。|
|L670|暖黄方块确定太阳中心区域。|
|L671|横向扩到72宽形成左右阶梯。|
|L672|纵向扩到72高形成上下阶梯。|
|L673|中心40见方提亮，留下暖色边沿。|


### L675–685

四朵远云每秒左移 9 px，每 1120 回卷，间距 280，高度和尺寸由编号奇偶切换。山每秒 4.5 px，以 320 为一组，每组两峰高低和明暗不同。从负一组起画可覆盖左边缘。

```cpp
 675  // 第二步：视差卷动的远云、像素雪山、近山丘陵与低空流云（loginAnimTime 在失焦时冻结）。
 676  const int farCloudShift = static_cast<int>(std::fmod(loginAnimTime * 9.0f, 1120.0f));
 677  for (int i = 0; i < 4; ++i) {
 678      const int cx = 1120 - ((farCloudShift + i * 280) % 1120) - 140;
 679      drawPixelCloud(cx, 62 + (i % 2) * 38, i % 2 == 0 ? 2 : 1);
 681  const int mountainShift = static_cast<int>(std::fmod(loginAnimTime * 4.5f, 320.0f));
 682  for (int base = -320; base < 1280; base += 320) {
 683      drawPixelMountain(base - mountainShift + 110, 290, 234, RGB(86, 134, 178), RGB(114, 164, 206), RGB(236, 247, 255));
 684      drawPixelMountain(base - mountainShift + 250, 326, 198, RGB(74, 120, 166), RGB(102, 150, 194), RGB(226, 240, 252));
```

|源码行|本行的作用与核对要点|
|---|---|
|L676|每秒九像素，1120后回卷远云。|
|L677|四朵均匀排布。|
|L678|彼此间隔280，额外左移140让云自然离屏。|
|L679|交替高度和倍数让相邻云有层次。|
|L681|雪山更慢，每秒4.5像素，每320重复。|
|L682|从屏外多画一组避免左边露空。|
|L683|组内偏110放高峰，传入两坡和雪色。|
|L684|偏250放矮峰，较低较暗与前峰交错。|


### L686–700

近丘每秒移动 11 px，240 px 一组。每组前三个矩形从宽到窄向上垒，后两个在右下另起一座山。最后三朵低云每秒 16 px，在 1160 范围回卷，高度每次相差 44。几层共用登录时钟，失焦时一起停下。

```cpp
 686  const int hillShift = static_cast<int>(std::fmod(loginAnimTime * 11.0f, 240.0f));
 687  for (int base = -240; base < 1200; base += 240) {
 688      const int hx = base - hillShift;
 689      pxBox(hx + 16, 446, 144, 78, RGB(66, 134, 114));
 690      pxBox(hx + 36, 430, 104, 16, RGB(78, 150, 124));
 691      pxBox(hx + 56, 418, 64, 12, RGB(94, 168, 134));
 692      pxBox(hx + 140, 462, 112, 62, RGB(54, 116, 102));
 693      pxBox(hx + 160, 450, 72, 12, RGB(70, 138, 116));
 695  const int nearCloudShift = static_cast<int>(std::fmod(loginAnimTime * 16.0f, 1160.0f));
 696  for (int i = 0; i < 3; ++i) {
 697      const int cx = 1160 - ((nearCloudShift + i * 386) % 1160) - 160;
 698      drawPixelCloud(cx, 156 + i * 44, 1);
```

|源码行|本行的作用与核对要点|
|---|---|
|L686|近丘每秒11像素，比雪山快。|
|L687|按240间隔从画布外铺丘陵。|
|L688|组起点减卷动量，带动整组平移。|
|L689|宽144底块压到地面。|
|L690|两侧缩20向上添一层。|
|L691|再次收窄作平顶。|
|L692|右边深色矮丘与前丘重合。|
|L693|矮丘顶部用浅绿提边。|
|L695|低云每秒16像素，1160后重复。|
|L696|前景仅画三朵。|
|L697|约386错位并在左侧屏外回卷。|
|L698|纵向逐朵下移44，都用原倍数。|


### L701–730

草地从 y=524 开始，先铺连续底，再每 24 像素叠草边细节，隔五格点花。砖层逐行改起点，每块宽 48，主面、顶光、侧暗依次覆盖。最后用行列组合挑部分砖加斑点。

```cpp
 701  // 第三步：底部贯穿画面的像素草地砖块平台（y = 524..640）。
 702  pxBox(0, LoginGroundY, ScreenWidth, 116, RGB(58, 38, 30));
 703  pxBox(0, LoginGroundY, ScreenWidth, 4, RGB(152, 232, 108));
 704  pxBox(0, LoginGroundY + 4, ScreenWidth, 10, RGB(96, 188, 76));
 705  pxBox(0, LoginGroundY + 14, ScreenWidth, 4, RGB(54, 126, 52));
 706  for (int x = 0; x < ScreenWidth; x += 24) {
 707      const int drop = (x / 24) % 2 == 0 ? 8 : 4;
 708      pxBox(x + 4, LoginGroundY + 14, 12, drop, RGB(96, 188, 76));
 709      pxBox(x + 4, LoginGroundY + 14 + drop, 12, 4, RGB(48, 104, 46));
 710      if ((x / 24) % 5 == 1) {
 711          // 草坪点缀像素小野花。
 712          const COLORREF petal = ((x / 24) % 2 == 0) ? RGB(255, 234, 108) : RGB(255, 168, 198);
 713          pxBox(x + 10, LoginGroundY - 4, 4, 4, petal);
 714          pxBox(x + 12, LoginGroundY, 2, 3, RGB(72, 152, 62));
 717  // 交错砖块层（带左上高光与右下阴影）。
 718  for (int row = 0; row < 4; ++row) {
 719      const int by = LoginGroundY + 22 + row * 24;
 720      const int offset = (row % 2) * 24;
 721      for (int bx = -offset; bx < ScreenWidth; bx += 48) {
 722          pxBox(bx + 2, by + 2, 44, 20, RGB(134, 88, 60));
 723          pxBox(bx + 2, by + 2, 44, 3, RGB(168, 118, 82));
 724          pxBox(bx + 2, by + 2, 3, 20, RGB(168, 118, 82));
 725          pxBox(bx + 2, by + 19, 44, 3, RGB(92, 58, 40));
```

|源码行|本行的作用与核对要点|
|---|---|
|L702|深褐底从524覆盖至画布底端。|
|L703|最上四行亮绿勾草沿。|
|L704|下接十行中绿作草面。|
|L705|再压四行暗绿分开泥土。|
|L706|每24像素重复一簇。|
|L707|奇偶簇交替下垂八或四。|
|L708|从左端向右四像素处加宽十二的垂草。|
|L709|紧接草尾加四高暗边。|
|L710|每五簇的第二簇才开花。|
|L712|按簇奇偶切黄粉花色。|
|L713|草面上方四像素放花瓣。|
|L714|在草面补窄茎连接花与地。|
|L718|四排砖覆盖草沿以下部分。|
|L719|从地面下22起，每排下移24。|
|L720|奇数行偏半砖以错开缝隙。|
|L721|从负偏移向右每48铺一砖。|
|L722|砖芯44乘20，四周留缝。|
|L723|顶边三像素加亮。|
|L724|左边同样提亮，形成左上光源。|
|L725|底部三像素加深。|

```cpp
 726  pxBox(bx + 43, by + 2, 3, 20, RGB(92, 58, 40));
 727  if (((bx + row * 17) / 48) % 3 == 0) pxBox(bx + 18, by + 9, 6, 4, RGB(112, 72, 48));
```

|源码行|本行的作用与核对要点|
|---|---|
|L726|右侧深边完成立体效果。|
|L727|按行列组合选择斑点，避免每砖完全相同。|


### L731–743

先读取预览色，在 x=128 画脚影。角色缩放 2.8 倍，先减去 29 倍缩放量，抵消 CharacterRenderer.cpp 的脚底偏移。时间在走而步态相位为零，末两项为假所以保持地面待机。名牌先画深边浅底，再用同一个配色查名并按实际字宽居中。

```cpp
 731  // 第四步：平台左侧放大 2.8 倍的鲸鱼娘（DeepSeek）待机呼吸动画 + 冒热气像素粒子的白饭。
 732  const int activePalette = loginDisplayPalette();
 733  pxBox(86, LoginGroundY - 2, 84, 6, RGB(42, 92, 46));
 734  constexpr float WhaleScale = 2.8f;
 735  drawWhaleGirl(128.0f, static_cast<float>(LoginGroundY) - 29.0f * WhaleScale, WhaleScale, 1,
 736      activePalette, loginAnimTime, 0.0f, false, 0.0f, 0.0f, false, false);
 737  // 角色脚下像素配色铭牌，直观提示当前实时预览的服装色。
 738  pxBox(54, LoginGroundY + 28, 152, 26, RGB(40, 28, 24));
 739  pxBox(56, LoginGroundY + 30, 148, 22, RGB(242, 232, 210));
 740  const std::wstring outfitLabel = std::wstring(L"DeepSeek · ") + paletteDisplayName(activePalette);
 741  settextstyle(15, 0, L"Microsoft YaHei", 0, 0, FW_BOLD, false, false, false);
 742  pxText(130 - textwidth(outfitLabel.c_str()) / 2, LoginGroundY + 33, outfitLabel, 15, RGB(64, 46, 38));
```

|源码行|本行的作用与核对要点|
|---|---|
|L732|先取实时预览色，供人物和铭牌共用。|
|L733|在脚底铺暗绿接触阴影。|
|L734|登录大图采用2.8倍。|
|L735|固定中心128，按缩放后的脚底偏移反算中心高。|
|L736|传登录时钟与零步态，关闭跑跳变形。|
|L738|深色底框给脚下铭牌留边。|
|L739|内缩二盖浅色文字底。|
|L740|拼角色名与实际色名，预览变化时同步。|
|L741|先设粗体15号供测量。|
|L742|用130减半字宽使铭牌文字居中。|


### L744–759

托盘上缘用亮线提边，饭碗按 1.45 倍缩放，用 23 的锚点修正位置。四股蒸汽各差四分之一周期，向上走约 40 px。正弦摆幅 6，再整除二乘二使偏移落在偶数像素。半周期变淡，55% 后去亮顶，65% 后边长从六变四。

```cpp
 744  // 平台竹席托盘与白米饭（复用内嵌图集），上方飘起 4 缕像素热气粒子。
 745  pxBox(204, LoginGroundY - 6, 48, 6, RGB(196, 152, 88));
 746  pxBox(204, LoginGroundY - 6, 48, 2, RGB(232, 194, 124));
 747  constexpr float RiceScale = 1.45f;
 748  drawRiceBowl(228.0f, static_cast<float>(LoginGroundY + 3) - 23.0f * RiceScale, RiceScale);
 749  for (int p = 0; p < 4; ++p) {
 750      const float cycle = std::fmod(loginAnimTime * 0.85f + p * 0.25f, 1.0f);
 751      const int sy = (LoginGroundY - 48) - static_cast<int>(cycle * 40.0f);
 752      const int sway = static_cast<int>(std::round(std::sin(loginAnimTime * 3.4f + p * 1.5f) * 6.0f));
 753      const int sx = 218 + (p % 2) * 12 + (sway / 2) * 2;
 754      const int sz = cycle < 0.65f ? 6 : 4;
 755      const COLORREF steamCol = cycle < 0.5f ? RGB(255, 255, 255) : RGB(228, 242, 252);
 756      pxBox(sx, sy, sz, sz, steamCol);
 757      if (cycle < 0.55f) pxBox(sx + 2, sy - 3, sz - 2, 3, RGB(242, 250, 255));
```

|源码行|本行的作用与核对要点|
|---|---|
|L745|地面上方六像素铺竹席。|
|L746|上沿两行亮色区分托盘和地面。|
|L747|饭碗放大1.45倍独立于人物。|
|L748|中心228，抵消图集纵向锚点对齐托盘。|
|L749|四股热气共用一套动画。|
|L750|每股错四分之一周期循环上升。|
|L751|从地面上方48起再上浮近40。|
|L752|正弦左右摆动六，编号错开相位。|
|L753|交替两个出口，偏移量对齐偶数像素。|
|L754|周期后段从六缩为四表现消散。|
|L755|半周期后由白转淡蓝。|
|L756|按当下位置、大小、色值画粒子。|
|L757|早期再加窄亮顶，超过55%消失。|


### L760–775

先画底座、杆身与高光、金色杆头。五片旗布宽各 8，高度从 26 每片减二。正弦相位每片落后 0.65，先取整再乘二，只会在 −2、0、2 三个垂直位置切换。每片先铺绿底再画顶亮和下暗条。

```cpp
 760  // 第五步：平台右侧随风微摆的绿色像素存档旗帜。
 761  pxBox(886, LoginGroundY - 8, 20, 8, RGB(96, 108, 120));
 762  pxBox(888, LoginGroundY - 8, 16, 2, RGB(154, 168, 182));
 763  pxBox(894, LoginGroundY - 98, 4, 90, RGB(206, 222, 232));
 764  pxBox(894, LoginGroundY - 98, 2, 90, RGB(242, 248, 252));
 765  pxBox(892, LoginGroundY - 104, 8, 6, RGB(246, 198, 72));
 766  for (int slice = 0; slice < 5; ++slice) {
 767      const int wave = static_cast<int>(std::round(std::sin(loginAnimTime * 3.2f - slice * 0.65f))) * 2;
 768      const int fx = 898 + slice * 8;
 769      const int fy = LoginGroundY - 94 + wave;
 770      const int fh = 26 - slice * 2;
 771      pxBox(fx, fy, 8, fh, RGB(78, 218, 142));
 772      pxBox(fx, fy, 8, 4, RGB(152, 252, 196));
 773      pxBox(fx, fy + fh - 4, 8, 4, RGB(44, 146, 96));
```

|源码行|本行的作用与核对要点|
|---|---|
|L761|灰底座托住右侧旗杆。|
|L762|底座上沿两像素高光。|
|L763|四像素宽竖杆连接底座。|
|L764|左半提亮形成立体边。|
|L765|顶端加金色端帽。|
|L766|旗布分五条分别摆动。|
|L767|先四舍五入再乘二，纵偏仅负二、零、二。|
|L768|每片向右八像素保证相连。|
|L769|以杆顶附近为基准叠加波动。|
|L770|每片高度减二，旗尾收窄。|
|L771|填绿色旗布主体。|
|L772|顶边四行用浅绿受光。|
|L773|底边随实际高度补四行深绿。|


### L776–792

dx、dy、dw、dh 是对话框左上与宽高。L779–780 两个错位矩形做右下阴影，782–783 横竖各退六切掉四角。785–787 铜边顶部多一条亮线，789–792 内缩深线再铺浅纸，露出的间距构成边框。

```cpp
 776  // 第六步：双层像素阶梯边框对话框（经典 FC/GBA 冒险者名牌主体）。
 777  const int dx = LoginDialogX, dy = LoginDialogY, dw = LoginDialogW, dh = LoginDialogH;
 778  // 阶梯像素投影。
 779  pxBox(dx + 12, dy + 8, dw - 8, dh, RGB(52, 86, 118));
 780  pxBox(dx + 8, dy + 12, dw, dh - 8, RGB(52, 86, 118));
 781  // 外层深色像素阶梯边框（切角 6px）。
 782  pxBox(dx + 6, dy, dw - 12, dh, RGB(40, 32, 46));
 783  pxBox(dx, dy + 6, dw, dh - 12, RGB(40, 32, 46));
 784  // 中层古铜金装饰框线。
 785  pxBox(dx + 8, dy + 4, dw - 16, dh - 8, RGB(182, 140, 84));
 786  pxBox(dx + 4, dy + 8, dw - 8, dh - 16, RGB(182, 140, 84));
 787  pxBox(dx + 8, dy + 4, dw - 16, 3, RGB(230, 196, 134));
 788  // 内层深色像素线与浅米暖白底色。
 789  pxBox(dx + 12, dy + 8, dw - 24, dh - 16, RGB(66, 50, 60));
 790  pxBox(dx + 8, dy + 12, dw - 16, dh - 24, RGB(66, 50, 60));
 791  pxBox(dx + 14, dy + 12, dw - 28, dh - 24, RGB(248, 241, 224));
 792  pxBox(dx + 12, dy + 14, dw - 24, dh - 28, RGB(248, 241, 224));
```

|源码行|本行的作用与核对要点|
|---|---|
|L777|复制对话框几何常量，后续全用相对偏移。|
|L779|右移十二、下移八画竖向阴影。|
|L780|互换两偏移补横向阴影，形成切角。|
|L782|左右退六保留完整高度。|
|L783|上下退六补两侧，四角保持空缺。|
|L785|内收八和四铺铜色竖框。|
|L786|互换内缩量补横框。|
|L787|铜框顶部三行高光。|
|L789|深色内框进一步收窄。|
|L790|交叉叠放补内框左右边。|
|L791|米白内页盖住深框中心。|
|L792|稍宽稍矮的纸块补出切角。|


### L793–815

上亮下暗各三像素，四颗铆钉按左上、右上、左下、右下排列。标题先设字号字重再测宽，左缘为中心减半宽。先各偏 4、2 画两层投影，双循环在九种位置中排除中心，八个邻位描深边，最后中心画金色。

```cpp
 793  // 羊皮纸内侧立体高光与暗边。
 794  pxBox(dx + 14, dy + 12, dw - 28, 3, RGB(255, 252, 244));
 795  pxBox(dx + 14, dy + dh - 15, dw - 28, 3, RGB(224, 210, 184));
 796  // 四角像素铜铆钉。
 797  drawPixelRivet(dx + 18, dy + 18);
 798  drawPixelRivet(dx + dw - 26, dy + 18);
 799  drawPixelRivet(dx + 18, dy + dh - 26);
 800  drawPixelRivet(dx + dw - 26, dy + dh - 26);
 802  // 第七步：顶部大字标题“极限试炼”（像素立体硬投影）+ 两侧金、粉双色像素四芒星。
 803  const int centerX = dx + dw / 2;
 804  const std::wstring mainTitle = L"极限试炼";
 805  settextstyle(46, 0, L"Microsoft YaHei", 0, 0, FW_HEAVY, false, false, false);
 806  const int titleW = textwidth(mainTitle.c_str());
 807  const int titleX = centerX - titleW / 2;
 808  const int titleY = dy + 26;
 809  // 硬投影层 → 描边层 → 暖金主体层。
 810  pxText(titleX + 4, titleY + 4, mainTitle, 46, RGB(44, 32, 48), FW_HEAVY);
 811  pxText(titleX + 2, titleY + 2, mainTitle, 46, RGB(126, 76, 42), FW_HEAVY);
 812  for (int ox : {-2, 0, 2}) for (int oy : {-2, 0, 2})
 813      if (ox != 0 || oy != 0) pxText(titleX + ox, titleY + oy, mainTitle, 46, RGB(54, 38, 36), FW_HEAVY);
 814  pxText(titleX, titleY, mainTitle, 46, RGB(248, 190, 56), FW_HEAVY);
```

|源码行|本行的作用与核对要点|
|---|---|
|L794|纸面上沿提亮三像素。|
|L795|底边对应三像素压暗。|
|L797|左上铆钉以框内18定位。|
|L798|右上从右端反算留出钉宽。|
|L799|左下从底边反算保持对称。|
|L800|右下同时反算两轴。|
|L803|从框位置求标题与徽章共用中线。|
|L804|固定本页主标题宽字符串。|
|L805|先设46号特粗确保测量匹配实际绘制。|
|L806|量实际字宽避免按字符数估算。|
|L807|中心减半宽得到起笔位置。|
|L808|标题距对话框顶26。|
|L810|右下偏四铺最深远影。|
|L811|偏二铺较浅近影。|
|L812|横纵偏移各取三个值构造九宫格。|
|L813|排除中心，八方向描深色边。|
|L814|在原点覆盖暖金色标题主体。|


### L816–829

秒数乘 2.5 再转整数查最低位，每 0.4 秒翻转一次。靠近标题的两颗大星同相，外侧小星取反，左右金粉互换。副标题先画细线，测量英文和中文合计宽度，在文字两边各多遮 12，再覆盖正文，线不会穿字。

```cpp
 816  const bool starPulse = (static_cast<int>(loginAnimTime * 2.5f) & 1) == 0;
 817  drawPixelFourStar(titleX - 36, titleY + 22, 3, RGB(246, 186, 44), RGB(255, 248, 190), starPulse);
 818  drawPixelFourStar(titleX - 64, titleY + 32, 2, RGB(238, 102, 172), RGB(255, 224, 242), !starPulse);
 819  drawPixelFourStar(titleX + titleW + 36, titleY + 22, 3, RGB(238, 102, 172), RGB(255, 224, 242), starPulse);
 820  drawPixelFourStar(titleX + titleW + 64, titleY + 32, 2, RGB(246, 186, 44), RGB(255, 248, 190), !starPulse);
 822  // 副标题装饰横线。
 823  pxBox(dx + 36, dy + 98, dw - 72, 2, RGB(196, 176, 146));
 824  const std::wstring subHeader = L"ADVENTURER CARD · 冒险者登录名牌";
 825  settextstyle(15, 0, L"Microsoft YaHei", 0, 0, FW_BOLD, false, false, false);
 826  const int subW = textwidth(subHeader.c_str());
 827  pxBox(centerX - subW / 2 - 12, dy + 90, subW + 24, 18, RGB(248, 241, 224));
 828  pxText(centerX - subW / 2, dy + 90, subHeader, 15, RGB(126, 98, 72));
```

|源码行|本行的作用与核对要点|
|---|---|
|L816|时间乘2.5查整数奇偶，每0.4秒翻转。|
|L817|左近大金星跟随脉动。|
|L818|左远小粉星用反相，错开闪动。|
|L819|右近大粉星以标题右端定位。|
|L820|右远小金星反相，与左侧颜色互换。|
|L823|两端留36铺副标题横线。|
|L824|双语副标题供测宽和绘制共用。|
|L825|设15号粗体匹配实际字号。|
|L826|取得中英文混排总宽。|
|L827|纸色遮住文字下的线，两侧各宽十二。|
|L828|在留白中心写副标题。|


### L830–854

输入区用上左暗、下右亮形成凹槽。字体选定后再量昵称，空串宽为零。每秒前 0.58 秒画光标，位置取文本末端和右侧预留量的较小值。实际 L846 未检查字符数是否已满，右侧另显示当前长度。

```cpp
 830  // 第八步：内凹像素牌匾样式昵称输入槽（1–20 字符）+ 定时闪烁方块光标 `_`。
 831  pxText(dx + 36, LoginInputY + 13, L"冒险者代号：", 21, RGB(58, 42, 36));
 832  // 内凹边框：上左深色内阴影，下右浅色高光，内部深色木石牌匾底。
 833  pxBox(LoginInputX - 3, LoginInputY - 3, LoginInputW + 6, LoginInputH + 6, RGB(96, 76, 58));
 834  pxBox(LoginInputX, LoginInputY, LoginInputW, LoginInputH, RGB(46, 40, 54));
 835  pxBox(LoginInputX, LoginInputY, LoginInputW, 4, RGB(26, 22, 32));
 836  pxBox(LoginInputX, LoginInputY, 4, LoginInputH, RGB(26, 22, 32));
 837  pxBox(LoginInputX, LoginInputY + LoginInputH, LoginInputW + 3, 3, RGB(255, 252, 242));
 838  pxBox(LoginInputX + LoginInputW, LoginInputY, 3, LoginInputH + 3, RGB(255, 252, 242));
 840  settextstyle(23, 0, L"Microsoft YaHei", 0, 0, FW_BOLD, false, false, false);
 841  const int textStartX = LoginInputX + 14;
 842  const int textStartY = LoginInputY + 13;
 843  pxText(textStartX, textStartY, loginInput, 23, RGB(255, 246, 218));
 844  const int inputPixels = loginInput.empty() ? 0 : textwidth(loginInput.c_str());
 845  // 方块像素下划线光标 `_`（定时闪烁，且未满 20 字时紧跟输入末尾）。
 846  const bool cursorOn = std::fmod(loginAnimTime, 1.0f) < 0.58f;
 847  if (cursorOn) {
 848      const int cursorX = std::min(LoginInputX + LoginInputW - 58, textStartX + inputPixels + 3);
 849      pxBox(cursorX, LoginInputY + 34, 14, 4, RGB(255, 206, 74));
 851  const std::wstring countTag = std::to_wstring(loginInput.size()) + L"/20";
 852  settextstyle(14, 0, L"Microsoft YaHei", 0, 0, FW_NORMAL, false, false, false);
 853  pxText(LoginInputX + LoginInputW - textwidth(countTag.c_str()) - 10, LoginInputY + 18, countTag, 14, RGB(154, 142, 128), FW_NORMAL);
```


### L855–872

徽章宽度取框宽减 72，两边各留 36。背景、边、字都先看是否存在有效档，其次看损坏，最后才走普通提示。外框内缩两像素盖底，左右各放 6×10 标记。读取 loginBadgeText 后用与绘制相同的 18 号字量宽，整行居中。

```cpp
 855  // 第九步：实时本地存档预览像素徽章栏（只读检索结果或新档/空昵称提示）+ 错误红字一体化反馈。
 856  const int badgeX = dx + 36, badgeY = 278, badgeW = dw - 72, badgeH = 44;
 857  const COLORREF badgeBg = loginPreview.exists ? RGB(228, 243, 216)
 858      : (loginPreview.corrupted ? RGB(250, 224, 222) : RGB(238, 230, 210));
 859  const COLORREF badgeBorder = loginPreview.exists ? RGB(78, 148, 86)
 860      : (loginPreview.corrupted ? RGB(186, 68, 68) : RGB(178, 158, 126));
 861  const COLORREF badgeFg = loginPreview.exists ? RGB(36, 92, 48)
 862      : (loginPreview.corrupted ? RGB(168, 38, 42) : RGB(104, 82, 58));
 863  pxBox(badgeX, badgeY, badgeW, badgeH, badgeBorder);
 864  pxBox(badgeX + 2, badgeY + 2, badgeW - 4, badgeH - 4, badgeBg);
 865  // 左右两侧像素小徽标点缀。
 866  pxBox(badgeX + 10, badgeY + 17, 6, 10, badgeBorder);
 867  pxBox(badgeX + badgeW - 16, badgeY + 17, 6, 10, badgeBorder);
 869  const std::wstring badgeLine = loginBadgeText();
 870  settextstyle(18, 0, L"Microsoft YaHei", 0, 0, FW_BOLD, false, false, false);
 871  pxText(centerX - textwidth(badgeLine.c_str()) / 2, badgeY + 12, badgeLine, 18, badgeFg);
```

|源码行|本行的作用与核对要点|
|---|---|
|L856|徽章距框左右36，高44，与输入区分离。|
|L857|命中已有档用浅绿底。|
|L858|未命中再分损坏浅红与常规米色。|
|L859|有效档外框用深绿。|
|L860|损坏红框，普通提示用棕框。|
|L861|有效档文字用暗绿确保对比。|
|L862|异常红字，普通提示棕字。|
|L863|先填外框色作为整体基底。|
|L864|四边内缩二铺状态底色。|
|L866|左侧用框色画六乘十小标。|
|L867|从右缘扣去边距与标宽镜像定位。|
|L869|取只读状态对应的徽章文案。|
|L870|先选18号粗体后测宽。|
|L871|依徽章文字实际宽度居中，颜色与状态同步。|


### L873–885

非空错误优先，用红框、浅底和 16 号字。没有错误时使用 15 号字，按预览是否已有档区分读取进度与同名规则。绘制只读取登录状态，没有在此创建文件。

```cpp
 873  if (!loginError.empty()) {
 874      pxBox(badgeX, 330, badgeW, 32, RGB(178, 46, 52));
 875      pxBox(badgeX + 2, 332, badgeW - 4, 28, RGB(253, 232, 232));
 876      settextstyle(16, 0, L"Microsoft YaHei", 0, 0, FW_BOLD, false, false, false);
 877      pxText(centerX - textwidth(loginError.c_str()) / 2, 337, loginError, 16, RGB(184, 32, 38));
 878  } else {
 879      const std::wstring subTip = loginPreview.exists
 880          ? L"已识别本地档案 · 按 Enter 读取进度并同步角色配色"
 881          : L"同名读取同一本地档案 · 预览阶段不会创建或修改文件";
 882      settextstyle(15, 0, L"Microsoft YaHei", 0, 0, FW_NORMAL, false, false, false);
 883      pxText(centerX - textwidth(subTip.c_str()) / 2, 338, subTip, 15, RGB(132, 108, 82), FW_NORMAL);
```

|源码行|本行的作用与核对要点|
|---|---|
|L873|有错误时占用常规提示区域。|
|L874|红色底框突出登录失败。|
|L875|内缩二铺淡红底提高可读性。|
|L876|选16号粗体突出错误。|
|L877|按实际错误长度居中输出。|
|L878|无错误才显示操作提示。|
|L879|根据是否已识别存档选择下一句。|
|L880|已有档提示回车读进度与外观。|
|L881|其他情况解释同名规则与预览只读。|
|L882|切常规15号降低提示视觉权重。|
|L883|按提示文字宽度居中，沿用弱色。|


### L886–901

两个标签和左坐标以相同下标配对。鼠标在按钮上时优先于键盘焦点，按住的按钮下沉两像素。绘制高度减三，开始用绿、退出用棕，两个都传可用。最后按 14 号常规字测量底部提示并居中，它只说明快捷键，不处理按键。

```cpp
 886  // 登录与主菜单共用木牌按钮，保留按下时轻微下沉的反馈。
 887  const wchar_t* btnLabels[]{L"开始试炼 (Enter)", L"退出游戏 (Esc)"};
 888  const int btnXs[]{LoginStartBtnX, LoginExitBtnX};
 889  for (int i = 0; i < 2; ++i) {
 890      const bool highlighted = (loginHoverButton >= 0 ? loginHoverButton : loginFocusButton) == i;
 891      int offset = loginPressedButton == i ? 2 : 0;
 892      DrawRetroButton(btnXs[i], LoginBtnY + offset, LoginBtnW, LoginBtnH - 3, btnLabels[i],
 893                      highlighted, true, i == 0 ? RGB(43, 101, 80) : RGB(124, 68, 57));
 896  const std::wstring footerHint = L"键入代号实时预览存档  ·  ←/→ 切换按钮  ·  Enter 确认 / Esc 退出  ·  F11 全屏";
 897  settextstyle(14, 0, L"Microsoft YaHei", 0, 0, FW_NORMAL, false, false, false);
 898  pxText(centerX - textwidth(footerHint.c_str()) / 2, dy + dh - 34, footerHint, 14, RGB(126, 102, 78), FW_NORMAL);
```

|源码行|本行的作用与核对要点|
|---|---|
|L887|按开始、退出顺序绑定按钮文字和快捷键。|
|L888|同样顺序存横坐标，与输入检测共用。|
|L889|两项共用绘制流程。|
|L890|鼠标悬停有效时优先，否则沿用键盘焦点。|
|L891|只让按住的一项下沉二像素。|
|L892|把偏移加到纵坐标，高度减三留出反馈空间。|
|L893|两键均可用，首项绿次项棕，焦点另传。|
|L896|汇总昵称预览、切换、确认、退出和全屏操作。|
|L897|用14号常规字给页脚测量。|
|L898|框底上方34处水平居中，不改变键盘处理。|


<a id="f33"></a>
## 33　src/Account.h · 账户字段、升级与持久化接口

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/Account.h) · [回到路线](#route)


### L1–19

文件系统路径、定长数组、宽文本和目录向量服务于本机存档。LoginPreview 四个标志区分空、合法、可读取和损坏，随后四项是登录卡片摘要。预览返回副本，未登录也可显示历史记录。

```cpp
   1  // 玩家内存档案接口：实现统一放在 PlayerSystem.cpp。
   2  #pragma once
   3  #include <filesystem>
   4  #include <array>
   5  #include <string>
   6  #include <vector>
   7  namespace game {
   8  // 登录界面只读存档预览：按当前输入昵称检索本地档案，返回通关进度、累计星数、金币与装备配色，绝不创建目录或写文件。
   9  struct LoginPreview {
  10      bool empty = true;       // 去除首尾空格后是否为空
  11      bool validName = false;  // 是否为 1–20 个可见字符的合法昵称
  12      bool exists = false;     // 是否命中已有合法存档
  13      bool corrupted = false;  // 是否存在同名文件但内容损坏
  14      int clearedLevels = 0;   // 已通关关卡数（0..15）
  15      int totalStars = 0;      // 十五关累计最高星数（0..45）
  16      int coins = 0;           // 账户金币数
  17      int palette = 0;         // 当前装备配色（0 深海蓝 / 1 海盐青 / 2 暮光紫 / 6 暖阳金 / 7 玫瑰红）
```


### L20–30

coins 是可支配余额，owned 是低两位购买掩码，unlocked 初值一表示可玩首关。配色单独存，所以拥有和穿着能不同。riceMask 每位一关，未分配点加两种已投点应等于已置位数。

```cpp
  20  class Account {
  21  public:
  22      int coins = 0, owned = 0, unlocked = 1;
  23      // 当前装备的鲸鱼娘配色（0 深海蓝 / 1 海盐青 / 2 暮光紫 / 6 暖阳金 / 7 玫瑰红），随版本 6 尾部字段持久化并向后兼容旧档。
  24      int equippedPalette = 0;
  25      // 养成进度：每关白饭只记一次，属性点可在移速与弹跳之间分配。
  26      // speedUpgrades/jumpUpgrades 保存已投入的点数；实际属性由 10 + 0.618 * 点数计算。
  27      int riceMask = 0;
  28      int attributePoints = 0;
  29      int speedUpgrades = 0;
  30      int jumpUpgrades = 0;
```


### L31–45

两种库存独立。药水价格十二且最多两瓶，购买和使用都返回能否提交。星与分各十五槽，零初始化。nickname 与 ready 表示当前身份；完整文件路径和所在目录分存，备用位置与写入失败是两种提示。

```cpp
  31  // 手榴弹是商店消耗品：购买数量跨死亡、跨关卡保存在账户里，每次投掷消耗 1 枚。
  32  int grenades = 0;
  33  static constexpr int PotionPrice = 12, PotionLimit = 2;
  34  int potions = 0;
  35  bool buyPotion();
  36  bool usePotion();
  37  std::array<int, 15> bestStars{}, bestScores{};
  38  std::wstring nickname;
  39  bool ready = false;
  40  std::filesystem::path path;
  41  // 实际选中的存档目录；与默认目录不同说明自动改用了备用可写位置。
  42  std::filesystem::path directory;
  43  bool fallbackDirectory = false;
  44  // 最近一次落盘是否失败；界面据此提示，避免通关进度被静默丢弃。
  45  bool lastSaveFailed = false;
```


### L46–52

登录会创建或迁移文件，静态 preview 只读取。传 root 可隔离测试，目录向量可模拟回退。头文件关于第一份存在的描述与实现有差别，读取按最新时间，写入按首个可写位置。

```cpp
  46  // 同昵称打开同一份本地档案；root 为空时自动挑选第一个可写目录。
  47  bool login(const std::wstring& name, std::filesystem::path root = {});
  48  // 按候选目录顺序登录：读取第一份存在的存档，写入第一个可写目录；测试与回退共用这一入口。
  49  bool loginInDirectories(const std::wstring& name, const std::vector<std::filesystem::path>& directories);
  50  // 只读预览本地档案：遵循与登录一致的候选目录与最新时间戳规则，但严禁创建目录、探测文件或写入磁盘。
  51  static LoginPreview preview(const std::wstring& name, std::filesystem::path root = {});
  52  static LoginPreview previewInDirectories(const std::wstring& name, const std::vector<std::filesystem::path>& directories);
```


### L53–73

save 接受拟提交余额与所有权，earn、buy 和 equip 分别管收入、购置、穿戴。awardRice 用零基章节去重，spendAttribute 用 0 和 1 选能力，resetUpgrades 归还两者。消耗品购买与使用分离。回退只改解锁上限，complete 更新各自最高值。inline account 让多个翻译单元共享同一实例。

```cpp
  53      bool save(int balance, int items);
  54      bool earn(int amount);
  55      bool buy(int item);
  56      // 切换并持久化当前装备的鲸鱼娘配色；未拥有的商店配色会被拒绝。
  57      bool equipPalette(int palette);
  58      // 白饭奖励按关卡编号去重；chapter 使用 0 基下标。
  59      bool awardRice(int chapter);
  60      // 消耗 1 点属性：0 移速、1 弹跳；失败时不改变内存与存档。
  61      bool spendAttribute(int kind);
  62      // 死亡退款：把已投入的移速/弹跳点数全部退回 attributePoints，属性回到基础 10。
  63      bool resetUpgrades();
  64      // 商店手榴弹：每枚 20 金币，购买数量没有上限并随账户持久化。
  65      bool buyGrenade();
  66      // 投掷时消耗一枚；保存失败会完整回滚，避免“用了却还在”的漏洞。
  67      bool useGrenade();
  68      // 只回退解锁上限，历史最佳纪录、成长与背包继续保留。
  69      bool returnToChapterEleven();
  70      bool complete(int chapter, int stars, int score);
  72  inline Account account;
```


<a id="f34"></a>
## 34　src/PlayerSystem.cpp · 昵称、选档、校验、写盘与购买

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/PlayerSystem.cpp) · [回到目录](#contents) · [回到路线](#route)

[写入与替换](#c34l213)


### L1–37

账户实现使用 Windows 路径、流与文件时间，关卡槽数为十五。环境变量接口取得动态缓冲，非空才复制到路径，随后释放原缓冲。取得可执行文件路径时，零长度或填满缓冲都拒绝，成功只取父目录。

```cpp
   1  // 模块说明：账户与存档。一个昵称对应一个文本存档（文件名是昵称的 UTF-16 十六进制）。
   2  // 关键流程：loginInDirectories() 探测可写目录 → 读最新一份旧档 → 迁移写回 → complete() 记录通关。
   3  // 存档目录候选顺序：%LOCALAPPDATA% → 程序目录 saves → 当前目录 saves → 临时目录。
   4  // 写盘使用临时文件 + MoveFileExW 原子替换；失败会置 lastSaveFailed，由 Game.cpp 的 HUD 红字提示。
   5  // 玩家系统：昵称映射到独立文件，内存保留当前玩家，原子落盘保存进度和账户。
   6  // 存档目录在登录时按候选顺序探测可写位置：默认在 %LOCALAPPDATA%，受限进程（例如被沙箱或代理启动）
   7  // 会自动改用程序目录、当前目录或临时目录，避免通关后写入失败却没有任何界面提示。
   8  #include "Account.h"
   9  #include <windows.h>
  10  #include <fstream>
  11  #include <cstdlib>
  12  #include <algorithm>
  13  #include <climits>
  14  #include <vector>
  15  namespace game {
  16  namespace {
  17  // 每份档案最多记录 15 关的最高星级和最高分，与关卡总数保持一致。
  18  constexpr int SlotCount = 15;
  20  // 读取环境变量；未设置或为空时返回空路径，由调用方决定是否跳过该候选目录。
  21  std::filesystem::path environmentPath(const wchar_t* name) {
  22      wchar_t* value = nullptr; std::size_t length = 0;
  23      _wdupenv_s(&value, &length, name);
  24      std::filesystem::path result;
```

```cpp
  25      if (value && *value) result = value;
  26      std::free(value);
  27      return result;
  30  // 程序所在目录：默认目录不可写时，优先在安装位置旁边建立 saves/players。
  31  std::filesystem::path executableDirectory() {
  32      wchar_t buffer[MAX_PATH]{};
  33      const DWORD length = GetModuleFileNameW(nullptr, buffer, MAX_PATH);
  34      if (length == 0 || length >= MAX_PATH) return {};
  35      return std::filesystem::path(buffer).parent_path();
```


### L38–53

空路径不可用，创建目录失败也拒绝。写探测文件后查流，失败先尝试删除再退出。成功路径同样尝试删除，但 L51 没有再检查删除错误，所以原注“任何一步”比实现更严格。

```cpp
  38  // 探测目录是否真的可写：建立目录、写入探测文件再删除；任何一步失败都视为不可写。
  39  bool writableDirectory(const std::filesystem::path& directory) {
  40      if (directory.empty()) return false;
  41      std::error_code error;
  42      std::filesystem::create_directories(directory, error);
  43      if (error) return false;
  44      const auto probe = directory / L".save-probe";
  46          std::ofstream file(probe, std::ios::trunc);
  47          file << '1'; file.flush();
  48          if (!file) { std::filesystem::remove(probe, error); return false; }
  50      std::filesystem::remove(probe, error);
  51      return true;
```


### L54–70

push 依次排空、按路径值去重。候选顺序为本地用户、程序旁、工作目录、临时目录。工作目录查询报错直接跳过。注意空根路径先拼子目录可能得到相对路径，push 只会拒绝最终仍为空的值。

```cpp
  54  // 候选存档目录顺序：系统用户目录 → 程序目录 → 当前目录 → 临时目录；重复路径只保留一次。
  55  std::vector<std::filesystem::path> candidateDirectories() {
  56      std::vector<std::filesystem::path> candidates;
  57      // 只追加非空且尚未出现过的路径，避免同一位置被探测两次。
  58      const auto push = [&candidates](const std::filesystem::path& value) {
  59          if (value.empty()) return;
  60          if (std::find(candidates.begin(), candidates.end(), value) == candidates.end()) candidates.push_back(value);
  62      push(environmentPath(L"LOCALAPPDATA") / L"IWannaGame" / L"players");
  63      push(executableDirectory() / L"saves" / L"players");
  64      std::error_code error;
  65      const auto working = std::filesystem::current_path(error);
  66      if (!error) push(working / L"saves" / L"players");
  67      push(environmentPath(L"TEMP") / L"IWannaGame" / L"players");
  68      return candidates;
```


### L71–91

去首尾普通空格，纯空或超过二十个宽字符拒绝。每个字符从高到低取四组四位，映射为十六进制，斜线等不能再充当路径分隔符。配色 0–2 直接合法，6、7 要求所有权低位或次低位，敌人编号拒绝。

```cpp
  71  // 昵称转文件名：去掉首尾空格，最多 20 字，用 UTF-16 十六进制编码，任何昵称都不能形成路径。
  72  bool encodeNickname(const std::wstring& name, std::wstring& clean, std::wstring& key) {
  73      const auto first = name.find_first_not_of(L" ");
  74      if (first == std::wstring::npos) return false;
  75      clean = name.substr(first, name.find_last_not_of(L" ") - first + 1);
  76      if (clean.size() > 20) return false;
  77      key.clear();
  78      for (wchar_t c : clean) {
  79          if (c < 32) return false;
  80          for (int shift : {12, 8, 4, 0}) key += L"0123456789abcdef"[(c >> shift) & 15];
  82      return true;
  84  // 校验配色编号是否属于合法且已解锁的鲸鱼娘配色（0 深海蓝、1 海盐青、2 暮光紫、6 暖阳金、7 玫瑰红）。
  85  bool validEquippedPalette(int palette, int ownedMask) {
  86      if (palette == 0 || palette == 1 || palette == 2) return true;
  87      if (palette == 6) return (ownedMask & 1) != 0;
  88      if (palette == 7) return (ownedMask & 2) != 0;
  89      return false;
```


### L92–107

初始文件名为空、时间最小。对每个非空目录拼编码文件名，文件不存在或取时间失败就略过。仅严格较新时替换，因此时间相同保留先出现的目录。此阶段不写探测文件。

```cpp
  92  // 只读检索：在候选目录链中查找该编码键对应的最后一次写入存档路径，不创建任何目录或临时探测文件。
  93  std::filesystem::path findNewestProfileFile(const std::wstring& key, const std::vector<std::filesystem::path>& directories) {
  94      std::filesystem::path newestFile;
  95      std::filesystem::file_time_type newestTime = std::filesystem::file_time_type::min();
  96      for (const auto& folder : directories) {
  97          if (folder.empty()) continue;
  98          const auto file = folder / (key + L".txt");
  99          std::error_code error;
 100          if (!std::filesystem::exists(file, error) || error) continue;
 101          const auto stamp = std::filesystem::last_write_time(file, error);
 102          if (error) continue;
 103          if (newestFile.empty() || stamp > newestTime) { newestFile = file; newestTime = stamp; }
 105      return newestFile;
```


### L108–118

先向临时账户读版本、余额、购买位图和解锁上限。任一提取失败即拒绝，版本只认 2–6，货币非负、位图 0–3，旧版 2 限五关，其他限十五。版本四起才读领取位图、未用点和两项投入，早期版本用默认零。

```cpp
 108  // 只读解析：将磁盘存档解析并校验至 candidate，兼容版本 2～6 及可选尾部装备配色字段。
 109  bool parseProfileFile(const std::filesystem::path& file, Account& candidate) {
 110      std::ifstream input(file);
 111      int version = 0;
 112      if (!(input >> version >> candidate.coins >> candidate.owned >> candidate.unlocked) ||
 113          (version < 2 || version > 6) || candidate.coins < 0 || candidate.owned < 0 || candidate.owned > 3 ||
 114          candidate.unlocked < 1 || candidate.unlocked > (version == 2 ? 5 : SlotCount)) return false;
 115      // 版本 4 在原有账户字段之后追加养成数据；旧版本按全零养成进度兼容读取。
 116      if (version >= 4) {
 117          if (!(input >> candidate.riceMask >> candidate.attributePoints >>
 118              candidate.speedUpgrades >> candidate.jumpUpgrades)) return false;
```


### L119–127

用一左移槽数再减一生成合法低位集合，所有点数须非负。逐位右移后与一取出领取位，累加得实际领取数。核对未用加已用恰好等于领取，避免缺失或凭空多出的点数。

```cpp
 119  const int maxMask = (1 << SlotCount) - 1;
 120  if (candidate.riceMask < 0 || candidate.riceMask > maxMask ||
 121      candidate.attributePoints < 0 || candidate.speedUpgrades < 0 || candidate.jumpUpgrades < 0)
 122      return false;
 123  int earned = 0;
 124  for (int bit = 0; bit < SlotCount; ++bit) earned += (candidate.riceMask >> bit) & 1;
 125  // 当前版本只有白饭一种点数来源，因此已分配点数 + 剩余点数必须等于已领取白饭数。
 126  if (candidate.attributePoints + candidate.speedUpgrades + candidate.jumpUpgrades != earned) return false;
```


### L128–145

版本五才读手榴弹，六才读药水且查上限；字段顺序若错会把星级当库存。随后每关交替读星与分，星 0–3、分非负。没有尾部配色时先试高位购买、再低位、否则默认；能读出尾值时必须合法且已拥有。

```cpp
 128  // 版本 5 在养成字段后追加商店手榴弹数量；版本 4 存档没有该字段，按 0 枚兼容。
 129  if (version >= 5 && (!(input >> candidate.grenades) || candidate.grenades < 0)) return false;
 130  // 版本 6 保存昵称库存；旧档保留默认的零瓶。
 131  if (version >= 6 && (!(input >> candidate.potions) || candidate.potions < 0 || candidate.potions > Account::PotionLimit)) return false;
 132  for (int i = 0; i < (version == 2 ? 5 : SlotCount); ++i)
 133      if (!(input >> candidate.bestStars[i] >> candidate.bestScores[i]) ||
 134          candidate.bestStars[i] < 0 || candidate.bestStars[i] > 3 || candidate.bestScores[i] < 0) return false;
 135  // 未显式保存装备配色的旧档按已购最高档商店配色回推，存在尾部配色字段时以实际装备值为准。
 136  candidate.equippedPalette = (candidate.owned & 2) ? 7 : ((candidate.owned & 1) ? 6 : 0);
 137  int savedPalette = -1;
 138  if (input >> savedPalette) {
 139      if (!validEquippedPalette(savedPalette, candidate.owned)) return false;
 140      candidate.equippedPalette = savedPalette;
 142  return true;
```


### L146–166

显式路径变单元素目录链。预览先记录空白状态，编码成功才认为名称有效。没找到文件是合法新用户。找到后用独立候选解析，失败仅标损坏，不覆盖原档或当前登录者。

```cpp
 146  LoginPreview Account::preview(const std::wstring& name, std::filesystem::path root) {
 147      if (!root.empty()) return previewInDirectories(name, {root});
 148      return previewInDirectories(name, candidateDirectories());
 151  LoginPreview Account::previewInDirectories(const std::wstring& name, const std::vector<std::filesystem::path>& directories) {
 152      LoginPreview result;
 153      const auto first = name.find_first_not_of(L" ");
 154      result.empty = (first == std::wstring::npos);
 155      std::wstring clean, key;
 156      if (!encodeNickname(name, clean, key)) return result;
 157      result.validName = true;
 158      const auto newestFile = findNewestProfileFile(key, directories);
 159      if (newestFile.empty()) return result;
 161      Account candidate;
 162      candidate.nickname = clean;
 163      if (!parseProfileFile(newestFile, candidate)) {
 164          result.corrupted = true;
 165          return result;
```


### L167–178

解锁到 N 通常推断通了 N−1 关，第十五关没有下一关，另查末槽星或分是否为正。因此末关零星零分仅凭这条规则不能确认。逐槽求星总和，再复制余额和当前配色给菜单。

```cpp
 167  result.exists = true;
 168  // unlocked 表示当前开放到的最大关号（1..15）：前 14 关通关即推高 unlocked，第 15 关通过最高星或最高分判断是否已通关。
 169  const bool finalCleared = candidate.unlocked >= SlotCount && (candidate.bestStars[SlotCount - 1] > 0 || candidate.bestScores[SlotCount - 1] > 0);
 170  result.clearedLevels = std::clamp(candidate.unlocked - 1, 0, SlotCount - 1) + (finalCleared ? 1 : 0);
 171  int stars = 0;
 172  for (int s : candidate.bestStars) stars += s;
 173  result.totalStars = stars;
 174  result.coins = candidate.coins;
 175  result.palette = candidate.equippedPalette;
 176  return result;
```


### L179–200

常规登录使用默认链，显式路径限制范围。编码失败、链为空、最新同名档损坏都会停止。先读最新数据再从头选择首个可写位置，源目录与目标可以不同，没有可写项就拒绝。

```cpp
 179  bool Account::login(const std::wstring& name, std::filesystem::path root) {
 180      // 显式传入目录时只使用该目录（测试与调试）；正常启动使用完整候选链。
 181      if (!root.empty()) return loginInDirectories(name, {root});
 182      return loginInDirectories(name, candidateDirectories());
 185  bool Account::loginInDirectories(const std::wstring& name, const std::vector<std::filesystem::path>& directories) {
 186      std::wstring clean, key;
 187      if (!encodeNickname(name, clean, key)) return false;
 188      if (directories.empty()) return false;
 189      // 第一步：在候选目录里挑出最后写入的一份存档来读取。同一台机器上普通启动和沙箱启动
 190      // 可能把进度写到不同目录，取最新一份才不会让新解锁被旧档案覆盖回去。
 191      Account candidate;
 192      candidate.nickname = clean;
 193      const auto newestFile = findNewestProfileFile(key, directories);
 194      if (!newestFile.empty() && !parseProfileFile(newestFile, candidate)) return false;
 195      // 第二步：选择第一个可写目录作为写入位置；全部不可写时登录失败，由主循环弹窗提示玩家。
 196      std::filesystem::path chosen;
 197      for (const auto& folder : directories) {
 198          if (writableDirectory(folder)) { chosen = folder; break; }
 200      if (chosen.empty()) return false;
```


### L201–210

先把选中目录、完整文件名和备用标志写进候选，置 ready 才可 save。先提交候选再整体赋给当前对象，失败不会切换身份。L205 说版本五，实际 L221 写六。

```cpp
 201  candidate.directory = chosen;
 202  candidate.path = chosen / (key + L".txt");
 203  candidate.fallbackDirectory = directories.size() > 1 && chosen != directories.front();
 204  candidate.ready = true;
 205  // 第三步：新档立即建立文件；旧档写入选中目录即完成迁移，并把旧版本统一升级为版本 5。
 206  if (!candidate.save(candidate.coins, candidate.owned)) return false;
 207  *this = candidate;
 208  return true;
```


### L211–212

save 的两个参数是准备提交的新余额与物品位图，其他字段取当前对象。按下列顺序对照 L109 的读取逻辑。

```cpp
 211  bool Account::save(int balance, int items) {
 212      // 完整档案写入临时文件后替换，失败不修改余额，并记录失败供界面提示。
```


<a id="c34l213"></a>
### L213–237

- **L213**　`if (!ready || balance < 0 || items < 0 || items > 3) return false;`　未登录、负余额或所有权掩码超出两位都拒绝。
- **L214**　`std::error_code error;`　保存文件系统错误，交给下一条分支判断。
- **L215**　`std::filesystem::create_directories(path.parent_path(), error);`　先保证目标父目录存在，无需重复创建已有目录。
- **L216**　`if (error) { lastSaveFailed = true; return false; }`　失败置界面提示标志，余额仍是原值。
- **L217**　`auto temporary = path; temporary += L".tmp";`　在同目录派生临时路径，正式档案此时未动。
- **L219**　`std::ofstream file(temporary, std::ios::trunc);`　截断旧临时文件，局部流在 L230 右花括号处关闭。

> L220　 版本 6：在手榴弹库存后追加药水数量，保持旧版本可向上迁移。

- **L221**　`file << 6 << ' ' << balance << ' ' << items << ' ' << unlocked << ' '`　先写版本、余额、所有权和解锁数，读取端必须同序。
- **L222**　`<< riceMask << ' ' << attributePoints << ' ' << speedUpgrades << ' ' << jumpUpgrades`　接着写领取位图、剩余点数及两项成长。
- **L223**　`<< ' ' << grenades << ' ' << potions;`　依次写两种库存，旧版读取需分版本。
- **L224**　`for (int i = 0; i < SlotCount; ++i) file << ' ' << bestStars[i] << ' ' << bestScores[i];`　每个槽连续写星数和分数，不能把全部星数集中到前面。

> L225　 在十五关星级/最高分之后追加当前装备配色，既保持版本 6 前序字段位置不变，又支持登录页实时还原外观。

- **L226**　`const int safePalette = validEquippedPalette(equippedPalette, items) ? equippedPalette : 0;`　以即将保存的所有权校验外观，无效时回退编号零。
- **L227**　`file << ' ' << safePalette;`　在既有记录尾部追加配色。
- **L228**　`file.flush();`　把流缓冲送到底层，以便检查写错误。
- **L229**　`if (!file) { lastSaveFailed = true; return false; }`　流失败就保留正式档，不尝试替换。
- **L231**　`if (!MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {`　同目录替换正式文件并请求写透，失败走下一行。
- **L232**　`lastSaveFailed = true; return false;`　记录持久化失败并向调用者返回 false。
- **L234**　`coins = balance; owned = items; equippedPalette = validEquippedPalette(equippedPalette, items) ? equippedPalette : 0;`　替换成功才同步内存余额、物品和校验后的外观。
- **L235**　`lastSaveFailed = false; return true;`　清除旧错误提示并报告成功。

### L238–253

收入必须为正且不超过 INT_MAX 减当前余额才执行相加。购买只接受已就绪且编号 0、1。已买直接换装，首次按 30 或 50 验余额。先暂存原配色，再用扣后余额和按位或的新所有权提交，失败恢复配色。

```cpp
 238  bool Account::earn(int amount) { return amount > 0 && amount <= INT_MAX - coins && save(coins + amount, owned); }
 240  bool Account::buy(int item) {
 241      // 已拥有物品只切换为当前装备配色，不重复支付；新购成功后自动装备并落盘。
 242      if (item < 0 || item > 1 || !ready) return false;
 243      const int targetPalette = 6 + item;
 244      if (owned & (1 << item)) return equipPalette(targetPalette);
 245      const int price = item == 0 ? 30 : 50;
 246      if (coins < price) return false;
 247      const int previousPalette = equippedPalette;
 248      equippedPalette = targetPalette;
 249      if (save(coins - price, owned | (1 << item))) return true;
 250      equippedPalette = previousPalette;
 251      return false;
```


### L254–276

装备前验权限，重复穿同一款返回成功而不写文件。换装备份旧值，失败还原。领取白饭先验关号再移位，已有该位拒绝，否则置位加一点，保存失败同时恢复位图和点数。

```cpp
 254  bool Account::equipPalette(int palette) {
 255      if (!ready || !validEquippedPalette(palette, owned)) return false;
 256      if (equippedPalette == palette) return true;
 257      const int previousPalette = equippedPalette;
 258      equippedPalette = palette;
 259      if (save(coins, owned)) return true;
 260      equippedPalette = previousPalette;
 261      return false;
 264  bool Account::awardRice(int chapter) {
 265      // 同一关的白饭只兑换一次；重复进入不会刷点。
 266      if (!ready || chapter < 0 || chapter >= SlotCount) return false;
 267      const int bit = 1 << chapter;
 268      if (riceMask & bit) return false;
 269      const Account previous = *this;
 270      riceMask |= bit;
 271      ++attributePoints;
 272      if (save(coins, owned)) return true;
 273      *this = previous;
 274      return false;
```


### L277–300

只接受类型 0、1 且有余点。备份后扣一、对应项加一，失败还原。死亡退款要求有投入，把两项之和移回余额，清零两项，合计不变；写入失败恢复原分配。

```cpp
 277  bool Account::spendAttribute(int kind) {
 278      // 0 = 移速，1 = 弹跳；先改内存再原子落盘，失败完整回滚。
 279      if (!ready || kind < 0 || kind > 1 || attributePoints <= 0) return false;
 280      const Account previous = *this;
 281      --attributePoints;
 282      if (kind == 0) ++speedUpgrades; else ++jumpUpgrades;
 283      if (save(coins, owned)) return true;
 284      *this = previous;
 285      return false;
 288  bool Account::resetUpgrades() {
 289      // 死亡后归还本局投入的全部养成点：已分配点数回到剩余点，属性重新从 10 开始。
 290      // 只改内存并在落盘成功后生效；没有可退点数时返回 false，避免产生无意义写盘。
 291      if (!ready || speedUpgrades + jumpUpgrades <= 0) return false;
 292      const Account previous = *this;
 293      attributePoints += speedUpgrades + jumpUpgrades;
 294      speedUpgrades = 0;
 295      jumpUpgrades = 0;
 296      if (save(coins, owned)) return true;
 297      *this = previous;
 298      return false;
```


### L301–320

药水购买同时受就绪、价格和容量限制，暂扣钱并增库存，写失败两项都退。使用只需库存为正，扣一后保存，失败补回。World.cpp L270 以这个返回值决定是否发盾。

```cpp
 301  bool Account::buyPotion() {
 302      // 使用原有账户存盘事务；写入失败时还原余额与库存。
 303      if (!ready || coins < PotionPrice || potions >= PotionLimit) return false;
 304      const Account previous = *this;
 305      coins -= PotionPrice;
 306      ++potions;
 307      if (save(coins, owned)) return true;
 308      *this = previous;
 309      return false;
 312  bool Account::usePotion() {
 313      // 成功保存后才允许世界激活效果。
 314      if (!ready || potions <= 0) return false;
 315      --potions;
 316      if (save(coins, owned)) return true;
 317      ++potions;
 318      return false;
```


### L321–342

另一消耗品单价二十，代码没有药水式容量判断。购买备份余额与库存，使用只需备份库存。每次提交失败都撤销对应的内存改动，Game.cpp L537 只在实际扣除成功时生成投掷物。

```cpp
 321  bool Account::buyGrenade() {
 322      // 商店补给：每枚固定 20 金币，购买次数不设上限；落盘失败时金币和库存一起回滚。
 323      constexpr int price = 20;
 324      if (!ready || coins < price) return false;
 325      const Account previous = *this;
 326      coins -= price;
 327      ++grenades;
 328      if (save(coins, owned)) return true;
 329      *this = previous;
 330      return false;
 333  bool Account::useGrenade() {
 334      // 投掷消耗：先减库存再保存；失败回滚，避免库存与磁盘状态分叉。
 335      if (!ready || grenades <= 0) return false;
 336      const Account previous = *this;
 337      --grenades;
 338      if (save(coins, owned)) return true;
 339      *this = previous;
 340      return false;
```


### L343–352

原进度不超过十一就直接成功，避免给低进度账户越级。否则备份上限、改十一、写失败恢复。历史数组及背包未动。

```cpp
 343  bool Account::returnToChapterEleven() {
 344      // 不给低进度账号越级解锁；写入失败也不能把内存误当成已保存。
 345      if (unlocked <= 11) return true;
 346      const int oldUnlocked = unlocked;
 347      unlocked = 11;
 348      if (save(coins, owned)) return true;
 349      unlocked = oldUnlocked;
 350      return false;
```


### L353–363

必须已就绪、关卡在开放范围且合法、星数与分数合规。备份整个账户；下标加二得到下一关显示号，最高十五且不能降低旧进度。星和分各取最大，可能来自两次挑战。失败整体赋回会连 lastSaveFailed 也还原，所以不能只靠错误标志推断本次成功，要看返回值。

```cpp
 353  bool Account::complete(int chapter, int stars, int score) {
 354      // 只接受已经开放的关卡；任何星数通关都解锁下一关，最高纪录只增不减。
 355      if (!ready || chapter < 0 || chapter >= unlocked || chapter > 14 || stars < 0 || stars > 3 || score < 0) return false;
 356      const Account previous = *this;
 357      unlocked = std::max(unlocked, std::min(15, chapter + 2));
 358      bestStars[chapter] = std::max(bestStars[chapter], stars);
 359      bestScores[chapter] = std::max(bestScores[chapter], score);
 360      if (save(coins, owned)) return true;
 361      *this = previous; return false;
```


<a id="f35"></a>
## 35　src/AudioSettings.h · 本机音乐和音效偏好

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/AudioSettings.h) · [回到路线](#route)


### L1–20

音乐与短音默认各开。先把两个值读到局部变量，整个提取表达式成功才一起改成员。缺文件、第二项损坏都保留之前的状态，不会只恢复一半。

```cpp
   1  // 音乐与音效开关属于本机偏好，登录前即可读取，不改变任何昵称存档。
   2  #pragma once
   3  #include <filesystem>
   4  #include <fstream>
   6  namespace game {
   7  struct AudioSettings {
   8      bool music = true;
   9      bool effects = true;
  11      // 文件不存在或不完整时保留默认值，两个开关必须一起读成功。
  12      void load(const std::filesystem::path& path) {
  13          std::ifstream input(path);
  14          bool bgm = true, sfx = true;
  15          if (input >> bgm >> sfx) {
  16              music = bgm;
  17              effects = sfx;
```


### L21–33

空路径立即失败。先建父目录并检查错误，再按音乐、空格、音效、换行的顺序写。关闭后才看 good，使关闭阶段错误也能传回。调用 const 保存不会撤销本次界面选择。

```cpp
  21  // 只在玩家切换选项时写入。目录不可写时仍能在本次游戏中使用。
  22  bool save(const std::filesystem::path& path) const {
  23      if (path.empty()) return false;
  24      std::error_code error;
  25      std::filesystem::create_directories(path.parent_path(), error);
  26      if (error) return false;
  27      std::ofstream output(path);
  28      output << music << ' ' << effects << '\n';
  29      output.close();
  30      return output.good();
```


<a id="f36"></a>
## 36　src/Music.h · 单声道采样率和返回类型

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/Music.h) · [回到路线](#route)


### L1–9

用 22050 个采样表示一秒。函数返回有符号 16 位的单声道 PCM 向量，长度按采样数计，Sound.h 送设备时再换算成字节。它不附带短音效的 WAV 文件头。

```cpp
   1  // 原创芯片音乐的乐谱与合成入口。只生成单声道采样，不依赖声卡或外部文件。
   2  #pragma once
   3  #include <cstdint>
   4  #include <vector>
   6  namespace game {
   7  constexpr int MusicRate = 22050;
   8  std::vector<std::int16_t> synthesizeAdventureMusic();
```


<a id="f37"></a>
## 37　src/Music.cpp · 乐谱、音符合成、鼓点与混音

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/Music.cpp) · [回到路线](#route)


### L1–19

每拍四格、每小节十六格。22050×60÷126÷4 恰好 2625 样本，整小节 42000。Measure 第一项根音 MIDI 号，第二项决定三度是三还是四半音，后八项每个占两格。下表每个数据行即一个小节，0 休止，−1 并入前一个音。

```cpp
   1  // 《云端启程》：两段冒险主题、转入小调的桥段、最后回到主旋律，循环播放。
   2  #include "Music.h"
   3  #include <algorithm>
   4  #include <cmath>
   5  #include <iterator>
   7  namespace game {
   8  namespace {
   9  // 126 BPM，每拍分四格，每小节 16 格。格长刚好是整数个采样，循环不会错拍。
  10  constexpr int Step = MusicRate * 60 / 126 / 4;
  11  constexpr int Bar = Step * 16;
  12  struct Measure {
  13      int bass;       // 和弦根音，MIDI 音高编号，60 是中央 C
  14      bool minor;     // 小三和弦
  15      int melody[8];  // 每个数字占半拍，0 休止，-1 延长前一个音
  18  constexpr Measure score[]{
  19      // A：D 大调上行号角，留出短暂的休止让琶音回应。
```


### L20–55

- **L20**　`{38, false, {62, 66, 69, -1, 71, 69, 66, 64}},`　根音 38 大三和弦，八个半拍依次为 62, 66, 69, 延音, 71, 69, 66, 64
- **L21**　`{33, false, {61, 64, 69, -1,  0, 64, 66, 69}},`　根音 33 大三和弦，八个半拍依次为 61, 64, 69, 延音,  休止, 64, 66, 69
- **L22**　`{35, true,  {71, -1, 74, 73, 71, 69, 66, -1}},`　根音 35 小三和弦，八个半拍依次为 71, 延音, 74, 73, 71, 69, 66, 延音
- **L23**　`{31, false, {67, 66, 64, -1, 62, -1,  0, 69}},`　根音 31 大三和弦，八个半拍依次为 67, 66, 64, 延音, 62, 延音,  休止, 69
- **L24**　`{38, false, {74, -1, 73, 69, 66, 69, 74, -1}},`　根音 38 大三和弦，八个半拍依次为 74, 延音, 73, 69, 66, 69, 74, 延音
- **L25**　`{33, false, {76, -1, 73, 69,  0, 71, 73, 76}},`　根音 33 大三和弦，八个半拍依次为 76, 延音, 73, 69,  休止, 71, 73, 76
- **L26**　`{31, false, {79, -1, 78, 74, 71, -1, 69, 67}},`　根音 31 大三和弦，八个半拍依次为 79, 延音, 78, 74, 71, 延音, 69, 67
- **L27**　`{33, false, {69, -1, -1,  0, 64, 66, 67, 69}},`　根音 33 大三和弦，八个半拍依次为 69, 延音, 延音,  休止, 64, 66, 67, 69

> L28　 A 变奏：后半段抬高旋律，低音增加切分。

- **L29**　`{38, false, {62, 66, 69, -1, 71, 69, 66, 64}},`　根音 38 大三和弦，八个半拍依次为 62, 66, 69, 延音, 71, 69, 66, 64
- **L30**　`{33, false, {61, 64, 69, 73, 76, -1, 73, 69}},`　根音 33 大三和弦，八个半拍依次为 61, 64, 69, 73, 76, 延音, 73, 69
- **L31**　`{35, true,  {71, -1, 74, 73, 71, 69, 66, 69}},`　根音 35 小三和弦，八个半拍依次为 71, 延音, 74, 73, 71, 69, 66, 69
- **L32**　`{31, false, {67, -1, 71, 74, 79, -1, 78, 76}},`　根音 31 大三和弦，八个半拍依次为 67, 延音, 71, 74, 79, 延音, 78, 76
- **L33**　`{38, false, {78, 76, 74, -1, 69, 74, 76, 78}},`　根音 38 大三和弦，八个半拍依次为 78, 76, 74, 延音, 69, 74, 76, 78
- **L34**　`{40, true,  {79, -1, 76, 71, 67, -1,  0, 71}},`　根音 40 小三和弦，八个半拍依次为 79, 延音, 76, 71, 67, 延音,  休止, 71
- **L35**　`{33, false, {73, 71, 69, 73, 76, -1, 73, 69}},`　根音 33 大三和弦，八个半拍依次为 73, 71, 69, 73, 76, 延音, 73, 69
- **L36**　`{38, false, {74, -1, -1, -1,  0, 69, 73, 74}},`　根音 38 大三和弦，八个半拍依次为 74, 延音, 延音, 延音,  休止, 69, 73, 74

> L37　 B：小调桥段，前四小节减少鼓点，给持续跑跳留出听觉空间。

- **L38**　`{35, true,  {78, -1, -1, 74, 71, -1,  0, 73}},`　根音 35 小三和弦，八个半拍依次为 78, 延音, 延音, 74, 71, 延音,  休止, 73
- **L39**　`{30, true,  {73, -1, 69, -1, 66, -1,  0, 69}},`　根音 30 小三和弦，八个半拍依次为 73, 延音, 69, 延音, 66, 延音,  休止, 69
- **L40**　`{31, false, {71, -1, 74, -1, 79, 78, 76, 74}},`　根音 31 大三和弦，八个半拍依次为 71, 延音, 74, 延音, 79, 78, 76, 74
- **L41**　`{38, false, {78, -1, 76, 74, 69, -1, -1,  0}},`　根音 38 大三和弦，八个半拍依次为 78, 延音, 76, 74, 69, 延音, 延音,  0
- **L42**　`{40, true,  {67, 71, 76, -1, 79, 78, 76, 74}},`　根音 40 小三和弦，八个半拍依次为 67, 71, 76, 延音, 79, 78, 76, 74
- **L43**　`{35, true,  {78, 74, 71, -1, 66, 69, 71, 74}},`　根音 35 小三和弦，八个半拍依次为 78, 74, 71, 延音, 66, 69, 71, 74
- **L44**　`{31, false, {79, -1, 78, 76, 74, 71, 74, 79}},`　根音 31 大三和弦，八个半拍依次为 79, 延音, 78, 76, 74, 71, 74, 79
- **L45**　`{33, false, {76, -1, -1, 73, 69, 71, 73, 76}},`　根音 33 大三和弦，八个半拍依次为 76, 延音, 延音, 73, 69, 71, 73, 76

> L46　 回归：最后一小节以属和弦引回开头。

- **L47**　`{38, false, {74, 78, 81, -1, 78, 76, 74, 69}},`　根音 38 大三和弦，八个半拍依次为 74, 78, 81, 延音, 78, 76, 74, 69
- **L48**　`{33, false, {73, 76, 81, -1,  0, 76, 73, 69}},`　根音 33 大三和弦，八个半拍依次为 73, 76, 81, 延音,  休止, 76, 73, 69
- **L49**　`{35, true,  {71, -1, 74, 73, 71, 69, 66, -1}},`　根音 35 小三和弦，八个半拍依次为 71, 延音, 74, 73, 71, 69, 66, 延音
- **L50**　`{31, false, {67, 71, 74, -1, 79, -1, 78, 76}},`　根音 31 大三和弦，八个半拍依次为 67, 71, 74, 延音, 79, 延音, 78, 76
- **L51**　`{38, false, {78, -1, 74, 69, 66, 69, 74, 78}},`　根音 38 大三和弦，八个半拍依次为 78, 延音, 74, 69, 66, 69, 74, 78
- **L52**　`{31, false, {79, -1, 74, 71, 67, -1, 69, 71}},`　根音 31 大三和弦，八个半拍依次为 79, 延音, 74, 71, 67, 延音, 69, 71
- **L53**　`{40, true,  {76, -1, 74, 71, 67, 66, 64, -1}},`　根音 40 小三和弦，八个半拍依次为 76, 延音, 74, 71, 67, 66, 64, 延音
- **L54**　`{33, false, {69, -1, 73, 76, 69, -1, 64, 61}}`　根音 33 大三和弦，八个半拍依次为 69, 延音, 73, 76, 69, 延音, 64, 61

### L56–65

Lead、Bass、Arpeggio 共用音符合成器。69 对应 440 Hz，每十二半音翻倍。长度用格数换样本，减去五分之一格留音间空隙。相位每样本加频率除采样率，满一折回。

```cpp
  57  enum class Voice { Lead, Bass, Arpeggio };
  59  // 方波主奏、窄脉冲琶音、阶梯三角波低音。音头和音尾稍作淡化，减少爆音。
  60  void note(std::vector<float>& mix, int start, int length, int pitch, Voice voice, float gain) {
  61      const double frequency = 440.0 * std::pow(2.0, (pitch - 69) / 12.0);
  62      const int count = length * Step - Step / 5;
  63      double phase = 0;
  64      for (int i = 0; i < count; ++i) {
  65          phase += frequency / MusicRate;
```


### L66–79

主旋律正负各半形成方波。琶音正四分之一、负四分之三且幅值为三分之一，平均接近零。低音把一周期切 32 级，对称折成三角。头 70、尾 410 样本分别淡入淡出，非低音再渐弱。使用 += 才能同时听见其他声部。

```cpp
  66          if (phase >= 1) phase -= 1;
  67          float wave = phase < 0.5 ? 1.0f : -1.0f;
  68          if (voice == Voice::Arpeggio) wave = phase < 0.25 ? 1.0f : -1.0f / 3;
  69          if (voice == Voice::Bass) {
  70              int level = static_cast<int>(phase * 32);
  71              wave = (std::min(level, 31 - level) - 7.5f) / 7.5f;
  73          float envelope = std::min(1.0f, i / 70.0f) * std::min(1.0f, (count - i) / 410.0f);
  74          if (voice != Voice::Bass) envelope *= 1.0f - 0.48f * i / count;
  75          mix[start + i] += wave * gain * envelope;
  79  // 短促的降调底鼓配噪声军鼓和踩镲。噪声使用自己的种子，不影响关卡随机数。
```


### L80–92

底鼓在 0、8、11，军鼓在 4、12，过门再加末两格。无鼓的奇数格不发声。每格从零相位起，衰减由一降到接近零。底鼓频率从约 170 降至 55，振幅按衰减平方降低。

```cpp
  80  void drums(std::vector<float>& mix, int start, int step, bool fill, std::uint32_t& seed) {
  81      bool kick = step == 0 || step == 8 || step == 11;
  82      bool snare = step == 4 || step == 12 || (fill && step >= 14);
  83      if (!kick && !snare && step % 2 != 0) return;
  84      double phase = 0;
  85      float lastNoise = 0;
  86      for (int i = 0; i < Step; ++i) {
  87          float decay = 1.0f - static_cast<float>(i) / Step;
  88          float sound = 0;
  89          if (kick) {
  90              phase += 6.2831853 * (55 + 115 * decay * decay * decay) / MusicRate;
  91              sound += static_cast<float>(std::sin(phase)) * 0.15f * decay * decay;
```


### L93–102

自有无符号种子按乘加递推，高 16 位缩放至约正负一。军鼓用衰减噪声，其余在前 700 样本用相邻差突出高频。每次保留当前噪声供下次作差，再叠入指定起点。

```cpp
  93  seed = seed * 1664525u + 1013904223u;
  94  float noise = static_cast<float>(seed >> 16) / 32767.5f - 1;
  95  if (snare) sound += noise * 0.105f * decay * decay;
  96  else if (i < 700) sound += (noise - lastNoise) * 0.035f * (1 - i / 700.0f);
  97  lastNoise = noise;
  98  mix[start + i] += sound;
```


### L103–114

混音向量按全谱小节数分配，局部种子 8612 使鼓声可复现。bar 是零基小节号，16–19 降低音量。跳过休止与续音，从实际音符向后数相邻 −1，整体发一次，避免每半拍重新起音。

```cpp
 103  std::vector<std::int16_t> synthesizeAdventureMusic() {
 104      std::vector<float> mix(std::size(score) * Bar);
 105      std::uint32_t seed = 8612;
 106      for (int bar = 0; bar < static_cast<int>(std::size(score)); ++bar) {
 107          const Measure& m = score[bar];
 108          const int start = bar * Bar;
 109          const bool quiet = bar >= 16 && bar < 20;
 110          // 延音合并为一个音符，避免每半拍都重新起音。
 111          for (int i = 0; i < 8; ++i) {
 112              if (m.melody[i] <= 0) continue;
 113              int beats = 1;
 114              while (i + beats < 8 && m.melody[i + beats] == -1) ++beats;
```


### L115–129

三和弦以根、三、五、八度展开。每格先定位样本起点，奇数格及部分变奏弱拍加高两八度的琶音。低音每拍起奏，非安静段第 6、14 格再加八度，第 8 格用五度。安静段音更长、鼓更稀，每八小节末启用过门。

```cpp
 115      note(mix, start + i * Step * 2, beats * 2, m.melody[i], Voice::Lead, quiet ? 0.077f : 0.095f);
 117  // 三和弦在弱拍上下展开，低音在根音、五度与八度之间跳动。
 118  const int chord[]{0, m.minor ? 3 : 4, 7, 12, 7, m.minor ? 3 : 4, 7, 12};
 119  for (int step = 0; step < 16; ++step) {
 120      const int at = start + step * Step;
 121      if (step % 2 == 1 || (bar >= 8 && !quiet && step % 4 == 2))
 122          note(mix, at, 1, m.bass + 24 + chord[(step / 2 + step % 2) % 8], Voice::Arpeggio, 0.052f);
 123      if (step % 4 == 0 || (!quiet && (step == 6 || step == 14))) {
 124          int pitch = m.bass + (step % 4 == 2 ? 12 : step == 8 ? 7 : 0);
 125          note(mix, at, quiet ? 4 : 2, pitch, Voice::Bass, 0.14f);
 127      if (!quiet || step % 8 == 0) drums(mix, at, step, bar % 8 == 7, seed);
```


### L130–142

把混音先按 127 档取整再还原，用 0.55 的差值向目标靠近。开头 24 个样本另做淡入。限到正负一后乘 24576 留余量，转成 16 位，返回连续采样。

```cpp
 130  // 保留 8 位台阶音色，平滑高频后交给 16 位播放设备，给跳跃等音效留出余量。
 131  std::vector<std::int16_t> pcm(mix.size());
 132  float smooth = 0;
 133  for (std::size_t i = 0; i < mix.size(); ++i) {
 134      float sample = std::round(mix[i] * 127) / 127;
 135      smooth += 0.55f * (sample - smooth);
 136      // 循环起点做约 1 毫秒淡入，避免首个鼓点从非零振幅开始。
 137      if (i < 24) smooth *= static_cast<float>(i) / 24;
 138      pcm[i] = static_cast<std::int16_t>(std::clamp(smooth, -1.0f, 1.0f) * 24576);
 140  return pcm;
```


<a id="f38"></a>
## 38　src/Sound.h · Windows 异步播放和设备生命周期

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/src/Sound.h) · [回到路线](#route)


### L1–19

两个项目头分别产出短 WAV 和长 PCM，Windows 多媒体接口链接 winmm。短音在构造时准备，长曲延迟到需要时。设备初值为空，采样和缓冲头是成员，异步播放期间必须保持有效。

```cpp
   1  // Windows 播放器：背景乐交给 waveOut 循环，短音效沿用 PlaySound，互不打断。
   2  #pragma once
   3  #include "Feedback.h"
   4  #include "Music.h"
   5  #include <windows.h>
   6  #include <mmsystem.h>
   7  #pragma comment(lib, "winmm.lib")
   9  namespace game {
  10  class Sound {
  11      const std::vector<unsigned char> jump = synthesizeSound(false);
  12      const std::vector<unsigned char> death = synthesizeSound(true);
  13      bool effectsEnabled = true;
  14      bool musicEnabled = false;
  15      // 系统异步读取采样和缓冲头，播放期间这两个对象不能移动或释放。
  16      std::vector<std::int16_t> track;
  17      HWAVEOUT device = nullptr;
  18      WAVEHDR buffer{};
```


### L20–27

首次合成后复用数组。格式为单声道、每样本两字节、16 位，每秒字节数为采样率两倍。系统选设备，无回调。打开失败清空句柄并返回假。

```cpp
  20  // 首次开启时合成整首曲子，由声卡循环同一个缓冲区，不依赖游戏帧率。
  21  bool startMusic() {
  22      if (track.empty()) track = synthesizeAdventureMusic();
  23      WAVEFORMATEX format{WAVE_FORMAT_PCM, 1, MusicRate, MusicRate * 2, 2, 16, 0};
  24      if (waveOutOpen(&device, WAVE_MAPPER, &format, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) {
  25          device = nullptr;
  26          return false;
```


### L28–40

清头后只借出数组首地址，长度乘元素大小。首尾循环标志同时设置表示单缓冲整段循环，次数为无符号最大值。准备失败就短路不写，任一步出错都走关闭路径。

```cpp
  28  buffer = {};
  29  buffer.lpData = reinterpret_cast<LPSTR>(track.data());
  30  buffer.dwBufferLength = static_cast<DWORD>(track.size() * sizeof(track[0]));
  31  buffer.dwFlags = WHDR_BEGINLOOP | WHDR_ENDLOOP;
  32  buffer.dwLoops = 0xffffffffu;
  33  if (waveOutPrepareHeader(device, &buffer, sizeof(buffer)) != MMSYSERR_NOERROR ||
  34      waveOutWrite(device, &buffer, sizeof(buffer)) != MMSYSERR_NOERROR) {
  35      closeMusic();
  36      return false;
  38  return true;
```


### L41–57

没设备无需清理。先 reset 收回排队数据，再仅对已准备的头解除准备，关闭并清句柄。禁止复制和赋值可防两个对象同时持有同一设备。析构还以空音源终止短音。

```cpp
  41      // 先停止循环并收回缓冲，再释放设备。没有声卡时游戏照常运行。
  42      void closeMusic() {
  43          if (!device) return;
  44          waveOutReset(device);
  45          if (buffer.dwFlags & WHDR_PREPARED) waveOutUnprepareHeader(device, &buffer, sizeof(buffer));
  46          waveOutClose(device);
  47          device = nullptr;
  49  public:
  50      Sound() = default;
  51      Sound(const Sound&) = delete;
  52      Sound& operator=(const Sound&) = delete;
  53      ~Sound() {
  54          closeMusic();
  55          PlaySoundW(nullptr, nullptr, 0);
```


### L58–68

请求不变时不反复调用系统，若上次启动失败且仍请求开启，返回假。状态改变后无设备才按需启动，有设备则恢复或暂停。失败先关闭，再按是否需要重开决定结果。

```cpp
  58  // 仅在开关或焦点变化时调用系统接口。重新开启后从刚才的位置继续。
  59  bool setMusic(bool enabled) {
  60      if (enabled == musicEnabled) return !enabled || device != nullptr;
  61      musicEnabled = enabled;
  62      if (!device) return !enabled || startMusic();
  63      MMRESULT result = enabled ? waveOutRestart(device) : waveOutPause(device);
  64      if (result == MMSYSERR_NOERROR) return true;
  65      closeMusic();
  66      return !enabled || startMusic();
```


### L69–80

短音开到关时立刻停播，之后 play 直接返回。died 决定选择哪份 WAV，标志表明从内存异步读取且失败不放默认声。因此临时局部数组不适合承载这里的数据。

```cpp
  69  // 关闭音效时立即停止正在播放的短音，背景音乐不受影响。
  70  void setEffects(bool enabled) {
  71      if (effectsEnabled && !enabled) PlaySoundW(nullptr, nullptr, 0);
  72      effectsEnabled = enabled;
  74  void play(bool died) const {
  75      if (!effectsEnabled) return;
  76      const auto& wav = died ? death : jump;
  77      PlaySoundW(reinterpret_cast<LPCWSTR>(wav.data()), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
```


<a id="f39"></a>
## 39　tests/WorldTests.cpp · 自测总入口与世界规则断言

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/tests/WorldTests.cpp) · [回到路线](#route)


### L1–16

这些测试直接调用规则和界面逻辑，不启动窗口。check 接到假就用英文消息抛异常，入口末端统一处理。step 的 count 是 120 Hz 的步数，input 按值传入，连续传 jump=true 会请求多次，区别于真实键盘边沿。

```cpp
   1  // 无窗口回归测试：验证物理、完整通关、计分、死亡、镜头及尖刺组同步。
   2  #include "World.h"
   3  #include "StarSystem.h"
   4  #include "Menu.h"
   5  #include "Music.h"
   6  #include "SpecialTraps.h"
   7  #include <cmath>
   8  #include <iostream>
   9  #include <stdexcept>
  11  namespace game {
  12  namespace {
  13  // 断言失败时抛出带定位信息的异常，由测试入口统一输出并返回非零退出码。
  14  void check(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
  15  // 以固定输入推进指定数量的物理步，避免测试依赖真实时间和键盘。
  16  void step(World& w, int count, Input input = {}) { for (int i = 0; i < count; ++i) w.update(input, FixedStep); }
```


### L17–27

只挑底边相差至多一像素、在前方且相距不超 110 的第一枚。目标左坐标为刺左减 28，扣掉身宽 24 只留约四像素。等待 200 步让它完成周期，再后退到约 50 像素处，避免起跳撞到短刺。

```cpp
  17  void baitFirstTrap(World& w) {
  18      // 走到同平台尖刺前 4 像素，覆盖 5–15 的全部随机阈值，停住等待一个完整周期。
  19      for (const auto& spike : w.level.spikes) {
  20          if (std::abs(w.player.body.bottom() - spike.bottom()) > 1 || spike.x < w.player.body.right() || spike.x - w.player.body.right() > 110) continue;
  21          for (int i = 0; i < 120 && w.player.body.x < spike.x - 28 && !w.dead; ++i) w.update({false, true}, FixedStep);
  22          step(w, 200);
  23          // 近距离诱发后后退留出起跳空间，避免起跳前碰到仍然存在的普通短刺。
  24          for (int i = 0; i < 60 && w.player.body.x > spike.x - 50 && !w.dead; ++i) w.update({true, false}, FixedStep);
  25          break;
```


### L28–38

每段先引诱，最多 180 步；未到目标才向右，步 0 和 36 各起跳一次，第二跳后落地即可交下一段。runSelfTests 的 try 覆盖随后所有检查，早期异常会阻止后续组执行。

```cpp
  28  void jumpTo(World& w, float target) {
  29      // 朝目标平台前进，起跳后补一次二段跳；安全落地后结束本段路线。
  30      baitFirstTrap(w);
  31      for (int i = 0; i < 180; ++i) {
  32          w.update({false, w.player.body.x < target, i == 0 || i == 36}, FixedStep);
  33          if (i > 36 && w.player.grounded) break;
  37  int runSelfTests() {
  38      try {
```


### L39–58

三次请求只能让序号从零变一再到二，拒绝第三跳不会再播声。连续两次 die 只能算一次且仅 48 粒。复制角色和首粒旧值，分别推进世界与表现，要求角色 y 不变而粒子纵速增加。再等 1.5 秒应清空，复活还要归零 age。

```cpp
  39  // 反馈回归：实际起跳计数、死亡去重、冻结规则、粒子重力与生命周期。
  40  World feedback;
  41  feedback.update({false, false, true}, FixedStep);
  42  check(feedback.player.jumpSerial == 1, "Jump feedback missing");
  43  feedback.update({false, false, true}, FixedStep);
  44  feedback.update({false, false, true}, FixedStep);
  45  check(feedback.player.jumpSerial == 2, "Rejected jump played feedback");
  46  feedback.die(L"反馈测试");
  47  feedback.die(L"重复死亡");
  48  check(feedback.deaths == 1 && feedback.deathBurst.drops.size() == 48, "Death burst duplicated");
  49  const auto frozen = feedback.player.body;
  50  const auto drop = feedback.deathBurst.drops.front();
  51  feedback.update({}, FixedStep);
  52  feedback.deathBurst.update(0.1f);
  53  check(feedback.player.body.y == frozen.y && feedback.deathBurst.drops.front().vy > drop.vy,
  54      "Death physics must freeze while particles fall");
  55  feedback.deathBurst.update(1.5f);
  56  check(feedback.deathBurst.drops.empty(), "Particles did not expire");
  57  feedback.respawn();
  58  check(feedback.deathBurst.age == 0 && feedback.deathBurst.drops.empty(), "Respawn left feedback behind");
```


### L59–79

两种音效各取内存字节，检查文件头、按持续时间推得的长度和首尾样本，隔离声卡影响。长曲每小节是 22050×60÷126×4=42000 样本，要求共 32 节、首尾静音；逐节先把有符号样本升为 int 再取绝对峰值，严格大于 2000 且小于 16000。

```cpp
  59  // 检查两种合成音色的 WAV 标识、长度和首尾静音包络。
  60  for (bool death : {false, true}) {
  61      const auto wav = synthesizeSound(death);
  62      check(wav.size() == 44 + (death ? 22050 / 2 : 22050 / 7) * 2, "WAV size mismatch");
  63      check(wav[0] == 'R' && wav[8] == 'W' && wav[34] == 16, "Invalid PCM header");
  64      check(wav[44] == 0 && wav[45] == 0 && wav.back() == 0 && wav[wav.size() - 2] == 0,
  65          "Sound envelope must start/end at silence");
  68  // 音乐不依赖设备即可测试。检查整曲长度、循环衔接、音量和各小节发声。
  69  const auto music = synthesizeAdventureMusic();
  70  constexpr int barSamples = MusicRate * 60 / 126 * 4;
  71  check(music.size() == 32 * barSamples && music.front() == 0 && music.back() == 0,
  72        "Music loop length or boundary mismatch");
  73  for (int bar = 0; bar < 32; ++bar) {
  74      int peak = 0;
  75      for (int i = 0; i < barSamples; ++i)
  76          peak = std::max(peak, std::abs(static_cast<int>(music[bar * barSamples + i])));
  77      check(peak > 2000 && peak < 16000, "Music bar is silent or too loud");
```


### L80–93

新建世界先空走 20 步，让接地判定稳定。身高 28，出生台顶 550，故顶坐标应在 522 的 0.01 像素误差内。第一次发跳跃要求 vy 为负、剩一次。隔五步再跳要用完次数。L89–91 保存第二跳后的速度，第三次请求只能让重力把数值增大。再过 150 步要接地且补到两次。

```cpp
  80  // 测试一：落地位置、第一次跳跃、二段跳、拒绝第三跳和落地补充次数。
  81  World w;
  82  step(w, 20);
  83  check(w.player.grounded && std::abs(w.player.body.y - 522) < 0.01f, "Ground landing failed");
  84  w.update({false, false, true}, FixedStep);
  85  check(w.player.vy < 0 && w.player.jumpsLeft == 1, "First jump failed");
  86  step(w, 5);
  87  w.update({false, false, true}, FixedStep);
  88  check(w.player.jumpsLeft == 0, "Double jump failed");
  89  const float before = w.player.vy;
  90  w.update({false, false, true}, FixedStep);
  91  check(w.player.vy > before, "Third jump must be rejected");
  92  step(w, 150);
  93  check(w.player.grounded && w.player.jumpsLeft == 2, "Landing must replenish jumps");
```

|源码行|本行的作用与核对要点|
|---|---|
|L81|新世界隔离前组状态。|
|L82|空跑二十步让出生位置稳定。|
|L83|脚底应为550，容差0.01可可发现穿地或悬空。|
|L84|仅第三项请求跳，模拟持续按住。|
|L85|负速且剩一跳，防止起跳方向或扣次错误。|
|L86|隔五步让角色处于空中。|
|L87|再次发独立跳跃事件。|
|L88|次数须清零，防空中无限跳。|
|L89|保留第三次请求前的纵速。|
|L90|用相同输入挑战次数上限。|
|L91|重力应使速度增大，若再给负初速就会失败。|
|L92|等150步覆盖下落和重新接地。|
|L93|同时要求站稳和补满两跳，防只能跳一轮。|


### L94–102

生命设一，x=185 故意送到出生地刺。只走一步就应死、计数一次并停在原处。保存死亡时刻，再持续 30 步输入右和跳、主动重复调用 die，三项都不应改变。分别对应 World.cpp L304 的冻结和死亡入口的去重。

```cpp
  94  // 测试二：触碰尖刺后冻结物理与计时，重复死亡请求不重复增加次数。
  95  w.health = 1; // 验证最后一点血耗尽后的死亡流程。
  96  w.player.body.x = 185;
  97  w.update({}, FixedStep);
  98  check(w.dead && w.deaths == 1 && w.player.body.x == 185, "Spike must show death screen before respawn");
  99  const float deathTime = w.elapsed;
 100  step(w, 30, {false, true, true});
 101  w.die(L"Repeated death");
 102  check(w.deaths == 1 && w.elapsed == deathTime && w.player.body.x == 185, "Death state must freeze simulation");
```

|源码行|本行的作用与核对要点|
|---|---|
|L95|只留一滴血确保接触致死。|
|L96|放进首组地刺的水平范围。|
|L97|无输入走一步隔离机关效果。|
|L98|死一次且原地停留，可发现自动复活。|
|L99|冻结前取时间基准。|
|L100|死后仍送右行和跳跃30步。|
|L101|再主动请求一次死亡。|
|L102|次数、时钟、位置均不变，防重复计死或死后移动。|


### L103–113

没碰旗先复活到 spawnX，死亡数仍为一。移至 (555,402)，脚底 430 与旗所在台面一致，走一步激活。再把顶点送到 y=800 超出深渊线，死亡数应变二。复活 x 必须改为旗的 555。

```cpp
 103  // 测试三：手动重生不重复记死亡；激活存档后掉落应回到存档点。
 104  w.respawn();
 105  check(!w.dead && w.deaths == 1 && w.player.body.x == w.level.spawnX, "Respawn must not count death twice");
 106  w.player.body = {555, 402, 24, 28};
 107  w.update({}, FixedStep);
 108  check(w.checkpointActive, "Checkpoint activation failed");
 109  w.player.body.y = 800;
 110  w.update({}, FixedStep);
 111  check(w.dead && w.deaths == 2, "Falling must settle death");
 112  w.respawn();
 113  check(!w.dead && w.player.body.x == 555, "Checkpoint respawn failed");
```

|源码行|本行的作用与核对要点|
|---|---|
|L104|尚未激活旗时手动复活。|
|L105|须回出生点且死亡数仍一，防复活多算一次。|
|L106|脚底430正对旗台，一步即可触碰。|
|L107|触发实际旗帜检测。|
|L108|激活位必须写入，防碰旗无效。|
|L109|把角色送过深渊线。|
|L110|空输入触发跌落检测。|
|L111|新死亡应独立计为第二次。|
|L112|这次用已激活的旗复活。|
|L113|须存活且横坐标555，可发现误回起点。|


### L114–122

用门左缘和门底减 28 直接对齐角色，推进一步期望胜利。保存用时再向左十步，位置和时间都应冻结。restart 后同时查胜利、旗、死亡数、用时已清零，区分从旗复活与重开。

```cpp
 114  // 测试四：触碰新终点后冻结世界，重新开始清除本局状态。
 115  w.player.body = {w.level.goal.x, w.level.goal.bottom() - 28, 24, 28};
 116  w.update({}, FixedStep);
 117  check(w.won, "Goal detection failed");
 118  const float elapsed = w.elapsed;
 119  step(w, 10, {true, false, false});
 120  check(w.elapsed == elapsed && w.player.body.x == w.level.goal.x, "Win must freeze simulation");
 121  w.restart();
 122  check(!w.won && !w.checkpointActive && w.deaths == 0 && w.elapsed == 0, "Restart failed");
```

|源码行|本行的作用与核对要点|
|---|---|
|L115|门底减身高，直接构造重叠。|
|L116|调用真实终点检测。|
|L117|要求胜利，可发现门区域判定失效。|
|L118|记录获胜时用时。|
|L119|尝试向左走十步。|
|L120|时间和位置须不变，可发现胜利后仍模拟。|
|L121|从头开始以区别普通复活。|
|L122|胜利、旗、死亡和时间全清，防旧局泄漏。|


### L123–132

地形只留 [100,200)×[100,120) 一块并清地刺。角色初始右缘 97，右行四步会撞左壁，容差 0.01。随后从 y=121 以 −400 px/s 向上冲，头不能穿入底面 120，并要求竖速归零。没有在本断言检查接地标志。

```cpp
 123  // 测试五：使用独立平台检查水平撞墙和上升撞到平台底部的处理。
 124  w.level.platforms = {{100, 100, 100, 20}};
 125  w.level.spikes.clear();
 126  w.player.body = {73, 100, 24, 28};
 127  step(w, 4, {false, true, false});
 128  check(w.player.body.right() <= 100.01f, "Side collision failed");
 129  w.player.body = {120, 121, 24, 28};
 130  w.player.vy = -400;
 131  w.update({}, FixedStep);
 132  check(w.player.body.y >= 120 && w.player.vy == 0, "Ceiling collision failed");
```

|源码行|本行的作用与核对要点|
|---|---|
|L124|单独一块墙，左缘100底边120。|
|L125|清除地刺排除额外死亡。|
|L126|初始右缘97，留三像素助跑。|
|L127|右行四步足以跨过墙边。|
|L128|右缘不得超过100.01，可发现侧穿。|
|L129|头顶在台底下一像素。|
|L130|给负纵速确保向上撞。|
|L131|只推进一次观察碰撞当步的速度。|
|L132|头顶不高过底面且纵速清零，可发现穿顶或继续上冲。|


### L133–145

这里直接构造 World，使用教学布局。第一段落在第二台，跨两枚各 100 的刺再加落地 150，合为 350 且清三项。跳到 555 要激活旗，等 180 步后跨向 780，旧终点不应赢；到 970 超出一屏，验证地图可滚动。

```cpp
 133  // 测试六：通过真实输入走完整个扩展地图，逐段引诱机关、跳跃并检查总分。
 134  World route;
 135  baitFirstTrap(route);
 136  jumpTo(route, 365);
 137  if (!route.player.grounded || route.player.body.x < 340) throw std::runtime_error("First gap failed: x=" + std::to_string(route.player.body.x) + ", y=" + std::to_string(route.player.body.y) + ", dead=" + std::to_string(route.dead));
 138  check(route.scoring.total() == 350 && route.scoring.cleared() == 3, "First two spikes and first landing should score 350");
 139  jumpTo(route, 555);
 140  check(route.checkpointActive, "Tutorial route cannot reach checkpoint");
 141  step(route, 180); // 等待存档点旁的整组尖刺缩回。
 142  jumpTo(route, 780);
 143  check(!route.won, "Old endpoint must no longer finish the expanded map");
 144  jumpTo(route, 970);
 145  check(!route.dead && route.player.body.x > ScreenWidth, "Player must move beyond the old screen edge");
```


### L146–162

后段在 1180 与 1640 附近等待机关，依序向 1410、1640、1870、2080 移动，最后再右行 50 步。断言通关且零死，3400 分和 20 项同时约束金额与去重数量。既查右端镜头也查不能胜后付费复活，重开和窄图均不能有负偏移。

```cpp
 146  jumpTo(route, 1180);
 147  step(route, 180);
 148  jumpTo(route, 1410);
 149  jumpTo(route, 1640);
 150  step(route, 180);
 151  jumpTo(route, 1870);
 152  jumpTo(route, 2080);
 153  step(route, 50, {false, true, false});
 154  check(route.won && route.deaths == 0, "Tutorial must be completable without dying");
 155  check(route.scoring.total() == 3400 && route.scoring.cleared() == 20, "Expanded route must score floor spikes, ceiling spikes and platforms");
 156  // 测试七：镜头停在地图边界，重生与重开后立即返回正确视野，窄地图不滚动。
 157  check(route.cameraX() == route.level.width - ScreenWidth, "Camera must stop at the map's right edge");
 158  check(!route.respawn() && route.won, "Completed run must not accept a paid respawn");
 159  route.restart();
 160  check(route.cameraX() == 0, "Restart must reset camera to map start");
 161  route.level.width = 500;
 162  check(route.cameraX() == 0, "A narrow level must not produce a negative camera offset");
```


### L163–181

新世界再走第一段，死亡冻结 350，输入二十步也不能变化。复活扣一百再走同一段仍只有 250、三项。重开后连结算副本和已领表都应为空，重新走同一区域时把实际拾币数乘五十另加。

```cpp
 163  // 测试八：死亡分数快照不变，重生重复经过同一障碍不能刷分。
 164  World scored;
 165  baitFirstTrap(scored);
 166  jumpTo(scored, 365);
 167  scored.die(L"Test death");
 168  check(scored.scoring.deathScore() == 350, "Death screen should snapshot score");
 169  step(scored, 20, {false, true, true});
 170  check(scored.scoring.total() == 350, "Cannot score while dead");
 171  scored.respawn();
 172  baitFirstTrap(scored);
 173  jumpTo(scored, 365);
 174  check(scored.scoring.total() == 250 && scored.scoring.cleared() == 3, "Respawn must deduct 100 and repeated obstacles must not farm points");
 175  // 测试九：重开后清空分数与已奖励集合，同样的障碍可以重新获得奖励。
 176  scored.restart();
 177  check(scored.scoring.total() == 0 && scored.scoring.cleared() == 0 && scored.scoring.deathScore() == 0 && !scored.dead,
 178      "Restart must clear score, settlement and awarded obstacles");
 179  baitFirstTrap(scored);
 180  jumpTo(scored, 365);
 181  check(scored.scoring.total() == 350 + scored.scoring.coinsCollected() * 50, "New game must restore obstacle and coin rewards");
```


### L182–195

把首刺改成 75 分，两个快照的 x 从 203 到 205 跨过右缘。先在下方应零分，再一起上移到 480 才应得 75，区分只查 x 的错误。死亡页分别点复活、重开、空白，比较三种动作。

```cpp
 182  // 测试十：尖刺允许自定义分值，从底部经过不能被当作成功跨越。
 183  World custom;
 184  custom.level.spikeScores[0] = 75;
 185  Player beforePlayer, afterPlayer;
 186  beforePlayer.body = {203, 550, 24, 28};
 187  afterPlayer.body = {205, 550, 24, 28};
 188  custom.scoring.update(beforePlayer, afterPlayer, custom.level);
 189  check(custom.scoring.total() == 0, "Passing underneath a spike should not score");
 190  beforePlayer.body.y = afterPlayer.body.y = 480;
 191  custom.scoring.update(beforePlayer, afterPlayer, custom.level);
 192  check(custom.scoring.total() == 75, "Obstacle-specific point values should be honored");
 193  // 测试十一：结算按钮内的坐标返回正确动作，按钮外的点击不执行动作。
 194  check(deathScreenClick(400, 360) == DeathAction::Respawn && deathScreenClick(400, 440) == DeathAction::Restart &&
 195      deathScreenClick(10, 10) == DeathAction::None, "Death screen button hitboxes failed");
```


### L196–208

先用远处角色和台底下的伪矩形验证不触发，再右行 45 步要求进入伸长。等 60 步后高度约 148、底边仍为 550，还要相邻同步且远组独立。若只查高度，整组向下长也可能漏检。

```cpp
 196  // 测试十二：远处和平台下方不触发，靠近后整组伸长、底座不动、远处组不受影响。
 197  World trapTest;
 198  step(trapTest, 20);
 199  check(trapTest.spikeActivity.traps[0].phase == SpikePhase::Idle, "Distant players must not trigger traps");
 200  trapTest.spikeActivity.update({210, 560, 24, 28}, trapTest.level.spikes, FixedStep);
 201  check(trapTest.spikeActivity.traps[0].phase == SpikePhase::Idle, "Players below platform must not trigger traps");
 202  step(trapTest, 45, {false, true, false});
 203  check(trapTest.spikeActivity.traps[0].phase == SpikePhase::Extending, "Approaching must trigger growth");
 204  step(trapTest, 60);
 205  const auto extended = trapTest.spikeActivity.bounds(1, trapTest.level.spikes[1]);
 206  check(std::abs(extended.h - 148) < 0.01f && extended.bottom() == 550, "Trap must extend upward with fixed base");
 207  check(trapTest.spikeActivity.bounds(0, trapTest.level.spikes[0]).h == extended.h, "Adjacent spikes must extend together");
 208  check(trapTest.spikeActivity.bounds(2, trapTest.level.spikes[2]).h == 24, "Distant groups must not activate together");
```


### L209–221

取首组引用，用上升秒数加保持秒数再加 0.1，减去已走时间，除以步长后向上取整，保证跨进回缩段。先比相邻两刺等高，100 步后要求耗尽且高度回到 24，再等 180 步仍耗尽。死亡并复活后才允许回到待机。

```cpp
 209  // 测试十三：经过保持阶段后整组同步缩回，完成后本条命不再重复触发。
 210  const auto& activeTrap = trapTest.spikeActivity.traps[0];
 211  step(trapTest, static_cast<int>(std::ceil((activeTrap.riseSeconds + activeTrap.holdSeconds + 0.1f - activeTrap.elapsed) / FixedStep)));
 212  check(trapTest.spikeActivity.traps[0].phase == SpikePhase::Retracting, "Trap should retract after hold");
 213  check(trapTest.spikeActivity.bounds(0, trapTest.level.spikes[0]).h ==
 214      trapTest.spikeActivity.bounds(1, trapTest.level.spikes[1]).h, "Grouped spikes must retract together");
 215  step(trapTest, 100);
 216  check(trapTest.spikeActivity.traps[0].phase == SpikePhase::Spent &&
 217      trapTest.spikeActivity.bounds(1, trapTest.level.spikes[1]).h == 24, "Trap should return to normal size");
 218  step(trapTest, 180);
 219  check(trapTest.spikeActivity.traps[0].phase == SpikePhase::Spent, "Trap must not retrigger continuously");
 220  trapTest.die(L"验证重生"); trapTest.respawn();
 221  check(trapTest.spikeActivity.traps[0].phase == SpikePhase::Idle, "Respawn should rearm traps");
```

|源码行|本行的作用与核对要点|
|---|---|
|L210|引用实际第一组以读取本次随机时长。|
|L211|走到保持结束后0.1秒，向上取整防少走一步。|
|L212|要求已回缩，可发现保持卡死。|
|L213|取第一枚的动态高度作基准。|
|L214|与第二枚相等，防同组先后缩回。|
|L215|再等100步跨过回缩尾端。|
|L216|阶段应为耗尽，防错误重置待机。|
|L217|第二枚须恢复24高，可发现残余伸长。|
|L218|继续模拟180步给误触发机会。|
|L219|仍耗尽，防一命反复触发。|
|L220|显式死亡复活以切换生命。|
|L221|回待机，防复活后机关永久失效。|


### L222–231

一滴血、空中、脚底 468，明显高于短刺顶部 526。推进 50 步须死亡，提示须指向伸长刺，分数仍为零。保存当前伸长比，死后再走 60 步要求完全相等，说明世界冻结也包括机关。

```cpp
 222  // 测试十四：原本位于短尖刺上方的角色会被伸长部分击中；死亡后机关冻结且不加分。
 223  trapTest.health = 1;
 224  trapTest.player.body = {210, 440, 24, 28};
 225  trapTest.player.grounded = false;
 226  step(trapTest, 50);
 227  check(trapTest.dead && trapTest.deathReason == L"你被突然伸长的尖刺刺中了", "Extended spike collision must be lethal");
 228  check(trapTest.scoring.total() == 0, "Trap death must not grant points");
 229  const float frozenExtension = trapTest.spikeActivity.traps[0].extension;
 230  step(trapTest, 60);
 231  check(trapTest.spikeActivity.traps[0].extension == frozenExtension, "Trap animation must freeze on death");
```

|源码行|本行的作用与核对要点|
|---|---|
|L223|保证一次有效碰撞致死。|
|L224|脚底468，原始短刺够不到。|
|L225|清旧接地让角色从空中开始。|
|L226|推进50步，观察下落时是否碰上伸长刺。|
|L227|死亡且提示为伸长刺，排除普通刺提示混用。|
|L228|分数应零，可发现死亡当步误奖。|
|L229|保存死亡瞬间伸长比例。|
|L230|死亡后再等半秒。|
|L231|伸长比完全不变，防机关独自推进。|


### L232–241

重开要求活着、伸长比为零、第一组待机。手动启用旗后再死亡复活，过 20 步要求活着且第二组仍待机。SpikeActivity.cpp L56 使下标 1 属于固定组，单看待机不能证明所有随机伸缩距离都安全。

```cpp
 232  // 测试十五：重开恢复机关状态，存档点重生位置在附近机关伸长时仍安全。
 233  trapTest.restart();
 234  check(!trapTest.dead && trapTest.spikeActivity.traps[0].extension == 0 &&
 235      trapTest.spikeActivity.traps[0].phase == SpikePhase::Idle, "Restart must reset trap state");
 236  trapTest.checkpointActive = true;
 237  trapTest.die(L"验证存档点重生");
 238  trapTest.respawn();
 239  step(trapTest, 20);
 240  check(!trapTest.dead && trapTest.spikeActivity.traps[1].phase == SpikePhase::Idle,
 241      "Checkpoint spawn must remain outside the randomized trigger range");
```

|源码行|本行的作用与核对要点|
|---|---|
|L233|重开以清除死亡残局。|
|L234|检查活着且伸长归零，防残留长刺。|
|L235|阶段也须待机，防只重置外观。|
|L236|模拟已有旗帜。|
|L237|建立从旗复活的前提。|
|L238|执行真正的旗帜复位。|
|L239|等二十步观察出生区。|
|L240|存活且第二组待机，检查出生即死或误启动。|
|L241|诊断指向触发范围，但固定组待机不能证明全部随机距离。|


### L242–247

同一层的 x 顺序故意写成 148、100、124，宽都是 24，中间一块把首尾连起来。另一层的 124 以及远处的 300 各成一组，因此总计三组且第一组有三枚。

```cpp
 242  // 测试十六：乱序存储的相邻尖刺链也应合并，不同楼层或远处分开成组。
 243  const std::vector<Rect> unorderedSpikes{{148, 526, 24, 24}, {100, 526, 24, 24}, {124, 526, 24, 24},
 244      {124, 406, 24, 24}, {300, 526, 24, 24}};
 245  auto groups = SpikeActivity::tutorial(unorderedSpikes);
 246  check(groups.traps.size() == 3 && groups.traps[0].indices.size() == 3,
 247      "Grouping must join an unsorted adjacent chain, but separate floors and distant spikes");
```

|源码行|本行的作用与核对要点|
|---|---|
|L243|首尾乱序，中间一枚接通两端。|
|L244|另放异层和远端作反例。|
|L245|用正式分组算法处理乱序。|
|L246|应三组且第一组三枚，可发现漏合并或跨层合并。|
|L247|报错区分相邻链与独立底座。|


### L248–257

最右一枚右缘 172，测试角色 x=176，间隙只有 4。第一次更新后第一组应伸长而第二组待机。再走 150 步，每步先更新再比 0 与 1、1 与 2 的高度，利用相等的传递性检查三枚同步。

```cpp
 248  // 测试十七：从整组右侧靠近也能触发，逐步检查整个周期内所有成员高度一致。
 249  groups.update({176, 522, 24, 28}, unorderedSpikes, FixedStep);
 250  check(groups.traps[0].phase == SpikePhase::Extending && groups.traps[1].phase == SpikePhase::Idle,
 251      "Approaching the rightmost group member must trigger the entire group only");
 252  for (int i = 0; i < 150; ++i) {
 253      groups.update({176, 522, 24, 28}, unorderedSpikes, FixedStep);
 254      check(groups.bounds(0, unorderedSpikes[0]).h == groups.bounds(1, unorderedSpikes[1]).h &&
 255          groups.bounds(1, unorderedSpikes[1]).h == groups.bounds(2, unorderedSpikes[2]).h,
 256          "Group members must remain synchronized throughout the whole cycle");
```

|源码行|本行的作用与核对要点|
|---|---|
|L249|从最右缘外四像素靠近。|
|L250|首组伸长而次组待机，可发现只查左端或跨组激活。|
|L251|失败信息标出右端触发场景。|
|L252|连续取150个时间点，防漏过中间失步。|
|L253|保持角色位置不变只推进机关。|
|L254|先比第零和第一枚动态高度。|
|L255|再比第一和第二枚，任一落后都能发现。|
|L256|诊断明确检查全周期同步。|


### L258–272

新菜单无无尽记录。点击继续无效，向下一次应跳到 2。两次确认依次进入模式与选关。虽然消息写 five，实际断言是 16，即十五关加返回。闯关不能激活继续，另开无尽后回首页才会默认选择继续并发 Continue。

```cpp
 258  // 测试十八：禁用不存在的继续进度，经模式页面进入真实的五关选择列表。
 259  Menu menu;
 260  check(menu.page == Page::Home && !menu.hasSession && !menu.enabled(1), "Fresh menu must disable continue");
 261  check(menu.click(100, 310) == MenuAction::None && menu.page == Page::Home, "Disabled continue must not start a game");
 262  menu.move(1);
 263  check(menu.selected == 2, "Keyboard navigation should skip disabled continue");
 264  menu.activate();
 265  check(menu.page == Page::Modes && menu.itemCount() == 3, "Home must open game modes before level selection");
 266  menu.activate();
 267  check(menu.page == Page::Levels && menu.itemCount() == 16, "Campaign must contain five levels and back");
 268  check(menu.activate() == MenuAction::Start && menu.page == Page::Playing && !menu.hasSession, "Level selection must start the only level");
 269  menu.home();
 270  check(!menu.enabled(1), "Campaign must not enable continue");
 271  menu.page = Page::Modes; menu.selected = 1; menu.activate(); menu.home();
 272  check(menu.selected == 1 && menu.activate() == MenuAction::Continue && menu.endlessMode, "Continue must restore endless mode");
```


### L273–294

从设置翻转提示，确认衣橱入口文字。进入衣橱要求六项，移动到青色时只改预览，当前装备仍为零。返回应落在原设置行。再切帧率到 60，窗口下标从全屏 3 绕回 0。

```cpp
 273  // 测试十九：各项设置真实切换，返回页面不影响是否能继续游戏。
 274  menu.home();
 275  menu.selected = 3;
 276  menu.activate();
 277  check(menu.page == Page::Settings, "Settings page must open");
 278  menu.activate();
 279  check(!menu.settings.showHints, "Hint toggle must change value");
 280  menu.selected = 1;
 281  // 衣橱支持键盘预览和返回，不把预览配色写入当前游戏。
 282  check(menu.itemText(1).find(L"DeepSeek") != std::wstring::npos, "Skin entry missing");
 283  menu.activate();
 284  check(menu.page == Page::Skins && menu.selected == 0 && menu.itemCount() == 6, "Wardrobe navigation");
 285  menu.move(1);
 286  check(menu.itemText(menu.selected).find(L"海盐青") != std::wstring::npos &&
 287        menu.settings.playerPalette == 0, "Preview must not change equipment");
 288  menu.back();
 289  check(menu.page == Page::Settings && menu.selected == 1, "Esc must return to skin entry");
 290  menu.selected = 2;
 291  menu.activate();
 292  check(menu.settings.frameLimit == 60, "Frame limit toggle must switch to 60 FPS");
 293  menu.selected = 3; menu.activate();
 294  check(menu.settings.windowSize == 0, "Display mode must switch from default fullscreen to windowed");
```


### L295–314

检查七项和默认双开。键盘只关音乐，文案随之变化。y=482 在缝隙不应关音效，500 才关，449 又只打开音乐。键盘再开音效，563 返回仍要有会话。鼠标开始进入模式，退出则只给动作信号。

```cpp
 295  // 键盘和鼠标都可以独立开关音乐、音效。行间空隙不能误触。
 296  check(menu.itemCount() == 7 && menu.settings.audio.music && menu.settings.audio.effects, "Audio defaults");
 297  menu.move(1);
 298  menu.activate();
 299  check(!menu.settings.audio.music && menu.settings.audio.effects &&
 300        menu.itemText(4).find(L"关闭") != std::wstring::npos, "Music toggle changed effects");
 301  menu.click(180, 482);
 302  check(menu.settings.audio.effects, "Gap between audio rows must be inert");
 303  menu.click(180, 500);
 304  check(!menu.settings.audio.music && !menu.settings.audio.effects, "Mouse effects toggle failed");
 305  menu.click(180, 449);
 306  check(menu.settings.audio.music && !menu.settings.audio.effects, "Mouse music toggle changed effects");
 307  menu.move(1);
 308  menu.activate();
 309  check(menu.settings.audio.music && menu.settings.audio.effects, "Keyboard effects toggle failed");
 310  menu.click(180, 563);
 311  check(menu.page == Page::Home && menu.hasSession, "Leaving settings must retain session");
 312  check(menu.click(100, 250) == MenuAction::None && menu.page == Page::Modes, "Mouse start must open modes");
 313  menu.home(); menu.selected = 4;
 314  check(menu.activate() == MenuAction::Exit, "Exit button must return exit action");
```


### L315–334

分开测固定倒刺与夹击。按类型找联动项，复活保留测试布局；重开会重新加载地图。上排跟随下排时要求高 120，普通型保持 48。再推进 180 步回 24，死后复活也要回基础高度。

```cpp
 315  // 测试二十：倒挂尖刺判定致命，夹击上排与下排使用完全相同的伸缩进度。
 316  World special; special.health = 1;
 317  const auto ceiling = special.level.overheadTraps[0];
 318  special.player.body = {ceiling.body.x + 6, ceiling.body.y + 20, 24, 28};
 319  check(hitOverheadTrap(ceiling, special) && special.dead, "Ceiling spike must kill on contact");
 320  // 在含夹击的机关样例中复活；重开会载入只有地刺的正式教学关。
 321  check(special.respawn(), "Trap fixture did not respawn");
 322  // 普通倒刺现受平台名额限制，按类型寻找夹击，不依赖前面有三枚倒刺。
 323  const auto upper = std::find_if(special.level.overheadTraps.begin(), special.level.overheadTraps.end(),
 324      [](const OverheadTrap& trap) { return trap.style == TrapStyle::Crusher; });
 325  check(upper != special.level.overheadTraps.end(), "Missing linked crusher");
 326  const auto crusher = *upper;
 327  special.player.body = {1218, 452, 24, 28};
 328  step(special, 60);
 329  check(!special.dead && overheadBounds(crusher, special).h == 120, "Crusher must close when its floor group extends");
 330  check(overheadBounds(ceiling, special).h == 48, "Static ceiling must not extend with other traps");
 331  step(special, 180);
 332  check(overheadBounds(crusher, special).h == 24, "Crusher must retract with its floor group");
 333  special.die(L"验证夹击复位"); special.respawn();
 334  check(overheadBounds(crusher, special).h == 24, "Respawn must reset upper crusher geometry");
```


### L335–348

依次调用综合、探险、经济、星级组；有一组抛异常就直接到 catch，向标准错误输出 what 并返回 1。全部顺利才印 PASS 返回 0。这里没有调用独立路线入口，不能把这条 PASS 当作 RouteTests 的结论。

```cpp
 335      // 所有检查通过返回成功；任意断言异常都在下方转换为失败提示和退出码。
 336      runExtendedTests();
 337      runAdventureTests();
 338      runEconomyTests();
 339      runStarTests();
 340      std::cout << "PASS: fifteen campaign routes, five feather routes, jump feel, adventure hazards, menu, fullscreen mapping, combat, boss, endless, scoring\n";
 341      return 0;
 342  } catch (const std::exception& e) {
 343      std::cerr << "FAIL: " << e.what() << '\n';
 344      return 1;
```


<a id="f40"></a>
## 40　tests/AdventureTests.cpp · 高路可达性与跳跃行为

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/tests/AdventureTests.cpp) · [回到路线](#route)


### L1–17

ensure 负责失败异常，ticks 把步数变成固定步循环。emptyWorld 先隔离与待测动作无关的危险，便于把结果归因给跳跃逻辑。后面从 L85 开始才改用实际载入的地图。

```cpp
   1  // 联合版本回归：验证真实键盘长按语义、跳跃容错、支线机关以及星羽完整获取路线。
   2  #include "AdventureMechanics.h"
   3  #include "Controls.h"
   4  #include <cmath>
   5  #include <stdexcept>
   6  #include <string>
   8  namespace game {
   9  namespace {
  10  void ensure(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
  11  void ticks(World& w, int count, Input input = {}) { for (int i = 0; i < count; ++i) w.update(input, FixedStep); }
  12  World emptyWorld() {
  13      // 独立物理测试只移除无关危险；完整关卡路线测试使用实际关卡，不移除任何机关。
  14      World w; w.level = Level{}; w.level.platforms = {{0, 550, 275, 90}};
  15      w.level.spawnX = 60; w.level.spawnY = 522; w.level.goal = {-1000, 0, 1, 1};
  16      w.level.checkpoints = {{-1000, 0, 1, 1}}; return w;
```


### L18–25

等待量从 0 到 240 每次加 16，第二次请求可省略或选 18、30、42、54。每种组合都复制起始世界，先等再试，避免失败候选污染下一个。每步重读移动目标中心，减半身宽 12 得角色左缘目标，左右各留 3 的死区。

```cpp
  18  bool reachSky(World& world, int index) {
  19      // 搜索等待和二段跳时机，以真实 WASD 输入抵达指定平台，不改变角色位置或生命。
  20      for (int delay = 0; delay <= 240; delay += 16) {
  21          for (int second : {-1, 18, 30, 42, 54}) {
  22              World candidate = world; ticks(candidate, delay);
  23              for (int t = 0; t < 210 && !candidate.dead; ++t) {
  24                  const auto& target = candidate.level.skyPlatforms[index].body;
  25                  const float destination = target.x + target.w * 0.5f - 12;
```


### L26–34

首步与约定的第二步起跳，保持按住且不用射击或快落。超过十二步且记录的高路编号正确才把副本交还调用者。210 步或死亡终止当前尝试，所有时机失败才返回假。

```cpp
  26              candidate.update({candidate.player.body.x > destination + 3, candidate.player.body.x < destination - 3,
  27                  t == 0 || t == second, false, false, true}, FixedStep);
  28              if (t > 12 && candidate.player.standingSky == index) { world = candidate; return true; }
  32  return false;
```


### L35–47

两个相同初态都只在第一步请求跳跃，差别是前者仅按两步，后者一直按。90 步中取最小 y 作最高点。短跳最高点的 y 反而要大出 35 以上。再直接翻转键表，确认按下与释放都传到 jumpHeld。

```cpp
  35  void runAdventureTests() {
  36      // 第一组：短按 W 的最高点更低，长按保持原有路线高度，松开不会反复截断。
  37      World shortJump = emptyWorld(), fullJump = emptyWorld();
  38      float shortTop = 522, fullTop = 522;
  39      for (int i = 0; i < 90; ++i) {
  40          shortJump.update({false, false, i == 0, false, false, i < 2}, FixedStep);
  41          fullJump.update({false, false, i == 0, false, false, true}, FixedStep);
  42          shortTop = std::min(shortTop, shortJump.player.body.y); fullTop = std::min(fullTop, fullJump.player.body.y);
  44      ensure(shortTop > fullTop + 35, "Short W press must produce a lower jump than holding W");
  45      bool keys[256]{}, previous[256]{}; keys['W'] = true;
  46      ensure(mapControls(keys, previous).jumpHeld, "Keyboard must pass W held state into physics");
  47      keys['W'] = false; ensure(!mapControls(keys, previous).jumpHeld, "Releasing W must reach physics");
```


### L48–58

x=274 靠近出生台边缘。离边六步约 0.05 秒，还能按地面跳留一次；二十步约 0.167 秒，只能用掉空中跳。另将玩家置于即将落地且剩零跳的状态，先按再等七步，向上且留一次说明缓存跨过了落地。

```cpp
  48  // 第二组：离边后短时间仍能地面跳，过期只留空中跳；用完次数后可缓存落地跳。
  49  World edge = emptyWorld(); edge.player.body.x = 274; ticks(edge, 6, {false, true});
  50  edge.update({false, false, true}, FixedStep);
  51  ensure(edge.player.vy < 0 && edge.player.jumpsLeft == 1, "Coyote jump must preserve the air jump");
  52  edge = emptyWorld(); edge.player.body.x = 274; ticks(edge, 20, {false, true});
  53  edge.update({false, false, true}, FixedStep);
  54  ensure(edge.player.jumpsLeft == 0, "After coyote time only the air jump remains");
  55  World buffered = emptyWorld(); buffered.player.body.y = 510; buffered.player.vy = 300;
  56  buffered.player.grounded = false; buffered.player.jumpsLeft = 0;
  57  buffered.update({false, false, true}, FixedStep); ticks(buffered, 7);
  58  ensure(buffered.player.vy < 0 && buffered.player.jumpsLeft == 1, "Pressing W before landing must buffer a jump");
```


### L59–70

设行程 (60,−20)、四秒周期的移动台，初始角色在其右 20。半秒后查搭乘编号与水平相对偏移。起跳后等十二步，编号清掉且横向偏差不足一，说明已释放。静止台另测上升穿透和下落接住。

```cpp
  59  // 第三组：上升穿过单向平台、下落落在顶面，移动平台携带玩家且离开后停止携带。
  60  World mover = emptyWorld(); mover.level.skyPlatforms = {{{40, 500, 100, 16}, 40, 500, 60, -20, 4}};
  61  mover.player.body = {60, 472, 24, 28}; mover.player.standingSky = 0;
  62  ticks(mover, 60);
  63  ensure(mover.player.standingSky == 0 && std::abs(mover.player.body.x - mover.level.skyPlatforms[0].body.x - 20) < 0.1f,
  64      "Moving platform must carry its rider horizontally and vertically");
  65  const float departure = mover.player.body.x; mover.update({false, false, true}, FixedStep); ticks(mover, 12);
  66  ensure(mover.player.standingSky == -1 && std::abs(mover.player.body.x - departure) < 1, "Jumping must release moving-platform attachment");
  67  World oneWay = emptyWorld(); oneWay.level.skyPlatforms = {{{40, 480, 110, 16}, 40, 480}};
  68  oneWay.update({false, false, true}, FixedStep); ticks(oneWay, 25);
  69  ensure(oneWay.player.body.y < 452 && oneWay.player.vy < 0, "One-way platform must allow upward passage");
  70  ticks(oneWay, 65); ensure(oneWay.player.standingSky == 0, "One-way platform must catch a falling player");
```


### L71–77

把四秒周期置于 3.1 秒，超过可站的前三秒。即使手工设回接地与搭乘，下一步也应释放。弹簧另在脚底放置，触发后要求精确 −820、空中还留一跳、已离地。

```cpp
  71  mover.level.skyPlatforms[0].timed = true; mover.elapsed = 3.1f;
  72  mover.player.body = {mover.level.skyPlatforms[0].body.x + 20, mover.level.skyPlatforms[0].body.y - 28, 24, 28};
  73  mover.player.grounded = true; mover.player.standingSky = 0; mover.player.vy = 0; ticks(mover, 1);
  74  ensure(!mover.player.grounded && mover.player.standingSky == -1, "Inactive timed platform must release its rider");
  75  // 第四组：弹簧从上方触发，落刺先预警、再致命，重生恢复机关。
  76  World spring = emptyWorld(); spring.level.springs = {{{60, 542, 30, 8}}}; ticks(spring, 1);
  77  ensure(spring.player.vy == -820 && spring.player.jumpsLeft == 1 && !spring.player.grounded, "Spring must launch and retain an air jump");
```


### L78–84

把落刺放在高路玩家正上方，只推进 finishAdventure 以隔离其他运动。第一步必须预警且未死，最多再试一百步要求致死，复活要回 Idle。

```cpp
  78  World falling = emptyWorld(); falling.health = 1; falling.level.fallingSpikes = {{{60, 150, 24, 32}, 150}};
  79  falling.player.body = {60, 230, 24, 28}; falling.player.grounded = false;
  80  finishAdventure(falling, FixedStep);
  81  ensure(falling.level.fallingSpikes[0].phase == FallingPhase::Warning && !falling.dead, "Falling spike must warn before moving");
  82  for (int i = 0; i < 100 && !falling.dead; ++i) finishAdventure(falling, FixedStep);
  83  ensure(falling.dead, "Falling spike must collide after warning");
  84  falling.respawn(); ensure(falling.level.fallingSpikes[0].phase == FallingPhase::Idle, "Respawn must reset falling spike");
```


### L85–96

注释的“每关”在此实际只循环下标 0–4。原地第 0、36 步跳，落在首高路后右行六步，纵速小于 −700 能区分强弹射与普通跳。后面逐块调用搜索，失败时报告章节和目标高路编号。

```cpp
  85  // 第五组：每关从真实出生点跳上起始高路、踩弹簧，再经后续平台拾取星羽。
  86  for (int chapter = 0; chapter < 5; ++chapter) {
  87      World route; route.load(chapter);
  88      for (int t = 0; t < 180; ++t) {
  89          route.update({false, false, t == 0 || t == 36}, FixedStep);
  90          if (t > 36 && route.player.standingSky == 0) break;
  92      ensure(route.player.standingSky == 0, "High route entrance must be reachable from spawn");
  93      ticks(route, 6, {false, true});
  94      ensure(route.player.vy < -700, "High route must actually use the spring");
  95      for (int platform = 1; platform <= 3; ++platform)
  96          if (!reachSky(route, platform)) throw std::runtime_error("Star route blocked: chapter=" + std::to_string(chapter + 1) + ", platform=" + std::to_string(platform));
```


### L97–111

奖励中心相对左端九像素，减玩家半宽十二得到 x−3。向两侧纠偏直至拾取或死亡。回程读实际第 3 块平台高度，向右至约 590 并快落，要求回到普通地面、脚底误差不足 0.1。失败消息把目标关和坐标拼在一起。

```cpp
  97  // 平台末端跳起触及星羽；按实际位置向奖励中心靠近。
  98  for (int t = 0; t < 100 && !route.level.feathers[0].collected && !route.dead; ++t) {
  99      const float target = route.level.feathers[0].body.x - 3;
 100      route.update({route.player.body.x > target + 2, route.player.body.x < target - 2, t == 0}, FixedStep);
 102  ensure(!route.dead && route.level.feathers[0].collected, "Each actual star route must reach its feather");
 103  // 收集后走出高台右沿并落回存档平台，验证支线有可用出口而非死胡同。
 104  // 存档平台的高度随关卡开局的起伏变化，这里按它当前的实际高度校验落点。
 105  const float landing = route.level.platforms[2].y;
 106  for (int t = 0; t < 180 && !route.dead; ++t) {
 107      route.update({false, route.player.body.x < 590, false, false, true}, FixedStep);
 108      if (route.player.grounded && route.player.standingSky == -1) break;
 110  ensure(!route.dead && route.player.grounded && std::abs(route.player.body.bottom() - landing) < 0.1f,
 111      ("Feather route must rejoin the main checkpoint platform safely: chapter=" + std::to_string(chapter + 1) +
```


### L112–120

至少五百分是奖励下限。死后复活只减一百且探索标志保留。手动再登记编号零仍不应加分，证明计分器本身去重。重开才允许再次领取并清分。

```cpp
 112      " x=" + std::to_string(route.player.body.x) + " bottom=" + std::to_string(route.player.body.bottom())).c_str());
 113  const int score = route.scoring.total(); ensure(score >= 500, "Feather must grant 500 points");
 114  route.die(L"test"); route.respawn();
 115  ensure(route.level.feathers[0].collected && route.scoring.total() == score - 100, "Respawn must preserve feather and deduct 100 points");
 116  route.scoring.collectFeather(0); ensure(route.scoring.total() == score - 100, "Feather cannot award twice");
 117  route.restart(); ensure(!route.level.feathers[0].collected && route.scoring.total() == 0, "Restart must reset feather and score");
```


<a id="f41"></a>
## 41　tests/EconomyTests.cpp · 账户、消费、成长及相关回归

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/tests/EconomyTests.cpp) · [回到目录](#contents) · [回到路线](#route)

[药水](#c41l67) · [备用目录](#c41l120) · [登录预览](#c41l158) · [成长退款](#c41l270) · [衣橱](#c41l348) · [复活成本](#c41l420) · [步长对比](#c41l470)


### L1–26

经济测试需要同时观察内存、文件和物理状态。expect 抛出失败消息，ticks 按固定步数推进。sameParameters 先比组数再逐组比触发距离和速度等参数，后面会分别用它验证同种子重现和复活重抽。

```cpp
   1  // 金币、重生费用与伪随机回归：验证单次领取、原子扣费、耗尽限制和随机参数稳定性。
   2  #include "World.h"
   3  #include "Account.h"
   4  #include "Controls.h"
   5  #include "Combat.h"
   6  #include <windows.h>
   7  #include <fstream>
   8  #include "Menu.h"
   9  #include "DisplayLayout.h"
  10  #include <algorithm>
  11  #include <chrono>
  12  #include <cmath>
  13  #include <set>
  14  #include <stdexcept>
  16  namespace game {
  17  namespace {
  18  void expect(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
  19  void ticks(World& w, int count, Input input = {}) { for (int i = 0; i < count; ++i) w.update(input, FixedStep); }
  20  bool sameParameters(const SpikeActivity& a, const SpikeActivity& b) {
  21      if (a.traps.size() != b.traps.size()) return false;
  22      for (std::size_t i = 0; i < a.traps.size(); ++i)
  23          if (a.traps[i].triggerDistance != b.traps[i].triggerDistance || a.traps[i].extensionSpeed != b.traps[i].extensionSpeed) return false;
  24      return true;
```


### L27–41

进程号拼系统计时作为测试名，降低旧临时档重名概率。取程序父目录尝试建探测目录，成功就删、失败才用临时根。之后按不同前缀隔离多个场景。这些是运行测试时的文件副作用，本册没有执行它们。

```cpp
  27  void runEconomyTests() {
  28          // 玩家昵称隔离、解锁持久化与空昵称验证，测试不接触真实玩家目录。
  29      // 同一进程号可能被系统重复使用，避免读取过去中断测试遗留的档案。
  30      const auto testId = std::to_string(GetCurrentProcessId()) + "-" + std::to_string(GetTickCount64());
  31      // 测试程序旁边的目录可写时优先使用，避免受系统临时目录权限影响。
  32      wchar_t executable[MAX_PATH]{};
  33      GetModuleFileNameW(nullptr, executable, MAX_PATH);
  34      auto testRoot = std::filesystem::path(executable).parent_path();
  35      std::error_code probeError;
  36      const auto probe = testRoot / ("game-probe-" + testId);
  37      if (std::filesystem::create_directory(probe, probeError))
  38          std::filesystem::remove(probe, probeError);
  39      else
  40          testRoot = std::filesystem::temp_directory_path();
  41      const auto folder = testRoot / ("game-profiles-" + testId);
```


### L42–57

在测试目录另写 audio.txt。先关音乐、再只关短音，每次重新读取检查两键互不覆盖。最后把文件截成单个 0，加载后仍须保留上次的真、假组合，证明读取要成对提交。

```cpp
  42  // 音频偏好保存到临时目录，验证重新启动时能还原两个独立开关。
  43  const auto audioFile = folder / "audio.txt";
  44  AudioSettings preferences, reopened;
  45  preferences.music = false;
  46  expect(preferences.save(audioFile), "Audio preference save failed");
  47  reopened.load(audioFile);
  48  expect(!reopened.music && reopened.effects, "Music preference not restored");
  49  preferences.music = true;
  50  preferences.effects = false;
  51  expect(preferences.save(audioFile), "Effects preference save failed");
  52  reopened.load(audioFile);
  53  expect(reopened.music && !reopened.effects, "Effects preference not restored");
  54  std::ofstream(audioFile) << "0";
  55  reopened.load(audioFile);
  56  expect(reopened.music && !reopened.effects, "Truncated audio file partially applied");
  57  std::filesystem::remove(audioFile);
```


### L58–66

空白名应失败。甲默认只开放首关，直接提交第二关必须被拒绝。入账 25 并以两星 600 过首关，乙仍零币只开首关。用第三个对象重登甲，余额、开放数、第一槽星分四项共同证明隔离和持久化。

```cpp
  58  Account firstPlayer, secondPlayer, restored;
  59  expect(!firstPlayer.login(L"   ", folder), "Blank nickname accepted");
  60  expect(firstPlayer.login(L"测试甲", folder), "Cannot create temporary test profile");
  61  expect(firstPlayer.unlocked == 1, "New player must start with one level");
  62  expect(!firstPlayer.complete(1, 3, 100), "Locked level awarded progress");
  63  expect(firstPlayer.earn(25) && firstPlayer.complete(0, 2, 600), "Progress write failed");
  64  expect(secondPlayer.login(L"测试乙", folder) && secondPlayer.coins == 0 && secondPlayer.unlocked == 1, "Profiles mixed");
  65  expect(restored.login(L"测试甲", folder) && restored.coins == 25 && restored.unlocked == 2 &&
  66      restored.bestStars[0] == 2 && restored.bestScores[0] == 600, "Profile reload failed");
```


<a id="c41l67"></a>
### L67–78

新昵称先试无钱购买，再入账 36。两次各减 12，余 12 足够支付第三次却必须因容量拒绝。重登应还剩两瓶。4 首次按下用掉一瓶得三盾，再保持按下既不能产生新事件也不能提前补盾。

```cpp
  67  // 独立昵称验证购买、持久化、实战命中和按键边沿。
  68  Account medicine, loaded;
  69  expect(medicine.login(L"药水测试", folder) && !medicine.buyPotion() && medicine.earn(36), "Potion wallet setup");
  70  expect(medicine.buyPotion() && medicine.coins == 24 && medicine.buyPotion(), "Potion price");
  71  expect(!medicine.buyPotion() && medicine.coins == 12 && medicine.potions == 2, "Potion cap");
  72  expect(loaded.login(L"药水测试", folder) && loaded.potions == 2, "Potion reload");
  73  bool current[256]{}, previous[256]{};
  74  current['4'] = true;
  75  World awake; awake.load(0, false);
  76  expect(potionPressed(current, previous) && awake.tryUsePotion(loaded) && awake.player.stunShields == 3, "Potion activation");
  77  previous['4'] = true;
  78  expect(!potionPressed(current, previous) && !awake.tryUsePotion(loaded) && loaded.potions == 1, "Potion repeat");
```


### L79–93

人工让 Text 与玩家重叠再推进战斗，眩晕为零。向右检查速度仍为 250，等至少六秒还剩两次，验证这是次数而非持续时间。循环在旧盾没用完前尝试补充，再送两次文字，依次剩一、零且未晕。

```cpp
  79  awake.projectiles.push_back({awake.player.body,0,0,2,true,ShotKind::Text,L"NS方程"});
  80  updateCombat(awake, {}, awake.player, FixedStep);
  81  expect(awake.player.stun == 0, "Potion immunity");
  82  Input right{}; right.right = true;
  83  awake.update(right, FixedStep);
  84  expect(std::abs(awake.player.vx - 250.0f) < 0.01f, "Potion speed");
  85  ticks(awake, static_cast<int>(std::ceil(6.0f / FixedStep)));
  86  awake.update(right, FixedStep);
  87  expect(awake.player.stunShields == 2, "Unused shields expired");
  88  for (int remaining = 1; remaining >= 0; --remaining) {
  89      expect(!awake.tryUsePotion(loaded) && loaded.potions == 1, "Active shields allowed refill");
  90      awake.projectiles.push_back({awake.player.body,0,0,2,true,ShotKind::Text,L"NS方程"});
  91      updateCombat(awake, {}, awake.player, FixedStep);
  92      expect(awake.player.stunShields == remaining && awake.player.stun == 0, "Shield count mismatch");
```


### L94–109

下一次文字应造成眩晕，此时不能补药。重开后用第二瓶再死，盾必须归零且库存不能返还。手写版本 5 存档时库存 3 后直接写首关两星 400，其余槽补零。流离开作用域才重读，第六版新增药水不得吞掉旧星数。

```cpp
  94  awake.projectiles.push_back({awake.player.body,0,0,2,true,ShotKind::Text,L"NS方程"});
  95  updateCombat(awake, {}, awake.player, FixedStep);
  96  expect(awake.player.stun > 0 && !awake.tryUsePotion(loaded), "Stun blocks potion");
  97  awake.restart();
  98  expect(awake.tryUsePotion(loaded), "Second bottle");
  99  awake.die(L"测试");
 100  expect(awake.player.stunShields == 0 && loaded.potions == 0, "Potion death reset");
 101  // 模拟版本 5 档案，手雷后的第一组星级与积分不能误读为药水。
 103      std::ofstream old(medicine.path);
 104      old << "5 12 0 1 0 0 0 0 3 2 400";
 105      for (int i = 1; i < static_cast<int>(loaded.bestScores.size()); ++i) old << " 0 0";
 107  expect(loaded.login(L"药水测试", folder) && loaded.potions == 0 && loaded.grenades == 3 &&
 108      loaded.bestScores[0] == 400, "Legacy potion migration");
 109  std::filesystem::remove(medicine.path);
```


### L110–119

进度只有二时回退请求不能凭空开放十一。逐关补到末尾后再回退，重新登录要求上限十一、首星末分和余额仍在。重玩下标十能开十二且更低成绩不覆盖旧值。另一昵称仍无变化，再清理测试文件。

```cpp
 110  // 后期封禁只锁回第十一关，原有纪录与库存保留，重新登录仍可从十一关继续解锁。
 111  expect(restored.returnToChapterEleven() && restored.unlocked == 2, "Ban unlocked new levels");
 112  for (int i = 1; i < 15; ++i) expect(restored.complete(i, 3, 1000), "Prepare late game");
 113  expect(restored.returnToChapterEleven(), "Ban save failed");
 114  Account bannedReload;
 115  expect(bannedReload.login(L"测试甲", folder) && bannedReload.unlocked == 11 && bannedReload.bestStars[0] == 2 &&
 116      bannedReload.bestScores[14] == 1000 && bannedReload.coins == 25, "Ban lost records");
 117  expect(bannedReload.complete(10, 1, 10) && bannedReload.unlocked == 12 && bannedReload.bestStars[10] == 3, "Replay after ban");
 118  expect(secondPlayer.coins == 0 && secondPlayer.unlocked == 1, "Ban affected another profile");
 119  std::filesystem::remove(firstPlayer.path); std::filesystem::remove(secondPlayer.path); std::filesystem::remove(folder);
```


<a id="c41l120"></a>
### L120–139

用同名普通文件挡住首选目录，迫使目录创建失败。指定候选链登录后查备用目录标志和解锁记录能否复读。再删备用目录并用文件占位，入账必须失败、留下 lastSaveFailed 且余额不变，验证失败没有发钱。

```cpp
 120  // 存档目录回退：默认目录不可写时自动换成备用目录，保证通关解锁不会静默丢失。
 121  const auto fallbackRoot = testRoot / ("game-fallback-" + testId);
 122  std::error_code fallbackError;
 123  std::filesystem::create_directories(fallbackRoot, fallbackError);
 124  const auto blocked = fallbackRoot / L"blocked";
 125  { std::ofstream placeholder(blocked, std::ios::trunc); placeholder << 'x'; }   // 用同名文件占位，目录无法建立
 126  const auto fallback = fallbackRoot / L"players";
 127  Account fallbackPlayer;
 128  expect(!fallbackPlayer.loginInDirectories(L"回退甲", {blocked}), "Unwritable profile directory must fail cleanly");
 129  expect(fallbackPlayer.loginInDirectories(L"回退甲", {blocked, fallback}) && fallbackPlayer.directory == fallback &&
 130      fallbackPlayer.fallbackDirectory, "Writable fallback directory must be selected");
 131  expect(fallbackPlayer.complete(0, 2, 450), "Fallback profile save failed");
 132  Account fallbackReload;
 133  expect(fallbackReload.loginInDirectories(L"回退甲", {blocked, fallback}) && fallbackReload.unlocked == 2 &&
 134      fallbackReload.bestStars[0] == 2 && fallbackReload.bestScores[0] == 450, "Fallback profile reload failed");
 135  // 落盘失败必须留下标志供界面提示，而不是每帧静默重试。
 136  std::filesystem::remove_all(fallback, fallbackError);
 137  { std::ofstream blocker(fallback, std::ios::trunc); blocker << 'x'; }
 138  expect(!fallbackReload.earn(10) && fallbackReload.lastSaveFailed && fallbackReload.coins == 0, "Write failure must be reported");
 139  std::filesystem::remove_all(fallbackRoot, fallbackError);
```


### L140–157

为同一昵称制造两份进度不同的文件，显式调开最后修改时间，排除文件系统时间精度造成的相等。按默认优先顺序重新登录，观察读出的是否较新及是否写回可用目录，对照 PlayerSystem.cpp L103、197。

```cpp
 140  // 多份档案并存时取最新写入的一份：沙箱里产生的进度回到普通启动后仍然生效，不会被旧档覆盖。
 141  const auto newestRoot = testRoot / ("game-newest-" + testId);
 142  const auto olderDir = newestRoot / L"older";
 143  const auto newerDir = newestRoot / L"newer";
 144  std::filesystem::create_directories(olderDir, fallbackError); std::filesystem::create_directories(newerDir, fallbackError);
 145  Account olderProfile, newerProfile;
 146  expect(olderProfile.loginInDirectories(L"最新甲", {olderDir}) && olderProfile.complete(0, 1, 100), "Older profile setup failed");
 147  expect(newerProfile.loginInDirectories(L"最新甲", {newerDir}) && newerProfile.complete(0, 3, 900) &&
 148      newerProfile.complete(1, 2, 500), "Newer profile setup failed");
 149  // 显式拉开两份档案的修改时间，避免依赖文件系统时间戳精度。
 150  std::filesystem::last_write_time(olderProfile.path,
 151      std::filesystem::file_time_type::clock::now() - std::chrono::minutes(10), fallbackError);
 152  std::filesystem::last_write_time(newerProfile.path, std::filesystem::file_time_type::clock::now(), fallbackError);
 153  Account mergedProfile;
 154  expect(mergedProfile.loginInDirectories(L"最新甲", {olderDir, newerDir}) && mergedProfile.directory == olderDir &&
 155      mergedProfile.unlocked == 3 && mergedProfile.bestScores[0] == 900 && mergedProfile.bestScores[1] == 500,
 156      "Newest profile must win");
 157  std::filesystem::remove_all(newestRoot, fallbackError);
```


<a id="c41l158"></a>
### L158–174

用测试批次名隔离根目录，先清旧数据，把尚不存在的子目录传给菜单。重置时应空名、默认色零和长度提示。逐字输入新勇者后先查目录仍不存在，再查合法但没有匹配档，外观和徽章仍是新人状态。

```cpp
 158  // 登录界面只读实时预览、角色配色联动、20 字上限、异常拦截与全分辨率坐标换算测试。
 160      const auto loginRoot = testRoot / ("game-login-preview-" + testId);
 161      const auto uncreatedDir = loginRoot / L"never-created";
 162      std::filesystem::remove_all(loginRoot, fallbackError);
 164      // 1. 严禁未确认前写盘：在不存在的候选目录中连续键入与退格，目录与文件均不得被创建。
 165      Menu loginMenu;
 166      loginMenu.resetLogin({uncreatedDir});
 167      expect(loginMenu.loginPreview.empty && loginMenu.loginDisplayPalette() == 0 &&
 168          loginMenu.loginBadgeText() == L"请输入 1–20 字昵称", "Initial empty login preview mismatch");
 169      for (wchar_t ch : std::wstring(L"新勇者")) expect(loginMenu.loginTypeChar(ch, {uncreatedDir}), "Typing valid nickname failed");
 170      expect(!std::filesystem::exists(uncreatedDir, fallbackError), "Read-only login preview must never create directories or files");
 171      expect(!loginMenu.loginPreview.exists && loginMenu.loginPreview.validName &&
 172          loginMenu.loginDisplayPalette() == 0 &&
 173          loginMenu.loginBadgeText() == L"新冒险者档案 · 从第一关启程", "New adventurer preview badge mismatch");
```

|源码行|本行的作用与核对要点|
|---|---|
|L160|批次号隔离预览测试。|
|L161|故意选尚未创建的子目录。|
|L162|清旧测试树避免残留文件伪造成功。|
|L165|新菜单隔离之前输入。|
|L166|指定唯一路径并重置表单。|
|L167|空名必须置空标记且用默认色，防旧外观残留。|
|L168|提示要给出长度范围，可发现误报新档。|
|L169|逐字输入均须接受，可发现正常汉字被过滤。|
|L170|目录仍不存在，可发现预览误写盘。|
|L171|新名合法却未命中，防把新用户判成坏名。|
|L172|仍用默认色，防继承别人装备。|
|L173|徽章须提示首关，可发现误展示旧进度。|


### L175–183

L176 整体设置超过二十字的名字，L177 同时要求截为二十且再键入 A 被拒。L179 换成三个空格，提交必须报空名、账户未就绪、错误文案非空。这里用整体替换构造空白，退格在 L214 测。

```cpp
 175  // 2. 20 字长度硬限制与退格回退为空昵称提示。
 176  loginMenu.loginSetInput(L"一二三四五六七八九十一二三四五六七八九十超", {uncreatedDir});
 177  expect(loginMenu.loginInput.size() == 20 && !loginMenu.loginTypeChar(L'A', {uncreatedDir}),
 178      "Login input must clamp strictly to 20 characters");
 179  loginMenu.loginSetInput(L"   ", {uncreatedDir});
 180  Account rejectedAccount;
 181  expect(loginMenu.submitLogin(rejectedAccount, {uncreatedDir}) == LoginResult::RejectedEmpty &&
 182      !rejectedAccount.ready && !loginMenu.loginError.empty(), "Empty nickname login must be blocked with error message");
```

|源码行|本行的作用与核对要点|
|---|---|
|L176|一次设置21字测试整串截断。|
|L177|只留20且单字追加也失败，覆盖两种入口。|
|L178|标明字符上限失守。|
|L179|用全空格测试去空白后无有效昵称。|
|L180|空账户供检查失败副作用。|
|L181|提交应按空名拒绝，防空白绕过。|
|L182|须未就绪且有错误，可发现失败仍登录或无提示。|


### L184–201

在 profiles 建老玩家档，135 币买编号 1 后余 85，三关分别得 3、2、3 星。只输入“老玩”时必须仍为默认蓝。补“家”才命中，检查配色 7、三关、八星、85 币和整行徽章，验证输入与实时查档同步。

```cpp
 184  // 3. 命中已有存档：实时还原五种合法装备配色与“已通关 X/15 关  |  累计 ★XX  |  金币 XXX”徽章文案。
 185  const auto existingDir = loginRoot / L"profiles";
 186  Account veteran;
 187  expect(veteran.loginInDirectories(L"老玩家", {existingDir}), "Veteran setup login failed");
 188  expect(veteran.earn(135) && veteran.buy(1), "Veteran rose palette purchase failed");
 189  expect(veteran.complete(0, 3, 1200) && veteran.complete(1, 2, 950) && veteran.complete(2, 3, 1500),
 190      "Veteran chapter completions failed");
 191  // 输入前缀时仍视为新档案（深海蓝），补齐最后一个字立即命中老玩家档案并切换为玫瑰红（7）。
 192  loginMenu.resetLogin({existingDir});
 193  loginMenu.loginTypeChar(L'老', {existingDir});
 194  loginMenu.loginTypeChar(L'玩', {existingDir});
 195  expect(!loginMenu.loginPreview.exists && loginMenu.loginDisplayPalette() == 0, "Prefix must not prematurely match full profile");
 196  loginMenu.loginTypeChar(L'家', {existingDir});
 197  expect(loginMenu.loginPreview.exists && loginMenu.loginDisplayPalette() == 7 &&
 198      loginMenu.loginPreview.clearedLevels == 3 && loginMenu.loginPreview.totalStars == 8 &&
 199      loginMenu.loginPreview.coins == 85 &&
 200      loginMenu.loginBadgeText() == L"已通关 3/15 关  |  累计 ★8  |  金币 85",
 201      "Existing profile live preview badge or rose palette mismatch");
```

|源码行|本行的作用与核对要点|
|---|---|
|L185|独立目录放已知档。|
|L186|新账户负责建立基准。|
|L187|确认建档成功，排除后面查无文件。|
|L188|135买玫瑰后余85，建立非默认色。|
|L189|连续写三关不同星分供汇总。|
|L190|任一通关写入失败即停止，避免误判预览。|
|L192|切到真实档目录且清输入。|
|L193|输入前缀首字。|
|L194|再补第二字仍缺最后一字。|
|L195|不能匹配且显示零色，可发现模糊匹配。|
|L196|补齐完整昵称触发刷新。|
|L197|必须命中且穿7号，可发现装备不同步。|
|L198|三关八星，可发现拿解锁数当通关数或漏加星。|
|L199|余额应为85，防读成消费前金额。|
|L200|完整徽章也要一致，可发现数据正确但显示错误。|
|L201|提示定位已存档与玫瑰色联动。|


### L202–216

改穿免费色 1 后重新给同名，必须刷新预览。下标 3 至 14 再通十二关各加一星，所以总数为 20。买编号 0 再减 30，配色 6、余额 55。退格删掉一个字应立刻回默认色及新人提示。

```cpp
 202  // 切换为海盐青（1）或暖阳金（6）以及打通第 15 关后，只读预览均能准确还原。
 203  expect(veteran.equipPalette(1), "Equip sea-salt cyan failed");
 204  loginMenu.loginSetInput(L"老玩家", {existingDir});
 205  expect(loginMenu.loginDisplayPalette() == 1, "Equipped sea-salt cyan preview failed");
 206  for (int c = 3; c < 15; ++c) expect(veteran.complete(c, 1, 500), "Full campaign clear setup failed");
 207  expect(veteran.buy(0), "Buy/equip warm gold failed");
 208  loginMenu.loginSetInput(L"老玩家", {existingDir});
 209  expect(loginMenu.loginPreview.clearedLevels == 15 && loginMenu.loginPreview.totalStars == 20 &&
 210      loginMenu.loginDisplayPalette() == 6 &&
 211      loginMenu.loginBadgeText() == L"已通关 15/15 关  |  累计 ★20  |  金币 55",
 212      "Full 15/15 clear or warm gold preview mismatch");
 213  // 删掉一字变回新昵称，左侧鲸鱼娘配色立即恢复默认深海蓝（0）。
 214  expect(loginMenu.loginTypeChar(L'\b', {existingDir}) && loginMenu.loginDisplayPalette() == 0 &&
 215      loginMenu.loginBadgeText() == L"新冒险者档案 · 从第一关启程", "Backspace must revert preview to default palette");
```

|源码行|本行的作用与核对要点|
|---|---|
|L203|换免费色1须成功，建立装备变化。|
|L204|同名重新查档防沿用旧缓存。|
|L205|应变青色，可发现只认付费色。|
|L206|余十二关各一星，任一失败提示造档失败。|
|L207|买金色须成功，余额再减30。|
|L208|刷新相同名字。|
|L209|满十五关二十星，可发现末关漏计。|
|L210|装备应为6，可发现商品号与色号混用。|
|L211|徽章应显示满关及55币，可发现余额或格式陈旧。|
|L212|失败归到满关金色案例。|
|L214|退格成功且回默认色，防旧装备停留。|
|L215|徽章回新人提示，可发现退格后没查档。|


### L217–224

用普通文件占住候选目录路径，文件不能再被当作目录。给 submitLogin 传入的列表实际上只有这一个路径。检查存储拒绝、账户仍未就绪、错误文案存在，避免把注释中提到的四个目录当成本例逐个验证过的内容。

```cpp
 217  // 4. 四处目录均不可写时阻止登录并保留错误提示；鼠标按压下沉、全屏与三档窗口等比缩放命中精准。
 218  const auto unwritableFile = loginRoot / L"locked-file";
 219  { std::ofstream lockOut(unwritableFile, std::ios::trunc); lockOut << 'x'; }
 220  loginMenu.loginSetInput(L"受阻玩家", {unwritableFile});
 221  Account blockedAccount;
 222  expect(loginMenu.submitLogin(blockedAccount, {unwritableFile}) == LoginResult::RejectedStorage &&
 223      !blockedAccount.ready && !loginMenu.loginError.empty(), "Unwritable directory must reject login and set error text");
```

|源码行|本行的作用与核对要点|
|---|---|
|L218|用文件名阻塞目录路径。|
|L219|写一个字节并在作用域末关闭，确保文件已存在。|
|L220|预览有内容的昵称排除空名分支。|
|L221|准备尚未登录的账户。|
|L222|唯一候选不可用须报存储失败，可发现错误分类。|
|L223|账户保持未就绪且界面有提示，防静默失败。|


### L225–237

六种分辨率覆盖正常比例、宽屏、竖屏。先把开始、退出、输入中心按视口缩放，再反算逻辑点检查命中。若存在左右或上下留边，取内容外恰一像素，应直接拒绝。

```cpp
 225  for (const auto& res : {std::pair<int, int>{960, 640}, {1200, 800}, {1440, 960}, {1920, 1080}, {2560, 1440}, {900, 1600}}) {
 226      const Viewport vp = fitViewport(res.first, res.second);
 227      int lx = -1, ly = -1;
 228      // 验证开始按钮中心 (438, 404)、退出按钮中心 (708, 404) 与输入框中心 (620, 236) 在所有分辨率下精确命中。
 229      expect(vp.mapPoint(vp.x + vp.width * 438 / 960, vp.y + vp.height * 404 / 640, lx, ly) &&
 230          loginMenu.loginHitButton(lx, ly) == 0, "Start button mapping failed across resolutions");
 231      expect(vp.mapPoint(vp.x + vp.width * 708 / 960, vp.y + vp.height * 404 / 640, lx, ly) &&
 232          loginMenu.loginHitButton(lx, ly) == 1, "Exit button mapping failed across resolutions");
 233      expect(vp.mapPoint(vp.x + vp.width * 620 / 960, vp.y + vp.height * 236 / 640, lx, ly) &&
 234          loginMenu.loginHitInput(lx, ly), "Nickname plaque mapping failed across resolutions");
 235      if (vp.x > 0) expect(!vp.mapPoint(vp.x - 1, vp.y + 100, lx, ly), "Horizontal letterbox leaked into login UI");
 236      if (vp.y > 0) expect(!vp.mapPoint(vp.x + 100, vp.y - 1, lx, ly), "Vertical letterbox leaked into login UI");
```


### L238–252

在开始中心按下只记录按钮零，原位松开才允许 LoggedIn，同时检查账户就绪、配色六和按压清空。另按退出中心得到一号和 Exit，最后清理登录测试目录。

```cpp
 238  // 验证鼠标点击下沉与确认登录同步装备配色、点击退出返回 Exit。
 239  loginMenu.loginSetInput(L"老玩家", {existingDir});
 240  loginMenu.loginMouseDown(438, 404);
 241  expect(loginMenu.loginPressedButton == 0, "Mouse press must sink Start Trial button");
 242  Account confirmedAccount;
 243  expect(loginMenu.loginMouseUp(438, 404, confirmedAccount, {existingDir}) == LoginResult::LoggedIn &&
 244      confirmedAccount.ready && loginMenu.settings.playerPalette == 6 && loginMenu.loginPressedButton == -1,
 245      "Mouse click login must load profile and sync player palette");
 246  loginMenu.loginMouseDown(708, 404);
 247  expect(loginMenu.loginPressedButton == 1 &&
 248      loginMenu.loginMouseUp(708, 404, confirmedAccount, {existingDir}) == LoginResult::Exit,
 249      "Mouse click on Exit button must return LoginResult::Exit");
 251  std::filesystem::remove_all(loginRoot, fallbackError);
```


### L253–261

临时账户显式给文件路径。40 买不起 50，余额应不变；买 30 后余十，重复买已拥有只装备。直接从文件读前三项必须为版本六、余额十、低位一，避免只检查内存。

```cpp
 253  // 临时账户与真实用户存档隔离，验证存盘、余额不足、去重购买及菜单返回。
 254  Account wallet; wallet.ready = true;
 255  wallet.path = testRoot / ("game-wallet-test-" + testId + ".txt");
 256  expect(wallet.earn(40) && wallet.coins == 40, "Wallet credit failed");
 257  expect(!wallet.buy(1) && wallet.coins == 40, "Insufficient purchase charged coins");
 258  expect(wallet.buy(0) && wallet.coins == 10 && wallet.owned == 1, "Purchase failed");
 259  expect(wallet.buy(0) && wallet.coins == 10, "Owned item charged twice");
 260  { std::ifstream file(wallet.path); int version, balance, owned; file >> version >> balance >> owned;
 261    expect(version == 6 && balance == 10 && owned == 1, "Account persistence failed"); }
```


### L262–269

账户原余 10，再赚 10 后刚好买一枚，余额归零。使用后要求内存库存为零，再买要失败且余额不变。文件只读版本、余额和所有权三项，未从文件复核投掷库存。最后删除这一测试档。

```cpp
 262  // 手榴弹商店：20 金币一枚，购买/投掷都会落盘，余额不足时不扣款。
 263  expect(wallet.earn(10) && wallet.buyGrenade() && wallet.coins == 0 && wallet.grenades == 1,
 264      "Grenade purchase failed");
 265  expect(wallet.useGrenade() && wallet.grenades == 0, "Grenade consume failed");
 266  expect(!wallet.buyGrenade() && wallet.coins == 0, "Insufficient grenade purchase charged coins");
 267  { std::ifstream file(wallet.path); int version, balance, owned; file >> version >> balance >> owned;
 268    expect(version == 6 && balance == 0 && owned == 1, "Grenade persistence failed"); }
 269  std::filesystem::remove(wallet.path);
```


<a id="c41l270"></a>
### L270–279

用临时路径接好账户。首次领第 1 关白饭后位图为 1，重复领取应失败且仍一点。先花给速度，领第 2 关再花给弹跳。L277–279 按文件头顺序读九项，要求版本 6、位图 3、未花零、两项升级各一、投掷库存零。这里不查后续药水字段。

```cpp
 270  // 养成账目：白饭只记一次、点数可分配、速度/弹跳公式严格线性。
 271  Account grow; grow.ready = true;
 272  grow.path = testRoot / ("game-growth-test-" + testId + ".txt");
 273  expect(grow.awardRice(0) && grow.attributePoints == 1 && grow.riceMask == 1, "Rice award failed");
 274  expect(!grow.awardRice(0) && grow.attributePoints == 1, "Duplicate rice awarded");
 275  expect(grow.spendAttribute(0) && grow.attributePoints == 0 && grow.speedUpgrades == 1, "Speed point spend failed");
 276  expect(grow.awardRice(1) && grow.spendAttribute(1) && grow.jumpUpgrades == 1, "Jump point spend failed");
 277  { std::ifstream file(grow.path); int version, coins, owned, unlocked, mask, points, speed, jump, grenades;
 278    file >> version >> coins >> owned >> unlocked >> mask >> points >> speed >> jump >> grenades;
 279    expect(version == 6 && mask == 3 && points == 0 && speed == 1 && jump == 1 && grenades == 0, "Growth persistence failed"); }
```

|源码行|本行的作用与核对要点|
|---|---|
|L271|模拟已登录以单测成长。|
|L272|指定临时档方便独立读回。|
|L273|首关给一点且最低位置位，可发现错位。|
|L274|重复领取失败且点数不变，防刷点。|
|L275|零号投入速度，余额清零且升一级。|
|L276|第二关再领投一号，确保弹跳独立升级。|
|L277|打开档案声明九个整数字段。|
|L278|按写入顺序读，跳过余额等非目标项。|
|L279|版本六、位图3、两项各一，可发现只改内存未保存。|


### L280–289

再领第三关投速度，退款前总投入 2+1，退款后可用点 3、两项归零。重读时位图仍是二进制 111，证明退点没开放重复领饭。另给世界一、二次升级，用基础值 10 每次加 0.618 得 10.618 和 11.236，浮点误差各小于 0.0005。

```cpp
 280  // 第三次白饭继续投移速，构造“2 移速 + 1 弹跳”；死亡退款应把 3 点全部退回。
 281  expect(grow.awardRice(2) && grow.spendAttribute(0) && grow.speedUpgrades == 2, "Third growth point failed");
 282  expect(grow.resetUpgrades() && grow.attributePoints == 3 &&
 283      grow.speedUpgrades == 0 && grow.jumpUpgrades == 0, "Death refund failed");
 284  { std::ifstream file(grow.path); int version, coins, owned, unlocked, mask, points, speed, jump, grenades;
 285    file >> version >> coins >> owned >> unlocked >> mask >> points >> speed >> jump >> grenades;
 286    expect(version == 6 && mask == 7 && points == 3 && speed == 0 && jump == 0 && grenades == 0, "Refund persistence failed"); }
 287  World growthWorld; growthWorld.setGrowth(1, 2);
 288  expect(std::abs(growthWorld.speedStat - 10.618f) < 0.0005f &&
 289      std::abs(growthWorld.jumpStat - 11.236f) < 0.0005f, "Growth formula failed");
```

|源码行|本行的作用与核对要点|
|---|---|
|L281|第三关再投速度，应有两级。|
|L282|退款成功且三点全返，可发现少退或多退。|
|L283|两项投入同时清空，防重复退款。|
|L284|重新开流排除前一次缓存。|
|L285|沿用相同字段顺序读退款结果。|
|L286|位图7保留、点数3且升级清零，防重登重复领饭。|
|L287|另造世界按速度一次弹跳两次换算。|
|L288|速度接近10.618，可发现倍率或参数顺序错误。|
|L289|弹跳接近11.236，容差0.0005允许浮点舍入。|


### L290–306

无敌下分别调用伤害和普通死亡，死亡计数不能变；force 请求则只记一次。接着创建有活敌且预先登记的断桥，中心落在敌框和平台上，要求敌死亡且原有断桥立刻坍塌。

```cpp
 290  // 无敌只屏蔽普通伤害/死亡，玩家主动结束挑战仍可强制死亡。
 291  World god; god.invincible = true;
 292  god.hurt(L"测试伤害");
 293  expect(!god.dead && god.health == World::MaxHealth, "Invincible damage failed");
 294  god.die(L"测试死亡");
 295  expect(!god.dead && god.deaths == 0, "Invincible death failed");
 296  god.die(L"强制结束", true);
 297  expect(god.dead && god.deaths == 1, "Forced death failed");
 298  // 手榴弹爆炸：范围内敌人死亡，普通地块进入脆弱列表；原本脆弱的地块立即坍塌。
 299  World blast; blast.load(0);
 300  blast.level.enemies.clear();
 301  Enemy target; target.body = {100, 550, 26, 28}; target.alive = true;
 302  blast.level.enemies.push_back(target);
 303  blast.level.fragile.push_back({0});
 304  blast.detonateGrenade(112, 550);
 305  expect(!blast.level.enemies.front().alive, "Grenade enemy kill failed");
 306  expect(blast.level.fragile.front().collapsed, "Grenade fragile collapse failed");
```


### L307–317

对照组没有预先登记，第一次只变脆。再构造两台在 275 处相接，200 起的敌人仅靠左台，263 起宽 26 的敌人跨两台。再触发坍塌，二者都在直接作用范围外，只有失去全部支撑者消失。

```cpp
 307  // 普通平台只转为脆弱平台，不会在爆炸瞬间直接坍塌。
 308  World softened; softened.load(0);
 309  softened.detonateGrenade(112, 550);
 310  expect(!softened.level.fragile.empty() && !softened.level.fragile.front().collapsed,
 311      "Grenade normal platform conversion failed");
 312  // 爆炸半径外的敌人也要随平台消失，另一块平台仍承重的敌人保留。
 313  softened.level.platforms = {{0,550,275,24}, {275,550,100,24}};
 314  softened.level.enemies = {{{200,522,26,28},200,200}, {{263,522,26,28},263,263}};
 315  softened.detonateGrenade(112,550);
 316  expect(!softened.level.enemies[0].alive && softened.level.enemies[1].alive,
 317      "Collapse must remove only enemies that lost support");
```


### L318–337

在 x=350 启动、目标 x=400，最多走十二步，要求目标死亡且飞行结束。末关取首领中心，连续两次后 12−4−4=4、未通关且末台仍实，第三次才归零。最后删除临时档并验证商店有四商品加返回。

```cpp
 318  // 投掷弹道：碰到第一个敌人立即爆炸并击杀，不会继续飞行。
 319  World thrown; thrown.load(0); thrown.level.enemies.clear();
 320  Enemy flyingTarget; flyingTarget.body = {400, 480, 26, 28}; flyingTarget.alive = true;
 321  thrown.level.enemies.push_back(flyingTarget);
 322  thrown.launchGrenade(350, 480, 600, 0);
 323  for (int i = 0; i < 12 && thrown.grenadeActive; ++i) thrown.updateGrenade(FixedStep);
 324  expect(!thrown.grenadeActive && !thrown.level.enemies.front().alive, "Thrown grenade collision failed");
 325  // BOSS 满血 12 点；手榴弹每颗 4 点，必须三颗才能击杀。
 326  World bossBlast; bossBlast.load(14);
 327  const int bossX = static_cast<int>(bossBlast.level.bossBody.x + bossBlast.level.bossBody.w * 0.5f);
 328  const int bossY = static_cast<int>(bossBlast.level.bossBody.y + bossBlast.level.bossBody.h * 0.5f);
 329  bossBlast.detonateGrenade(static_cast<float>(bossX), static_cast<float>(bossY));
 330  bossBlast.detonateGrenade(static_cast<float>(bossX), static_cast<float>(bossY));
 331  expect(bossBlast.platformSolid(bossBlast.level.platforms.size() - 1), "Boss arena lost its floor");
 332  expect(bossBlast.bossHealth == 4 && !bossBlast.won, "Grenade boss damage failed");
 333  bossBlast.detonateGrenade(static_cast<float>(bossX), static_cast<float>(bossY));
 334  expect(bossBlast.bossHealth == 0, "Grenade boss three-hit kill failed");
 335  std::filesystem::remove(grow.path);
 336  Menu shop; shop.selected = 5; shop.activate();
 337  expect(shop.page == Page::Shop && shop.itemCount() == 5, "Shop entry missing");
```


### L338–347

暂存共享钱包再切临时账户，第一次确认只开弹窗。取消应不扣，明确同意才交易，补货可以重复。衣橱另设专属目录与余额，用光标移动对比实际穿戴，区分可预览和可购买。

```cpp
 338  // 使用临时钱包验证弹窗隔离、取消、真实扣款和可重复补货。
 339  const auto previousWallet = account;
 340  account = wallet; account.coins = 40;
 341  shop.click(550,200); expect(shop.shopModal && !shop.confirmPurchase && account.coins==40, "Opening dialog charged coins");
 342  shop.hover(80,180); shop.click(80,180); expect(shop.shopModal && shop.selected==2, "Click leaked through dialog");
 343  shop.back(); expect(!shop.shopModal && shop.page==Page::Shop && account.coins==40, "Cancel changed wallet");
 344  shop.activate(); shop.move(-1); shop.activate(); expect(account.coins==20 && account.grenades==1 && !shop.shopModal, "Keyboard confirm failed");
 345  shop.activate(); shop.click(310,375); expect(account.coins==0 && account.grenades==2, "Restock failed");
 346  expect(shop.activate()==MenuAction::Denied && !shop.shopModal, "Insufficient funds opened dialog");
 347  shop.selected=0; expect(shop.activate()==MenuAction::Owned && !shop.shopModal, "Owned item opened dialog");
```


<a id="c41l348"></a>
### L348–360

建衣橱测试账户，110 币买第一款余 80。删除旧测试钱包文件后用副本替换共享账户，让菜单读到同一组值。打开设置，同步实际配色，点击 (110,314) 后衣橱应选下标 3，代表配色号 6。悬停到 y=484 准备试穿下一款，是否能交易由后续断言检验。

```cpp
 348  // 衣橱使用临时钱包。锁定款能试穿但不能扣费，已购款和免费款都能重新装备。
 349  const auto skinFolder = testRoot / ("game-skins-" + testId);
 350  Account wardrobeAccount;
 351  expect(wardrobeAccount.login(L"换装测试", skinFolder) && wardrobeAccount.earn(110) &&
 352      wardrobeAccount.buy(0), "Wardrobe profile setup failed");
 353  std::filesystem::remove(account.path);
 354  account = wardrobeAccount;
 355  Menu skins;
 356  skins.page = Page::Settings;
 357  skins.settings.playerPalette = account.equippedPalette;
 358  skins.click(110, 314);
 359  expect(skins.page == Page::Skins && skins.selected == 3, "Wardrobe did not select equipped gold");
 360  skins.hover(110, 484);
```

|源码行|本行的作用与核对要点|
|---|---|
|L349|独立目录隔离衣橱购买记录。|
|L350|建换装专用账户。|
|L351|确认登录并入账110，排除余额不足。|
|L352|买零号须成功，预设已穿金色。|
|L353|移除上一测试钱包文件防残留。|
|L354|替换菜单实际访问的共享账户。|
|L355|构造新菜单避免沿用旧光标。|
|L356|直接进入设置隔离主页导航。|
|L357|把账户装备同步给设置。|
|L358|点击衣橱入口的逻辑坐标。|
|L359|要求进入衣橱且选3，可发现把配色号6用作列表号。|
|L360|移到另一款供下一条验证试穿。|


### L361–382

未购配色拒绝且不弹购买窗，仍有八十币、所有权一、装备六。点免费款后账户与菜单都转二，重登仍为二。令 ready 假模拟不可提交，菜单保持原色。恢复后重穿金色不再收费，最后删除测试文件并还原共享账户。

```cpp
 361  expect(skins.selected == 4 && skins.activate() == MenuAction::Denied && !skins.shopModal &&
 362      account.coins == 80 && account.owned == 1 && account.equippedPalette == 6, "Locked skin changed wallet");
 363  skins.click(110, 366);
 364  expect(account.equippedPalette == 2 && skins.settings.playerPalette == 2, "Free skin not equipped");
 365  Account reloadedSkin;
 366  expect(reloadedSkin.login(L"换装测试", skinFolder) && reloadedSkin.equippedPalette == 2 &&
 367      reloadedSkin.coins == 80, "Wardrobe selection did not persist");
 368  // 模拟存档不可用，不应留下只在本次运行中生效的假装备。
 369  account.ready = false;
 370  expect(skins.click(110, 250) == MenuAction::Denied && skins.settings.playerPalette == 2,
 371      "Failed save changed active skin");
 372  account.ready = true;
 373  skins.selected = 2;
 374  skins.move(1);
 375  skins.activate();
 376  expect(account.equippedPalette == 6 && account.coins == 80, "Re-equipping gold charged coins");
 377  skins.click(110, 544);
 378  expect(skins.page == Page::Settings && skins.selected == 1, "Click did not return from wardrobe");
 379  std::filesystem::remove(account.path);
 380  std::filesystem::remove(skinFolder);
 381  account = previousWallet;
 382  shop.selected = 4; shop.activate(); expect(shop.page == Page::Home, "Shop return failed");
```


### L383–406

局内进入时先造一个活动弹窗，第一次 back 只关弹窗，选返回才恢复游玩。无尽复活恢复地图金币和计数资格。里程组比较前进、回头、奖励、复活与重开，只有最远整数米增长才会增加分，重开里程归零。

```cpp
 383  // 局内商店先关闭购买弹窗，再通过返回项恢复游戏。
 384  shop.openPlayShop();
 385  shop.shopModal = true;
 386  shop.back();
 387  expect(shop.page == Page::Shop && !shop.shopModal, "Cancel should stay in shop");
 388  shop.selected = 4;
 389  shop.activate();
 390  expect(shop.page == Page::Playing, "Shop should resume game");
 391  // 无尽重生恢复金币并允许再次计数；闯关重生保留已吃状态。
 392  World refill; refill.load(0, true);
 393  refill.level.coins[0].collected = true; refill.scoring.collectCoin(0);
 394  refill.die(L"刷新金币"); refill.respawn();
 395  expect(!refill.level.coins[0].collected && refill.scoring.coinsCollected() == 0, "Endless coins not reset");
 396  refill.scoring.collectCoin(0);
 397  expect(refill.scoring.coinsCollected() == 1 && refill.scoring.total() == 0, "Reset coin cannot be collected again");
 398  // 无尽以最远距离计分，金币和战斗不加分，重生不扣费也不限制次数。
 399  World distanceWorld; distanceWorld.load(0, true);
 400  distanceWorld.scoring.advanceDistance(100);
 401  distanceWorld.scoring.collectCoin(0); distanceWorld.scoring.defeatEnemy(0);
 402  expect(distanceWorld.scoring.total() == 200 && distanceWorld.scoring.coinsCollected() == 1, "Endless distance-only scoring failed");
 403  distanceWorld.scoring.advanceDistance(50);
 404  for (int i = 0; i < 15; ++i) { distanceWorld.die(L"无限重生"); expect(distanceWorld.respawn(), "Endless respawn limited"); }
 405  expect(distanceWorld.scoring.total() == 200 && distanceWorld.stamina == 10, "Endless respawn charged a fee");
```

```cpp
 406  distanceWorld.restart(); expect(distanceWorld.scoring.total() == 0 && distanceWorld.scoring.distanceMeters == 0, "Endless restart retained distance");
```


### L407–419

同一地图取第零活动组和第一固定组。对固定组持续模拟两秒，要求高度不变且伸长比例零；对活动组同样靠近一步就应大于零。复活可以重抽距离与速度，不能改变固定类型。

```cpp
 407  // 混合类型回归：靠近固定组不伸长，活动组仍响应，重生保持类型。
 408  World mixed; mixed.load(0);
 409  expect(mixed.spikeActivity.traps[0].retractable && !mixed.spikeActivity.traps[1].retractable, "Mixed spike types missing");
 410  const auto fixedIndex = mixed.spikeActivity.traps[1].indices.front();
 411  const auto base = mixed.level.spikes[fixedIndex];
 412  for (int i = 0; i < 240; ++i) mixed.spikeActivity.update(base, mixed.level.spikes, FixedStep);
 413  expect(mixed.spikeActivity.bounds(fixedIndex, base).h == base.h &&
 414      mixed.spikeActivity.traps[1].extension == 0, "Fixed spikes must never extend");
 415  const auto movingIndex = mixed.spikeActivity.traps[0].indices.front();
 416  mixed.spikeActivity.update(mixed.level.spikes[movingIndex], mixed.level.spikes, FixedStep);
 417  expect(mixed.spikeActivity.traps[0].extension > 0, "Moving spikes must still extend");
 418  mixed.die(L"类型复位测试"); mixed.respawn();
 419  expect(!mixed.spikeActivity.traps[1].retractable, "Respawn changed fixed spike type");
```


<a id="c41l420"></a>
### L420–429

第一关十体力、零分、47 币。站三步不赠币，活着请求复活不能收费。右行三十步再等五步应拾两枚得一百，重复编号零不再加。人工加首领奖励抬高分数，保留死亡前数值与随机参数供对照。

```cpp
 420  // 第一组：开局不扣体力、不自动送金币；真实移动收集两枚，每枚 50 分且只领一次。
 421  World w; w.load(0);
 422  expect(w.stamina == 10 && w.scoring.total() == 0 && w.level.coins.size() == 47, "New challenge must start at ten stamina with road coins");
 423  ticks(w, 3); expect(w.scoring.total() == 0, "Spawn must not overlap a coin");
 424  expect(!w.respawn() && w.stamina == 10, "Alive player cannot spend a respawn");
 425  ticks(w, 30, {false, true}); ticks(w, 5);
 426  expect(w.scoring.total() == 100 && w.scoring.coinsCollected() == 2, "Two collected road coins must award exactly 100");
 427  w.scoring.collectCoin(0); expect(w.scoring.total() == 100, "Repeated coin ID must not award twice");
 428  w.scoring.defeatBoss(); const int beforeDeath = w.scoring.total();
 429  const auto beforeRandom = w.spikeActivity;
```


### L430–436

连续死亡两次只记一次，冻结分等于旧值且仍十体力。成功复活变九、减一百，连按不再扣。地刺参数应变化，重复经过已领取区域仍只有两枚，证明世界标志和事件去重同步。

```cpp
 430  w.die(L"扣费测试"); w.die(L"重复死亡");
 431  expect(w.stamina == 10 && w.deaths == 1 && w.scoring.deathScore() == beforeDeath, "Death itself must not spend a respawn");
 432  expect(w.respawn() && w.stamina == 9 && w.scoring.total() == beforeDeath - 100, "Successful respawn must spend exactly one stamina and 100 points");
 433  expect(!w.respawn() && w.stamina == 9, "Double-clicking respawn must not double charge");
 434  expect(!sameParameters(beforeRandom, w.spikeActivity), "A new life must draw fresh group parameters");
 435  ticks(w, 30, {false, true});
 436  expect(w.scoring.coinsCollected() == 2 && w.scoring.total() == beforeDeath - 100, "Collected coins must stay absent after respawn");
```


### L437–448

循环花完剩余九次，最后一次允许扣到零。再死后资格与执行都要拒绝，分数不变。点击时只允许重开。重开同时查体力、币数、分和全部 collected。另测零分复活不会变负及换章清局。

```cpp
 437  // 第二组：最后一点可支付最后一次重生，之后死亡只能重开，所有入口共享限制。
 438  for (int i = 9; i > 0; --i) { w.die(L"消耗体力"); expect(w.respawn() && w.stamina == i - 1, "Each life must consume one remaining respawn"); }
 439  w.die(L"体力已耗尽");
 440  const int exhaustedScore = w.scoring.total();
 441  expect(!w.canRespawn() && !w.respawn() && w.dead && w.stamina == 0 && w.scoring.total() == exhaustedScore, "Exhausted run must reject respawn without extra charges");
 442  expect(deathScreenClick(400, 360, false) == DeathAction::None && deathScreenClick(400, 440, false) == DeathAction::Restart,
 443      "Exhausted death screen must disable revive but allow restart");
 444  w.restart();
 445  expect(w.stamina == 10 && !w.dead && w.scoring.total() == 0 && w.scoring.coinsCollected() == 0 &&
 446      std::none_of(w.level.coins.begin(), w.level.coins.end(), [](const auto& c) { return c.collected; }), "Restart must reset stamina, score and coins");
 447  w.die(L"零分重生"); w.respawn(); expect(w.scoring.total() == 0, "Respawn score cannot become negative");
 448  w.load(1); expect(w.stamina == 10 && w.scoring.total() == 0, "Changing chapter must start a fresh challenge");
```


### L449–457

在尖刺位置插币，让一滴血玩家同一步碰两者，要求死亡、币未取、分为零。随后两个相同种子的世界使用相同加载和复活序列，参数两次都要彼此一致。

```cpp
 449  // 第三组：金币与危险同时触碰时先结算死亡，不让死亡帧获得金币。
 450  World lethal; lethal.load(0); lethal.health = 1; lethal.level.coins.push_back({{185, 522, 16, 16}});
 451  lethal.player.body.x = 185; ticks(lethal, 1);
 452  expect(lethal.dead && !lethal.level.coins.back().collected && lethal.scoring.total() == 0, "Death frame must not collect a coin");
 453  // 第四组：相同种子和操作可重现，新种子覆盖 5–15 的端点，更新过程不重抽参数。
 454  World a(42), b(42); a.load(0); b.load(0);
 455  expect(sameParameters(a.spikeActivity, b.spikeActivity), "Identical seeds must reproduce spike parameters");
 456  a.die(L"test"); b.die(L"test"); a.respawn(); b.respawn();
 457  expect(sameParameters(a.spikeActivity, b.spikeActivity), "Identical respawn sequences must reproduce parameters");
```


### L458–469

种子 1 至 128 逐组检查数值在闭区间 5–15。两个集合都恰有十一种才说明样本覆盖端点与中间值。拷贝前后对比六十步，普通更新不能消耗新的随机参数。

```cpp
 458  std::set<int> distances, speeds;
 459  for (std::uint32_t seed = 1; seed <= 128; ++seed) {
 460      World sample(seed);
 461      for (const auto& trap : sample.spikeActivity.traps) {
 462          expect(trap.triggerDistance >= 5 && trap.triggerDistance <= 15 && trap.extensionSpeed >= 5 && trap.extensionSpeed <= 15,
 463              "Spike distance and speed must stay within inclusive 5–15");
 464          distances.insert(static_cast<int>(trap.triggerDistance)); speeds.insert(static_cast<int>(trap.extensionSpeed));
 467  expect(distances.size() == 11 && speeds.size() == 11, "Seed sample must cover both endpoints and varied values");
 468  const auto original = a.spikeActivity;
 469  ticks(a, 60); expect(sameParameters(original, a.spikeActivity), "Ordinary frames must not reroll spike parameters");
```


<a id="c41l470"></a>
### L470–482

用底座左端减触发距离再减身宽设置边界，多退 0.1 不能触发。恰好在界上分别走六个 1/60 和十二个 1/120，都是 0.1 秒。理论高度 24+速度×60×0.1，实际误差应小于 0.01，同组另一个底座也要等高。

```cpp
 470  // 第五组：边界外不触发、边界内触发；不同时间步的总伸长相同，整组同步。
 471  const auto bases = a.level.spikes;
 472  auto sixty = a.spikeActivity, oneTwenty = a.spikeActivity;
 473  const float distance = sixty.traps[0].triggerDistance;
 474  sixty.update({bases[0].x - distance - 24 - 0.1f, 522, 24, 28}, bases, FixedStep);
 475  expect(sixty.traps[0].phase == SpikePhase::Idle, "Outside the sampled trigger radius must not activate");
 476  const Rect trigger{bases[0].x - distance - 24, 522, 24, 28};
 477  for (int i = 0; i < 6; ++i) sixty.update(trigger, bases, 1.0f / 60);
 478  for (int i = 0; i < 12; ++i) oneTwenty.update(trigger, bases, FixedStep);
 479  const float expectedHeight = 24 + sixty.traps[0].extensionSpeed * 60 * 0.1f;
 480  expect(std::abs(sixty.bounds(0, bases[0]).h - expectedHeight) < 0.01f &&
 481      std::abs(sixty.bounds(0, bases[0]).h - oneTwenty.bounds(0, bases[0]).h) < 0.01f, "Extension speed must use elapsed time, not render frames");
 482  expect(sixty.bounds(0, bases[0]).h == sixty.bounds(1, bases[1]).h, "Neighbors must share randomized extension progress");
```


### L483–493

人工把旧组放在完全伸长的保持期，记录旧参数和币总数，再移到地图末端附近扩图。币应追加而旧币已取标志不丢，无尽不发事件分；组的触发距离、速度、阶段和比例保持。

```cpp
 483  // 第六组：无尽生成追加金币和新组，旧金币、积分和正在伸长的组全部保留。
 484  World endless(7); endless.load(0, true);
 485  endless.scoring.collectCoin(0); endless.level.coins[0].collected = true;
 486  endless.spikeActivity.traps[0].phase = SpikePhase::Holding; endless.spikeActivity.traps[0].extension = 1;
 487  const auto old = endless.spikeActivity.traps[0]; const auto count = endless.level.coins.size();
 488  endless.player.body.x = endless.level.width - 200; endless.extendEndless();
 489  const auto& kept = endless.spikeActivity.traps[0];
 490  expect(endless.level.coins.size() > count && endless.level.coins[0].collected && endless.scoring.total() == 0,
 491      "Endless extension must append coins without duplicating old rewards");
 492  expect(kept.triggerDistance == old.triggerDistance && kept.extensionSpeed == old.extensionSpeed && kept.extension == 1 && kept.phase == old.phase,
 493      "Endless extension must preserve old spike parameters and state");
```


### L494–515

重复扩图十二轮。参考引擎用种子七，先模拟世界构造时教学图消耗的随机数，再一次性构建完整分组。按组比参数、成员编号和类型，再逐刺要求反查得到本组地址，防止扩容后仍引用旧地址。

```cpp
 494  // 用同一个种子从头生成整张图，核对逐段追加后的分组顺序、随机参数和每枚尖刺的归属。
 495  for (int i = 0; i < 12; ++i) {
 496      endless.player.body.x = endless.level.width - 500;
 497      endless.extendEndless();
 499  std::mt19937 referenceSeed(7);
 500  World initial;
 501  initial.spikeActivity.reset(initial.level.spikes, referenceSeed); // 构造世界时先初始化教学地图。
 502  auto reference = SpikeActivity::tutorial(endless.level.spikes);
 503  reference.reset(endless.level.spikes, referenceSeed);
 504  expect(sameParameters(reference, endless.spikeActivity), "Endless growth changed spike random sequence");
 505  for (std::size_t i = 0; i < reference.traps.size(); ++i) {
 506      const auto& actual = endless.spikeActivity.traps[i];
 507      expect(actual.indices == reference.traps[i].indices && actual.retractable == reference.traps[i].retractable,
 508          "Incremental spike groups differ from full layout");
 509      for (auto index : actual.indices)
 510          expect(endless.spikeActivity.groupFor(index) == &actual, "Spike lookup lost its group after growth");
```


<a id="f42"></a>
## 42　tests/ExtendedTests.cpp · 平台限制、旗帜、模拟通行和综合规则

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/tests/ExtendedTests.cpp) · [回到目录](#contents) · [回到路线](#route)

[生命与输入](#c42l380) · [炮台和拳垫](#c42l440) · [开局通行](#c42l488) · [无尽模式](#c42l596) · [十五关与检查点](#c42l673) · [地形差异](#c42l781) · [简化路线](#c42l839) · [末关隔离检查](#c42l883) · [失败诊断](#c42l943)


### L1–27

这里先独立检查生成完的地图，再构造局部战斗，最后做带约束的路线试跑。require 为假会抛异常。按锯轮整个摆动范围加齿尖外沿判断是否覆盖台面，最低点与台面至少相距 80。按脚底差小于 0.1 且水平重合计敌，每台至多一名。

```cpp
   1  // 模式与机关回归测试：验证五关配置、战斗结果、断桥以及真实无尽通行路线。
   2  #include "World.h"
   3  #include "Menu.h"
   4  #include "Account.h"
   5  #include "Combat.h"
   6  #include "Controls.h"
   7  #include "DisplayLayout.h"
   8  #include <stdexcept>
   9  #include <utility>
  10  #include <cmath>
  11  #include <algorithm>
  13  namespace game {
  14  namespace {
  15  void require(bool result, const char* message) { if (!result) throw std::runtime_error(message); }
  16  // 从最终地图逐个平台复核，避免只测试裁剪函数自身。
  17  void checkPlatformLimits(const Level& level) {
  18      // 八个齿尖围绕偏移 12 的圆心旋转，最下端比碰撞盒顶边低 29。
  19      for (const auto& p : level.platforms) {
  20          for (const auto& saw : level.saws)
  21              if (saw.originX + saw.range + 29 > p.x && saw.originX - saw.range - 5 < p.right())
  22                  require(p.y - (saw.body.y + 29) >= 80, "Saw teeth too close to platform");
  23          const auto enemies = std::count_if(level.enemies.begin(), level.enemies.end(), [&](const Enemy& e) {
  24              return e.body.x < p.right() && e.body.right() > p.x && std::abs(e.body.bottom() - p.y) < 0.1f;
```

```cpp
  25  });
  26  require(enemies <= 1, "Patrols stacked on one platform");
```


### L28–44

重新分组并把高路也加入表面列表。near 查水平重合以及台顶上 300 至台底下 4 的交集。每组用布尔并集把下排成员和上排夹击合为一个名额，防止同一夹击重复计数。

```cpp
  28  const auto groups = SpikeActivity::tutorial(level.spikes);
  29  auto surfaces = level.platforms;
  30  for (const auto& sky : level.skyPlatforms) surfaces.push_back(sky.body);
  31  for (std::size_t i = 0; i < surfaces.size(); ++i) {
  32      const Rect p = surfaces[i];
  33      auto near = [&](const Rect& r) {
  34          return r.right() > p.x && r.x < p.right() && r.bottom() >= p.y - 300 && r.y <= p.bottom() + 4;
  36      int total = 0;
  37      for (const auto& group : groups.traps) {
  38          bool present = false;
  39          for (auto index : group.indices) {
  40              present |= near(level.spikes[index]);
  41              for (const auto& trap : level.overheadTraps)
  42                  if (trap.style == TrapStyle::Crusher && trap.linkedSpike == index) present |= near(trap.body);
  44          total += present;
```


### L45–56

独立倒刺逐个计，锯用中心减行程和宽加双行程构造扫过范围。通用循环加激光、炮、拳和落刺。若台号出现在断桥名单，上限为零，否则为二。它直接检查结果，不依赖生成器给出的剩余值。

```cpp
  46  for (const auto& trap : level.overheadTraps)
  47      if (trap.style == TrapStyle::Ceiling) total += near(trap.body);
  48  for (const auto& saw : level.saws)
  49      total += near({saw.originX - saw.range, saw.body.y, saw.body.w + 2 * saw.range, saw.body.h});
  50  auto count = [&](const auto& items) { for (const auto& item : items) total += near(item.body); };
  51  count(level.lasers); count(level.cannons); count(level.fists); count(level.fallingSpikes);
  52  const bool fragile = std::any_of(level.fragile.begin(), level.fragile.end(),
  53      [&](const FragilePlatform& bridge) { return bridge.index == i; });
  54  require(total <= (fragile ? 0 : 2), "Platform hazard budget exceeded");
```


### L57–70

从第二块起查 y 在 240–528，单段上升不超 62、下降不超 65。未凑足三块先跳过。首领最后三块强制等高，其他滑动窗口最高最低差至少 24。这两个断言必须分支，否则跑道必然报错。

```cpp
  57  // 从生成后的主路读取真实台面，跨越开局、扩展与无尽追加边界检查，不含星羽空中支线。
  58  void checkRoadHeights(const Level& level) {
  59      for (std::size_t i = 1; i < level.platforms.size(); ++i) {
  60          const float y = level.platforms[i].y, last = level.platforms[i - 1].y;
  61          require(y >= 240 && y <= 528 && last - y <= 62 && y - last <= 65, "Unreachable road height");
  62          if (i < 2) continue;
  63          const float earlier = level.platforms[i - 2].y;
  64          if (level.boss && i + 1 == level.platforms.size())
  65              require(earlier == last && last == y, "Boss runway must stay flat");
  66          else
  67              require(std::max({earlier, last, y}) - std::min({earlier, last, y}) >= 24, "Three flat road platforms");
```


### L71–84

先要求恰两旗。通过全宽包含和旗底贴面找所属台，验证迭代器后才相减得到编号。保护本台及相邻各一台，首尾限制索引。威胁左右缘必须完全在每个受保护台外侧。

```cpp
  71  // 用实际落脚台及巡逻端点独立验证两种保护：相邻三台全禁，远处同高只禁朝旗帜的炮。
  72  void checkFlagLanes(const Level& level) {
  73      require(level.checkpoints.size() == 2, "Missing campaign checkpoint");
  74      for (const Rect& flag : level.checkpoints) {
  75          auto owner = std::find_if(level.platforms.begin(), level.platforms.end(), [&](const Rect& p) {
  76              return p.x <= flag.x && p.right() >= flag.right() && p.y == flag.bottom();
  77          });
  78          require(owner != level.platforms.end(), "Flag not grounded");
  79          const auto index = static_cast<std::size_t>(owner - level.platforms.begin());
  80          auto check = [&](const Rect& body, float left, float right, int direction) {
  81              for (std::size_t j = index ? index - 1 : 0; j <= std::min(index + 1, level.platforms.size() - 1); ++j) {
  82                  const Rect& deck = level.platforms[j];
  83                  require(right <= deck.x || left >= deck.right(), "Enemy or cannon on checkpoint or neighbor");
```


### L85–93

远处另查同高带及左右 650。方向零的巡逻者不能进入该射界，炮则要求朝远离旗的一侧。敌人传巡逻界加身宽，炮传自身左右。此处对称 650 与 LevelDesign.cpp L682 右侧 686 并不完全相同。

```cpp
  85      if (body.y <= flag.bottom() + 16 && body.bottom() >= flag.bottom() - 56 &&
  86          right >= flag.x - 650 && left <= flag.x + 650)
  87          require((direction < 0 && right < flag.x) || (direction > 0 && left > flag.x),
  88              "Checkpoint inside horizontal firing lane");
  90  for (const auto& e : level.enemies) check(e.body, e.left, e.right + e.body.w, 0);
  91  for (const auto& c : level.cannons) check(c.body, c.body.x, c.body.right(), c.direction);
```


### L94–116

每面旗分形象 1、3 两轮，复制整个世界并统一敌人类型。指定旗后走实际死亡和重生，查接地、横坐标和脚底。记录生命再站 720 步即六秒，死亡、掉血、眩晕任一出现都报告章号、旗序、形象和步数。

```cpp
  94  // 分别模拟文字与双星射界，覆盖重生后首轮攻击和弹丸飞行时间。
  95  void checkFlagRespawnSimulation(const World& base) {
  96      for (std::size_t index = 0; index < base.level.checkpoints.size(); ++index) {
  97          const Rect& flag = base.level.checkpoints[index];
  98          for (int avatar : {1, 3}) {
  99              World sim = base;
 100              for (auto& enemy : sim.level.enemies) enemy.avatar = avatar;
 101              sim.checkpointActive = true;
 102              sim.checkpointIndex = index;
 103              sim.die(L"校验旗帜重生");
 104              require(sim.respawn() && sim.player.grounded && sim.player.body.x == flag.x &&
 105                  sim.player.body.bottom() == flag.bottom(), "Failed to respawn on flag");
 106              const int health = sim.health;
 107              for (int tick = 0; tick < 720; ++tick) {
 108                  sim.update({}, FixedStep);
 109                  if (sim.dead || sim.health != health || sim.player.stun > 0.0f)
 110                      throw std::runtime_error("Unsafe respawn: chapter=" + std::to_string(base.chapter + 1) +
 111                          ", flag=" + std::to_string(index + 1) + ", avatar=" + std::to_string(avatar) +
 112                          ", tick=" + std::to_string(tick));
```


### L117–142

steps 把等待变成固定次数更新。baitNearby 先靠近同层前方刺诱发，再留时间收回。silenceAhead 仅针对活着的形象 1，水平在前方 600 内且高差不超 60 才尝试。每个等待时长都从副本持续按 J，存活且敌已败才覆盖原局。

```cpp
 117  void steps(World& w, int count, Input input = {}) { for (int i = 0; i < count; ++i) w.update(input, FixedStep); }
 118  void baitNearby(World& w) {
 119      // 用真实移动靠近至最小随机触发半径内，不修改陷阱参数或生命状态。
 120      for (const auto& spike : w.level.spikes) {
 121          if (std::abs(w.player.body.bottom() - spike.bottom()) > 1 || spike.x < w.player.body.right() || spike.x - w.player.body.right() > 110) continue;
 122          for (int i = 0; i < 120 && w.player.body.x < spike.x - 28 && !w.dead; ++i) w.update({false, true, false, true}, FixedStep);
 123          steps(w, 200, {false, false, false, true});
 124          for (int i = 0; i < 60 && w.player.body.x > spike.x - 50 && !w.dead; ++i) w.update({true, false, false, true}, FixedStep);
 125          break;
 128  void silenceAhead(World& w) {
 129      // GPT 每 3 秒发射一发字符串弹幕且命中会眩晕，路线规划前先按住 J 击倒同一平台前方的施法者。
 130      // 只在副本里尝试，任何一次尝试中弹身亡都不会污染真实状态。
 131      for (std::size_t index = 0; index < w.level.enemies.size(); ++index) {
 132          if (!w.level.enemies[index].alive || w.level.enemies[index].avatar != 1) continue;
 133          const float dx = w.level.enemies[index].body.x - w.player.body.x;
 134          if (dx <= 0 || dx > 600 || std::abs(w.level.enemies[index].body.y - w.player.body.y) > 60) continue;
 135          for (int frames : {30, 60, 90, 120, 180, 240, 300, 420, 600}) {
 136              World candidate = w;
 137              for (int i = 0; i < frames && !candidate.dead && candidate.level.enemies[index].alive; ++i)
 138                  candidate.update({false, false, false, true}, FixedStep);
 139              if (!candidate.dead && !candidate.level.enemies[index].alive) { w = candidate; break; }
```


### L143–165

眩晕秒数除步长再加一，等状态消失再出发。闯关调用上面辅助函数，无尽分支把前方 600 内所有活敌标死，条件并未限制为注释中的 GPT。清落刺、地刺并重建组，再清炮。因此此段成功只能说明简化场景可走。

```cpp
 143  bool travelTo(World& world, float target) {
 144      // 尝试不同等待和二段跳时机，使用真实物理与危险判定寻找一条可行路线。
 145      // 眩晕期间必须等待恢复后才能尝试下一次跳跃。
 146      if (world.player.stun > 0) steps(world, static_cast<int>(world.player.stun / FixedStep) + 1);
 147      if (!world.endless) {
 148          silenceAhead(world);
 149      } else {
 150          // 无尽模式机关密度高，站桩清怪会改变落刺与锯轮相位；GPT 的字符串弹幕已在专用用例与
 151          // 闯关路线中覆盖，这里只保留地形与机关的通行性验证，因此直接把前方 GPT 标记为已击倒。
 152          // 下落尖刺的预警与伤害由下面的“Falling spike must hit”用例单独覆盖，其余段落差过大时
 153          // 脚本等待窗口太窄，这里同样只保留对地形与其余机关的回归。
 154          for (auto& enemy : world.level.enemies)
 155              if (enemy.alive && enemy.body.x > world.player.body.x &&
 156                  enemy.body.x - world.player.body.x < 600) enemy.alive = false;
 157          world.level.fallingSpikes.clear();
 158          // 伸缩尖刺的伸缩相位与脚本等待时间相互影响，站桩等时机时容易被伸长的尖刺刺中；
 159          // 尖刺伸缩与伤害由尖刺相关用例单独覆盖，这里只保留地形与其余机关的回归。
 160          world.level.spikes.clear();
 161          world.spikeActivity = SpikeActivity::tutorial(world.level.spikes);
 162          // 炮台的扫射弹幕在站立高度上，脚本无法稳定地在两级台阶间找到空中窗口；炮台行为由
 163          // “Cannon must fire horizontally”用例覆盖，这里只保留地形与其余机关的回归。
 164          world.level.cannons.clear();
```


### L166–183

先诱发，再组合六种助跑、每六步一个等待值和八个第二跳时刻。每次复制状态，按正负方向助跑，再等待并射击。最多 240 步，首步和第二时刻起跳，到目标前持续向右。存活、接地且离目标不差四像素才把副本写回。

```cpp
 166  baitNearby(world);
 167  for (int approach : {0, -4, -8, 16, 32, 48}) for (int delay = 0; delay <= 480; delay += 6) {
 168      for (int secondJump : {24, 36, 48, 60, 18, 30, 42, 54}) {
 169          World candidate = world;
 170          // 可在平台上后退起跳，或先走过头顶锯轮/倒刺再跳，保持真实碰撞。
 171          steps(candidate, std::abs(approach), {approach < 0, approach > 0, false, true});
 172          steps(candidate, delay, {false, false, false, true});
 173          for (int tick = 0; tick < 240 && !candidate.dead; ++tick) {
 174              candidate.update({false, candidate.player.body.x < target, tick == 0 || tick == secondJump, true}, FixedStep);
 175              if (!candidate.dead && candidate.player.grounded && candidate.player.body.x >= target - 4) {
 176                  world = candidate; return true;
 181  return false;
```


### L184–197

八轮各生成十五关，不依赖后面路线重试。分别查道路与射界。前两关应空，第三关目标十，其后按整数公式加风暴额外一名。检查的是至少达到目标。缺口异常用下标加一报告关号。

```cpp
 184  void runExtendedTests() {
 185      // 怪物形象会影响危险权重；多次独立生成，仅运行几何断言，不依赖路线重试。
 186      for (int sample = 0; sample < 8; ++sample) {
 187          for (int chapter = 0; chapter < 15; ++chapter) {
 188              const Level layout = Level::campaign(chapter);
 189              checkRoadHeights(layout);
 190              checkFlagLanes(layout);
 191              // 第三关加入断桥和地刺后仍需保留十名巡逻者。
 192              if (chapter < 2) require(layout.enemies.empty(), "Tutorials must not spawn patrols");
 193              const int expected = chapter < 2 ? 0 : (chapter == 2 ? 10 : 6 + chapter * 6 / 14 + (layout.banStorm ? 1 : 0));
 194              if (layout.enemies.size() < static_cast<std::size_t>(expected))
 195                  throw std::runtime_error("Missing safe patrols in chapter " + std::to_string(chapter + 1));
```


### L198–209

人工构造拥挤布局，把主题激光的优先级与成组地刺放在一起。检查剩余地刺、分表、上排数量与联动新编号是否一起变化，再用独立上限函数复核，能发现只删了外框却未更新分数或链接。

```cpp
 198  // 两束主题激光占满第一块平台，整组夹击随地刺移除；第二组分数和引用正确前移。
 199  Level crowded{};
 200  crowded.platforms = {{0,100,100,20},{160,100,100,20}};
 201  crowded.spikes = {{20,80,20,20},{40,80,20,20},{180,80,20,20}};
 202  crowded.spikeScores = {10,20,30};
 203  crowded.overheadTraps = {{{20,40,20,20},TrapStyle::Crusher,0},{{180,40,20,20},TrapStyle::Crusher,2}};
 204  crowded.lasers = {{{10,30,8,70}},{{70,30,8,70}}};
 205  crowded.limitPlatformHazards(3);
 206  require(crowded.lasers.size() == 2 && crowded.spikes.size() == 1 &&
 207      crowded.spikeScores == std::vector<int>{30} && crowded.overheadTraps.size() == 1 &&
 208      crowded.overheadTraps.front().linkedSpike == 0, "Crusher pruning split a group or broke indices");
 209  checkPlatformLimits(crowded);
```


### L210–224

一基 n 映射到 campaign(n−1)。先验形象 0–3 再访问 seen。GPT 不能早于五，Gemini 不能早于十，Claude 不能早于十一，十起禁 Grok。随后反向检查必出的代表关，防止完全不生成也通过“不能太早”。

```cpp
 210  // 按真实关号检查所有投放路径，首秀和星级目标必须出现，不能靠多抽几次碰运气。
 211  for (int n = 1; n <= 15; ++n) {
 212      const Level level = Level::campaign(n - 1);
 213      bool seen[4]{};
 214      for (const auto& e : level.enemies) {
 215          require(e.avatar >= 0 && e.avatar < 4, "Unknown enemy");
 216          seen[e.avatar] = true;
 218      if (n < 5) require(!seen[1], "Early GPT");
 219      if (n < 10) require(!seen[3], "Early Gemini");
 220      if (n < 11) require(!seen[0], "Early Claude");
 221      if (n >= 10) require(!seen[2], "Late Grok");
 222      if (n == 5 || n == 13 || n == 15) require(seen[1], "Missing GPT");
 223      if (n == 10) require(seen[3], "Missing Gemini");
 224      if (n == 11 || n == 12 || n == 15) require(seen[0], "Missing Claude");
```


### L225–235

教学关有地刺，无上排和桥。三到八要求桥与刺，四到八要求光，八九还检查复用。按关号依次禁止提前出现光、炮、拳、落刺，八必须真有落刺。

```cpp
 225  if (n == 1) require(!level.spikes.empty() && level.overheadTraps.empty() && level.fragile.empty(), "Tutorial hazards");
 226  // 复用前面学过的机关，同时检查新机关不会提前出现。
 227  if (n >= 3 && n <= 8) require(!level.fragile.empty() && !level.spikes.empty(), "Missing bridge or spikes");
 228  if (n >= 4 && n <= 8) require(!level.lasers.empty(), "Missing laser");
 229  if (n == 8) require(!level.fists.empty(), "Missing fist after debut");
 230  if (n == 9) require(!level.fallingSpikes.empty() && !level.fists.empty(), "Missing earlier traps");
 231  if (n < 4) require(level.lasers.empty(), "Early laser");
 232  if (n < 6) require(level.cannons.empty(), "Early cannon");
 233  if (n < 7) require(level.fists.empty(), "Early fist");
 234  if (n < 8) require(level.fallingSpikes.empty(), "Early falling spike");
 235  if (n == 8) require(!level.fallingSpikes.empty(), "Missing falling spike");
```


### L236–258

第十关锯和炮都得存在。逐台按锯原点、炮左端标出危险台，编号差至少四。危险台与下一台都不能覆盖巡逻区。九以前不得有锯，只有十一应有专用 hint。

```cpp
 236  // 第十关检查最终生成结果，包含旗帜选址后的敌人迁移。
 237  if (n == 10) {
 238      require(!level.saws.empty() && !level.cannons.empty(), "Missing valley hazards");
 239      int lastHazard = -4;
 240      for (int i = 0; i < static_cast<int>(level.platforms.size()); ++i) {
 241          const auto& p = level.platforms[i];
 242          bool hazard = false;
 243          for (const auto& saw : level.saws)
 244              if (saw.originX >= p.x && saw.originX < p.right()) hazard = true;
 245          for (const auto& gun : level.cannons)
 246              if (gun.body.x >= p.x && gun.body.x < p.right()) hazard = true;
 247          if (hazard) {
 248              require(i - lastHazard >= 4, "Valley hazards too close together");
 249              lastHazard = i;
 251          if (i - lastHazard <= 1)
 252              for (const auto& e : level.enemies)
 253                  require(e.right + e.body.w <= p.x || e.left >= p.right(), "Valley recovery zone occupied");
 256  if (n < 9) require(level.saws.empty(), "Early saw");
 257  require((levelInfo(n - 1).hint[0] != 0) == (n == 11), "Unexpected chapter hint");
```


### L259–278

清掉环境干扰，用远距离和高差检查封禁弹的方向、形态等结果。再把形象换成 GPT，贴身不能按普通接触伤害结算。另一场景设固定敌与玩家同高、相距三百，便于隔离发射时钟。

```cpp
 259  // Claude 在旧射程以外且存在高度差时仍能朝玩家甩出放大图片。
 260  World ranged; ranged.level.platforms.clear(); ranged.level.spikes.clear(); ranged.level.overheadTraps.clear();
 261  ranged.player.body = {800,200,24,28};
 262  ranged.level.enemies = {{{100,100,26,28},100,150,0,1,true,0,4.0f}};
 263  updateCombat(ranged,{},ranged.player,FixedStep);
 264  require(ranged.projectiles.size() == 1 && ranged.projectiles[0].kind == ShotKind::Ban && ranged.projectiles[0].vx > 0 && ranged.projectiles[0].vy > 0, "Claude ranged throw missing");
 265  require(ranged.projectiles[0].body.w == BanWidth && ranged.projectiles[0].body.h == BanHeight, "Ban image collision size mismatch");
 266  World ban; ban.level.enemies.clear(); ban.player.body = {50,200,24,28}; ban.hurtCooldown = 1;
 267  ban.projectiles.push_back({ban.player.body,0,0,2,true,ShotKind::Ban});
 268  updateCombat(ban, {}, ban.player, FixedStep);
 269  require(ban.dead && ban.health == 0 && ban.banPending, "Ban must bypass health and immunity");
 270  // GPT 只有远程弹幕攻击：贴身接触不扣血，每 3 秒一发、弹速 260，命中只眩晕 2 秒。
 271  World gptTouch; gptTouch.level.platforms.clear(); gptTouch.level.spikes.clear(); gptTouch.level.overheadTraps.clear();
 272  gptTouch.player.body = {100,200,24,28};
 273  gptTouch.level.enemies = {{{100,200,26,28},80,120,0,1,true,1,0.0f}};
 274  updateCombat(gptTouch, {}, gptTouch.player, FixedStep);
 275  require(!gptTouch.dead && gptTouch.health == World::MaxHealth, "GPT must not hurt on contact");
 276  World gptShot; gptShot.level.platforms.clear(); gptShot.level.spikes.clear(); gptShot.level.overheadTraps.clear();
 277  gptShot.player.body = {400,200,24,28};
 278  gptShot.level.enemies = {{{100,200,26,28},80,120,0,1,true,1,0.0f}};
```


### L279–296

两轮都先清弹表，前 359 步逐步要求为空，第 360 步应恰一发；120 步一秒所以是三秒。随后验水平速度 260、敌对、Text 和非空文案。用与玩家重合的文字强制命中，应给两秒眩晕但不扣血。

```cpp
 279  // 固定步长每秒 120 帧，首发和下一发都要等满 360 帧。
 280  for (int volley = 0; volley < 2; ++volley) {
 281      gptShot.projectiles.clear();
 282      for (int frame = 1; frame < 360; ++frame) {
 283          updateCombat(gptShot, {}, gptShot.player, FixedStep);
 284          require(gptShot.projectiles.empty(), "GPT fired before three seconds");
 286      updateCombat(gptShot, {}, gptShot.player, FixedStep);
 287      require(gptShot.projectiles.size() == 1, "GPT must fire once every three seconds");
 289  require(gptShot.projectiles.size() == 1 && gptShot.projectiles[0].vx == 260.0f && gptShot.projectiles[0].hostile,
 290      "GPT shot must be faster than the old 130 pixels per second");
 291  require(gptShot.projectiles[0].kind == ShotKind::Text && !gptShot.projectiles[0].text.empty(),
 292      "GPT must fire a text string");
 293  World stun; stun.player.body = {50,200,24,28};
 294  stun.projectiles.push_back({stun.player.body,0,0,2,true,ShotKind::Text,L"局部光滑性猜想"});
 295  updateCombat(stun, {}, stun.player, FixedStep);
 296  require(stun.player.stun == World::GptStunSeconds && stun.health == World::MaxHealth, "GPT must stun for two seconds without damage");
```


### L297–314

再做首击后等待六十步，保存剩余时间后第二次命中，要求不续时。普通敌弹对照应死且无眩晕。眩晕中发移动请求，x 不变但计时下降；把人放回安全台面等 241 步，再向右应能移动。

```cpp
 297  // 连续字符串弹幕不得无限续期眩晕：已在眩晕中命中只保留原本的剩余时间。
 298  World chain; chain.player.body = {50,200,24,28};
 299  chain.projectiles.push_back({chain.player.body,0,0,2,true,ShotKind::Text,L"NS方程"});
 300  updateCombat(chain, {}, chain.player, FixedStep);
 301  steps(chain, 60);
 302  const float remaining = chain.player.stun;
 303  chain.projectiles.push_back({chain.player.body,0,0,2,true,ShotKind::Text,L"NS方程"});
 304  updateCombat(chain, {}, chain.player, FixedStep);
 305  require(chain.player.stun <= remaining && !chain.dead, "Another string hit must not refresh an ongoing stun");
 306  World plain; plain.player.body = {50,200,24,28};
 307  plain.projectiles.push_back({plain.player.body,0,0,2,true});
 308  updateCombat(plain, {}, plain.player, FixedStep);
 309  require(plain.dead && plain.player.stun == 0, "Non-text enemy bullets must still hurt instead of stunning");
 310  const float oldX = stun.player.body.x; stun.update({false,true,true,true},FixedStep);
 311  require(stun.player.body.x == oldX && stun.player.stun < World::GptStunSeconds, "Stun must block movement and count down");
 312  stun.player.body = {60,522,24,28}; stun.player.vy = 0;
 313  steps(stun, 241); require(stun.player.stun == 0 && !stun.dead, "Stun must end after two seconds");
 314  stun.update({false,true},FixedStep); require(stun.player.body.x > 60, "Movement did not resume after stun");
```


### L315–338

近战形象用接近触发的时钟测试实际受击。随后从真实第十关确认 Gemini 形象，再改变玩家高度与所在侧检查双星。不能只检查数量，还要查同发组号、颜色与横速随方向为正负 155。

```cpp
 315  World axe; axe.player.body = {60,200,24,28};
 316  axe.level.enemies = {{{80,200,26,28},70,100,0,1,true,2,1.4f}};
 317  updateCombat(axe,{},axe.player,FixedStep);
 318  require(axe.dead && axe.health == 0, "Grok axe must kill a one-health player");
 319  // 第十关起出现的 Gemini 仍发射交织双星。
 320  World gemWait; gemWait.level.platforms.clear(); gemWait.level.spikes.clear(); gemWait.level.overheadTraps.clear();
 321  gemWait.player.body = {400,200,24,28};
 322  gemWait.level.enemies = {{{100,200,26,28},80,120,0,1,true,3,GeminiFireInterval - 0.1f}};
 323  updateCombat(gemWait, {}, gemWait.player, FixedStep);
 324  require(gemWait.projectiles.empty(), "Gemini must wait full interval before firing a star");
 325  World gemFire; gemFire.level.platforms.clear(); gemFire.level.spikes.clear(); gemFire.level.overheadTraps.clear();
 326  // 玩家在不同高度和方位时，每次都向对应一侧发射反相位双星。
 327  static_assert(GeminiFireInterval == 2.6f && GeminiChargeSeconds == 0.60f);
 328  for (int direction : {-1, 1}) {
 329      gemFire.projectiles.clear();
 330      gemFire.player.body = {300.0f + direction * 200, 150, 24, 28};
 331      gemFire.level.enemies = {{{300,200,26,28},280,320,0,1,true,3,GeminiFireInterval}};
 332      updateCombat(gemFire, {}, gemFire.player, FixedStep);
 333      require(gemFire.projectiles.size() == 2, "Gemini must launch a star pair");
 334      gemFire.level.enemies.clear();
 335      const auto& gold = gemFire.projectiles[0];
 336      const auto& pink = gemFire.projectiles[1];
 337      require(gold.accent == 0 && pink.accent == 1 && gold.volley == pink.volley &&
```

```cpp
 338  gold.vx == direction * 155 && pink.vx == gold.vx, "Twin star launch");
```


### L339–360

在无阻挡副本检验接近五秒时星仍在。另一组观察四分之一周期的峰值，比较上星底到下星顶的空隙至少为身高 28。对一个方向再走四分之一周期回交点，复制目标框后才 push_back，避免扩容使先前引用失效。用零 dt 只测交叠，交点应清两颗，分开时留一颗。

```cpp
 339  // 在无障碍路线验证两颗星接近五秒时仍存活，随后一起到期。
 340  World flight = gemFire;
 341  flight.level.platforms.clear();
 342  flight.player.body.y = 0;
 343  updateCombat(flight, {}, flight.player, 4.98f);
 344  require(flight.projectiles.size() == 2, "Twin stars expired early");
 345  updateCombat(flight, {}, flight.player, 0.02f);
 346  require(flight.projectiles.empty(), "Twin stars exceeded five seconds");
 347  // 模拟站在实体平台上发射，四分之一周期后中缝应能容纳玩家。
 348  gemFire.level.platforms = {{0,228,1000,24}};
 349  updateCombat(gemFire, {}, gemFire.player, GeminiStarPeriod / 4 - FixedStep);
 350  require(gemFire.projectiles.size() == 2 && std::abs(gold.body.y - pink.body.y - 52) < 0.01f &&
 351      gold.body.y - pink.body.bottom() >= 28, "Twin stars must leave a passable opening");
 352  if (direction == 1) {
 353      // 在半周期交点同时拦截两颗；另一侧的用例在波峰只拦截一颗。
 354      updateCombat(gemFire, {}, gemFire.player, GeminiStarPeriod / 4);
 356  const Rect target = gold.body;
 357  gemFire.projectiles.push_back({target,0,0,1,false});
 358  updateCombat(gemFire, {}, gemFire.player, 0);
 359  require(gemFire.projectiles.size() == (direction == 1 ? 0u : 1u), "Twin star interception");
```


### L361–379

故意让敌星先入队，两弹和玩家都重叠。只要拦截先于伤害，两弹就消失而生命和分不变。单独星体命中应普通死亡且不封禁；直接把形象 3 放同位，再确认侧碰也致命。

```cpp
 361  // 星弹先入队且已接触玩家，普通子弹应优先抵消它，无伤且无分。
 362  World intercept;
 363  intercept.player.body = {50,200,24,28};
 364  const int hp = intercept.health, initialScore = intercept.scoring.total();
 365  intercept.projectiles = {{intercept.player.body,0,0,2,true,ShotKind::Star},
 366      {intercept.player.body,0,0,2,false,ShotKind::Normal}};
 367  updateCombat(intercept, {}, intercept.player, FixedStep);
 368  require(intercept.projectiles.empty() && !intercept.dead && intercept.health == hp &&
 369      intercept.scoring.total() == initialScore, "Star interception must consume both shots without damage or score");
 370  World gemHit; gemHit.level.enemies.clear(); gemHit.player.body = {50,200,24,28};
 371  gemHit.projectiles.push_back({gemHit.player.body,0,0,2,true,ShotKind::Star,L"",1});
 372  updateCombat(gemHit, {}, gemHit.player, FixedStep);
 373  require(gemHit.dead && gemHit.health == 0 && !gemHit.banPending,
 374      "Gemini star hit must kill normally without wiping campaign progress");
 375  World gemTouch; gemTouch.level.platforms.clear(); gemTouch.level.spikes.clear(); gemTouch.level.overheadTraps.clear();
 376  gemTouch.player.body = {100,200,24,28};
 377  gemTouch.level.enemies = {{{100,200,26,28},80,120,0,1,true,3,0.0f}};
 378  updateCombat(gemTouch, {}, gemTouch.player, FixedStep);
 379  require(gemTouch.dead && gemTouch.health == 0, "Gemini side contact must hurt player");
```


<a id="c42l380"></a>
### L380–386

L381–385 先检查初始一滴血，第一次受击立即死，第二次不能重复计数。复活恢复这一滴并把冷却清零。体力决定还能复活几次，和血量是两套字段。

```cpp
 380  // 一滴血、致命伤害和重生恢复均由独立血量系统管理。
 381  World blood; require(blood.health == 1, "Initial health must be one");
 382  blood.hurt(L"测试受伤");
 383  require(blood.health == 0 && blood.dead && blood.deaths == 1, "Single hit must kill");
 384  blood.hurt(L"重复死亡"); require(blood.deaths == 1, "Death must be idempotent");
 385  blood.respawn(); require(blood.health == 1 && blood.hurtCooldown == 0, "Respawn must restore health");
```


### L387–400

先只把当前帧的 W、A、S 置真，检查跳跃请求、左行、没有右行和快落四项。给上一帧也补 W 后请求要消失。再换成 D、J 检查右行与连续射击。最后同时给空格、左右方向键和 Z，确保旧键位不会触发左右或跳跃。这里还未调用物理更新。

```cpp
 387  // 输入回归：W 单次起跳、A/D 左右、S 快落，旧方向键和空格不再操纵角色。
 388  bool keys[256]{}, previous[256]{};
 389  keys['W'] = keys['A'] = keys['S'] = true;
 390  auto controls = mapControls(keys, previous);
 391  require(controls.jump && controls.left && !controls.right && controls.fastFall, "WASD mapping must match platform controls");
 392  previous['W'] = true;
 393  require(!mapControls(keys, previous).jump, "Holding W must not repeatedly jump");
 394  keys['W'] = keys['A'] = keys['S'] = false;
 395  keys['D'] = keys['J'] = true;
 396  require(mapControls(keys, previous).right && mapControls(keys, previous).shoot, "D and J must support held movement and shooting");
 397  keys['D'] = keys['J'] = false;
 398  keys[32] = keys[37] = keys[39] = keys['Z'] = true;
 399  controls = mapControls(keys, previous);
 400  require(!controls.left && !controls.right && !controls.jump, "Legacy gameplay bindings must not trigger movement or jump");
```


### L401–407

L402 只传前三项，jumpHeld 沿用默认 true。先跳再空走 10 步让脚离开地面，此时按 S 后的 vy 才不会立即因碰撞清零。L405 要求至少 600 px/s，持续 60 步还必须被 y=550 的地面接住。没有在同一个模拟步测试新跳与快落的优先级。

```cpp
 401  World fall;
 402  fall.update({false, false, true}, FixedStep);
 403  steps(fall, 10); // 先离开地面，再验证空中快落速度，避免同一步已经落地归零。
 404  fall.update({false, false, false, false, true}, FixedStep);
 405  require(fall.player.vy >= 600, "S must start a fast downward movement in the air");
 406  steps(fall, 60, {false, false, false, false, true});
 407  require(fall.player.grounded && fall.player.body.bottom() == 550, "Fast fall must still collide with platforms");
```


### L408–419

宽屏、竖屏都用 Viewport 检查比例、中心位置和留边拒绝。有效点才应写出逻辑坐标，不能把边缘黑色区域折算成菜单可点范围。

```cpp
 408  // 显示回归：宽屏和竖屏保持比例，黑边不触发点击，菜单与死亡按钮坐标正确。
 409  for (const auto& size : {std::pair<int,int>{1920,1080}, {1600,900}, {900,1600}, {960,640}}) {
 410      const auto viewport = fitViewport(size.first, size.second);
 411      require(viewport.width * 2 == viewport.height * 3, "Viewport must maintain 3:2 aspect ratio");
 412      int x = -1, y = -1;
 413      require(viewport.mapPoint(viewport.x + viewport.width / 2, viewport.y + viewport.height / 2, x, y) && x == 480 && y == 320,
 414          "Fullscreen center must map to logical center");
 415      require(!viewport.mapPoint(viewport.x - 1, viewport.y, x, y), "Letterbox must not trigger buttons");
 416      require(viewport.mapPoint(viewport.x + viewport.width * 400 / 960, viewport.y + viewport.height * 360 / 640, x, y) &&
 417          deathScreenClick(x, y) == DeathAction::Respawn, "Scaled death button must remain clickable");
 419  require(Menu{}.settings.windowSize == 3, "Game must default to fullscreen");
```


### L420–439

按关号构造地图，先核对前五关名称、主题与特征机关，再遍历新章节确认主题与实体数据合法。选关界面逐项生成文案，尤其覆盖旧五项数组之外的章节，避免扩展后读越界。

```cpp
 420  // 第一组：五关名称、背景索引和专属机关完整，无尽入口不经过关卡选择。
 421  const wchar_t* names[]{L"小试牛刀", L"断桥危机", L"敌人来袭", L"小心激光", L"终章：瘫坐眩晕"};
 422  for (int i = 0; i < 5; ++i) {
 423      World w; w.load(i);
 424      require(w.level.theme == i && w.level.name.find(names[i]) != std::wstring::npos, "Five chapters must have exact names and distinct themes");
 425      require(!w.dead && !w.won && w.player.body.x == 60, "Loading a chapter must start cleanly");
 427  // 新章节保持主题循环、地图递增，所有敌人形象均来自三选一。
 428  for (int i = 0; i < 15; ++i) {
 429      World expanded; expanded.load(i);
 430      require(expanded.chapter == i && expanded.level.width > 3600, "Expanded chapter missing");
 431      for (const auto& enemy : expanded.level.enemies) require(enemy.avatar >= 0 && enemy.avatar < 4, "Invalid AI monster");
 433  Menu cards; cards.page = Page::Levels;
 434  // 覆盖所有卡片文字，防止扩充关卡后旧名称数组发生越界。
 435  for (int i = 0; i < 15; ++i)
 436      require(cards.itemText(i) == std::to_wstring(i + 1) + L" 关", "Level card title invalid");
 437  require(cards.itemText(15) == L"返回游戏模式", "Back card title invalid");
 438  require(cards.itemText(-1).empty() && cards.itemText(16).empty(), "Invalid card index accepted");
 439  cards.selected = 0; cards.hover(165,211); require(cards.selected == 0, "Card gap changed selection");
```


<a id="c42l440"></a>
### L440–450

取第六关首座炮台的副本算安全位置，再直接改世界里的计时器，让它只差一步就发射。传入移动前快照和空输入，先查角色没有死亡，再查弹丸非空、敌对、纵速零且向左。复活后旧弹与炮台时钟都要清零。

```cpp
 440  // 定时炮台必须水平发射；重生会清除弹丸与发射计时。
 441  World cannon; cannon.load(5);
 442  require(!cannon.level.cannons.empty(), "Chapter six cannon missing");
 443  const auto gun = cannon.level.cannons.front();
 444  cannon.player.body = {gun.body.x - 200, gun.body.y - 100, 24, 28};
 445  cannon.level.cannons.front().timer = gun.period - FixedStep;
 446  const Player beforeGun = cannon.player;
 447  require(updateCombat(cannon, {}, beforeGun, FixedStep), "Cannon update killed distant player");
 448  require(!cannon.projectiles.empty() && cannon.projectiles.back().hostile && cannon.projectiles.back().vy == 0 && cannon.projectiles.back().vx < 0, "Cannon must fire horizontally");
 449  cannon.die(L"测试复位"); cannon.respawn();
 450  require(cannon.projectiles.empty() && cannon.level.cannons.front().timer == 0, "Cannon reset failed");
```


### L451–459

取第七关第一块拳垫，玩家顶点放到底边上方 28 px 并强制接地。仅调用一次战斗更新，期望 vy 为 −900 px/s、离地且计时大于 1 秒。死亡再复活后计时须归零。注释还提到防连发，这里没有在冷却中再踩一次。

```cpp
 451  // 隐藏拳头脚踩即弹飞，冷却期间不能连续触发，重生重新隐藏。
 452  World punch; punch.load(6); require(!punch.level.fists.empty(), "Chapter seven fist missing");
 453  const auto pad = punch.level.fists.front().body;
 454  punch.player.body = {pad.x, pad.bottom() - 28, 24, 28}; punch.player.grounded = true;
 455  const Player beforePunch = punch.player;
 456  require(updateCombat(punch, {}, beforePunch, FixedStep), "Fist update failed");
 457  require(punch.player.vy == -900 && !punch.player.grounded && punch.level.fists.front().timer > 1, "Fist did not launch player");
 458  punch.die(L"测试复位"); punch.respawn();
 459  require(punch.level.fists.front().timer == 0, "Fist did not hide on respawn");
```


### L460–467

模式页下标 1 应直接返回 Start 并进入无尽。回首页再把选关游标设为 4，记录旧解锁数。未解锁时应拒绝，改为已开五关后应启动第五关且退出无尽。末行恢复旧值，避免全局账户影响后续检查。

```cpp
 460  Menu menu; menu.page = Page::Modes; menu.selected = 1;
 461  require(menu.activate() == MenuAction::Start && menu.endlessMode, "Endless mode must start directly");
 462  menu.home(); menu.page = Page::Levels; menu.selected = 4;
 463  const int oldUnlocked = account.unlocked;
 464  require(menu.activate() == MenuAction::None, "Locked chapter must reject activation");
 465  account.unlocked = 5;
 466  require(menu.activate() == MenuAction::Start && menu.chosenLevel == 4 && !menu.endlessMode, "Campaign selection must select the boss chapter");
 467  account.unlocked = oldUnlocked;
```


### L468–487

从第二关实际 fragile.front().index 反查支撑台，不硬编码布局。把静止敌人置于另一端，让角色触发后经过等待，验证桥消失和失去支撑的后果。随后检查复活恢复及锯轮随时间改变位置。

```cpp
 468  // 第二组：断桥踩踏后自动坍塌，重生恢复；锯轮碰撞致命。
 469  // 断桥落在哪一块逐关不同（第 2 关刻意不把断口后的落脚板做成脆板），
 470  // 所以直接取 fragile 表里的第一块，再去 platforms 里查它的实际位置。
 471  World bridge; bridge.load(1);
 472  const std::size_t fragileIndex = bridge.level.fragile.front().index;
 473  const Rect firstBoard = bridge.level.platforms[fragileIndex];
 474  bridge.player.body = {firstBoard.x + 25, firstBoard.y - 28, 24, 28};
 475  // 让一个静止巡逻者站在桥的另一端，验证倒计时坍塌同样处理支撑。
 476  bridge.level.enemies.push_back({{firstBoard.right()-28, firstBoard.y-28,26,28},
 477      firstBoard.right()-28, firstBoard.right()-28, 0,1,true,1});
 478  steps(bridge, 90);
 479  require(!bridge.level.enemies.back().alive, "Timed collapse left a floating patrol");
 480  require(bridge.level.fragile[0].collapsed && bridge.player.body.y > firstBoard.y - 28, "Fragile bridge must collapse and let player fall");
 481  bridge.die(L"验证断桥重生"); bridge.respawn();
 482  require(!bridge.level.fragile[0].collapsed, "Respawn must restore fragile platforms");
 483  bridge.load(8);
 484  require(!bridge.level.saws.empty(), "Missing chapter nine saw");
 485  bridge.player.body = bridge.level.saws[0].body;
 486  steps(bridge, 1);
 487  require(bridge.dead && bridge.challenge.killedBySaw, "Moving saw must be lethal");
```


<a id="c42l488"></a>
### L488–505

真实循环是下标 1–14，即第二至十五。每关取头两块，试验函数重新加载，指定固定起跳位置，最多 150 步右行。死亡回 −1，越过初台且接地后按脚底吻合目标回 1 或 0，超时也回零。

```cpp
 488  // 第二关出门那道断口是“必须二段跳”的门槛：单跳够不到对面，补一次 W 才落得上。
 489  // 这里真的跑一遍物理，而不是只看数字，保证手感门槛没被后续调整改回去。
 490  // 每一关的开局都要“单跳跃不过去、二段跳能过去”，而不是只看表里的数字。
 491  for (int chapter = 1; chapter < 15; ++chapter) {
 492      World probe; probe.load(chapter);
 493      const Rect gateSpawn = probe.level.platforms[0];
 494      const Rect gateBoard = probe.level.platforms[1];
 495      auto runGap = [chapter](const float startX, const float startY, const float boardY, const int secondJump) {
 496          World w; w.load(chapter);
 497          w.player.body = {startX, startY, 24, 28};
 498          for (int t = 0; t < 150; ++t) {
 499              w.update({false, true, t == 0 || t == secondJump, true}, FixedStep);
 500              if (w.dead) return -1;
 501              if (w.player.grounded && w.player.body.x > w.level.platforms[0].right())
 502                  return std::abs(w.player.body.bottom() - boardY) < 0.1f ? 1 : 0;
 504          return 0;
```


### L506–514

起跳点在出生台右缘左 40。第二跳时刻传 −1 代表不补跳，结果不得为一。随后在 18–60 每三步试一次，只需一次成功。这验证指定起点与脚本下的差别，没有穷举所有单跳起点。

```cpp
 506  const float gateY = gateSpawn.y - 28.0f;
 507  require(runGap(gateSpawn.right() - 40.0f, gateY, gateBoard.y, -1) != 1,
 508      ("Chapter " + std::to_string(chapter + 1) + " opening must not be crossable with a single jump").c_str());
 509  int doubleJumpLands = 0;
 510  for (int second = 18; second <= 60 && doubleJumpLands == 0; second += 3)
 511      doubleJumpLands = runGap(gateSpawn.right() - 40.0f, gateY, gateBoard.y, second) == 1 ? 1 : 0;
 512  require(doubleJumpLands == 1,
 513      ("Chapter " + std::to_string(chapter + 1) + " opening must be crossable with a double jump").c_str());
```


### L515–533

用关卡实际巡逻位置摆放角色，分别检查主动发射和从上方踩中，观察敌人存活、分数及玩家反弹。激光另用同一几何位置改变周期相位，亮时伤害、暗时可过，排除单纯位置差造成的结果。

```cpp
 515  // 第三组：子弹击败巡逻敌人并计分；从上方踩击也可以消灭敌人。
 516  World enemy; enemy.load(2);
 517  // 首旗附近的怪物会被迁移，按实际巡逻起点布置射击测试。
 518  const Rect targetEnemy = enemy.level.enemies.front().body;
 519  enemy.player.body = {targetEnemy.x - 45, targetEnemy.y, 24, 28};
 520  steps(enemy, 45, {false, false, false, true});
 521  require(!enemy.dead && !enemy.level.enemies[0].alive && enemy.scoring.total() >= 200, "Player shots must defeat enemies and grant reward");
 522  enemy.restart();
 523  enemy.player.body = {enemy.level.enemies[0].body.x, enemy.level.enemies[0].body.y - 32, 24, 28}; enemy.player.vy = 90;
 524  steps(enemy, 5);
 525  require(!enemy.dead && !enemy.level.enemies[0].alive && enemy.player.vy < 0, "Stomping must defeat enemy and bounce player");
 526  // 第四组：激光在亮起期致命，在熄灭期允许同一位置通过。
 527  World laser; laser.load(3); laser.health = 1;
 528  const Rect laserBoard = laser.level.platforms[1];
 529  const float laserX = laser.level.lasers[0].body.x + 2.0f;
 530  laser.player.body = {laserX, laserBoard.y - 28, 24, 28}; steps(laser, 1);
 531  require(laser.dead && laser.challenge.killedByLaser, "Active laser must kill player");
 532  laser.restart(); laser.elapsed = 2; laser.player.body = {laserX, laserBoard.y - 28, 24, 28}; steps(laser, 1);
 533  require(!laser.dead, "Inactive laser must allow passage");
```


### L534–556

第五关清巡逻，把首领时钟推至 1.999，下一步应出现一发底边贴地的波。第十关另清炮、光、锯，在 1.399 秒跨进锁定时刻，预警本身安全。横移 60 后让攻击触发应存活，移回原列才应死亡。

```cpp
 534  // 第五组：第 5、10 关的 BOSS 可以选择绕过；第 15 关必须击败 BOSS，弹幕仍可伤人。
 535  // 清掉场外干扰，分别验证贴地波、预警锁定和隐藏挑战的重开行为。
 536  World arena;
 537  arena.load(4);
 538  arena.level.enemies.clear();
 539  arena.player.body = {arena.level.bossBody.x - 180, arena.level.bossBody.bottom() - 28, 24, 28};
 540  arena.bossTimer = 1.999f;
 541  updateCombat(arena, {}, arena.player, FixedStep);
 542  require(arena.projectiles.size() == 1 && arena.projectiles.front().body.bottom() == arena.level.bossBody.bottom(),
 543      "Pudding wave must follow the floor");
 544  arena.load(9);
 545  arena.level.enemies.clear();
 546  arena.level.cannons.clear();
 547  arena.level.lasers.clear();
 548  arena.level.saws.clear();
 549  arena.player.body = {arena.level.bossBody.x - 180, arena.level.bossBody.bottom() - 28, 24, 28};
 550  arena.bossTimer = 1.399f;
 551  updateCombat(arena, {}, arena.player, FixedStep);
 552  require(arena.bossCharging() && !arena.dead, "Lightning warning must be safe");
 553  arena.player.body.x += 60;
 554  arena.bossTimer = 1.999f;
 555  updateCombat(arena, {}, arena.player, FixedStep);
 556  require(!arena.dead, "Lightning must not follow a dodge");
```


### L557–577

隐藏第五关重开保留拳王与门禁；普通第五关碰门即赢，末关活首领仍锁门。把末关首领设一滴血后近处持续射击，查生命、至少一千分和玩家存活，再碰门查胜利。另开局直接放入重叠的敌弹确认致死。

```cpp
 557  arena.player.body.x -= 60;
 558  updateCombat(arena, {}, arena.player, FixedStep);
 559  require(arena.dead, "Lightning must strike the marked column");
 560  arena.load(4, false, true);
 561  arena.restart();
 562  require(arena.level.bossKind == BossKind::Popcorn && arena.level.bossGate, "Hidden boss lost on restart");
 563  World optionalBoss; optionalBoss.load(4); optionalBoss.player.body = optionalBoss.level.goal; steps(optionalBoss, 1);
 564  require(optionalBoss.won, "Optional boss must not lock the fifth chapter goal");
 565  require(optionalBoss.level.boss && !optionalBoss.level.bossGate, "Fifth chapter must carry an optional boss");
 566  World boss; boss.load(14); boss.player.body = boss.level.goal; steps(boss, 1);
 567  require(!boss.won, "Living final boss must lock goal");
 568  require(boss.level.bossGate, "Final chapter must require the boss");
 569  boss.restart(); boss.level.enemies.clear(); boss.bossHealth = 1;
 570  boss.player.body = {boss.level.bossBody.x - 45.0f, boss.level.bossBody.y + boss.level.bossBody.h - 28.0f, 24, 28};
 571  steps(boss, 25, {false, false, false, true});
 572  require(boss.bossHealth == 0 && !boss.dead && boss.scoring.total() >= 1000, "Shooting must defeat boss and grant reward");
 573  boss.player.body = boss.level.goal; steps(boss, 1);
 574  require(boss.won, "Defeated boss must unlock goal");
 575  boss.restart(); boss.level.enemies.clear(); boss.health = 1;
 576  boss.projectiles.push_back({boss.player.body, 0, 0, 1, true}); steps(boss, 1);
 577  require(boss.dead, "Hostile boss bullet must kill player");
```


### L578–595

找门右 50 之外形象零，先验证找到再访问。只留此敌，玩家在左二百。半秒尚无弹、一秒已有 Ban，约束风暴间隔所在区间。独立末关清敌，200 步空再 60 步有三发，首发水平绝对值小于 200；测试没有逐发断言合速度都等于 160。

```cpp
 578  // 终焉关的 Claude 与 BOSS 一起守在关卡最后，并按 0.9 秒的间隔持续甩出封禁图片。
 579  World storm; storm.load(14);
 580  std::size_t guardIndex = storm.level.enemies.size();
 581  for (std::size_t i = 0; i < storm.level.enemies.size(); ++i)
 582      if (storm.level.enemies[i].avatar == 0 && storm.level.enemies[i].body.x > storm.level.goal.x + 50.0f) { guardIndex = i; break; }
 583  require(guardIndex < storm.level.enemies.size(), "Final chapter must place Claude next to the boss at the level end");
 584  const Enemy guard = storm.level.enemies[guardIndex];
 585  storm.level.enemies.assign(1, guard);
 586  storm.player.body = {guard.body.x - 200.0f, guard.body.y, 24, 28};
 587  steps(storm, 60); require(storm.projectiles.empty(), "Final Claude must hold fire until its storm interval");
 588  steps(storm, 60);
 589  require(!storm.projectiles.empty() && storm.projectiles.front().kind == ShotKind::Ban, "Final Claude must keep throwing ban images");
 590  // 2026-11-04 起 BOSS 弹幕放慢：满血每 2 秒才打一轮，三发弹速降到 160 像素每秒。
 591  World slowBoss; slowBoss.load(14); slowBoss.level.enemies.clear();
 592  slowBoss.player.body = {slowBoss.level.bossBody.x - 120.0f, slowBoss.level.bossBody.y + slowBoss.level.bossBody.h - 28.0f, 24, 28};
 593  steps(slowBoss, 200); require(slowBoss.projectiles.empty(), "Boss must wait two seconds before the first volley");
 594  steps(slowBoss, 60); require(slowBoss.projectiles.size() == 3, "Slow boss must fire three bullets after two seconds");
 595  require(std::abs(slowBoss.projectiles[0].vx) < 200.0f, "Boss bullets must be slower than the old 230 pixels per second");
```


<a id="c42l596"></a>
### L596–611

注释写十二段，循环实际最多二十四段。最多三次重新装无尽，先向右 65 步。每轮先延路，默认目标前方 150，找到首个左端在玩家右五像素外的平台就改为台左加 24，避免一次扩多段造成选错。

```cpp
 596  // 第六组：真实移动越过十二段无尽平台，验证生成会延伸且不会意外通关。
 597  // 无尽怪物形象随机，脚本偶尔会被巡逻者堵在窄平台上；最多重开三次再判定失败。
 598  World endless; endless.load(0, true);
 599  const float initialWidth = endless.level.width;
 600  bool endlessRouted = false;
 601  std::string endlessFailure;
 602  for (int attempt = 0; attempt < 3 && !endlessRouted; ++attempt) {
 603      endless.load(0, true);
 604      steps(endless, 65, {false, true, false});
 605      bool blocked = false;
 606      for (std::size_t i = 1; i <= 24 && !blocked; ++i) {
 607          endless.extendEndless();
 608          // 以玩家前方第一块平台为目标，避免一次生成多段后使用绝对下标导致目标过远。
 609          float target = endless.player.body.x + 150;
 610          for (const auto& platform : endless.level.platforms)
 611              if (platform.x > endless.player.body.x + 5) { target = platform.x + 24; break; }
```


### L612–630

travelTo 失败时将宽字符原因逐个转整数文本，并附段号、目标、坐标、死亡、眩晕、落刺和敌人数。置 blocked 后停止当前轮。成功仍核验活着且到位，并为下一段引诱附近机关。

```cpp
 612      if (!travelTo(endless, target)) {
 613          std::string codes;
 614          for (wchar_t ch : endless.deathReason) codes += std::to_string(static_cast<int>(ch)) + ",";
 615          endlessFailure = "Endless mixed trap route blocked: i=" + std::to_string(i) +
 616              ", target=" + std::to_string(static_cast<int>(target)) +
 617              ", x=" + std::to_string(endless.player.body.x) +
 618              ", y=" + std::to_string(endless.player.body.y) +
 619              ", dead=" + std::to_string(endless.dead) +
 620              ", stun=" + std::to_string(endless.player.stun) +
 621              ", falling=" + std::to_string(endless.level.fallingSpikes.size()) +
 622              ", enemies=" + std::to_string(endless.level.enemies.size()) +
 623              ", codes=" + codes;
 624          blocked = true;
 625          break;
 627      require(!endless.dead && endless.player.body.x >= target - 5, "Generated endless platform must be reachable");
 628      baitNearby(endless); // 根据新的近距离阈值主动引诱，等待整组缩回再出发。
 630  if (!blocked) endlessRouted = true;
```


### L631–659

至少一轮未阻塞才通过。要求路更长、没通关、有里程分；额外扩图一步不能凭空发旧分。重开仍是无尽，分归零且横坐标回六十。深区另通过扩图和反复抽样检查主题、代表形象和机关覆盖，不要求短路程必遇所有形象。

```cpp
 632  if (!endlessRouted) throw std::runtime_error(endlessFailure);
 633  require(endless.level.width > initialWidth && !endless.won && endless.scoring.total() > 0, "Endless generation must continue with stable scoring");
 634  const int score = endless.scoring.total();
 635  endless.extendEndless(); steps(endless, 1);
 636  require(endless.scoring.total() == score, "Generation must not award old platforms again");
 637  endless.restart();
 638  require(endless.endless && endless.scoring.total() == 0 && endless.player.body.x == 60, "Endless restart must reset run but keep mode");
 639  // 第六组补充：无尽模式深远区域必须覆盖四种怪物、落刺、炮台，并随深度切换背景主题。
 640  World deep; deep.load(0, true);
 641  for (int wave = 0; wave < 60; ++wave) {
 642      deep.player.body.x = deep.level.width - 600;
 643      deep.extendEndless();
 645  checkRoadHeights(deep.level);
 646  checkPlatformLimits(deep.level);
 647  require(!deep.level.fallingSpikes.empty(), "Endless must contain falling spikes");
 648  require(!deep.level.cannons.empty(), "Endless must contain horizontal cannons");
 649  require(deep.level.theme != 5, "Endless must vary background theme with depth");
 650  // 深处继续抽样，避免短路线恰好缺少某种随机敌人。
 651  for (int wave = 0; wave < 180; ++wave) {
 652      deep.player.body.x = deep.level.width - 600;
 653      deep.extendEndless();
 655  bool avatars[4]{false, false, false, false};
 656  for (const auto& deepEnemy : deep.level.enemies)
```

```cpp
 657      if (deepEnemy.avatar >= 0 && deepEnemy.avatar < 4) avatars[deepEnemy.avatar] = true;
 658  require(avatars[0] && avatars[1] && avatars[2] && avatars[3], "Endless must eventually spawn Claude, GPT, Grok and Gemini");
```


### L660–672

无尽第一处候选可能被断桥清理掉。最多五次把玩家移到地图右缘左侧 400 px 逼近生成线，直到存在落刺。先断言非空再取第一枚，玩家脚底放到原高度下方 200 px，竖速为零。140 步后只检查死亡标志，没有在此断言预警时长或死亡来源。

```cpp
 660  // 落刺会在玩家走到正下方时预警落下，一滴血会被直接清空。
 661  World drop; drop.load(0, true);
 662  // 最早的落刺候选位于断桥，继续生成到下一个实体平台上的落刺。
 663  for (int i = 0; i < 5 && drop.level.fallingSpikes.empty(); ++i) {
 664      drop.player.body.x = drop.level.width - 400;
 665      drop.extendEndless();
 667  require(!drop.level.fallingSpikes.empty(), "Endless must contain falling spikes");
 668  const auto dropSpike = drop.level.fallingSpikes.front();
 669  drop.player.body = {dropSpike.body.x, dropSpike.homeY + 200 - 28, 24, 28};
 670  drop.player.vy = 0;
 671  steps(drop, 140);
 672  require(drop.dead, "Falling spike must hit a player standing underneath");
```


<a id="c42l673"></a>
### L673–688

十五关外层逐章，每章最多三次，try 内任一运行时异常会进入本章重试。加载后先用独立复活模拟，再查恰两旗、从左到右且至少相距 450。重试通过不等于所有随机布局都通过。

```cpp
 673  // 第七组：十五关实际配置均使用真实等待、跳跃、射击走到终点，包含新增高路的影响。
 674  for (int chapter = 0; chapter < 15; ++chapter) {
 675      // 怪物形象与随机弹幕每次加载不同，个别时机可能把脚本路线卡住；三次重试后再判失败。
 676      bool routed = false;
 677      std::string failure;
 678      for (int attempt = 0; attempt < 3 && !routed; ++attempt) {
 679      try {
 680      // 每关固定两面旗帜：出生区一面、后段动态权重（或 BOSS 警戒线左侧）一面；
 681      // 非 BOSS 关还须满足距终点 >= 360px、至少间隔 3 块平台，且第二面旗帜至终点间至少有 2 个有效威胁。
 683          World flags; flags.load(chapter);
 684          checkFlagRespawnSimulation(flags);
 685          require(flags.level.checkpoints.size() == 2, "Each campaign level must use two checkpoints");
 686          require(flags.level.checkpoints[1].x > flags.level.checkpoints[0].x, "Checkpoint flags must advance along the level");
 687          const float finish = flags.level.checkpoints.back().x;
 688          require(finish >= flags.level.checkpoints.front().x + 450.0f, "Second checkpoint must sit at least 450px from the first");
```


### L689–708

逐旗用原矩形做严格相交判断。L691–698 分别检查地刺原框、激光、炮、拳，宽度为零时略过。L699–701 从锯中心原位向左退一个振幅，包围宽度加两个振幅，故涵盖整个横扫区。L702–705 夹击取原高与伸长高的较大者，普通倒刺只用原高。L706–707 只看活敌当前矩形，没把完整巡逻段算进去，这里也没有查落刺。

```cpp
 689  // 校验两面旗帜均不与机关或巡逻敌人重叠。
 690  for (const auto& flag : flags.level.checkpoints) {
 691      for (const auto& spike : flags.level.spikes)
 692          if (spike.w > 0) require(!overlaps(flag, spike), "Checkpoint must not overlap floor spike");
 693      for (const auto& flagLaser : flags.level.lasers)
 694          if (flagLaser.body.w > 0) require(!overlaps(flag, flagLaser.body), "Checkpoint must not overlap laser");
 695      for (const auto& flagCannon : flags.level.cannons)
 696          if (flagCannon.body.w > 0) require(!overlaps(flag, flagCannon.body), "Checkpoint must not overlap cannon");
 697      for (const auto& fist : flags.level.fists)
 698          if (fist.body.w > 0) require(!overlaps(flag, fist.body), "Checkpoint must not overlap spring fist");
 699      for (const auto& saw : flags.level.saws)
 700          if (saw.body.w > 0) require(!overlaps(flag, {saw.originX - saw.range, saw.body.y, saw.body.w + 2.0f * saw.range, saw.body.h}),
 701              "Checkpoint must not overlap saw sweep");
 702      for (const auto& trap : flags.level.overheadTraps)
 703          if (trap.body.w > 0) require(!overlaps(flag, {trap.body.x, trap.body.y, trap.body.w,
 704              trap.style == TrapStyle::Crusher ? std::max(trap.body.h, trap.extendedHeight) : trap.body.h}),
 705              "Checkpoint must not overlap overhead trap");
 706      for (const auto& patrol : flags.level.enemies)
 707          if (patrol.alive && patrol.body.w > 0) require(!overlaps(flag, patrol.body), "Checkpoint must not overlap enemy");
```

|源码行|本行的作用与核对要点|
|---|---|
|L690|两旗逐一检查，不能只验证出生旗。|
|L691|遍历每枚地刺底座。|
|L692|有效刺不得压旗，防出生即受击。|
|L693|逐束取激光。|
|L694|光束原框不得碰旗，亮灭相位不影响检查。|
|L695|逐座取炮。|
|L696|有效炮身不得占旗，未检查弹道。|
|L697|逐个取隐藏拳垫。|
|L698|垫子不能与旗交叠，防复活即弹飞。|
|L699|逐个取移动锯。|
|L700|从原位减振幅开始，宽加双倍振幅，覆盖两端。|
|L701|报错指向完整扫过区，防只检开局位置。|
|L702|逐个取上排机关。|
|L703|排除失效框，沿用原左上角与宽。|
|L704|夹击用最大高度，防缩短时漏掉伸长碰旗。|
|L705|标明上方威胁与地刺有别。|
|L706|逐名检查巡逻者。|
|L707|仅活且有宽的当前框不能压旗，未验证全巡逻区。|


### L709–713

首领关先要求第二旗左缘严格在门左侧 600 px 以外，再要求旗右缘不越过首领左方 385 px 的触发线。第一个条件等号会失败，第二个允许相等。else 后转到普通关的距离与威胁数量要求。

```cpp
 709  if (flags.level.boss) {
 710      require(finish < flags.level.goal.x - 600.0f, "Boss levels must not spawn next to the boss arena");
 711      require(flags.level.checkpoints.back().right() <= flags.level.bossBody.x - 385.0f,
 712          "Boss second checkpoint must sit left of boss aggro trigger zone");
 713  } else {
```

|源码行|本行的作用与核对要点|
|---|---|
|L709|有首领时另查竞技场安全距离。|
|L710|旗左缘距门须严格大于600，防过近。|
|L711|旗右缘至首领至少385，防只看旗左端。|
|L712|提示定位仇恨线，等号在此允许。|
|L713|普通关改用下方末段距离条件。|


### L714–725

非首领第二旗到门至少 360。用旗左右包在台面内且底部相差小于一找归属。secondDeck+5 不超过总数，意味着旗台后至少三块过渡台再接终点。找不到保持 size 哨兵也会触发失败。

```cpp
 714  require(flags.level.goal.x - finish >= 360.0f, "Non-boss second checkpoint must keep at least 360px before goal");
 715  std::size_t secondDeck = flags.level.platforms.size();
 716  const Rect& secondFlag = flags.level.checkpoints.back();
 717  for (std::size_t pIdx = 0; pIdx < flags.level.platforms.size(); ++pIdx) {
 718      const Rect& deck = flags.level.platforms[pIdx];
 719      if (secondFlag.x >= deck.x && secondFlag.right() <= deck.right() && std::abs(secondFlag.bottom() - deck.y) < 1.0f) {
 720          secondDeck = pIdx;
 721          break;
 724  require(secondDeck + 5 <= flags.level.platforms.size(),
 725      "Non-boss second checkpoint must leave at least three platforms before the goal platform");
```


### L726–761

末段从旗右缘到门左缘，中心必须严格在内部。先计活敌，再合并地刺组的最左最右，按中心只计一次。光、锯、炮、落刺分项加入，倒刺跳过无效项并将间隔八以内合并。最后要求至少两项，所以两枚相邻地刺不够。

```cpp
 726  // 统计第二面旗帜到终点门之间的有效威胁（巡逻敌人或致命/伤害型危险机关），确保末段不出现真空区。
 727  const float afterFlagX = secondFlag.right();
 728  const float beforeGoalX = flags.level.goal.x;
 729  const auto inTail = [&](float cx) { return cx > afterFlagX && cx < beforeGoalX; };
 730  int tailThreats = 0;
 731  for (const auto& patrol : flags.level.enemies)
 732      if (patrol.alive && patrol.body.w > 0 && inTail(patrol.body.x + patrol.body.w * 0.5f)) ++tailThreats;
 733  const auto spikeGroups = SpikeActivity::tutorial(flags.level.spikes);
 734  for (const auto& grp : spikeGroups.traps) {
 735      float left = 1.0e9f, right = -1.0e9f;
 736      bool valid = false;
 737      for (auto idx : grp.indices) {
 738          if (flags.level.spikes[idx].w <= 0) continue;
 739          left = std::min(left, flags.level.spikes[idx].x);
 740          right = std::max(right, flags.level.spikes[idx].right());
 741          valid = true;
 743      if (valid && inTail((left + right) * 0.5f)) ++tailThreats;
 745  for (const auto& beam : flags.level.lasers)
 746      if (beam.body.w > 0 && inTail(beam.body.x + beam.body.w * 0.5f)) ++tailThreats;
 747  for (const auto& blade : flags.level.saws)
 748      if (blade.body.w > 0 && inTail(blade.originX + blade.body.w * 0.5f)) ++tailThreats;
 749  for (const auto& turret : flags.level.cannons)
 750      if (turret.body.w > 0 && inTail(turret.body.x + turret.body.w * 0.5f)) ++tailThreats;
```

```cpp
 751  for (const auto& falling : flags.level.fallingSpikes)
 752      if (falling.body.w > 0 && inTail(falling.body.x + falling.body.w * 0.5f)) ++tailThreats;
 753  float lastCeilingRight = -1.0e9f;
 754  for (const auto& trap : flags.level.overheadTraps) {
 755      if (trap.style != TrapStyle::Ceiling || trap.body.w <= 0) continue;
 756      if (!inTail(trap.body.x + trap.body.w * 0.5f)) continue;
 757      if (trap.body.x > lastCeilingRight + 8.0f) ++tailThreats;
 758      lastCeilingRight = std::max(lastCeilingRight, trap.body.right());
 760  require(tailThreats >= 2, "Non-boss levels must keep at least two effective threats between the second checkpoint and the goal");
```


### L762–770

只在首章作全局比较，构造十五个标题，用 j 从 i+1 起避免自比和重复，再查第六与末关关键字。第三关起检查敌人数下限和形象范围，排除仅有平台却忘了加入巡逻者。

```cpp
 762  // 十五关各有独立关名，第六关起不再沿用前五关的循环命名。
 763  if (chapter == 0) {
 764      std::vector<std::wstring> titles;
 765      for (int i = 0; i < 15; ++i) { World named; named.load(i); titles.push_back(named.level.name); }
 766      for (std::size_t i = 0; i < titles.size(); ++i)
 767          for (std::size_t j = i + 1; j < titles.size(); ++j)
 768              require(titles[i] != titles[j], "Campaign level names must be unique");
 769      require(titles[5].find(L"水平弹幕") != std::wstring::npos, "Level 6 must be renamed");
 770      require(titles[14].find(L"终焉") != std::wstring::npos, "Final level must be renamed");
```


### L771–780

每个下标新建世界再加载，先交给 checkPlatformLimits 查台面配额。下标至少 2 才要求六名以上敌人，异常里加一换回玩家关号。形象检查适用全部关卡的每个敌人，0 到 3 合法，负一表明没初始化。

```cpp
 771  // 第三关起都必须生成怪物：至少六只，且形象编号有效（-1 表示忘了赋值）。
 772  // 机关表漏写 enemies.push_back 时曾经出现过整关只有机关没有敌人的情况。
 773  for (int i = 0; i < 15; ++i) {
 774      World armed; armed.load(i);
 775      checkPlatformLimits(armed.level);
 776      if (i >= 2 && armed.level.enemies.size() < 6)
 777          throw std::runtime_error(("Chapter " + std::to_string(i + 1) + " must spawn at least six enemies").c_str());
 778      for (const auto& armedEnemy : armed.level.enemies)
 779          require(armedEnemy.avatar >= 0 && armedEnemy.avatar < 4, "Campaign enemies must have a valid avatar");
```

|源码行|本行的作用与核对要点|
|---|---|
|L773|遍历全部十五个内部下标。|
|L774|每次新建并实际装关防串数据。|
|L775|独立核查平台机关配额。|
|L776|下标2起少于六敌即违规，前两关豁免。|
|L777|异常将下标加一，定位缺敌章节。|
|L778|数量合格仍逐名检查。|
|L779|只允许0至3，发现未赋值的负一或越界形象。|


<a id="c42l781"></a>
### L781–793

L783–790 收集每关下标 10 至末尾的顶面 y 列表。注意基台表长度不一，按下标截取未必恰好从扩展入口开始。L791–793 对 15 关做 105 对比较，长度不同或任意对应 y 不同即可通过。这里没有比较 x、宽度或间隙。

```cpp
 781  // 十五关的地形也必须各不相同：比较扩展段（第 10 块平台之后）的“高度序列”，
 782  // 任意两关完全相同就说明 StageLayout 表被误改成重复模板。
 783  std::vector<std::vector<float>> terrains;
 784  for (int i = 0; i < 15; ++i) {
 785      World shaped; shaped.load(i);
 786      std::vector<float> shape;
 787      for (std::size_t p = 10; p < shaped.level.platforms.size(); ++p)
 788          shape.push_back(shaped.level.platforms[p].y);
 789      terrains.push_back(shape);
 791  for (std::size_t i = 0; i < terrains.size(); ++i)
 792      for (std::size_t j = i + 1; j < terrains.size(); ++j)
 793          require(terrains[i] != terrains[j], "Campaign terrains must differ between chapters");
```

|源码行|本行的作用与核对要点|
|---|---|
|L783|外层容器按关保存高度序列。|
|L784|再次遍历全部关卡。|
|L785|独立装关取得成品平台。|
|L786|每关新建空序列防拼接。|
|L787|固定下标10开始读至末尾。|
|L788|只收顶面高度，水平差异无法掩盖重复。|
|L789|保存本关结果以便跨关比较。|
|L791|取被比较的一关。|
|L792|只选后面的关，避免自比及重复。|
|L793|两序列完全相同就失败，防复制后段。|


### L794–805

再单查开局，p 从 2 起同时受 10 和实际长度约束，最多取下标 2 至 9 共八个高度。每关重新建 shape，加入 openings 后两两比较，防止各关只把后段改得不同。

```cpp
 794  // 开局前段（第 2~9 块平台）也必须有各自的起伏，不能十五关共用同一条水平走廊。
 795  std::vector<std::vector<float>> openings;
 796  for (int i = 0; i < 15; ++i) {
 797      World opened; opened.load(i);
 798      std::vector<float> shape;
 799      for (std::size_t p = 2; p < 10 && p < opened.level.platforms.size(); ++p)
 800          shape.push_back(opened.level.platforms[p].y);
 801      openings.push_back(shape);
 803  for (std::size_t i = 0; i < openings.size(); ++i)
 804      for (std::size_t j = i + 1; j < openings.size(); ++j)
 805          require(openings[i] != openings[j], "Campaign openings must differ between chapters");
```

|源码行|本行的作用与核对要点|
|---|---|
|L795|开局另存，避免后段差异掩盖开局重复。|
|L796|十五关全部参与。|
|L797|重载实际开局布局。|
|L798|每次清空本关采样。|
|L799|下标2到9且不能超实际长度。|
|L800|同样仅记录纵向起伏。|
|L801|把本关序列加入开局集合。|
|L803|选开局基准关。|
|L804|每对仅查一次。|
|L805|高度序列须不同，可发现前段共用同一路面。|


### L806–818

逐关加载并只读借用关卡。逐条桥记录先拒绝末台和越界下标，才访问台面。局部函数引用捕获这一块，先要求横向严格交叠，再要求纵向进入台面上方 300 至下方 4 px 的带状区域。仅接边不会被判为占用。

```cpp
 806  // 断桥规则：门、旗帜、怪物、机关与金币都不能出现在会坍塌的平台上，
 807  // 且最后一块承载终点门的平台必须是实体，不能是断桥。
 808  for (int i = 0; i < 15; ++i) {
 809      World guarded; guarded.load(i);
 810      const Level& level = guarded.level;
 811      for (const auto& piece : level.fragile) {
 812          if (piece.index + 1 >= level.platforms.size())
 813              throw std::runtime_error(("Chapter " + std::to_string(i + 1) + " puts the goal on a fragile bridge").c_str());
 814          const Rect& deck = level.platforms[piece.index];
 815          const auto overBridge = [&deck](const Rect& body) {
 816              return body.right() > deck.x && body.x < deck.right() &&
 817                  body.y < deck.y + 4.0f && body.bottom() > deck.y - 300.0f;
```

|源码行|本行的作用与核对要点|
|---|---|
|L808|每关都检查断桥约束。|
|L809|独立世界防桥状态跨关。|
|L810|只读借用关卡避免复制。|
|L811|逐条取桥所在平台号。|
|L812|加一后到达总数说明是末台或越界。|
|L813|先抛带关号的异常，避免非法取台。|
|L814|借用此桥的矩形作统一基准。|
|L815|按引用捕获桥面，所有物件共用同一判断。|
|L816|左右边严格跨入台宽，接边排除。|
|L817|还须进入台上300至台下4的带状区。|


### L819–838

禁放对象按 L819 门、820–821 旗、822–823 巡逻者、824–825 地刺、826–827 激光、828–829 锯、830–831 炮、832–833 币逐类检查。旗和刺本身就是矩形，其余多取 body。锯此处只看本体，与 L700 全行程检查的范围不同。L838 新建路线专用世界，避免沿用上轮配置。

```cpp
 819                  require(!overBridge(level.goal), "Fragile bridge must not carry the goal");
 820                  for (const auto& flag : level.checkpoints)
 821                      require(!overBridge(flag), "Fragile bridge must not carry a checkpoint");
 822                  for (const auto& patrol : level.enemies)
 823                      require(!overBridge(patrol.body), "Fragile bridge must not carry an enemy");
 824                  for (const auto& ground : level.spikes)
 825                      require(!overBridge(ground), "Fragile bridge must not carry a spike");
 826                  for (const auto& beam : level.lasers)
 827                      require(!overBridge(beam.body), "Fragile bridge must not carry a laser");
 828                  for (const auto& blade : level.saws)
 829                      require(!overBridge(blade.body), "Fragile bridge must not carry a saw");
 830                  for (const auto& turret : level.cannons)
 831                      require(!overBridge(turret.body), "Fragile bridge must not carry a cannon");
 832                  for (const auto& pickup : level.coins)
 833                      require(!overBridge(pickup.body), "Fragile bridge must not carry a coin");
 838  World route; route.load(chapter);
```

|源码行|本行的作用与核对要点|
|---|---|
|L819|门不能依赖会消失的支撑。|
|L820|逐旗检查复活点。|
|L821|防旗台坍塌后复活悬空。|
|L822|逐个巡逻者查初始位置。|
|L823|防敌人初始站在桥上。|
|L824|逐枚取地刺矩形。|
|L825|防桥消失后刺悬空。|
|L826|逐束查激光。|
|L827|防光束占断桥路线。|
|L828|逐个取锯。|
|L829|禁止当前锯身压桥，这里未扩展摆幅。|
|L830|逐个取炮台。|
|L831|防桥塌后炮台失去承托。|
|L832|逐枚取金币。|
|L833|防奖励放在可坍塌区域。|
|L838|为后续跑图重新按当前章装关。|


<a id="c42l839"></a>
### L839–854

路线阶段主动清敌人、炮台和激光。先诱发附近刺，从第 1 至最多第 9 下标取左端加 20 作为目标。逐目标试跑，失败时拼章号、位置、纵速、死亡、眩晕、弹数和接地。这里成功不能代替保留完整场景的 RouteTests。

```cpp
 839  // 路线用例只验证地形可通过性：水平炮台、错峰激光与 BOSS 弹幕的伤害行为分别由
 840  // “Cannon must fire horizontally”“错峰激光”和 BOSS 相关用例覆盖；这里清掉它们，
 841  // 避免脚本靠固定节奏硬穿时序机关时被误杀（机关本身仍保留在真实关卡里）。
 842  // 怪物密度和攻击单独验证，地形路线测试清除随机巡逻及其弹幕。
 843  route.level.enemies.clear();
 844  route.level.cannons.clear();
 845  route.level.lasers.clear();
 846  baitNearby(route);
 847  // 关卡身份化之后每关的基座平台位置都不一样，目标点不能再写死：
 848  // 取前九个基座平台的落点（平台左端 +20，与物理落点贴合，留出约 15 像素余量）。
 849  std::vector<float> baseTargets;
 850  for (std::size_t i = 1; i < route.level.platforms.size() && i < 10; ++i)
 851      baseTargets.push_back(route.level.platforms[i].x + 20.0f);
 852  for (float target : baseTargets) {
 853      if (!travelTo(route, target)) throw std::runtime_error("Campaign route blocked: chapter=" + std::to_string(chapter + 1) + ", target=" + std::to_string(static_cast<int>(target)) + ", x=" + std::to_string(route.player.body.x) + ", y=" + std::to_string(route.player.body.y) + ", vy=" + std::to_string(route.player.vy) + ", dead=" + std::to_string(route.dead) + ", stun=" + std::to_string(route.player.stun) + ", shots=" + std::to_string(route.projectiles.size()) + ", grounded=" + std::to_string(route.player.grounded));
```


### L855–869

末关再按门外特征移除守门者，先前清空后这一步通常无元素可删。暂时关闭首领并清弹。另两首领关也关闭首领，避免把路面通行性与首领测试混在一起。

```cpp
 855  if (chapter == 14) {
 856      // 先移除守在门口的 Claude（它的站位与持续封禁由第五组用例单独验证），只验证 BOSS 门。
 857      route.level.enemies.erase(std::remove_if(route.level.enemies.begin(), route.level.enemies.end(),
 858          [&route](const Enemy& e) { return e.avatar == 0 && e.body.x > route.level.goal.x + 50.0f; }),
 859          route.level.enemies.end());
 860      // 终焉关的 BOSS 守在关卡最后的终点门旁，扩展段行进期间先关闭它，避免远程弹幕干扰地形通过性；
 861      // 走到终点平台后再恢复满血 BOSS，专门验证“必须击杀才能开门”。
 862      route.level.boss = false;
 863      route.projectiles.clear();
 865  if (chapter % 5 == 4 && chapter != 14) {
 866      // 第 5、10 关的 BOSS 不是通关条件：路线测试只验证终点可达，BOSS 本体由第五组用例覆盖。
 867      route.level.boss = false;
 868      route.projectiles.clear();
```


### L870–882

从下标十开始把每块左端加 25 作目标。失败诊断额外记录平台号、目标、首领生命、胜利状态以及宽字符数字序列，帮助区分没落稳、已结算或受伤。

```cpp
 870  for (std::size_t i = 10; i < route.level.platforms.size(); ++i) {
 871      const float expandedTarget = route.level.platforms[i].x + 25;
 872      if (!travelTo(route, expandedTarget)) {
 873          std::string codes;
 874          for (wchar_t ch : route.deathReason) codes += std::to_string(static_cast<int>(ch)) + ",";
 875          throw std::runtime_error("Expanded route blocked: chapter=" + std::to_string(chapter + 1) +
 876              ", i=" + std::to_string(i) + ", target=" + std::to_string(static_cast<int>(expandedTarget)) +
 877              ", x=" + std::to_string(route.player.body.x) + ", y=" + std::to_string(route.player.body.y) +
 878              ", dead=" + std::to_string(route.dead) + ", stun=" + std::to_string(route.player.stun) +
 879              ", boss=" + std::to_string(route.bossHealth) + ", won=" + std::to_string(route.won) +
 880              ", codes=" + codes);
```


<a id="c42l883"></a>
### L883–898

末关另恢复满血十二，清敌和弹，直接把角色放在首领左四百、两者脚底同高的位置。在通常 385 触发线外主动发射，测试隔离后的伤害与门禁，不是跑完整关的输入录像。

```cpp
 883  if (chapter == 14) {
 884      // 站在终点平台前半段，恢复满血 BOSS：终焉关必须击杀它才能走进终点门。
 885      route.level.boss = true;
 886      route.bossHealth = 12;
 887      // 清掉扩展段残留的随机弹幕与敌人，单独验证“躲 BOSS 弹幕并击杀”这一段。
 888      route.projectiles.clear();
 889      route.level.enemies.clear();
 890      route.player.body.x = route.level.bossBody.x - 400.0f;
 891      route.player.body.y = route.level.bossBody.y + route.level.bossBody.h - route.player.body.h;
 892      bool defeated = false;
 893      // 记录最后一次尝试的过程数据，失败时一起抛出，方便定位“打不掉”发生在哪一环。
 894      std::string fightInfo;
 895      // 玩家只有一滴血，站在 BOSS 弹幕里对射必然被秒；这里从竞技场外缘（BOSS 开火半径之外）
 896      // 连续射击，验证满血 BOSS 可以被正常击败、然后门会打开。靠近后的弹幕与可躲性由
 897      // “Slow boss must fire three bullets”与“Final chapter must require the boss”两组用例覆盖。
```


### L899–914

复制局面后至多 900 步持续射击，角色死或首领清零即停。保存副本位置、生命、朝向、弹数和眩晕。只有自己活着且对手归零才写回。否则把原局、首领、门和最后尝试并列写到异常消息。

```cpp
 899      World fight = route;
 900      for (int tick = 0; tick < 900 && !fight.dead && fight.bossHealth > 0; ++tick)
 901          fight.update({false, false, false, true}, FixedStep);
 902      fightInfo = "fight(dead=" + std::to_string(fight.dead) + ", boss=" + std::to_string(fight.bossHealth) +
 903          ", x=" + std::to_string(fight.player.body.x) + ", y=" + std::to_string(fight.player.body.y) +
 904          ", facing=" + std::to_string(fight.facing) + ", proj=" + std::to_string(fight.projectiles.size()) +
 905          ", stun=" + std::to_string(fight.player.stun) + ", won=" + std::to_string(fight.won) + ")";
 906      if (!fight.dead && fight.bossHealth <= 0) { route = fight; defeated = true; }
 908  if (!defeated) throw std::runtime_error("Full-health BOSS must be defeatable from the arena edge: x=" +
 909      std::to_string(route.player.body.x) + ", y=" + std::to_string(route.player.body.y) +
 910      ", dead=" + std::to_string(route.dead) + ", stun=" + std::to_string(route.player.stun) +
 911      ", boss=" + std::to_string(route.bossHealth) +
 912      ", bx=" + std::to_string(route.level.bossBody.x) + ", by=" + std::to_string(route.level.bossBody.y) +
 913      ", goal=" + std::to_string(route.level.goal.x) + ", proj=" + std::to_string(route.projectiles.size()) +
 914      ", last=" + fightInfo);
```


### L915–932

首领倒下后单查门是否开启。收尾前另清干扰和残弹。以 0、12、…、120 为起跳步，各复制一次，最多右行射击 240 步，活着获胜才接受并停止。

```cpp
 915      // BOSS 倒下后再进终点门，验证门确实打开。
 916      route.player.body = route.level.goal;
 917      steps(route, 2);
 918      require(route.won && !route.dead, "Final chapter gate must open after the boss falls");
 919      // BOSS 倒下后残留弹幕与 Claude 的持续封禁仍会致命；终焉关的 Claude 由第五组用例单独验证，
 920      // 这里清场后只验证收尾路线的可通过性。
 921      route.projectiles.clear();
 922      route.level.enemies.clear();
 924  // 收尾段先直接小跑起跳；若终点在更高平台，再倒退几步尝试不同起跳时机。
 925  route.projectiles.clear();
 926  bool finished = false;
 927  for (int start : {0, 12, 24, 36, 48, 60, 72, 84, 96, 108, 120}) {
 928      World finish = route;
 929      for (int tick = 0; tick < 240 && !finish.dead && !finish.won; ++tick)
 930          finish.update({false, true, tick == start, true}, FixedStep);
 931      if (finish.won && !finish.dead) { route = finish; finished = true; break; }
```


### L933–942

第一轮没有成功，再组合向左小退、原地或前进的助跑步数，起跳间隔缩到六，允许 300 步。每次都从副本试；内层 break 只退出最近一重循环，要结合 finished 看后续控制流。

```cpp
 933  if (!finished) {
 934      for (int approach : {-8, -4, 0, 16, 32}) for (int start = 0; start <= 120; start += 6) {
 935          World finish = route;
 936          steps(finish, std::abs(approach), {approach < 0, approach > 0, false, true});
 937          for (int tick = 0; tick < 300 && !finish.dead && !finish.won; ++tick)
 938              finish.update({false, true, tick == start, true}, FixedStep);
 939          if (finish.won && !finish.dead) { route = finish; finished = true; break; }
 940          if (finished) break;
```


<a id="c42l943"></a>
### L943–949

只有所有尝试仍未到门才收集诊断。平台右边大于 3900 且左边小于 4700 就记录取整的 x、y、宽，不要求整块在区间内。L948–949 接着附全部上排机关的坐标，不受前一条件限制。

```cpp
 943  if (!finished) {
 944      std::string geometry;
 945      for (const auto& tile : route.level.platforms)
 946          if (tile.right() > 3900 && tile.x < 4700) geometry += "[" + std::to_string(static_cast<int>(tile.x)) + "," +
 947              std::to_string(static_cast<int>(tile.y)) + "," + std::to_string(static_cast<int>(tile.w)) + "]";
 948      for (const auto& trap : route.level.overheadTraps)
 949          geometry += "T" + std::to_string(static_cast<int>(trap.body.x)) + "," + std::to_string(static_cast<int>(trap.body.y));
```

|源码行|本行的作用与核对要点|
|---|---|
|L943|只有所有抵达尝试失败才生成详情。|
|L944|先留空几何摘要。|
|L945|逐块查末段附近平台。|
|L946|右缘过3900且左缘未至4700才追加整数横坐标。|
|L947|追加顶面和宽以还原落脚区间。|
|L948|另查所有上排机关，不套平台过滤条件。|
|L949|用T区分机关，附左上位置便于查撞头。|


### L950–961

Windows 下逐个 wchar_t 转无符号整数并用逗号隔开，保留 UTF-16 代码单元，不能把代理对误读为两个独立字符。异常依次带人读关号、玩家位置、门的四个分量、首领余血、几何摘要、死亡与获胜两标志、眩晕秒数及原因序列。

```cpp
 950  // 死亡原因按 UTF-16 码点记录，避免窄字符转换截断中文提示。
 951  std::string reason;
 952  for (wchar_t code : route.deathReason) reason += std::to_string(static_cast<unsigned>(code)) + ",";
 953  throw std::runtime_error("Finish not reached: chapter=" + std::to_string(chapter + 1) +
 954      ", x=" + std::to_string(route.player.body.x) + ", y=" + std::to_string(route.player.body.y) +
 955      ", goal=" + std::to_string(static_cast<int>(route.level.goal.x)) + "," + std::to_string(static_cast<int>(route.level.goal.y)) + "," +
 956      std::to_string(static_cast<int>(route.level.goal.w)) + "," + std::to_string(static_cast<int>(route.level.goal.h)) +
 957      ", boss=" + std::to_string(route.bossHealth) + ", geom=" + geometry +
 958      ", dead=" + std::to_string(route.dead) + ", won=" + std::to_string(route.won) +
 959      ", stun=" + std::to_string(route.player.stun) +
 960      ", reason=" + reason);
```

|源码行|本行的作用与核对要点|
|---|---|
|L951|准备独立死亡原因字符串。|
|L952|逐宽字符转无符号数字，避免中文窄化丢失。|
|L953|抛异常先标人读关号，定位失败关。|
|L954|附角色坐标看停在哪里。|
|L955|列出门左上角供比较距离。|
|L956|补门宽高以判断是否真正相交。|
|L957|附首领余血和地形，区分门锁与地形问题。|
|L958|列死与胜，辨别死亡、未到门或已结束。|
|L959|附眩晕剩余秒数，解释输入为何无效。|
|L960|拼完整死亡原因交给外层重试。|


### L962–968

未抛出才标记本轮成功，外层循环会因 routed 为真退出。出错只保留最后一条 what 文本，直至本章尝试耗尽仍未成功才把它重新抛给自测总入口。

```cpp
 962  routed = true;
 963  } catch (const std::runtime_error& error) { failure = error.what(); }
 965  if (!routed) throw std::runtime_error(failure);
```

|源码行|本行的作用与核对要点|
|---|---|
|L962|全部检查完成才记本章成功。|
|L963|本轮失败保留最后异常文字供重试耗尽时用。|
|L965|仍无成功才向总入口报错，防吞掉整章失败。|


<a id="f43"></a>
## 43　tests/StarTests.cpp · 挑战达成与授星边界

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/tests/StarTests.cpp) · [回到路线](#route)


### L1–18

requireStar 失败用消息定位。测试自列十五关时间表，零表示不按秒判第一星。每章八种掩码覆盖三项的所有真假组合。每次重建世界并临时设已赢，只测授星，先验证金币目标不超过总数。

```cpp
   1  // 星级回归：覆盖独立条件组合、门槛边界、击杀保留与真实通关冻结。
   2  #include "StarSystem.h"
   3  #include "World.h"
   4  #include <stdexcept>
   6  namespace game {
   7  namespace {
   8  void requireStar(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
  10  void runStarTests() {
  11      // 第一组：每关枚举八种条件组合，确认不是必须先取得前一星才能取得后一星。
  12      // 按玩家看到的关号列出限时，0 表示第一星不计时。用独立的目标值检查压线和超时一帧。
  13      constexpr int limits[] = {60, 0, 0, 0, 0, 90, 85, 100, 0, 0, 0, 0, 0, 75, 0};
  14      for (int chapter = 0; chapter < 15; ++chapter) {
  15          const auto rules = starRules(chapter);
  16          for (int mask = 0; mask < 8; ++mask) {
  17              World w; w.load(chapter); w.won = true;
  18              requireStar(rules.coinTarget <= static_cast<int>(w.level.coins.size()), "Star coin quota exceeds available coins");
```


### L19–31

低位控制第一项。失败型记录用反值，直接击败用正值。第三关先登记编号 0 和 1，第三次故意在 2 和重复 0 中选择，检查要求不同敌人。每逢首领关仅成功时记击败，第十四关先设两次死亡。

```cpp
  19  const bool pass = (mask & 1) != 0;
  20  w.challenge.fellIntoPit = !pass;
  21  w.challenge.killedByLaser = !pass;
  22  w.challenge.killedBySaw = !pass;
  23  w.challenge.killedByClaude = !pass;
  24  w.challenge.blastedClaude = pass;
  25  w.challenge.hitByGpt = !pass;
  26  if (chapter == 2) {
  27      w.scoring.defeatEnemy(0); w.scoring.defeatEnemy(1);
  28      w.scoring.defeatEnemy(pass ? 2 : 0);
  30  if ((chapter + 1) % 5 == 0 && pass) w.scoring.defeatBoss();
  31  if (chapter == 13) w.deaths = 2;
```


### L32–44

非计时用 999 秒排除误判，计时成功正好到限、失败多一步。第二位控制白饭，第三位让币数刚够或差一。双重取反将位值变成 0/1 后求和，再逐位比较明细，最后撤销通关或切无尽都应零星。

```cpp
  32  // 非计时任务即使超时也能拿星。
  33  w.elapsed = 999;
  34  if (limits[chapter] > 0) w.elapsed = limits[chapter] + (pass ? 0.0f : FixedStep);
  35  w.level.feathers.front().collected = (mask & 2) != 0;
  36  const int coins = rules.coinTarget - ((mask & 4) ? 0 : 1);
  37  for (int i = 0; i < coins; ++i) w.scoring.collectCoin(i);
  38  const auto result = evaluateStars(w);
  39  requireStar(result.count == !!(mask & 1) + !!(mask & 2) + !!(mask & 4), "Independent star combination failed");
  40  for (int i = 0; i < 3; ++i) requireStar(result.achieved[i] == ((mask & (1 << i)) != 0), "Wrong star objective state");
  41  w.won = false; requireStar(evaluateStars(w).count == 0, "Unfinished challenge cannot settle stars");
  42  w.won = true; w.endless = true; requireStar(evaluateStars(w).count == 0, "Endless mode cannot settle stars");
```


### L45–54

第三关先放入击败、拾币、探索标记和 23 秒用时。复活应四项全留，重开应四项全清。两次断言是同一组字段的镜像，能查出只清了一半的重置。

```cpp
  45  // 第二组：第三关必须存在可击败的敌人；击杀、收集和累计时间跨重生保留，重开清除。
  46  World w; w.load(2);
  47  requireStar(!w.level.enemies.empty(), "Missing Grok");
  48  w.scoring.defeatEnemy(0); w.scoring.collectCoin(0); w.level.feathers.front().collected = true; w.elapsed = 23;
  49  w.die(L"星级重生测试"); w.respawn();
  50  requireStar(w.scoring.defeatedEnemyCount() == 1 && w.scoring.coinsCollected() == 1 &&
  51      w.level.feathers.front().collected && w.elapsed == 23, "Respawn lost challenge objective progress");
  52  w.restart();
  53  requireStar(w.scoring.defeatedEnemyCount() == 0 && w.scoring.coinsCollected() == 0 &&
  54      !w.level.feathers.front().collected && w.elapsed == 0, "Restart retained old objectives");
```


### L55–66

第二区域跌出底线，复活后仍算掉坑，重开才消除。第十二关对首敌位置直接结算，查特殊击败标志。切第十三关让文字弹正好重叠，盾挡住眩晕但挑战应记中弹，同时不能残留上一关记录。

```cpp
  55  // 通过实际碰撞验证任务记录，重生不能洗掉失败，重开才算新的一局。
  56  w.load(1); w.player.body.y = 750; w.update({}, FixedStep);
  57  requireStar(w.respawn() && w.challenge.fellIntoPit, "Pit failure lost on respawn");
  58  w.restart(); requireStar(!w.challenge.fellIntoPit, "Pit failure retained on restart");
  59  w.load(11);
  60  const Rect target = w.level.enemies.front().body;
  61  w.detonateGrenade(target.x, target.y);
  62  requireStar(w.challenge.blastedClaude, "Direct grenade kill missing");
  63  w.load(12); w.player.stunShields = 1;
  64  w.projectiles.push_back({w.player.body, 0, 0, 1, true, ShotKind::Text});
  65  w.update({}, FixedStep);
  66  requireStar(w.challenge.hitByGpt && w.player.stun == 0 && !w.challenge.blastedClaude, "Shielded hit or chapter reset");
```


### L67–76

第十四关设第三次死亡，即使时间足也不能拿第一星。末关封禁尚待保存时拒绝复活，模拟保存完成后跨章节回十一会重建记录。已在十一受击则只清旗保留失败。无尽只死不封，能在原模式复活。

```cpp
  67  w.load(13); w.won = true; w.deaths = 3;
  68  requireStar(!evaluateStars(w).achieved[0], "Fourth life counted as speedrun");
  69  w.load(14); w.dieFromClaude();
  70  requireStar(w.banPending && !w.respawn(), "Unsaved ban bypassed");
  71  w.banPending = false;
  72  requireStar(w.respawn() && w.chapter == 10 && !w.challenge.killedByClaude, "Wrong chapter after ban");
  73  w.checkpointActive = true; w.dieFromClaude(); w.banPending = false;
  74  requireStar(w.respawn() && !w.checkpointActive && w.challenge.killedByClaude, "Chapter eleven ban lost");
  75  w.load(0, true); w.dieFromClaude();
  76  requireStar(w.dead && !w.banPending && w.respawn() && w.endless, "Endless ban affected campaign");
```


### L77–87

首关三十秒碰门，只达第一项，再以十秒大步长送输入，分、时间、星仍不变。普通五关和末关采用同样碰门动作，只有前者可在首领活着时通过。

```cpp
  77  // 第三组：通过实际终点触发结算，随后规则更新不得改变分数、用时与星级。
  78  w.load(0); w.elapsed = 30; w.player.body = w.level.goal; w.update({}, FixedStep);
  79  requireStar(w.won && evaluateStars(w).count == 1, "Goal did not award timed completion star");
  80  const auto time = w.elapsed; const auto score = w.scoring.total();
  81  w.update({false, true, true}, 10);
  82  requireStar(w.elapsed == time && w.scoring.total() == score && evaluateStars(w).count == 1, "Victory did not freeze result");
  83  // 第 5 关的 BOSS 现在可以选择绕过；第 15 关仍必须击败 BOSS 才开放终点。
  84  w.load(4); w.player.body = w.level.goal; w.update({}, FixedStep);
  85  requireStar(w.won, "Optional boss must not lock the fifth chapter goal");
  86  w.load(14); w.player.body = w.level.goal; w.update({}, FixedStep);
  87  requireStar(!w.won, "Final chapter must require the boss before victory");
```


### L88–94

第一按钮左上角包含，第二、三按钮内分别重开、主页。x=360 是第一按钮右端，必须返回无操作，避免相邻区域误触。

```cpp
  88  // 第四组：按钮边界及空白点击映射，防止全屏坐标转换后误操作。
  89  requireStar(victoryScreenClick(160, 506) == VictoryAction::Next &&
  90      victoryScreenClick(400, 530) == VictoryAction::Restart &&
  91      victoryScreenClick(700, 530) == VictoryAction::Home &&
  92      victoryScreenClick(360, 530) == VictoryAction::None, "Victory button hit regions mismatch");
```


<a id="f44"></a>
## 44　tests/RouteTests.cpp · 复制世界并搜索可通关输入序列

[对照源码](https://github.com/liqiu007/game/blob/9ddd66dc9af4039f6b04cbcb9146c1cec1faa944/tests/RouteTests.cpp) · [回到路线](#route)


### L1–18

这里的 progress 是给搜索排序的估计值，不会写玩家积分。通常以 x 奖励前进，锁门且首领存活时取倒数第四台左缘加 32 为理想位置，离开越远罚越多，每消耗首领一点生命补 30。要求平台数至少四。

```cpp
   1  // 独立实战路线测试：从出生点开始，保留完整关卡，只通过按键推进世界。
   2  #include "World.h"
   3  #include <algorithm>
   4  #include <cmath>
   5  #include <iostream>
   6  #include <vector>
   8  namespace game {
   9  namespace {
  10  // 优先向终点前进，兼顾落地后可以再次起跳。锁门时留在门前攻击首领。
  11  float progress(const World& world) {
  12      float x = world.player.body.x;
  13      if (world.level.bossGate && world.bossHealth > 0) {
  14          // 在跑道入口前一台对准首领射击，避免同时进入两位守门者的攻击范围。
  15          const auto& approach = world.level.platforms[world.level.platforms.size() - 4];
  16          const float firingPoint = approach.x + 32;
  17          x = firingPoint - std::abs(x - firingPoint) + (12 - world.bossHealth) * 30;
```


### L19–28

每留一次跳跃加 30，站稳加 65，剩余眩晕每秒减 60，避免只保留冲得最远但无处落脚的状态。相似要求剩跳完全相同，横差小于 20、纵差小于 24、竖速差小于 150；不同弹幕或机关相位仍可能被合并。

```cpp
  19      // 地面等待能躲过激光，还能等下一次射击。避免把所有路线都挤到空中。
  20      return x + world.player.jumpsLeft * 30 + (world.player.grounded ? 65 : 0) - world.player.stun * 60;
  23  // 同一位置保留不同的跳跃阶段，避免每次都选到相同的落点和时机。
  24  bool similar(const Player& a, const Player& b) {
  25      return a.jumpsLeft == b.jumpsLeft && std::abs(a.body.x - b.body.x) < 20 &&
  26          std::abs(a.body.y - b.body.y) < 24 && std::abs(a.vy - b.vy) < 150;
```


### L29–41

候选从一个完整世界开始，最多 360 轮且没有候选提前停止。右移或等待乘正常、起跳、快落，最多六个分支，reserve 只预留容量。无跳数跳过起跳，接地跳过快落，复制世界后再试以隔离状态。

```cpp
  29  bool findRoute(const World& start, int frames, std::size_t width) {
  30      std::vector<World> routes{start};
  31      float farthest = 0;
  32      // 每段可选择向右或等待，配合起跳、正常移动或快速下落。全程按住 J。
  33      for (int round = 0; round < 360 && !routes.empty(); ++round) {
  34          std::vector<World> next;
  35          next.reserve(routes.size() * 6);
  36          for (const auto& route : routes) {
  37              for (bool right : {true, false}) {
  38                  for (int action = 0; action < 3; ++action) {
  39                      if (action == 1 && route.player.jumpsLeft == 0) continue;
  40                      if (action == 2 && route.player.grounded) continue;
  41                      World trial = route;
```


### L42–50

每段最多 frames 步，死亡就停。左键恒假，右键按分支，起跳只在段首，射击恒真，快落仅动作二，起跳段末松键。赢就输出人读章节号和模拟秒数，立即成功。

```cpp
  42  for (int frame = 0; frame < frames && !trial.dead; ++frame) {
  43      const bool jump = action == 1 && frame == 0;
  44      // 每段最后一帧松开跳跃键，下一段才能再按。
  45      trial.update({false, right, jump, true, action == 2, action == 1 && frame + 1 < frames}, FixedStep);
  46      if (trial.won) {
  47          std::cout << "PASS chapter " << start.chapter + 1 << " in " << trial.elapsed << "s" << std::endl;
  48          return true;
```


### L51–64

死亡直接淘汰。若已下落、无跳且未站稳，就在前方约 230 px 内寻找顶面不高于脚底的台。没有则剪枝。这里只看平台矩形，未完整预测高路与动态实体。最远值只统计保留到此的段尾，随后移动副本入下一层。

```cpp
  51  if (trial.dead) continue;
  52  // 已用完二段跳且跌到所有可达平台下方的路线没有落点。
  53  if (!trial.player.grounded && trial.player.jumpsLeft == 0 && trial.player.vy > 0) {
  54      bool landing = false;
  55      for (const auto& p : trial.level.platforms)
  56          if (p.right() > trial.player.body.x && p.x < trial.player.body.x + 230 &&
  57              p.y >= trial.player.body.bottom()) landing = true;
  58      if (!landing) continue;
  60  farthest = std::max(farthest, trial.player.body.x);
  61  next.push_back(std::move(trial));
```


### L65–82

生成 0 到 next.size()−1 的下标并按估值从大到小排序，避免排序整份世界。清旧层，逐个与保留者比较相似度，只移动不重复项，满 width 即停。最后的最远位置是排查线索，找不到不等于数学上无路。

```cpp
  65      // 只排序下标，避免排序时反复移动整份地图。
  66      std::vector<std::size_t> order;
  67      for (std::size_t i = 0; i < next.size(); ++i) order.push_back(i);
  68      std::sort(order.begin(), order.end(), [&](auto a, auto b) { return progress(next[a]) > progress(next[b]); });
  69      routes.clear();
  70      for (auto i : order) {
  71          bool duplicate = false;
  72          for (const auto& kept : routes)
  73              if (similar(kept.player, next[i].player)) duplicate = true;
  74          if (!duplicate) routes.push_back(std::move(next[i]));
  75          if (routes.size() == width) break;
  78  std::cout << "No route found in chapter " << start.chapter + 1 << ", farthest x=" << farthest << std::endl;
  79  return false;
```


### L83–95

前十五轮各载一关，余四轮都重载下标 9。每轮用同一初始布局依次尝试每段 20 步宽 18、18 步宽 65、24 步宽 85。与运算短路，任何一次成功都不会记失败。最终进程码只区分零次和至少一次失败。

```cpp
  83  // 各关独立记录结果，便于一次定位多处可能卡住的位置。
  84  int runRouteTests() {
  85      int failed = 0;
  86      // 第十关额外抽取四组原生巡逻配置，覆盖不同的 GPT 和 Gemini 分布。
  87      for (int run = 0; run < 19; ++run) {
  88          World start;
  89          start.load(run < 15 ? run : 9);
  90          // 同一张地图上再试更细的跳跃时机，不重新抽取敌人。
  91          if (!findRoute(start, 20, 18) && !findRoute(start, 18, 65) && !findRoute(start, 24, 85)) ++failed;
  93      return failed == 0 ? 0 : 1;
```


<a id="audit"></a>
## 核对清单

以固定提交的 Git 文件树为准，逐文件按 LF 拆行，过滤空白、仅含括号分隔符的行及资产。三个图集保留调色板与帧表的声明，略去 L6–69、L71 起至 AiSprites.h L665、CharacterSprites.h L467、GeminiSprites.h L270 的资产区。代码列包含预处理指令，纯注释另计。逐章提取行号，与应收行号按顺序逐项比较，重复、遗漏、顺序不同均会触发错误。44 个文件共 10,446 个物理行。下表收录 6,764 行代码和 1,086 行纯注释。末列所列 7 个文件共 17 段已在对应代码块下逐行补注 734 行。破折号表示本次未改动该章节。语义抽查见表后。

|相对路径|物理行数|代码|纯注释|本次逐行补注范围|
|---|---:|---:|---:|---|
|src/main.cpp|53|45|5|—|
|src/Game.h|33|21|9|—|
|src/Game.cpp|925|705|99|—|
|src/Controls.h|13|7|3|—|
|src/World.h|260|183|56|—|
|src/World.cpp|414|291|58|—|
|src/AdventureMechanics.h|16|10|5|—|
|src/AdventureMechanics.cpp|150|106|19|—|
|src/SpikeActivity.h|49|31|12|—|
|src/SpikeActivity.cpp|127|86|17|—|
|src/SpecialTraps.h|10|5|3|—|
|src/SpecialTraps.cpp|23|15|4|—|
|src/Combat.h|7|5|1|—|
|src/Combat.cpp|254|175|36|—|
|src/LevelDesign.cpp|1484|1049|217|—|
|src/system.h|57|38|14|—|
|src/system.cpp|160|107|25|—|
|src/StarSystem.h|22|17|2|—|
|src/StarSystem.cpp|172|123|21|—|
|src/DisplayLayout.h|20|13|3|—|
|src/SceneRenderer.h|12|8|3|—|
|src/SceneRenderer.cpp|468|355|36|L102–191、212–303|
|src/CharacterRenderer.h|13|9|3|—|
|src/CharacterRenderer.cpp|155|116|19|L15–38、100–127|
|src/CharacterSprites.h|475|10|2|—|
|src/AiSprites.h|673|10|2|—|
|src/GeminiSprites.h|270|5|1|—|
|src/Feedback.h|68|52|4|—|
|src/RetroUI.h|54|29|14|—|
|src/RetroUI.cpp|191|129|15|L72–105、138–191|
|src/Menu.h|77|63|10|—|
|src/Menu.cpp|901|680|74|L266–336、651–829、855–901|
|src/Account.h|73|51|18|—|
|src/PlayerSystem.cpp|363|258|42|—|
|src/AudioSettings.h|33|22|3|—|
|src/Music.h|9|6|1|—|
|src/Music.cpp|142|108|12|—|
|src/Sound.h|80|59|6|—|
|tests/WorldTests.cpp|348|299|34|L80–132、209–257|
|tests/AdventureTests.cpp|120|95|11|—|
|tests/EconomyTests.cpp|515|446|46|L158–224、270–289、348–360|
|tests/ExtendedTests.cpp|968|781|100|L689–713、771–838、943–968|
|tests/StarTests.cpp|94|78|9|—|
|tests/RouteTests.cpp|95|63|12|—|

<a id="checks"></a>
## 逐文件语义抽查

下面列出静态阅读时核对的 100 个位置。每行给出一组依据和可复查的结论。检查程序另对固定提交中每一处的行号和关键字做匹配。匹配成功只说明位置无误，测试段落讲的是预期行为，没有在 Windows 上运行 EasyX 或执行测试。

|文件|行号与检索词|核对内容|
|---|---|---|
|[src/main.cpp](#f1)|L7 `runSelfTests`、L8 `runRouteTests`、L52 `application.run`|两条测试先返回，普通启动才传预览值。|
|[src/Game.h](#f2)|L18 `optional`|无尽备份允许为空。|
|[src/Game.cpp](#f3)|L119 `setMusic`、L436 `previousKeys`、L593 `pendingJump`、L602 `pendingJump`、L847 `platformSolid`|音乐跟随焦点，按键看前帧，跳跃请求在首个模拟步后清掉，预测只查实体平台。|
|[src/Controls.h](#f4)|L11 `previous`|W 的按下沿和当前持续状态占不同字段。|
|[src/World.h](#f5)|L22 `120`、L178 `MaxHealth`、L228 `banPending`|步长为 1/120 秒，默认一点生命，待保存时禁止复活。|
|[src/World.cpp](#f6)|L16 `a.right`、L155 `hitRect`、L270 `usePotion`、L318 `input.right`、L337 `previousBottom`、L349 `jumpsLeft`、L401 `bossGate`|贴边不算交叠，平台受爆炸半径约束，药水靠短路保护，方向相减，旧脚底用于单向台，落地补跳，终点另查门禁。|
|[src/AdventureMechanics.h](#f7)|L12 `jumpScale`|跳跃倍率默认一。|
|[src/AdventureMechanics.cpp](#f8)|L74 `0.12`、L75 `0.1`、L86 `0.45`、L128 `1.1`|预按和离边的时长不同，松手截速一次，落刺停台后等 1.1 秒。|
|[src/SpikeActivity.h](#f9)|L22 `holdSeconds`|满伸阶段保持 0.75 秒。|
|[src/SpikeActivity.cpp](#f10)|L19 `60`、L56 `retractable`、L125 `bottom`|速度先按参考步折秒，偶数组可动，伸缩保持底边。|
|[src/SpecialTraps.h](#f11)|L9 `bool`|受击接口返回布尔值。|
|[src/SpecialTraps.cpp](#f12)|L21 `world.dead`|已相交但免伤时不必停止本步。|
|[src/Combat.h](#f13)|L6 `before`|战斗需要移动前的只读快照。|
|[src/Combat.cpp](#f14)|L28 `lightningX`、L87 `before`、L120 `nextStarVolley`、L205 `overlaps`、L232 `hitByGpt`|预警锁列，踩踏读旧脚底，双星共用组号，先拦截，文字碰盾也记命中。|
|[src/LevelDesign.cpp](#f15)|L391 `resize`、L425 `brittleSlot`、L1068 `bandDist`、L1258 `remap`、L1332 `placeCampaignCheckpoints`、L1344 `placeCampaignCheckpoints`、L1475 `theme`|非教学布局只留首台，断桥取余，危险占比带外计罚，裁剪重映射，两次选旗，无尽主题分段切换。|
|[src/system.h](#f16)|L29 `coinCount`|cleared 扣除了金币项。|
|[src/system.cpp](#f17)|L65 `distanceMeters`|无尽按最远距离，回头不减。|
|[src/StarSystem.h](#f18)|L10 `achieved`|三个布尔位另配总数。|
|[src/StarSystem.cpp](#f19)|L66 `deaths`、L96 `coinsCollected`|十四关第一项有死亡上限，第三项按枚数。|
|[src/DisplayLayout.h](#f20)|L10 `logicalX`|先减视口左偏移再按宽比换算。|
|[src/SceneRenderer.h](#f21)|L9 `camera`|风景镜头默认零。|
|[src/SceneRenderer.cpp](#f22)|L43 `starY`、L196 `camera`、L341 `128`|尾迹复用星体曲线，背景用离散滚动，贴图透明度有阈值。|
|[src/CharacterRenderer.h](#f23)|L10 `falling`|省略最后两项适合静止预览。|
|[src/CharacterRenderer.cpp](#f24)|L45 `sprites::index`、L84 `role`、L89 `falling`|统一字符解码，敌人按姿态加偏移，玩家空中分升降。|
|[src/CharacterSprites.h](#f25)|L471 `26`|大写区之后才是小写区。|
|[src/AiSprites.h](#f26)|L670 `52`|数字符号从 52 开始。|
|[src/GeminiSprites.h](#f27)|L70 `Frames`|三组姿态各 64 行。|
|[src/Feedback.h](#f28)|L30 `720`|粒子重力与玩家重力分开。|
|[src/RetroUI.h](#f29)|L31 `alpha`|透明度默认 150。|
|[src/RetroUI.cpp](#f30)|L33 `AlphaBlend`、L61 `textwidth`|单像素混色，居中先量字宽。|
|[src/Menu.h](#f31)|L29 `hasSession`|继续只针对无尽会话。|
|[src/Menu.cpp](#f32)|L79 `hasSession`、L149 `170`、L215 `buyPotion`、L582 `delta`、L846 `cursorOn`|继续受限，卡片含间隔，确认后才扣款，双按钮切换，光标由时间控制。|
|[src/Account.h](#f33)|L33 `PotionLimit`|药水定价 12，容量二。|
|[src/PlayerSystem.cpp](#f34)|L103 `newestTime`、L198 `writableDirectory`、L221 `balance`、L361 `previous`|读最新，写首个可写目录，实际输出六版，通关失败整体回滚。|
|[src/AudioSettings.h](#f35)|L15 `sfx`|两个开关全部提取后才更新。|
|[src/Music.h](#f36)|L7 `22050`|每秒 22050 个采样。|
|[src/Music.cpp](#f37)|L10 `126`、L114 `beats`、L138 `24576`|每格 2625 个样本，合并延音，输出留余量。|
|[src/Sound.h](#f38)|L32 `dwLoops`、L63 `waveOutPause`|缓冲区循环，关音乐时可暂停。|
|[tests/WorldTests.cpp](#f39)|L71 `32`、L155 `3400`、L267 `16`|曲长三十二节，教学路线期望 3400，选关断言实际十六项。|
|[tests/AdventureTests.cpp](#f40)|L86 `chapter`|实际高路试跑五章。|
|[tests/EconomyTests.cpp](#f41)|L70 `24`、L107 `potions`、L477 `sixty.update`、L478 `FixedStep`|先扣十二币、旧档无药水、两种步长按相同时间比对。|
|[tests/ExtendedTests.cpp](#f42)|L107 `720`、L606 `24`、L843 `enemies`、L890 `400`|复活站六秒，无尽尝试二十四段，地形测试先清敌，末关另设距首领四百的试验点。|
|[tests/StarTests.cpp](#f43)|L16 `mask`、L34 `FixedStep`|三项八种组合，限时失败只多一步。|
|[tests/RouteTests.cpp](#f44)|L45 `trial.update`、L87 `19`、L91 `findRoute`|段末释放，十九轮，每轮最多三套搜索预算。|

### 自己复核

下面两条命令适用于有该提交的 Git Bash。第一条列出文件，第二条查看主循环中的一次固定步进。换成上表中的其他相对路径和行号即可复核对应章节。

```bash
git ls-tree -r --name-only 9ddd66dc9af4039f6b04cbcb9146c1cec1faa944 | grep -Ei '\.(cpp|h|hpp)$'
git show 9ddd66dc9af4039f6b04cbcb9146c1cec1faa944:src/Game.cpp | nl -ba | sed -n '586,605p'
```

复核覆盖时先为源文件的全部物理行编号，再跳过空白、只含空白和 `{};,` 的行及上表说明的资产区域。去掉前导空白后以 `//` 开头的行归入纯注释，其余归入代码。每个文件章节只读代码块左侧编号、列表加粗行号和引用开头的行号，正文提及的交叉引用不计。将两组编号依次比较，可以发现缺号、多号和乱序。由此能确定行号覆盖，语义仍需结合前后文判断。

[回到目录](#contents) · [回到路线](#route)
