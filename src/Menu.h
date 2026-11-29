// 主页面状态与设置：负责导航和选项，游戏规则仍由 World 负责。
#pragma once
#include <string>

namespace game {
enum class Page { Home, Modes, Levels, Settings, Shop, Playing };
enum class MenuAction { None, Start, Continue, Exit, Owned, Denied };
struct GameSettings {
    // 设置在本次运行中生效：提示开关、三种角色配色、绘制帧率上限。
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
    void home();
    void back();
    // 绘制主页面、模式页、十五关选择页和设置页，不推进世界计时。
    void render() const;
private:
    bool shopFromPlay = false;
    void renderShop() const;
    int hit(int x, int y) const;
};
}
