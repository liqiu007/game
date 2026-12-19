// 主页面状态与设置：负责登录名牌、主菜单导航和选项，游戏规则仍由 World 负责。
#pragma once
#include "Account.h"
#include "AudioSettings.h"
#include <filesystem>
#include <string>
#include <vector>

namespace game {
enum class Page { Home, Modes, Levels, Settings, Skins, Shop, Playing };
enum class MenuAction { None, Start, Continue, Exit, Owned, Denied };
// 登录界面提交结果：区分继续等待、登录成功、主动退出、空昵称拦截与存储目录不可写/损坏错误。
enum class LoginResult { Pending, LoggedIn, Exit, RejectedEmpty, RejectedStorage };
struct GameSettings {
    // 音频开关按本机用户保存，角色配色随昵称保存，其他设置只在本次运行生效。
    AudioSettings audio;
    bool audioSaveFailed = false;
    bool musicUnavailable = false;
    bool showHints = true;
    int playerPalette = 0;
    int frameLimit = 120;
    // 第四档为默认无边框全屏，前三档仍可从设置或 F11 切回窗口。
    int windowSize = 3;
};
class Menu {
public:
    Page page = Page::Home;
    // 仅表示本次运行中是否存在可恢复的无尽世界。
    bool hasSession = false;
    int selected = 0;
    int chosenLevel = 0;
    bool endlessMode = false;
    GameSettings settings;
    std::wstring shopMessage;
    bool shopModal = false, confirmPurchase = false;
    // 像素风冒险者名牌登录状态：输入缓存、只读存档预览、错误提示、按钮焦点/悬停/按压与动画时钟。
    std::wstring loginInput;
    LoginPreview loginPreview;
    std::wstring loginError;
    int loginFocusButton = 0;
    int loginHoverButton = -1;
    int loginPressedButton = -1;
    float loginAnimTime = 0.0f;
    // 登录界面纯逻辑交互接口（不依赖窗口句柄，供主循环与无窗口自测共用）。
    void resetLogin(const std::vector<std::filesystem::path>& customDirs = {});
    void loginSetInput(const std::wstring& value, const std::vector<std::filesystem::path>& customDirs = {});
    bool loginTypeChar(wchar_t ch, const std::vector<std::filesystem::path>& customDirs = {});
    void loginMoveFocus(int delta);
    int loginHitButton(int x, int y) const;
    bool loginHitInput(int x, int y) const;
    void loginHover(int x, int y);
    void loginMouseDown(int x, int y);
    LoginResult loginMouseUp(int x, int y, Account& targetAccount, const std::vector<std::filesystem::path>& customDirs = {});
    LoginResult submitLogin(Account& targetAccount, const std::vector<std::filesystem::path>& customDirs = {});
    int loginDisplayPalette() const;
    std::wstring loginBadgeText() const;
    void renderLogin() const;
    // 按当前页面列出按钮，禁用没有游戏进度时的“继续游戏”。
    int itemCount() const;
    bool enabled(int index) const;
    std::wstring itemText(int index) const;
    // 鼠标与键盘共用同一导航和执行入口，保证两种操作结果一致。
    void move(int direction);
    void hover(int x, int y);
    MenuAction click(int x, int y);
    MenuAction activate();
    void openPlayShop();
    void openPlaySettings();
    // 局内商店、设置及其衣橱子页都保留当前关卡音乐。
    bool inGame() const { return page == Page::Playing || fromPlay; }
    bool canEnterLevel(int chapter) const;
    // 临时开放只影响选关和下一关，真实进度仍由账户记录。
    bool temporaryLevel(int chapter) const { return unlockAll && chapter >= account.unlocked && chapter < 15; }
    void home();
    void back();
    // 绘制主页面、模式页、十五关选择页和设置页，不推进世界计时。
    void render() const;
private:
    bool fromPlay = false;
    bool unlockAll = false;
    void renderShop() const;
    int hit(int x, int y) const;
};
}
