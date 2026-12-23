// 模块说明：表现层主循环。负责窗口、输入采集、120 Hz 固定步长更新、页面切换与全部绘制。
// 主循环顺序：读取键盘/鼠标 → 菜单交互 → world.update(...) → 通关/死亡处理 → render()。
// 自动截图模式（Preview 枚举）也在这里：加载指定关卡跑几帧后把画面存成 *-smoke-test.png。
// 新增 HUD 文案或结算提示时改 render()；新增自动截图模式时同时改 Game.h、main.cpp 与这里的分支。
// 游戏主循环与画面：收集输入、按固定步长更新世界，再绘制当前状态。
#include "Game.h"
#include "Account.h"
#include "StarSystem.h"
#include "RetroUI.h"
#include "Sound.h"
#include "SpecialTraps.h"
#include "SceneRenderer.h"
#include "Controls.h"
#include "DisplayLayout.h"
#include "CharacterRenderer.h"
#pragma warning(push)
#pragma warning(disable: 4201) // EasyX 消息结构使用匿名联合，仅在此头文件内忽略警告。
#include <graphics.h>
#pragma warning(pop)
#include <algorithm>
#include <chrono>
#include <cmath>
#include <string>
#include <thread>
#include <iostream>

namespace game {
namespace {
void box(const Rect& r, COLORREF color) {
    // 将浮点外框转换为像素矩形，右下边缘减一以匹配矩形宽高。
    setfillcolor(color);
    solidrectangle(static_cast<int>(r.x), static_cast<int>(r.y),
        static_cast<int>(r.right()) - 1, static_cast<int>(r.bottom()) - 1);
}
void label(int x, int y, const std::wstring& text, int size, COLORREF color) {
    // 统一设置字体、字号和颜色后输出界面文字。
    settextstyle(size, 0, L"Microsoft YaHei");
    settextcolor(color);
    outtextxy(x, y, text.c_str());
}
// 只读取按键当前是否按住；单次触发由主循环比较上一帧状态实现。
bool down(int key) { return (GetAsyncKeyState(key) & 0x8000) != 0; }
// HUD 右下角两个按钮的绘制和点击共用同一套 960×640 逻辑坐标。
const Rect kSettingsButton{744, 553, 184, 32};
bool insideButton(const Rect& button, int x, int y) {
    return x >= button.x && x < button.right() && y >= button.y && y < button.bottom();
}
const Rect kInvincibleButton{744, 590, 184, 32};
constexpr float kGrenadeThrowSpeed = 720.0f;
constexpr float kDefaultGrenadeAngle = 0.5235988f; // 30°


}

int Game::run(Preview preview, bool debugSix, bool allLevels) {
    const bool debugSession = debugSix || allLevels;
    // 第一步：创建窗口。正常启动停留主页面，截图模式直接进入指定页面或场景。
    const bool smokeTest = preview != Preview::None;
    // 昵称登录在图形窗口创建后执行。
    int pendingCoins = 0;
    // 正常启动使用时间种子；自动回归和预览保持固定种子，便于复现随机陷阱。
    if (!smokeTest) world = World(static_cast<std::uint32_t>(std::chrono::high_resolution_clock::now().time_since_epoch().count()));
    // 使用固定逻辑画布，窗口大小只影响最终缩放，不改变物理坐标。
    int widths[]{960, 1200, 1440, GetSystemMetrics(SM_CXSCREEN)};
    int heights[]{640, 800, 960, GetSystemMetrics(SM_CYSCREEN)};
    int appliedSize = menu.settings.windowSize;
    HWND window = initgraph(widths[appliedSize], heights[appliedSize]);
    IMAGE canvas(ScreenWidth, ScreenHeight);
    if (!window) return 1;
    // 大尺寸若超过当前显示器工作区，保持 3:2 比例缩小，防止系统单独截掉高度。
    MONITORINFO monitor{sizeof(MONITORINFO)};
    monitor.rcMonitor = {0, 0, widths[3], heights[3]};
    RECT outer{}, client{};
    GetWindowRect(window, &outer); GetClientRect(window, &client);
    if (GetMonitorInfo(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &monitor)) {
        // 全屏使用整块显示器区域；窗口档仍按不遮挡任务栏的工作区适配。
        widths[3] = monitor.rcMonitor.right - monitor.rcMonitor.left;
        heights[3] = monitor.rcMonitor.bottom - monitor.rcMonitor.top;
        const int maxW = static_cast<int>(monitor.rcWork.right - monitor.rcWork.left - (outer.right - outer.left - client.right));
        const int maxH = static_cast<int>(monitor.rcWork.bottom - monitor.rcWork.top - (outer.bottom - outer.top - client.bottom));
        for (int i = 0; i < 3; ++i) {
            const int unit = std::max(1, std::min({widths[i] / 3, heights[i] / 2, maxW / 3, maxH / 2}));
            widths[i] = unit * 3; heights[i] = unit * 2;
        }
        // 起始窗口也可能受小屏幕限制，首次绘制前用适配后的尺寸重新建立。
        if (client.right != widths[appliedSize] || client.bottom != heights[appliedSize]) {
            closegraph(); window = initgraph(widths[appliedSize], heights[appliedSize]);
            if (!window) return 1;
        }
    }
    // 无边框全屏不修改系统分辨率，覆盖当前显示器，仍可正常 Alt+Tab 切换应用。
    const auto applyDisplayStyle = [&]() {
        if (appliedSize != 3) return;
        SetWindowLongPtrW(window, GWL_STYLE, WS_POPUP | WS_VISIBLE);
        SetWindowLongPtrW(window, GWL_EXSTYLE, GetWindowLongPtrW(window, GWL_EXSTYLE) & ~(WS_EX_WINDOWEDGE | WS_EX_CLIENTEDGE));
        SetWindowPos(window, HWND_TOP, monitor.rcMonitor.left, monitor.rcMonitor.top,
            widths[3], heights[3], SWP_FRAMECHANGED | SWP_SHOWWINDOW);
    };
    applyDisplayStyle();
    Viewport viewport = fitViewport(widths[appliedSize], heights[appliedSize]);
    SetWindowTextW(window, L"game | 极限试炼");
    setbkmode(TRANSPARENT);
    BeginBatchDraw();
    Sound sound;
    // 音频设置在登录前生效。截图和测试不读写偏好，也不播放任何声音。
    auto& settings = menu.settings;
    std::filesystem::path audioPath;
    if (!smokeTest && !debugSession) {
        wchar_t folder[MAX_PATH]{};
        DWORD count = GetEnvironmentVariableW(L"LOCALAPPDATA", folder, MAX_PATH);
        if (count > 0 && count < MAX_PATH) {
            audioPath = std::filesystem::path(folder) / L"IWannaGame" / L"audio.txt";
            settings.audio.load(audioPath);
        }
    }
    sound.setEffects(!smokeTest && settings.audio.effects);
    // 切出窗口时只暂停播放，不改用户的开关。同一场景内由播放器保持进度。
    const auto syncMusic = [&](bool focused) {
        const MusicTheme theme = sceneMusic(world, menu.inGame());
        settings.musicUnavailable = !sound.setMusic(!smokeTest && focused && settings.audio.music, theme);
    };
    if (!smokeTest && !debugSession) {
        // 像素风冒险者名牌登录循环：所有绘制均在 960×640 逻辑画布上完成并按 viewport 等比缩放，
        // 失焦时停止背景视差与角色呼吸动画，取消或 Esc 直接退出，存储不可写时红字+弹窗双重拦截。
        menu.resetLogin();
        auto loginClock = std::chrono::steady_clock::now();
        bool loggedIn = false;
        while (!loggedIn && IsWindow(window)) {
            const auto frameNow = std::chrono::steady_clock::now();
            const float dt = static_cast<float>(std::min(std::chrono::duration<double>(frameNow - loginClock).count(), 0.1));
            loginClock = frameNow;
            const bool focused = GetForegroundWindow() == window;
            syncMusic(focused);
            if (focused && !paused) menu.loginAnimTime += dt;
            else menu.loginPressedButton = -1;

            const auto renderLoginFrame = [&]() {
                SetWorkingImage(&canvas);
                setbkmode(TRANSPARENT);
                menu.renderLogin();
                SetWorkingImage();
                setbkcolor(RGB(7, 11, 18));
                cleardevice();
                SetStretchBltMode(GetImageHDC(), COLORONCOLOR);
                StretchBlt(GetImageHDC(), viewport.x, viewport.y, viewport.width, viewport.height,
                    GetImageHDC(&canvas), 0, 0, ScreenWidth, ScreenHeight, SRCCOPY);
                FlushBatchDraw();
            };

            const auto handleLoginResult = [&](LoginResult result) -> int {
                if (result == LoginResult::LoggedIn) {
                    sound.play(SoundEffect::Jump);
                    loggedIn = true;
                    return 1;
                }
                if (result == LoginResult::Exit) return -1;
                if (result == LoginResult::RejectedEmpty) {
                    sound.play(SoundEffect::Death);
                } else if (result == LoginResult::RejectedStorage) {
                    sound.play(SoundEffect::Death);
                    renderLoginFrame();
                    MessageBoxW(window, menu.loginError.c_str(), L"登录未完成", MB_OK | MB_ICONWARNING);
                    loginClock = std::chrono::steady_clock::now();
                }
                return 0;
            };

            ExMessage msg{};
            while (peekmessage(&msg)) {
                if (!focused) continue;
                if (msg.message == WM_CHAR) {
                    if (msg.ch == 22) {
                        // 支持 Ctrl+V 粘贴纯文本昵称，自动截断至 20 字上限。
                        if (OpenClipboard(window)) {
                            if (HANDLE data = GetClipboardData(CF_UNICODETEXT)) {
                                if (const auto* clip = static_cast<const wchar_t*>(GlobalLock(data))) {
                                    for (std::size_t k = 0; clip[k] != L'\0' && menu.loginInput.size() < 20; ++k)
                                        if (clip[k] >= 32 && clip[k] != 127) menu.loginTypeChar(clip[k]);
                                    GlobalUnlock(data);
                                }
                            }
                            CloseClipboard();
                        }
                    } else if (msg.ch != L'\r' && msg.ch != L'\n' && msg.ch != L'\t' && msg.ch != 27) {
                        menu.loginTypeChar(msg.ch);
                    }
                } else if (msg.message == WM_KEYDOWN) {
                    if (msg.vkcode == VK_ESCAPE) {
                        EndBatchDraw(); closegraph(); return 0;
                    } else if (msg.vkcode == VK_F11) {
                        menu.settings.windowSize = menu.settings.windowSize == 3 ? 0 : 3;
                    } else if (msg.vkcode == VK_LEFT || msg.vkcode == VK_UP) {
                        menu.loginFocusButton = 0;
                    } else if (msg.vkcode == VK_RIGHT || msg.vkcode == VK_DOWN) {
                        menu.loginFocusButton = 1;
                    } else if (msg.vkcode == VK_TAB) {
                        menu.loginMoveFocus(1);
                    } else if (msg.vkcode == VK_RETURN) {
                        if (menu.loginFocusButton == 1) { EndBatchDraw(); closegraph(); return 0; }
                        if (handleLoginResult(menu.submitLogin(account)) < 0) {
                            EndBatchDraw(); closegraph(); return 0;
                        }
                    }
                } else if (msg.message == WM_MOUSEMOVE) {
                    int lx = -1, ly = -1;
                    if (viewport.mapPoint(msg.x, msg.y, lx, ly)) menu.loginHover(lx, ly);
                    else menu.loginHover(-1, -1);
                } else if (msg.message == WM_LBUTTONDOWN) {
                    int lx = -1, ly = -1;
                    if (viewport.mapPoint(msg.x, msg.y, lx, ly)) menu.loginMouseDown(lx, ly);
                    else menu.loginPressedButton = -1;
                } else if (msg.message == WM_LBUTTONUP) {
                    int lx = -1, ly = -1;
                    const bool inside = viewport.mapPoint(msg.x, msg.y, lx, ly);
                    const auto res = menu.loginMouseUp(inside ? lx : -1, inside ? ly : -1, account);
                    if (handleLoginResult(res) < 0) {
                        EndBatchDraw(); closegraph(); return 0;
                    }
                }
            }
            if (loggedIn) break;

            if (appliedSize != menu.settings.windowSize) {
                SetWorkingImage(); EndBatchDraw(); closegraph();
                appliedSize = menu.settings.windowSize;
                window = initgraph(widths[appliedSize], heights[appliedSize]);
                if (!window) return 1;
                applyDisplayStyle();
                viewport = fitViewport(widths[appliedSize], heights[appliedSize]);
                SetWindowTextW(window, L"game | 极限试炼");
                BeginBatchDraw();
            }
            renderLoginFrame();
            std::this_thread::sleep_until(frameNow + std::chrono::microseconds(1000000 / menu.settings.frameLimit));
        }
        if (!loggedIn) {
            if (IsWindow(window)) { EndBatchDraw(); closegraph(); }
            return 0;
        }
        menu.home();
        flushmessage();
    }
    bool progressSaved = false;
    // 通关存档失败后的重试间隔：失败时约每秒重试一次，不再每帧静默重试。
    float saveRetryDelay = 0;
    float banRetryDelay = 0;
    if (smokeTest) {
        world.load(0);
        menu.page = (preview == Preview::Home || preview == Preview::Login) ? Page::Home :
            (preview == Preview::Levels ? Page::Levels : (preview == Preview::Modes ? Page::Modes :
            ((preview == Preview::Settings || preview == Preview::Window) ? Page::Settings : Page::Playing)));
    }
    // 只给预览分配示例点数，方便核对模式卡片与局内 HUD 的显示是否一致。
    if (preview == Preview::Endless || preview == Preview::Modes) {
        account.attributePoints = 3;
        account.speedUpgrades = 2;
        account.jumpUpgrades = 1;
        if (preview == Preview::Modes) menu.selected = 1;
    }
    // 衣橱预览仅模拟已拥有暖阳金的状态，不写真实存档。
    if (preview == Preview::Skins) {
        menu.page = Page::Skins;
        menu.selected = 3;
        account.owned = 1;
    }
    if (preview == Preview::Login) {
        // 登录页自动截图仅填充内存预览状态，绝不触碰或创建任何本地玩家存档。
        menu.resetLogin({std::filesystem::path{}});
        menu.loginInput = L"鲸鱼勇者";
        menu.loginPreview = {false, true, true, false, 8, 21, 360, 0};
        menu.loginAnimTime = 1.15f;
    }
    // 手榴弹预览不读写真实存档：商店给两份存货与 60 金币，投掷预览固定手持/瞄准。
    if (preview == Preview::GrenadeShop || preview == Preview::ShopConfirm) {
        account.ready = true;
        account.nickname = L"预览";
        account.coins = 60;
        account.grenades = 2;
        menu.page = Page::Shop; menu.selected = 2;
        // 预览只进入确认框，保持默认取消，避免写入玩家存档。
        if (preview == Preview::ShopConfirm) menu.activate();
    }
    if (preview == Preview::Pause) paused = true;
    if (preview == Preview::GrenadeAim) {
        account.ready = true;
        account.nickname = L"预览";
        account.grenades = 1;
        grenadeHeld = true;
        mouseAimArmed = false;
        grenadeAimAngle = kDefaultGrenadeAngle;
        // 站在第二块平台上，30° 轨迹正好落到下一块平台，便于检查虚线与落点。
        world.player.body = {360, 462, 24, 28};
        world.player.grounded = true;
    }
    // 选关预览在内存档案里填入示例星数，用于核对卡片上的“历史最高星”徽标，不写入任何存档。
    if (preview == Preview::Levels) {
        account.ready = true;
        account.nickname = L"预览";
        account.unlocked = 9;
        account.bestStars = {3, 2, 1, 3, 2, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0};
    }
    // 第二步：构造验证场景，使用真实机关和计分流程，菜单预览不伪造继续游戏记录。
    const bool previewDeath = preview == Preview::Death || preview == Preview::DeathKeep;
    if (previewDeath || preview == Preview::Spikes) {
        for (int i = 0; i < 45; ++i) world.update({false, true, false}, FixedStep);
        const int steps = previewDeath ? 200 : 12;
        for (int i = 0; i < steps; ++i) world.update({}, FixedStep);
        if (previewDeath) {
            // 预览只使用内存中的示例分配，方便检查勾选和未勾选两种样式。
            keepGrowth = preview == Preview::DeathKeep;
            account.speedUpgrades = 2;
            account.jumpUpgrades = 1;
            // 近距离诱发后先后退，再跳过仍存在的普通短刺。
            for (int i = 0; i < 12; ++i) world.update({true, false}, FixedStep);
            for (int i = 0; i < 180; ++i) {
                world.update({false, world.player.body.x < 365, i == 0 || i == 36}, FixedStep);
                if (i > 36 && world.player.grounded) break;
            }
            world.die(L"你坠入了深渊");
        }
    }
    if (preview == Preview::Map || preview == Preview::Traps) {
        world.player.body = preview == Preview::Map ? Rect{1640, 322, 24, 28} : Rect{1218, 452, 24, 28};
        for (int i = 0; i < 12; ++i) world.update({}, FixedStep);
    }
    // 开局预览停在第二关前段，用来核对每关一开局的高低起伏与向上攀爬的路线。
    if (preview == Preview::Start) {
        world.load(1);
        const Rect& step = world.level.platforms[2];
        world.player.body = {step.x + 60.0f, step.y - 28.0f, 24, 28};
    }
    // 终点预览停在第二关终点门前，用来核对门下方是实体平台而不是会坍塌的断桥。
    if (preview == Preview::Goal) {
        world.load(1);
        const Rect& deck = world.level.platforms.back();
        world.player.body = {world.level.goal.x - 120.0f, deck.y - 28.0f, 24, 28};
    }
    // 主题预览定位到具有代表性的机关区域，真实关卡配置与正常游戏一致。
    if (preview == Preview::Bridge || preview == Preview::Enemies || preview == Preview::Lasers || preview == Preview::Boss || preview == Preview::Cloud || preview == Preview::Popcorn || preview == Preview::Final || preview == Preview::Highland || preview == Preview::Endless) {
        int chapter = 14;
        if (preview == Preview::Bridge) chapter = 1;
        if (preview == Preview::Enemies) chapter = 2;
        if (preview == Preview::Lasers) chapter = 3;
        if (preview == Preview::Boss || preview == Preview::Popcorn) chapter = 4;
        if (preview == Preview::Cloud) chapter = 9;
        if (preview == Preview::Highland) chapter = 10;
        world.load(chapter, preview == Preview::Endless, preview == Preview::Popcorn);
        if (preview == Preview::Boss || preview == Preview::Cloud || preview == Preview::Popcorn || preview == Preview::Final) {
            // 停在新位置 BOSS 的左侧，画面同时拍到 BOSS 与终点门。
            world.player.body = {world.level.bossBody.x - 130.0f, world.level.bossBody.y + world.level.bossBody.h - 28.0f, 24, 28};
        }
        // 苍崖逐风预览停在扩展段的巡逻者前方，用来核对这一关确实有怪物生成。
        else if (preview == Preview::Highland) {
            const float target = world.level.enemies.front().body.x - 260.0f;
            world.player.body = {target, 332, 24, 28};
        }
        // 无尽预览停在开局二十段之后，让巡逻怪物、落刺与新机关一起进入画面。
        else if (preview == Preview::Endless) {
            world.applyGrowth(account);
            world.player.body.x = 2000;
            world.extendEndless();
        }
        else if (preview != Preview::Endless) world.player.body = {970, 397, 24, 28};
    }
    if (preview == Preview::Exhausted) {
        // 使用真实重生流程耗尽十点体力，最后一次死亡显示禁用的重生按钮。
        for (int i = 0; i < World::InitialStamina; ++i) { world.die(L"验证体力消耗"); world.respawn(); }
        world.die(L"本次挑战已用完所有重生体力");
    }
    // 第三步：记录前一帧按键，统一处理菜单与游戏的单次按下事件，防止跨页面误触发。
    if (preview == Preview::Adventure) {
        // 定位到第八关高路，真实更新触发落刺预警，便于检查角色和机关的可读性。
        world.load(7); world.player.body = {385, 195, 24, 28}; world.player.grounded = false;
        world.update({}, FixedStep);
    }
    if (previewDeath || preview == Preview::Exhausted) world.deathBurst.update(0.6f);
    // 通关预览覆盖部分星与满星，通过真实终点更新进入结算状态。
    if (preview == Preview::Victory || preview == Preview::VictoryFull) {
        world.load(0);
        // 预留一秒给终点碰撞，确保满星预览也满足当前限时。
        world.elapsed = starRules(0).timeLimit - 1.0f;
        if (preview == Preview::VictoryFull) {
            world.level.feathers.front().collected = true; world.scoring.collectFeather(0);
            for (int i = 0; i < starRules(0).coinTarget; ++i) { world.level.coins[i].collected = true; world.scoring.collectCoin(i); }
        }
        world.player.body = world.level.goal; world.update({}, FixedStep);
    }
    if (preview == Preview::Weapons) {
        // 素材验证场景不推进碰撞，也不读写正式存档。
        world.load(6); world.player.body = {60,522,24,28};
        world.projectiles = {
            {{100,180,static_cast<float>(BanWidth),static_cast<float>(BanHeight)},0,0,4,true,ShotKind::Ban},
            {{360,240,150,40},0,0,4,true,ShotKind::Text,L"NS方程"},
            {{560,300,258,40},0,0,4,true,ShotKind::Text,L"局部光滑性猜想"},
            {{560,397,14,14},-GeminiStarSpeed,0,4,true,ShotKind::Star,L"",0,1,423,0.9f},
            {{560,449,14,14},-GeminiStarSpeed,0,4,true,ShotKind::Star,L"",1,1,423,0.9f}};
        world.level.enemies = {
            {{430,430,26,28},400,470,0,1,true,2,0,0.3f},
            {{650,430,26,28},620,690,0,-1,true,3,1.95f,0.0f}};
    }
    if (debugSix) {
        // 使用内存调试账户，直接进入第六关起点；正式昵称档案不参与读写。
        account = Account{}; account.nickname = L"第六关调试"; account.unlocked = 15;
        world.load(5); menu.chosenLevel = 5; menu.endlessMode = false; menu.page = Page::Playing;
        SetWindowTextW(window, L"game | 第六关调试");
    }
    if (allLevels) {
        // 临时选关只使用内存账户，退出后恢复正常昵称登录。
        account = Account{};
        account.nickname = L"临时全关解锁";
        account.unlocked = 15;
        menu.page = Page::Levels;
        menu.selected = 14;
        SetWindowTextW(window, L"game | 临时全关解锁");
    }
    using Clock = std::chrono::steady_clock;
    auto previous = Clock::now();
    double accumulator = 0;
    bool previousKeys[256]{};
    // 登录确认瞬间仍按住的 Enter 等按键先记入上一帧状态，防止进入主页面首帧误触发“开始游戏”。
    if (!smokeTest) {
        for (int key : {VK_ESCAPE, VK_RETURN, VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, VK_SHIFT, VK_F11})
            previousKeys[key] = down(key);
    }
    bool pendingJump = false;
    bool running = true;
    int frames = 0;
    while (running && IsWindow(window)) {
        const bool wasDead = world.dead;
        if (!world.won) { victoryAge = 0; progressSaved = false; saveRetryDelay = 0; }
        const auto now = Clock::now();
        const double frameTime = std::min(std::chrono::duration<double>(now - previous).count(), 0.1);
        previous = now;
        const bool focused = GetForegroundWindow() == window;
        // 无敌状态属于本次运行，不写入存档；每帧同步给规则层，换关后也保持。
        world.invincible = invincible;
        bool keys[256]{};
        const int trackedKeys[]{VK_ESCAPE, VK_RETURN, VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, VK_SHIFT, VK_F2, VK_F11,
            '1', '2', VK_NUMPAD1, VK_NUMPAD2, '3', '4', 'F', 'A', 'D', 'I', 'J', 'K', 'P', 'R', 'S', 'W'};
        for (int key : trackedKeys) keys[key] = focused && !smokeTest && down(key);
        const auto pressed = [&](int key) { return keys[key] && !previousKeys[key]; };
        Input controls = mapControls(keys, previousKeys);
        // F11 可在任何页面切换显示模式，不重置世界进度。
        if (pressed(VK_F11)) menu.settings.windowSize = menu.settings.windowSize == 3 ? 0 : 3;
        // 第四步：收集鼠标移动和点击，菜单按钮和死亡按钮根据当前页面分别处理。
        bool clicked = false;
        int clickX = 0, clickY = 0;
        ExMessage message;
        while (peekmessage(&message)) {
            if (!focused || smokeTest) continue;
            if (message.message == WM_MOUSEMOVE || message.message == WM_LBUTTONDOWN) {
                int x = -1, y = -1;
                if (!viewport.mapPoint(message.x, message.y, x, y)) continue;
                // 菜单里的鼠标移动不改变手榴弹的预瞄方向。
                if (menu.page == Page::Playing && !paused) {
                    mouseX = x; mouseY = y;
                    if (message.message == WM_MOUSEMOVE && grenadeHeld) mouseAimArmed = true;
                }
                if (message.message == WM_MOUSEMOVE && menu.page != Page::Playing) menu.hover(x, y);
                if (message.message == WM_LBUTTONDOWN) { clicked = true; clickX = x; clickY = y; }
            }
        }
        if (menu.page != Page::Playing) {
            // 第五步：菜单期间冻结模拟；闯关与无尽世界分开，继续只恢复无尽快照。
            const AudioSettings oldAudio = settings.audio;
            MenuAction action = MenuAction::None;
            if (pressed(VK_ESCAPE) || pressed('A') ||
                (menu.page == Page::Settings && menu.inGame() && pressed(VK_F2))) menu.back();
            else {
                if ((menu.page == Page::Shop && pressed(VK_LEFT)) || (!menu.shopModal && (pressed('W') || pressed(VK_UP)))) menu.move(-1);
                if ((menu.page == Page::Shop && pressed(VK_RIGHT)) || (!menu.shopModal && (pressed('S') || pressed(VK_DOWN)))) menu.move(1);
                if (clicked) action = menu.click(clickX, clickY);
                else if (pressed(VK_RETURN) || pressed('D')) action = menu.activate();
            }
            // 鼠标与键盘共用这条应用路径，仅在开关变化时保存。
            if (oldAudio.music != settings.audio.music || oldAudio.effects != settings.audio.effects) {
                sound.setEffects(settings.audio.effects);
                if (!oldAudio.effects && settings.audio.effects) sound.play(SoundEffect::Jump);
                if (!debugSession && !smokeTest) settings.audioSaveFailed = !settings.audio.save(audioPath);
            }
            if (action == MenuAction::Owned) sound.play(SoundEffect::Jump);
            if (action == MenuAction::Denied) sound.play(SoundEffect::Death);
            if (action == MenuAction::Start) {
                if (world.endless) endlessSession = world;
                // 在第五关卡片按住 Shift 确认，进入隐藏挑战；仍需正常解锁该关。
                world.load(menu.chosenLevel, menu.endlessMode, keys[VK_SHIFT]);
            } else if (action == MenuAction::Continue && !world.endless && endlessSession) {
                world = *endlessSession;
            }
            if (action == MenuAction::Start || action == MenuAction::Continue) {
                // 新开、直接继续和跨模式恢复都使用最新的昵称加点，保留无尽路程和积分。
                world.applyGrowth(account);
                paused = false;
            }
            if (action == MenuAction::Exit) running = false;
            accumulator = 0;
            pendingJump = false;
        } else if (!world.dead && !world.won && (pressed(VK_F2) || pressed('F') ||
                   (clicked && !paused && insideButton(kSettingsButton, clickX, clickY)))) {
            // 先拦截界面操作，避免点击设置时误投手雷。原先的暂停状态保持不变。
            if (pressed('F') && !pressed(VK_F2)) menu.openPlayShop();
            else menu.openPlaySettings();
            accumulator = 0;
            pendingJump = false;
        } else if (pressed(VK_ESCAPE) && !world.banPending) {
            // 死亡后直接离开沿用退点规则，活着返回菜单时不改属性。
            if (world.dead) world.applyDeathAction(DeathAction::Leave, account, keepGrowth);
            menu.home();
            accumulator = 0;
            pendingJump = false;
        } else {
            // 第七步：处理暂停和死亡操作，重生与重开共用按钮/快捷键动作。
            // 无敌按钮优先吃掉点击，避免同一次点击又落到死亡/胜利按钮上。
            if (clicked && !paused && !world.dead && !world.won && insideButton(kInvincibleButton, clickX, clickY)) {
                invincible = !invincible;
                world.invincible = invincible;
                clicked = false;
            }
            if (pressed('I') && !paused) {
                invincible = !invincible;
                world.invincible = invincible;
            }
            if (!paused && !pressed('P') && potionPressed(keys, previousKeys)) world.tryUsePotion(account);
            // 点按无尽属性按钮时优先消费点击，避免手持手雷时误投。一次操作只分配一点。
            if (!paused && !world.dead && !world.won && !pressed('P') && !pressed('R')) {
                int kind = world.endless && clicked ? growthButtonAt(clickX, clickY) : -1;
                if (kind >= 0) clicked = false;
                else if (pressed('1') || pressed(VK_NUMPAD1)) kind = 0;
                else if (pressed('2') || pressed(VK_NUMPAD2)) kind = 1;
                if (kind >= 0) world.trySpendAttribute(account, kind);
            }
            // 3 取出手榴弹/收回；手持期间鼠标移动直接更新预瞄，左键立即投出。
            if (pressed('3') && !paused && !world.dead && !world.won) {
                if (grenadeHeld) grenadeHeld = false;
                else if (account.grenades > 0) {
                    grenadeHeld = true;
                    grenadeAimAngle = kDefaultGrenadeAngle;
                }
                mouseAimArmed = false;
            }
            const float facing = world.facing < 0 ? -1.0f : 1.0f;
            const float handX = world.player.body.x + (facing > 0 ? world.player.body.w - 1 : 1);
            const float handY = world.player.body.y + 9;
            if (grenadeHeld) {
                // 人物正前方为 0°，向上为 +90°，向下为 -90°；鼠标在背后时夹在正上方/正下方。
                if (mouseAimArmed) {
                    const float forward = std::max(1.0f,
                        (static_cast<float>(mouseX) - (handX - world.cameraX())) * facing);
                    const float upward = handY - static_cast<float>(mouseY);
                    grenadeAimAngle = std::clamp(std::atan2(upward, forward),
                        -3.1415926f * 0.5f, 3.1415926f * 0.5f);
                }
                if (clicked && !paused && !world.dead && !world.won) {
                    if (account.useGrenade()) {
                        world.launchGrenade(handX, handY,
                            std::cos(grenadeAimAngle) * kGrenadeThrowSpeed * facing,
                            -std::sin(grenadeAimAngle) * kGrenadeThrowSpeed);
                        sound.play(SoundEffect::Throw);
                        grenadeHeld = account.grenades > 0;
                    }
                    mouseAimArmed = false;
                    clicked = false;
                }
                controls.shoot = false;
            }
            // 切换复选框只改变本次运行的偏好，不扣体力、不重生，也不提前写档。
            const bool deathPanel = world.dead && world.deathBurst.age >= 0.55f;
            DeathAction action = deathPanel && clicked ? deathScreenClick(clickX, clickY, world.canRespawn()) : DeathAction::None;
            if (action == DeathAction::ToggleGrowth || (deathPanel && world.canRespawn() && pressed('K'))) {
                keepGrowth = !keepGrowth;
                action = DeathAction::None;
            }
            if (pressed('P') && !world.dead && !world.won) { paused = !paused; pendingJump = false; }
            if (pressed('R')) {
                if (world.won || keys[VK_SHIFT]) action = DeathAction::Restart;
                else if (world.canRespawn()) action = DeathAction::Respawn;
                else world.die(L"你选择了结束本次挑战", true);
            }
            if (world.canRespawn() && pressed(VK_RETURN)) action = DeathAction::Respawn;
            // 通关按钮与快捷键共用动作；页面切换时清除缓存输入与累计时间。
            const auto victory = world.won && clicked ? victoryScreenClick(clickX, clickY) : VictoryAction::None;
            if (victory == VictoryAction::Restart) action = DeathAction::Restart;
            if (victory == VictoryAction::Home) { menu.home(); accumulator = 0; pendingJump = false; }
            // 闯关结束后顺序进入下一关；最终关回主页面，无尽模式不会出现通关面板。
            if (world.won && (pressed(VK_RETURN) || victory == VictoryAction::Next)) {
                // 存档还没成功时先立刻重试一次，失败则留在结算页并显示红字提示，
                // 避免玩家按“下一关”却被静默送回主页，误以为关卡没有解锁。
                if (!smokeTest && !debugSession && !progressSaved && !menu.temporaryLevel(world.chapter))
                    progressSaved = account.complete(world.chapter, evaluateStars(world).count, world.scoring.total());
                const bool advance = menu.canEnterLevel(world.chapter + 1);
                if (advance) { world.load(world.chapter + 1); world.applyGrowth(account); menu.chosenLevel = world.chapter; }
                else if (world.chapter == 14) menu.home();
                accumulator = 0; pendingJump = false;
            }
            if (action != DeathAction::None && world.applyDeathAction(action, account, keepGrowth)) {
                paused = false;
                pendingJump = false;
                accumulator = 0;
            }
            // 第八步：以 120 Hz 固定步长更新，设置中的帧率只影响绘图，不影响运动速度。
            if (controls.jump && !paused && !world.dead && action == DeathAction::None) pendingJump = true;
            if (focused && !smokeTest && !paused && !world.dead && menu.page == Page::Playing) {
                accumulator += frameTime;
                while (accumulator >= FixedStep) {
                    const auto jumpSerial = world.player.jumpSerial;
                    const auto explosionSerial = world.explosionSerial;
                    const int coinsBefore = world.scoring.coinsCollected();
                    const int riceBefore = static_cast<int>(std::count_if(world.level.feathers.begin(), world.level.feathers.end(),
                        [](const auto& f) { return f.collected; }));
                    world.update({controls.left, controls.right, pendingJump, controls.shoot, controls.fastFall, controls.jumpHeld}, FixedStep);
                    pendingCoins += world.scoring.coinsCollected() - coinsBefore;
                    // 新拾取白饭只兑换一次；账户层用关卡位图防止重复刷点。
                    if (!smokeTest && !debugSession && account.ready && !world.endless) {
                        const int riceAfter = static_cast<int>(std::count_if(world.level.feathers.begin(), world.level.feathers.end(),
                            [](const auto& f) { return f.collected; }));
                        if (riceAfter > riceBefore) account.awardRice(world.chapter);
                    }
                    // 每次引爆只响一次。同一步同时起跳时优先播放爆炸声。
                    if (world.explosionSerial != explosionSerial) sound.play(SoundEffect::Blast);
                    else if (!world.dead && world.player.jumpSerial != jumpSerial) sound.play(SoundEffect::Jump);
                    pendingJump = false;
                    accumulator -= FixedStep;
                }
            } else { accumulator = 0; pendingJump = false; }

        }
        // 调试模式不写真实档案。存档失败时保留本次死亡，每秒尝试一次。
        if (world.banPending) {
            banRetryDelay -= static_cast<float>(frameTime);
            if (banRetryDelay <= 0) {
                if (smokeTest || debugSession || menu.temporaryLevel(world.chapter) || account.returnToChapterEleven()) {
                    world.banPending = false;
                    menu.chosenLevel = 10;
                    banRetryDelay = 0;
                } else {
                    banRetryDelay = 1;
                }
            }
        }
        // 通关存档：成功才标记已保存；失败时按固定间隔重试，并由 HUD 与结算页明确提示，
        // 避免出现“第一关打通了却没有解锁第二关”却毫无反馈的情况。
        // 临时跳到未正式开放的关卡时，结算只展示本局成绩。
        if (!smokeTest && !debugSession && world.won && !world.endless && !progressSaved &&
            !menu.temporaryLevel(world.chapter)) {
            saveRetryDelay -= static_cast<float>(frameTime);
            if (saveRetryDelay <= 0) {
                progressSaved = account.complete(world.chapter, evaluateStars(world).count, world.scoring.total());
                saveRetryDelay = 1.0f;
            }
        }
        if (world.won && menu.page == Page::Playing && (focused || smokeTest)) victoryAge += static_cast<float>(frameTime);
        if (smokeTest) victoryAge = 3;
        // 仅真实游玩入账，保存失败保留待存金币并重试。
        if (!smokeTest && !debugSession && pendingCoins > 0 && account.earn(pendingCoins)) pendingCoins = 0;
        // 死亡反馈单独推进，规则世界保持冻结；菜单、失焦和暂停不消耗动画。
        if (world.dead && !wasDead) {
            paused = false;
            if (!smokeTest) sound.play(SoundEffect::Death);
        }
        if (world.dead && menu.page == Page::Playing && (focused || smokeTest) && !paused)
            world.deathBurst.update(static_cast<float>(frameTime));
        std::copy(std::begin(keys), std::end(keys), std::begin(previousKeys));
        // 本帧的页面和关卡切换处理完毕后，再同步音乐。
        syncMusic(focused);
        // 第九步：按页面绘制；切出窗口的提示只显示在进行中的游戏画面。
        // 窗口设置生效时重建实际窗口，菜单、世界和当前设置仍保存在内存中。
        // 显示预览从全屏切换三种窗口档，再回到全屏，检查重建后的尺寸和样式。
        if (preview == Preview::Window && frames > 0) {
            const int sequence[]{3, 0, 1, 2, 3, 3};
            menu.settings.windowSize = sequence[std::min(frames, 5)];
        }
        if (appliedSize != menu.settings.windowSize) {
            SetWorkingImage(); EndBatchDraw(); closegraph();
            appliedSize = menu.settings.windowSize;
            window = initgraph(widths[appliedSize], heights[appliedSize]);
            if (!window) return 1;
            applyDisplayStyle();
            viewport = fitViewport(widths[appliedSize], heights[appliedSize]);
            SetWindowTextW(window, L"game | 极限试炼"); BeginBatchDraw();
        }
        if (preview == Preview::Window) {
            RECT verifiedClient{}; GetClientRect(window, &verifiedClient);
            if (verifiedClient.right != widths[appliedSize] || verifiedClient.bottom != heights[appliedSize]) {
                std::cerr << "Window mismatch: requested=" << widths[appliedSize] << 'x' << heights[appliedSize]
                    << " actual=" << verifiedClient.right << 'x' << verifiedClient.bottom << " frame=" << frames << '\n';
                EndBatchDraw(); closegraph(); return 2;
            }
            // 全屏必须精确覆盖显示器且没有标题栏，不能只把窗口放大。
            if (appliedSize == 3) {
                RECT verifiedOuter{}; GetWindowRect(window, &verifiedOuter);
                if (!EqualRect(&verifiedOuter, &monitor.rcMonitor) || (GetWindowLongPtrW(window, GWL_STYLE) & WS_CAPTION)) {
                    std::cerr << "Fullscreen bounds/style verification failed\n";
                    EndBatchDraw(); closegraph(); return 3;
                }
            }
        }
        SetWorkingImage(&canvas);
        setbkmode(TRANSPARENT);
        if (preview == Preview::Login) {
            menu.renderLogin();
        } else if (menu.page == Page::Playing) {
            render();
            if (!focused && !smokeTest && !paused && !world.won && !world.dead)
                label(340, 280, L"点击游戏窗口继续", 26, RGB(255, 221, 132));
        } else menu.render();
        // 居中等比显示逻辑画布；两侧或上下留边，人物和按钮不会被拉伸。
        SetWorkingImage();
        setbkcolor(RGB(7, 11, 18)); cleardevice();
        SetStretchBltMode(GetImageHDC(), COLORONCOLOR);
        StretchBlt(GetImageHDC(), viewport.x, viewport.y, viewport.width, viewport.height,
            GetImageHDC(&canvas), 0, 0, ScreenWidth, ScreenHeight, SRCCOPY);
        FlushBatchDraw();
        // 第十步：截图验证保存三帧后的画面；正常运行按设置限制帧率。
        if (smokeTest && ++frames >= (preview == Preview::Window ? 6 : 3)) {
            const wchar_t* path = L"smoke-test.png";
            switch (preview) {
            case Preview::Login: path = L"login-smoke-test.png"; break;
            case Preview::Home: path = L"menu-smoke-test.png"; break;
            case Preview::Levels: path = L"levels-smoke-test.png"; break;
            case Preview::Skins: path = L"skins-smoke-test.png"; break;
            case Preview::Settings: path = L"settings-smoke-test.png"; break;
            case Preview::DeathKeep: path = L"death-keep-smoke-test.png"; break;
            case Preview::Death: path = L"death-smoke-test.png"; break;
            case Preview::Spikes: path = L"spike-smoke-test.png"; break;
            case Preview::Map: path = L"map-smoke-test.png"; break;
            case Preview::Traps: path = L"traps-smoke-test.png"; break;
            case Preview::Modes: path = L"modes-smoke-test.png"; break;
            case Preview::Window: path = L"window-smoke-test.png"; break;
            case Preview::Bridge: path = L"bridge-smoke-test.png"; break;
            case Preview::Enemies: path = L"enemies-smoke-test.png"; break;
            case Preview::Lasers: path = L"lasers-smoke-test.png"; break;
            case Preview::Cloud: path = L"cloud-smoke-test.png"; break;
            case Preview::Popcorn: path = L"popcorn-smoke-test.png"; break;
            case Preview::Weapons: path = L"weapons-smoke-test.png"; break;
            case Preview::Boss: path = L"boss-smoke-test.png"; break;
            case Preview::Final: path = L"final-smoke-test.png"; break;
            case Preview::Highland: path = L"highland-smoke-test.png"; break;
            case Preview::Goal: path = L"goal-smoke-test.png"; break;
            case Preview::Start: path = L"start-smoke-test.png"; break;
            case Preview::Endless: path = L"endless-smoke-test.png"; break;
            case Preview::Adventure: path = L"adventure-smoke-test.png"; break;
            case Preview::Exhausted: path = L"exhausted-smoke-test.png"; break;
            case Preview::Victory: path = L"victory-smoke-test.png"; break;
            case Preview::VictoryFull: path = L"victory-full-smoke-test.png"; break;
            case Preview::GrenadeShop: path = L"grenade-shop-smoke-test.png"; break;
            case Preview::ShopConfirm: path = L"shop-confirm-smoke-test.png"; break;
            case Preview::Pause: path = L"pause-smoke-test.png"; break;
            case Preview::GrenadeAim: path = L"grenade-aim-smoke-test.png"; break;
            default: break;
            }
            saveimage(path);
            break;
        }
        std::this_thread::sleep_until(now + std::chrono::microseconds(1000000 / menu.settings.frameLimit));
    }
    // 第十一步：结束批量绘图并关闭仍然存在的窗口。
    if (IsWindow(window)) { EndBatchDraw(); closegraph(); }
    return 0;
}
void Game::render() const {
    // 绘制步骤一：计算世界到屏幕的水平变换；背景、HUD 和结算界面不参与滚动。
    const float camera = world.cameraX();
    const auto screenRect = [camera](Rect r) { r.x -= camera; return r; };
    // 绘制步骤二：各关使用独立的背景主题，装饰不参与碰撞。
    drawBackground(world);
    // 绘制步骤三：半透明羊皮纸留出高路视野，所有数值都来自当前世界。
    const COLORREF ink = RGB(71, 44, 27), paper = RGB(245, 235, 210);
    const COLORREF green = RGB(27, 94, 64), red = RGB(155, 43, 30);
    DrawTranslucentPanel(16, 12, 456, 76, paper, 222);
    DrawTranslucentPanel(488, 12, 456, 76, paper, 222);
    DrawRetroText(32, 22, world.level.name, 22, ink);
    std::wstring status = L"血量 " + std::to_wstring(world.health) + L" / " + std::to_wstring(World::MaxHealth);
    status += world.endless ? L"     无限重生" : L"     体力 " + std::to_wstring(world.stamina) + L" / 10";
    if (!world.endless) {
        const auto rice = std::count_if(world.level.feathers.begin(), world.level.feathers.end(),
            [](const auto& f) { return f.collected; });
        status += L"     白饭 " + std::to_wstring(rice) + L" / " + std::to_wstring(world.level.feathers.size());
    }
    DrawRetroText(32, 56, status, 17, world.health == 0 || world.stamina <= 2 ? red : ink);
    DrawRetroText(504, 24, L"积分 " + std::to_wstring(world.scoring.total()) +
        L"    金币 " + std::to_wstring(world.scoring.coinsCollected()) +
        L"    障碍 " + std::to_wstring(world.scoring.cleared()), 18, ink);
    DrawRetroText(504, 56, L"死亡 " + std::to_wstring(world.deaths) + L"    时间 " +
        std::to_wstring(static_cast<int>(world.elapsed)) + L" 秒", 17, ink);
    DrawRetroTextRight(928, 56, world.endless ? L"距离 " + std::to_wstring(world.scoring.distanceMeters) + L" m" :
        (world.checkpointActive ? L"存档点 " + std::to_wstring(world.checkpointIndex + 1) + L" / " +
        std::to_wstring(world.level.checkpoints.size()) : L"前往绿色旗帜存档"), 17, green);
    // 绘制步骤四：主题材质、高路、移动轨迹和预警，让地图的可探索区域更清楚。
    drawTerrain(world);
    drawAdventureScene(world);
    // 危险物保留原碰撞边界，补上深色轮廓，避免与暖色远景混在一起。
    setlinestyle(PS_SOLID, 1);
    setlinecolor(RGB(99, 45, 69));
    // 绘制步骤五：使用尖刺活动模块的实时外框画三角形，伸长时变为更鲜明的红色。
    for (std::size_t i = 0; i < world.level.spikes.size(); ++i) {
        const auto spike = screenRect(world.spikeActivity.bounds(i, world.level.spikes[i]));
        POINT points[3] = {{static_cast<LONG>(spike.x), static_cast<LONG>(spike.bottom())},
            {static_cast<LONG>(spike.x + spike.w / 2), static_cast<LONG>(spike.y)},
            {static_cast<LONG>(spike.right()), static_cast<LONG>(spike.bottom())}};
        setfillcolor(spike.h > world.level.spikes[i].h + 1 ? RGB(255, 64, 82) : RGB(255, 105, 128));
        fillpolygon(points, 3);
    }
    // 绘制步骤六：上排尖刺向下绘制，顶部支架固定，夹击陷阱使用联动后的高度。
    for (const auto& trap : world.level.overheadTraps) {
        const auto r = screenRect(overheadBounds(trap, world));
        box({r.x, r.y - 10, r.w, 10}, RGB(52, 71, 94));
        POINT points[3]{{static_cast<LONG>(r.x), static_cast<LONG>(r.y)},
            {static_cast<LONG>(r.right()), static_cast<LONG>(r.y)},
            {static_cast<LONG>(r.x + r.w / 2), static_cast<LONG>(r.bottom())}};
        setfillcolor(trap.style == TrapStyle::Crusher ? RGB(255, 154, 90) : RGB(186, 136, 255));
        fillpolygon(points, 3);
    }
    // 绘制步骤七：一面旗帜对应一处存档点，当前重生点用亮绿色、尚未到达的用暗绿色。
    for (std::size_t i = 0; i < world.level.checkpoints.size(); ++i) {
        const auto flag = screenRect(world.level.checkpoints[i]);
        const bool active = world.checkpointActive && i == world.checkpointIndex;
        box({flag.x, flag.y, 3, flag.h}, RGB(177, 207, 215));
        box({flag.x + 3, flag.y, 24, 17}, active ? RGB(107, 255, 175) : RGB(55, 151, 115));
    }
    const auto goal = screenRect(world.level.goal);
    // 只有必须击败 BOSS 的第 15 关会在 BOSS 存活时把终点画成暗红色；第 5、10 关的终点始终开放。
    box(goal, world.level.boss && world.level.bossGate && world.bossHealth > 0 ? RGB(130, 80, 80) : RGB(234, 183, 80));
    box({goal.x + 5, goal.y + 5, 22, 47}, RGB(76, 61, 42));
    label(static_cast<int>(goal.x) - 3, static_cast<int>(goal.y) - 29, L"终点", 18, RGB(60, 38, 42));
    label(static_cast<int>(goal.x) - 4, static_cast<int>(goal.y) - 30, L"终点", 18, RGB(255, 221, 132));
    drawCombatScene(world);
    // 绘制步骤七：鲸鱼娘随奔跑、起跳和落地播放动作，HUD 显示本关探索奖励。
    if (!world.dead && (world.hurtCooldown <= 0 || static_cast<int>(world.hurtCooldown * 12) % 2 == 0)) drawPlayer(world, menu.settings.playerPalette);
    // 手榴弹：飞行弹体、爆炸光圈、手持图标和投掷预览都画在角色之后、HUD 之前。
    if (world.grenadeActive)
        drawGrenadeIcon(static_cast<int>(world.grenadeX - camera), static_cast<int>(world.grenadeY), 5);
    if (world.explosionTimer > 0) {
        const float progress = 1.0f - world.explosionTimer / 0.45f;
        const int radius = static_cast<int>(World::GrenadeRadius * (0.55f + 0.45f * progress));
        setlinecolor(progress < 0.4f ? RGB(255, 240, 170) : RGB(255, 145, 64));
        setlinestyle(PS_SOLID, 3);
        circle(static_cast<int>(world.explosionX - camera), static_cast<int>(world.explosionY), radius);
        setlinecolor(RGB(255, 92, 48));
        circle(static_cast<int>(world.explosionX - camera), static_cast<int>(world.explosionY), std::max(2, radius - 5));
        setlinestyle(PS_SOLID, 1);
    }
    const float handFacing = world.facing < 0 ? -1.0f : 1.0f;
    const float handWorldX = world.player.body.x + (handFacing > 0 ? world.player.body.w - 1 : 1);
    const float handWorldY = world.player.body.y + 9;
    const int handScreenX = static_cast<int>(handWorldX - camera);
    // 头顶青色细条显示剩余抗晕次数。
    if (world.player.stunShields > 0) {
        const Rect bar{world.player.body.x - camera, world.player.body.y - 8, world.player.body.w, 4};
        box(bar, RGB(35, 68, 78));
        box({bar.x, bar.y, bar.w * world.player.stunShields / 3.0f, bar.h}, RGB(132, 252, 239));
    }
    const int handScreenY = static_cast<int>(handWorldY);
    if (grenadeHeld && !world.dead && !world.won && !paused)
        drawGrenadeIcon(handScreenX, handScreenY, 6);
    // 投掷预览：虚线采样 + 落点圆圈；鼠标移动时实时更新角度。
    if (grenadeHeld && !world.dead && !world.won && !paused) {
        const float angle = grenadeAimAngle;
        float px = handWorldX, py = handWorldY;
        float vx = std::cos(angle) * kGrenadeThrowSpeed * handFacing;
        float vy = -std::sin(angle) * kGrenadeThrowSpeed;
        constexpr float previewStep = 1.0f / 120.0f;
        std::vector<POINT> path;
        for (int i = 0; i < 420; ++i) {
            vy += 1550.0f * previewStep;
            px += vx * previewStep;
            py += vy * previewStep;
            if (py > ScreenHeight + 80 || px < -100 || px > world.level.width + 100) break;
            bool hit = false;
            for (std::size_t p = 0; p < world.level.platforms.size(); ++p) {
                const Rect& tile = world.level.platforms[p];
                if (world.platformSolid(p) && px >= tile.x && px <= tile.right() && py >= tile.y && py <= tile.bottom()) {
                    hit = true;
                    break;
                }
            }
            if (i % 4 == 0) path.push_back({static_cast<LONG>(px - camera), static_cast<LONG>(py)});
            if (hit) break;
        }
        setlinecolor(RGB(190, 235, 255));
        setlinestyle(PS_SOLID, 1);
        for (std::size_t i = 0; i + 2 < path.size(); i += 4)
            line(path[i].x, path[i].y, path[i + 2].x, path[i + 2].y);
        if (!path.empty()) {
            setlinecolor(RGB(255, 236, 150));
            circle(path.back().x, path.back().y, 5);
            line(path.back().x - 8, path.back().y, path.back().x + 8, path.back().y);
            line(path.back().x, path.back().y - 8, path.back().x, path.back().y + 8);
        }
    }
    if (world.player.stun > 0) label(320, 125, L"眩晕 " + std::to_wstring(static_cast<int>(std::ceil(world.player.stun))) + L" 秒", 28, RGB(255,210,100));
    // 血滴使用世界坐标和当前镜头，短拖尾显示飞溅方向，末段缩小消失。
    for (const auto& p : world.deathBurst.drops) {
        const float fade = std::min(1.0f, p.life * 3);
        const int x = static_cast<int>(p.x - camera), y = static_cast<int>(p.y);
        setlinecolor(RGB(145, 20, 32));
        line(x, y, static_cast<int>(p.x - camera - p.vx * 0.018f), static_cast<int>(p.y - p.vy * 0.018f));
        setfillcolor(RGB(225, 35, 48));
        solidcircle(x, y, std::max(1, static_cast<int>(p.radius * fade)));
    }
    // 道具和按键分列在脚下平台的下方。第十一关与无尽模式沿用各自的提示。
    if (!world.dead && !world.won && !paused) {
        if (menu.settings.showHints) {
            DrawTranslucentPanel(16, 563, 414, 59, paper, 215);
            DrawRetroText(30, 571, L"A / D 移动    W 二段跳    S 快速下落    J 射击", 15, ink);
            DrawRetroText(30, 595, L"R 重生   Shift+R 重开   P 暂停   Esc 菜单   F11 全屏", 15, ink);
            if (world.endless || world.chapter == 10) {
                DrawTranslucentPanel(16, 94, 456, 32, paper, 217);
                DrawRetroText(30, 101, world.endless ? L"W 短按小跳 / 长按高跳，S 快落，J 射击。" :
                    levelInfo(world.chapter).hint, 15, ink);
            }
        }
        DrawTranslucentPanel(444, 563, 284, 59, paper, 218);
        if (world.endless) {
            // 剩余点与已投点分开显示。即使已用完，仍可看到从闯关继承的分配。
            const bool available = account.attributePoints > 0;
            DrawRetroText(453, 571, L"可用 " + std::to_wstring(account.attributePoints), 16, available ? green : ink);
            for (int i = 0; i < 2; ++i) {
                const auto& r = GrowthButtons[i];
                const bool hover = available && insideButton(r, mouseX, mouseY);
                const int x = static_cast<int>(r.x), y = static_cast<int>(r.y);
                DrawTranslucentPanel(x, y, static_cast<int>(r.w), static_cast<int>(r.h),
                    hover ? green : (available ? RGB(200, 229, 186) : RGB(225, 214, 191)), 245, available ? green : ink);
                const std::wstring label = i == 0 ? L"[1] 移速 " + std::to_wstring(account.speedUpgrades) :
                                                    L"[2] 弹跳 " + std::to_wstring(account.jumpUpgrades);
                DrawRetroTextCentered(x + 47, y + 4, label, 15, hover ? paper : (available ? green : ink));
            }
        } else {
            DrawRetroText(456, 571, L"属性点 " + std::to_wstring(account.attributePoints) +
                L"    [1] 移速    [2] 弹跳", 15, ink);
        }
        DrawRetroText(456, 595, L"[3] 手雷 ×" + std::to_wstring(account.grenades) +
            L"    [4] 药水 ×" + std::to_wstring(account.potions) + L"    [F] 商店", 15, ink);
        DrawRetroButton(static_cast<int>(kSettingsButton.x), static_cast<int>(kSettingsButton.y),
            static_cast<int>(kSettingsButton.w), static_cast<int>(kSettingsButton.h), L"设置  (F2)", false);
        DrawRetroButton(static_cast<int>(kInvincibleButton.x), static_cast<int>(kInvincibleButton.y),
            static_cast<int>(kInvincibleButton.w), static_cast<int>(kInvincibleButton.h),
            invincible ? L"无敌：开  (I)" : L"无敌：关  (I)", invincible);
    }
    // 切换到可用的备用目录时无需提示，真正写入失败仍然提醒。
    if (account.ready && account.lastSaveFailed)
        label(32, 535, L"存档写入失败：本次进度尚未保存，请检查存档目录权限。", 16, RGB(255, 118, 108));
    // 绘制步骤八：死亡结算优先覆盖整个场景，否则显示暂停或通关面板。
    if (world.dead) {
        if (world.deathBurst.age >= 0.55f) drawDeathScreen(world, keepGrowth);
        return;
    }
    if (world.won) {
        drawVictoryScreen(world, victoryAge);
        // 通关档写入失败时在结算页说明，避免玩家按“下一关”却回到主页而不知道原因。
        if (account.ready && account.lastSaveFailed)
            label(150, 574, L"进度保存失败：存档目录不可写，本关解锁可能不会保留。", 17, red);
        return;
    }
    if (paused) {
        DrawScreenTint(RGB(28, 18, 12), 110);
        DrawRetroPanel(235, 210, 490, 178);
        DrawRetroTextCentered(480, 246, L"游戏已暂停", 30, ink);
        DrawDivider(350, 610, 300);
        DrawRetroTextCentered(480, 327, L"P 继续 / F2 设置 / Esc 主页面", 19, ink);
    }
}
}

