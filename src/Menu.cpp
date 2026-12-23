// 模块说明：菜单与设置页。Menu 只负责导航状态，游戏规则仍由 World/Account 提供。
// 页面：首页 → 模式选择 → 选关（十五张卡片，显示关名、最高星、锁图标）→ 设置/商店。
// 选关卡片每次进入都从 account.bestStars 读取历史最高星，因此只会越玩越亮。
// 主页面实现：独立维护菜单状态，使用 EasyX 绘制可交互的游戏入口。
#include "Menu.h"
#include "Account.h"
#include "CharacterRenderer.h"
#include "StarSystem.h"
#include "World.h"
#include "RetroUI.h"
#include "SceneRenderer.h"
#pragma warning(push)
#pragma warning(disable: 4201)
#include <graphics.h>
#pragma warning(pop)
#include <algorithm>
#include <cmath>
#include <iterator>

namespace game {
namespace {
// 统一按钮位置，命中检测和绘制共用，避免显示与点击区域错位。
// 全关开关放在首页金币下方，单独处理小字的命中范围。
constexpr int UnlockItem = 6, UnlockRight = 896, UnlockY = 76;
constexpr int ButtonX = 64, ButtonWidth = 350, ButtonHeight = 46;
// 设置页有七项，适当收紧行距，仍为衣橱、首页保留原坐标。
int buttonTop(Page page) { return page == Page::Settings ? 216 : 242; }
int buttonStep(Page page) { return page == Page::Settings ? 54 : 58; }
void fill(int x, int y, int right, int bottom, COLORREF color) {
    setfillcolor(color);
    solidrectangle(x, y, right, bottom);
}
// 商品排列与点击区域共享同一组尺寸，返回入口位于顶栏。
constexpr int cardStart = 54, cardStep = 216, cardWidth = 204, cardTop = 135, cardHeight = 295;
constexpr int shopBackX = 790, shopBackY = 34, shopBackW = 128, shopBackH = 48;
const wchar_t* productNames[]{L"暖阳金配色", L"玫瑰红配色", L"手榴弹", L"咖啡因浓缩剂"};
const wchar_t* descriptions[]{L"将角色外观换成暖阳金。", L"将角色外观换成玫瑰红。", L"按 3 取出，点击鼠标投掷，对爆炸范围内的敌人造成伤害。", L"按 4 使用，抵挡接下来 3 次 GPT 眩晕弹幕，次数用完后可再喝。最多携带 2 瓶。"};
constexpr int prices[]{30,50,20,Account::PotionPrice};
bool owned(int i) { return i < 2 && (account.owned & (1 << i)); }
int dialogButton(int x,int y) {
    if (y < 350 || y >= 402) return -1;
    if (x >= 290 && x < 468) return 0;
    return x >= 492 && x < 670 ? 1 : -1;
}
void shopCoin(int x,int y) {
    setfillcolor(RGB(245,180,57)); solidcircle(x,y,10);
    setlinecolor(RGB(255,231,150)); circle(x,y,7); line(x,y-4,x,y+4);
}
// 3～5 是敌人的图集编号，衣橱只列出玩家配色。
constexpr int skinIds[]{0, 1, 2, 6, 7};
constexpr int skinCount = static_cast<int>(std::size(skinIds));
const wchar_t* paletteDisplayName(int palette);
bool skinUnlocked(int palette) {
    return palette < 3 || owned(palette - 6);
}

// 内嵌小卡片（右侧说明区 / 商店信息条共用）
void drawInsetCard(int x, int y, int w, int h) {
    fill(x + 3, y + 3, x + w + 3, y + h + 3, RGB(60, 40, 26));
    fill(x, y, x + w, y + h, RGB(232, 221, 194));
    setlinecolor(RGB(110, 78, 48));   rectangle(x, y, x + w, y + h);
    setlinecolor(RGB(205, 185, 145)); rectangle(x + 3, y + 3, x + w - 3, y + h - 3);
}

// 菜单共用的像素山景，画在羊皮纸面板底层。
void drawBackdrop() {
    setlinestyle(PS_SOLID, 1);
    drawLandscape(0, 0, ScreenWidth, ScreenHeight, 0);
}
}
int Menu::itemCount() const {
    if (page == Page::Skins) return skinCount + 1;
    if (page == Page::Home) return UnlockItem + 1;
    if (page == Page::Settings) return 7;
    if (page == Page::Shop) return 5;
    if (page == Page::Levels) return 16;
    if (page == Page::Modes) return 3;
    return 0;
}
// 选关卡片和结算页的“下一关”使用同一条开放规则。
bool Menu::canEnterLevel(int chapter) const {
    return chapter >= 0 && chapter < 15 && (chapter < account.unlocked || unlockAll);
}
bool Menu::enabled(int index) const {
    if (index < 0 || index >= itemCount()) return false;
    if (page == Page::Levels && index < 15) return canEnterLevel(index);
    return !(page == Page::Home && index == 1 && !hasSession);
}
std::wstring Menu::itemText(int index) const {
    // 先检查索引，避免无效选项访问页面名称数组。
    if (index < 0 || index >= itemCount()) return L"";
    // 为每种页面生成实际状态文字；设置按钮直接显示当前值。
    if (page == Page::Home) {
        if (index == UnlockItem) return unlockAll ? L"本次已解锁全部关卡" : L"解锁全部关卡";
        const wchar_t* items[]{L"开始游戏", L"继续无尽模式", L"游戏模式", L"设置", L"退出游戏", L"游戏商店"};
        return index >= 0 && index < 6 ? items[index] : L"";
    }
    if (page == Page::Shop) {
        if (index == 3) return L"咖啡因浓缩剂 ×1    12 金币";
        if (index == 4) return fromPlay ? L"返回游戏" : L"返回主页面";
        if (index == 2) return L"手榴弹 ×1    20 金币";
        const wchar_t* names[]{L"暖阳金配色", L"玫瑰红配色"};
        return std::wstring(names[index]) + ((account.owned & (1 << index)) ? L"  已拥有 / 装备" : (index == 0 ? L"  30 金币" : L"  50 金币"));
    }
    if (page == Page::Modes) {
        const wchar_t* items[]{L"闯关模式", L"无尽模式", L"返回主页面"};
        return items[index];
    }
    if (page == Page::Levels) {
        // 十五张卡片动态生成短标题，返回按钮独立处理。
        return index == 15 ? L"返回游戏模式" : std::to_wstring(index + 1) + L" 关";
    }
    if (page == Page::Skins) {
        if (index == skinCount) return L"返回设置";
        int palette = skinIds[index];
        std::wstring name = paletteDisplayName(palette);
        if (settings.playerPalette == palette) return name + L"    已装备";
        if (!skinUnlocked(palette)) return name + L"    未解锁";
        return name;
    }
    if (page == Page::Settings) {
        if (index == 0) return std::wstring(L"操作提示   ") + (settings.showHints ? L"开启" : L"关闭");
        if (index == 1) return std::wstring(L"DeepSeek 娘皮肤   ") + paletteDisplayName(settings.playerPalette);
        if (index == 2) return L"帧率上限   " + std::to_wstring(settings.frameLimit) + L" FPS";
        if (index == 3) {
            const wchar_t* sizes[]{L"960 × 640", L"1200 × 800", L"1440 × 960", L"全屏（无边框）"};
            return std::wstring(L"显示模式   ") + sizes[settings.windowSize];
        }
        if (index == 4) return std::wstring(L"背景音乐   ") + (settings.audio.music ? L"开启" : L"关闭");
        if (index == 5) return std::wstring(L"游戏音效   ") + (settings.audio.effects ? L"开启" : L"关闭");
        return fromPlay ? L"返回游戏" : L"返回主页面";
    }
    return L"";
}
void Menu::move(int direction) {
    // 循环选择并跳过禁用项，让无进度时的键盘操作跳过继续按钮。
    if (shopModal) { confirmPurchase = !confirmPurchase; return; }
    shopMessage.clear();
    const int count = itemCount();
    if (count == 0) return;
    do { selected = (selected + direction + count) % count; } while (!enabled(selected));
}
int Menu::hit(int x, int y) const {
    // 间隔区域不算点击，按钮最右和最下边缘也不越界到下一项。
    // 正方形卡片的鼠标命中与显示位置一致。
    if (page == Page::Shop) {
        if (x >= shopBackX && x < shopBackX + shopBackW && y >= shopBackY && y < shopBackY + shopBackH) return 4;
        for (int i=0;i<4;++i) {
            int left=cardStart+i*cardStep;
            if (x>=left && x<left+cardWidth && y>=cardTop && y<cardTop+cardHeight) return i;
        }
        return -1;
    }
    if (page == Page::Levels) {
        if (x >= 64 && x < 250 && y >= 550 && y < 590) return 15;
        if (x < 64 || y < 210) return -1;
        int col = (x - 64) / 170, row = (y - 210) / 108;
        return col < 5 && row < 3 && (x - 64) % 170 < 96 && (y - 210) % 108 < 96 ? row * 5 + col : -1;
    }
    if (page == Page::Home && x >= UnlockRight - 132 && x < UnlockRight + 4 &&
        y >= UnlockY - 6 && y < UnlockY + 22) return UnlockItem;
    const int offset = y - buttonTop(page);
    if (x < ButtonX || x >= ButtonX + ButtonWidth || offset < 0) return -1;
    const int index = offset / buttonStep(page);
    if (page == Page::Home && index == UnlockItem) return -1;
    return index < itemCount() && offset % buttonStep(page) < ButtonHeight ? index : -1;
}
void Menu::hover(int x, int y) {
    if (shopModal) { int button=dialogButton(x,y); if(button>=0) confirmPurchase=button==0; return; }
    const int index = hit(x, y);
    if (enabled(index) && index != selected) {
        shopMessage.clear();
        selected = index;
    }
}
MenuAction Menu::click(int x, int y) {
    if (shopModal) { int button=dialogButton(x,y); if(button<0) return MenuAction::None; confirmPurchase=button==0; return activate(); }
    // 鼠标点击先检查命中与可用性，再复用键盘确认流程。
    const int index = hit(x, y);
    if (!enabled(index)) return MenuAction::None;
    selected = index;
    return activate();
}
// 记录局内商店的返回位置，取消购买时仍留在商店。
void Menu::openPlayShop() {
    page = Page::Shop;
    selected = 0;
    fromPlay = true;
    shopModal = false;
    shopMessage.clear();
}
// 进设置时记住来源，进入衣橱后仍然可以沿原路返回关卡。
void Menu::openPlaySettings() {
    page = Page::Settings;
    selected = 0;
    fromPlay = true;
    shopMessage.clear();
}
void Menu::home() {
    fromPlay = false;
    page = Page::Home;
    selected = hasSession ? 1 : 0;
}
void Menu::back() {
    if (shopModal) { shopModal=false; return; }
    shopMessage.clear();
    if (fromPlay && (page == Page::Shop || page == Page::Settings)) {
        fromPlay = false;
        page = Page::Playing;
        return;
    }
    if (page == Page::Skins) { page = Page::Settings; selected = 1; return; }
    // 选关返回模式页，其余菜单返回首页，保留正在进行的游戏。
    if (page == Page::Levels) { page = Page::Modes; selected = 0; } else home();
}
MenuAction Menu::activate() {
    // 第一步：禁止禁用项执行，主页面决定打开子页面还是启动游戏。
    if (!enabled(selected)) return MenuAction::None;
    if (page == Page::Home) {
        if (selected == UnlockItem) {
            unlockAll = !unlockAll;
            return MenuAction::None;
        }
        if (selected == 1) { endlessMode = true; page = Page::Playing; return MenuAction::Continue; }
        if (selected == 4) return MenuAction::Exit;
        page = selected == 5 ? Page::Shop : (selected == 3 ? Page::Settings : Page::Modes);
        selected = 0;
    } else if (page == Page::Modes) {
        // 模式选择是唯一入口，闯关才进入选关，无尽直接生成新地图。
        if (selected == 0) { page = Page::Levels; selected = 0; }
        else if (selected == 1) { endlessMode = true; hasSession = true; page = Page::Playing; return MenuAction::Start; }
        else home();
    } else if (page == Page::Levels) {
        // 十五关按进度解锁；通关后还可在游戏内按 Enter 顺序进入下一关。
        if (selected < 15) { chosenLevel = selected; endlessMode = false; page = Page::Playing; return MenuAction::Start; }
        back();
    } else if (page == Page::Shop) {
        // 模态期间锁定商品，只有二次确认才调用账户购买事务。
        if (shopModal) {
            shopModal=false;
            if (!confirmPurchase) return MenuAction::None;
            bool ok = selected==3 ? account.buyPotion() : selected==2 ? account.buyGrenade() : account.buy(selected);
            if (!ok) { shopMessage=L"购买失败，请检查余额或存档"; return MenuAction::Denied; }
            if (selected < 2) settings.playerPalette = account.equippedPalette;
            shopMessage=selected==3 ? L"购买成功，药水已入库" : selected==2 ? L"购买成功，库存已增加 1 枚" : L"购买成功，已装备";
        } else if (selected==3 && account.potions >= Account::PotionLimit) { shopMessage=L"已达上限"; return MenuAction::Denied; }
        else if (selected==4) back();
        else if (owned(selected)) {
            if (!account.equipPalette(6 + selected)) {
                shopMessage = L"装备失败，请检查存档";
                return MenuAction::Denied;
            }
            settings.playerPalette = account.equippedPalette;
            shopMessage = L"已拥有，已装备";
            return MenuAction::Owned;
        }
        else if (account.coins<prices[selected]) { shopMessage=L"金币不足，还差 " + std::to_wstring(prices[selected]-account.coins) + L" 金币"; return MenuAction::Denied; }
        else { shopMessage.clear(); shopModal=true; confirmPurchase=false; }
    } else if (page == Page::Skins) {
        // 预览不写入账户。确认时只允许换装，锁定款必须在商店完成购买。
        if (selected == skinCount) { back(); return MenuAction::None; }
        int palette = skinIds[selected];
        if (!skinUnlocked(palette)) {
            shopMessage = L"请先在游戏商店解锁这款皮肤";
            return MenuAction::Denied;
        }
        if (!account.equipPalette(palette)) {
            shopMessage = L"装备失败，请检查存档";
            return MenuAction::Denied;
        }
        settings.playerPalette = palette;
        shopMessage.clear();
        return MenuAction::Owned;
    } else if (page == Page::Settings) {
        // 第三步：修改可立即生效的设置，设置页面自身不改变世界状态。
        if (selected == 0) settings.showHints = !settings.showHints;
        // 打开衣橱时让光标落在当前装备的皮肤上。
        else if (selected == 1) {
            page = Page::Skins;
            shopMessage.clear();
            selected = 0;
            for (int i = 0; i < skinCount; ++i)
                if (skinIds[i] == settings.playerPalette) selected = i;
        }
        else if (selected == 2) settings.frameLimit = settings.frameLimit == 120 ? 60 : 120;
        else if (selected == 3) settings.windowSize = (settings.windowSize + 1) % 4;
        else if (selected == 4) settings.audio.music = !settings.audio.music;
        else if (selected == 5) settings.audio.effects = !settings.audio.effects;
        else back();
    }
    return MenuAction::None;
}
void Menu::renderShop() const {
    // 使用现有的商品卡片与返回按钮坐标，保证鼠标和键盘选中同一项。
    const COLORREF ink = RGB(70, 43, 25), muted = RGB(106, 78, 54);
    const COLORREF green = RGB(36, 104, 72), gold = RGB(134, 78, 14), red = RGB(164, 50, 38);
    drawBackdrop();
    DrawScreenTint(RGB(0, 0, 0), 70);
    DrawRetroPanel(20, 14, 920, 606);
    DrawRetroText(54, 45, L"游戏商店", 34, ink);
    shopCoin(578, 62);
    DrawRetroText(600, 49, std::to_wstring(account.coins), 23, gold);
    DrawRetroButton(shopBackX, shopBackY, shopBackW, shopBackH, L"返回  Esc", selected == 4);
    DrawDivider(54, 906, 106);

    for (int i = 0; i < 4; ++i) {
        const int x = cardStart + i * cardStep, cx = x + cardWidth / 2;
        drawInsetCard(x, cardTop, cardWidth, cardHeight);
        fill(x + 7, cardTop + 7, x + cardWidth - 7, 296, RGB(251, 242, 218));
        if (i == 3) {
            // 玻璃瓶与青色药液沿用原商店的像素造型。
            fill(cx - 9, 177, cx + 9, 201, muted);
            fill(cx - 20, 198, cx + 20, 238, ink);
            fill(cx - 16, 202, cx + 16, 234, RGB(201, 241, 235));
            fill(cx - 16, 214, cx + 16, 234, RGB(50, 184, 188));
            fill(cx - 11, 174, cx + 11, 182, gold);
        } else if (i == 2) {
            drawGrenadeIcon(cx, 211, 28);
        } else {
            drawWhaleGirl(static_cast<float>(cx), 201, 2, 1, 6 + i, 0, 0, false, 0, 0);
        }
        DrawRetroTextCentered(cx, 264, productNames[i], 20, ink);
        shopCoin(cx - 18, 326);
        DrawRetroText(cx, 312, std::to_wstring(prices[i]), 24, account.coins < prices[i] ? red : gold);
        DrawDivider(x + 22, x + cardWidth - 22, 356);
        std::wstring state = owned(i) ? L"已拥有" : L"未拥有";
        if (i == 2) state = L"库存 × " + std::to_wstring(account.grenades);
        if (i == 3) state = account.potions >= Account::PotionLimit ? L"已达上限" :
            L"库存 " + std::to_wstring(account.potions) + L" / " + std::to_wstring(Account::PotionLimit);
        DrawRetroTextCentered(cx, 377, state, 20, owned(i) || i >= 2 ? green : muted);
        if (selected == i) {
            setlinestyle(PS_SOLID, 4);
            setlinecolor(green);
            rectangle(x, cardTop, x + cardWidth, cardTop + cardHeight);
            setlinestyle(PS_SOLID, 1);
        }
    }

    // 详情栏优先显示购买结果，库存和余额由账户实时提供。
    drawInsetCard(54, 460, 852, 126);
    if (selected < 4) {
        DrawRetroText(78, 474, productNames[selected], 24, ink);
        DrawRetroText(78, 513, descriptions[selected], 17, muted);
        std::wstring prompt = L"方向键选择 · Enter 或点击购买";
        if (account.coins < prices[selected]) prompt = L"金币不足";
        if (owned(selected)) prompt = L"已拥有 · Enter 装备";
        if (selected == 3 && account.potions >= Account::PotionLimit) prompt = L"已达上限";
        if (!shopMessage.empty()) prompt = shopMessage;
        DrawRetroText(78, 549, prompt, 18, green);
    } else {
        DrawRetroText(78, 509, fromPlay ? L"Enter 返回游戏" : L"Enter 返回主页面", 22, ink);
    }

    // 购买框放在暗色遮罩上，两个按钮与 dialogButton 的判定范围一致。
    if (!shopModal) return;
    DrawScreenTint(RGB(23, 14, 8), 160);
    DrawRetroPanel(234, 211, 492, 220);
    DrawRetroTextCentered(480, 242, std::wstring(L"是否购买 ") + productNames[selected] + L"？", 28, ink);
    DrawRetroTextCentered(480, 299, L"消耗 " + std::to_wstring(prices[selected]) + L" 金币", 21, gold);
    DrawRetroButton(290, 350, 178, 52, L"确认购买", confirmPurchase);
    DrawRetroButton(492, 350, 178, 52, L"取消", !confirmPurchase);
}

void Menu::render() const {
    if (page == Page::Shop) { renderShop(); return; }
    // 主菜单、模式、设置、选关共用背景和纸张边框。
    drawBackdrop();
    DrawScreenTint(RGB(0, 0, 0), 70);

    DrawRetroPanel(36, 24, 888, 590);

    // 选关显示当前卡片的玩法与难度，其余页面预览上次选择的关卡。
    const int chapter = std::clamp(page == Page::Levels && selected < 15 ? selected : chosenLevel, 0, 14);
    const LevelInfo info = levelInfo(chapter);
    const wchar_t* title = page == Page::Home ? L"极限试炼" : page == Page::Modes ? L"游戏模式" :
        page == Page::Levels ? L"选择关卡" : page == Page::Skins ? L"角色衣橱" : L"游戏设置";
    DrawRetroText(64, 46, L"冒险者  " + (account.nickname.empty() ? L"I WANNA" : account.nickname), 17, RGB(80, 50, 30));
    DrawRetroTextRight(896, 46, L"金币  " + std::to_wstring(account.coins), 17, RGB(133, 84, 24));
    if (page == Page::Home) {
        const bool focused = selected == UnlockItem;
        const auto text = itemText(UnlockItem);
        DrawRetroTextRight(UnlockRight, UnlockY, focused ? L"› " + text : text, 14,
            focused || unlockAll ? RGB(39, 99, 77) : RGB(125, 99, 72));
    }
    DrawPixelStar(332, 105, 10, RGB(206, 91, 132));
    DrawPixelStar(360, 99, 7, RGB(224, 159, 44));
    DrawPixelStar(628, 105, 10, RGB(206, 91, 132));
    DrawPixelStar(600, 99, 7, RGB(224, 159, 44));
    DrawRetroTextCentered(480, 77, title, 46, RGB(63, 37, 22));
    std::wstring sub = L"每一次重来，都离终点更近。";
    if (page == Page::Home && selected == UnlockItem)
        sub = unlockAll ? L"再次选择可恢复正常选关。" : L"仅本次开放 15 关，跳关不记录星级和最高分。";
    if (page == Page::Levels)
        sub = std::to_wstring(chapter + 1) + L" 关 · " + info.name + L"    " + info.tagline +
            L"    难度 " + std::wstring(levelDifficulty(chapter), L'★');
    if (page == Page::Modes) sub = L"挑战十五关，或在无尽模式刷新距离纪录。";
    if (page == Page::Settings) sub = fromPlay ? L"游戏已暂停，按 F2 或 Esc 返回游戏。" : L"设置即时生效，窗口大小自动适配屏幕。";
    if (page == Page::Skins) sub = L"移动光标试穿，点击或按 Enter 装备。";
    DrawRetroTextCentered(480, 141, sub, 17, RGB(106, 72, 45));
    DrawDivider(300, 660, 177);

    // 常规木牌使用胡桃色，松绿只标识当前焦点。
    auto bodyColor = [&](int i) -> COLORREF {
        if (selected == i) return RGB(43, 101, 80);
        if (page == Page::Home && i == 5) return RGB(146, 92, 33);
        if (page == Page::Home ? i == 4 : i == itemCount() - 1) return RGB(124, 68, 57);
        return RGB(132, 87, 55);
    };

    // 选关页：五列三行羊皮纸小卡片，坐标与 hit() 完全一致
    if (page == Page::Levels) {
        for (int i = 0; i < 15; ++i) {
            int x = 64 + i % 5 * 170, y = 210 + i / 5 * 108;
            const bool active = enabled(i), focused = (i == selected && active);
            fill(x + 4, y + 4, x + 100, y + 100, RGB(60, 40, 26));
            fill(x, y, x + 96, y + 96, focused ? RGB(255, 239, 174) : active ? RGB(238, 226, 198) : RGB(208, 198, 176));
            setlinestyle(PS_SOLID, focused ? 4 : 1);
            setlinecolor(focused ? RGB(49, 117, 77) : RGB(110, 78, 48));
            rectangle(x, y, x + 96, y + 96);
            setlinestyle(PS_SOLID, 1);
            setlinecolor(RGB(205, 185, 145));
            rectangle(x + 3, y + 3, x + 93, y + 93);

            DrawRetroTextCentered(x + 48, y + 14, itemText(i), 21,
                                  active ? RGB(50, 30, 20) : RGB(120, 110, 96), true);
            if (active) {
                drawLevelStars(x + 28, y + 54, account.bestStars[i]);
                DrawRetroTextCentered(x + 48, y + 72, temporaryLevel(i) ? L"临时开放" : L"挑战", 15, RGB(120, 90, 60), true);
            } else {
                const int cx = x + 48, top = y + 54;
                setlinecolor(RGB(120, 100, 80)); setfillcolor(RGB(150, 135, 110));
                arc(cx - 12, top, cx + 12, top + 26, 0, 3.14159265);
                solidrectangle(cx - 15, top + 12, cx + 15, top + 30);
            }
        }
        DrawRetroButton(64, 550, 186, 40, L"返回游戏模式", selected == 15);
        if (selected < 15 && enabled(selected))
            DrawRetroText(288, 544, L"★  " + firstStarGoal(chapter), 18, RGB(119, 74, 19));
        DrawRetroText(288, 573, L"W / S 选择 · Enter 确认 · Esc 返回", 15, RGB(110, 80, 52));
        return;
    }

    // 首页、模式和设置复用原来的键盘选择和鼠标命中区域。
    const int buttonCount = page == Page::Home ? UnlockItem : itemCount();
    for (int i = 0; i < buttonCount; ++i) {
        const bool focused = selected == i && enabled(i);
        std::wstring label = itemText(i);
        if (page == Page::Home && i == 1 && !hasSession) label += L"（暂无进度）";
        DrawRetroButton(ButtonX, buttonTop(page) + i * buttonStep(page), ButtonWidth, ButtonHeight,
                        label, focused, enabled(i), bodyColor(i));
    }

    // 设置展示实际装备，衣橱单独预览光标下的颜色，不影响游戏角色。
    const bool wardrobe = page == Page::Skins || page == Page::Settings;
    const bool endless = (page == Page::Modes || page == Page::Home) && selected == 1;
    int palette = settings.playerPalette;
    if (page == Page::Skins && selected < skinCount) palette = skinIds[selected];
    drawInsetCard(492, 206, 400, 330);
    std::wstring heading = endless ? L"无尽模式" : info.name;
    std::wstring caption = endless ? L"持续生成 / 距离与积分挑战" : info.tagline;
    const bool audioRow = page == Page::Settings && (selected == 4 || selected == 5);
    if (audioRow) {
        heading = selected == 4 ? L"菜单《星屿来信》" : L"游戏音效";
        caption = selected == 4 ? L"冒险《云端启程》  ·  首领《逆风决战》" : L"跳跃、手榴弹、死亡和菜单反馈";
    } else if (wardrobe) {
        heading = L"DeepSeek 娘";
        caption = paletteDisplayName(palette);
    }
    DrawRetroTextCentered(692, 226, heading, 25, RGB(65, 37, 20));
    DrawRetroTextCentered(692, 262, caption, 18, RGB(110, 78, 48));

    // 预览与关卡复用同一张风景，角色站在像素草台上。
    fill(522, 295, 861, 470, RGB(103, 70, 43));
    drawLandscape(524, 297, 336, 172, endless ? 5 : info.theme);
    fill(612, 448, 771, 468, RGB(107, 70, 51));
    fill(612, 448, 771, 453, RGB(149, 191, 90));
    fill(612, 454, 771, 457, RGB(76, 126, 72));
    for (int x = 619; x < 768; x += 26) fill(x, 460, x + 12, 463, RGB(148, 94, 60));
    drawWhaleGirl(692, 379, 2.4f, 1, palette, 0, 0, false, 0, 0);
    if (audioRow) {
        // 音乐和音效分别开关，设置写入失败时保留本次选择并提示玩家。
        std::wstring tip = selected == 4 ? L"重新开启时从暂停位置继续" : L"开启时会播放一声跳跃音效";
        bool warning = settings.audioSaveFailed || (selected == 4 && settings.musicUnavailable);
        if (settings.audioSaveFailed) tip = L"保存失败，设置仅本次生效";
        else if (warning) tip = L"音乐设备不可用，请重新开启试试";
        DrawRetroTextCentered(692, 490, tip, 17, warning ? RGB(151, 64, 41) : RGB(40, 93, 70));
    } else if (wardrobe) {
        std::wstring status = L"当前已装备";
        if (page == Page::Settings) status = L"选择左侧「DeepSeek 娘皮肤」更换外观";
        else if (!shopMessage.empty()) status = shopMessage;
        else if (!skinUnlocked(palette)) status = L"商店解锁  ·  " + std::to_wstring(prices[palette - 6]) + L" 金币";
        else if (palette != settings.playerPalette) status = L"试穿中  ·  Enter 装备";
        DrawRetroTextCentered(692, 490, status, 17, skinUnlocked(palette) && shopMessage.empty() ?
                              RGB(40, 93, 70) : RGB(151, 64, 41));
    } else if (endless) {
        // 进无尽前即可核对还剩多少点、哪些点已经分配到属性上。
        const auto points = L"闯关共享  ·  可用 " + std::to_wstring(account.attributePoints) +
            L" 点    移速 " + std::to_wstring(account.speedUpgrades) +
            L"    弹跳 " + std::to_wstring(account.jumpUpgrades);
        DrawRetroTextCentered(692, 488, points, 16, RGB(40, 93, 70));
    } else if (chapter == 10 && settings.showHints)
        DrawRetroTextCentered(692, 488, info.hint, 13, RGB(145, 60, 42));
    else
        DrawRetroTextCentered(692, 488, std::wstring(L"DeepSeek 娘  ·  ") + paletteDisplayName(palette), 16, RGB(110, 78, 48));
    DrawRetroTextCentered(692, 560, L"W / S 选择 · Enter 确认 · Esc 返回 · F11 全屏", 15, RGB(100, 68, 40));
}

namespace {
// 登录界面统一几何常量（960×640 逻辑画布）：绘制与鼠标命中严格共用同一组边界，保证任意缩放比例下命中精准。
constexpr int LoginGroundY = 524;
constexpr int LoginDialogX = 280, LoginDialogY = 66, LoginDialogW = 588, LoginDialogH = 420;
constexpr int LoginInputX = 446, LoginInputY = 212, LoginInputW = 384, LoginInputH = 50;
constexpr int LoginBtnY = 380, LoginBtnW = 246, LoginBtnH = 52;
constexpr int LoginStartBtnX = 316, LoginExitBtnX = 586;

// 精确像素块填充（宽高制）：规避 EasyX solidrectangle 右下闭区间带来的 1 像素外溢，确保像素阶梯与铆钉边缘锐利。
void pxBox(int x, int y, int w, int h, COLORREF color) {
    if (w <= 0 || h <= 0) return;
    setfillcolor(color);
    solidrectangle(x, y, x + w - 1, y + h - 1);
}

// 像素风格加粗文字输出，可指定字重以增强复古 RPG 名牌的可读性。
void pxText(int x, int y, const std::wstring& value, int size, COLORREF color, int weight = FW_BOLD) {
    settextstyle(size, 0, L"Microsoft YaHei", 0, 0, weight, false, false, false);
    settextcolor(color);
    outtextxy(x, y, value.c_str());
}

// 绘制像素阶梯四芒星图标（完全由整数像素块对称拼合）：用于“极限试炼”大标题两侧的金、粉双色星徽点缀。
void drawPixelFourStar(int cx, int cy, int unit, COLORREF outer, COLORREF core, bool pulse) {
    const int reach = (pulse ? 5 : 4) * unit;
    const int arm = std::max(1, unit / 2);
    // 实心对称十字长芒与菱形中腹。
    pxBox(cx - reach, cy - arm, reach * 2 + 1, arm * 2 + 1, outer);
    pxBox(cx - arm, cy - reach, arm * 2 + 1, reach * 2 + 1, outer);
    pxBox(cx - 2 * unit, cy - unit, 4 * unit + 1, 2 * unit + 1, outer);
    pxBox(cx - unit, cy - 2 * unit, 2 * unit + 1, 4 * unit + 1, outer);
    // 实心亮色星核。
    pxBox(cx - unit, cy - arm, 2 * unit + 1, arm * 2 + 1, core);
    pxBox(cx - arm, cy - unit, arm * 2 + 1, 2 * unit + 1, core);
}

// 绘制像素云朵：全部对齐 4px 像素网格，包含顶光、云体与平底暗部。
void drawPixelCloud(int x, int y, int scale) {
    const int u = 4 * scale;
    pxBox(x + 2 * u, y, 5 * u, u, RGB(255, 255, 255));
    pxBox(x + u, y + u, 8 * u, 2 * u, RGB(245, 251, 255));
    pxBox(x, y + 2 * u, 10 * u, 2 * u, RGB(236, 246, 255));
    pxBox(x + u, y + 4 * u, 8 * u, u, RGB(194, 220, 244));
}

// 绘制阶梯状像素远山：以 4px 台阶逐层收窄，左侧受光、山巅覆雪。
void drawPixelMountain(int peakX, int peakY, int height, COLORREF shadow, COLORREF lit, COLORREF snow) {
    for (int row = 0; row < height; row += 4) {
        const int half = (row * 11) / 10 + 4;
        const int y = peakY + row;
        pxBox(peakX - half, y, half, 4, lit);
        pxBox(peakX, y, half, 4, shadow);
        if (row < height / 4) {
            const int snowHalf = std::max(4, half - (row % 8 == 0 ? 0 : 4));
            pxBox(peakX - snowHalf, y, snowHalf + snowHalf / 2, 4, snow);
        }
    }
}

// 绘制四角像素铜铆钉（8×8 像素）。
void drawPixelRivet(int x, int y) {
    pxBox(x, y, 8, 8, RGB(74, 52, 38));
    pxBox(x + 1, y + 1, 6, 6, RGB(198, 154, 78));
    pxBox(x + 1, y + 1, 2, 2, RGB(255, 238, 172));
    pxBox(x + 5, y + 5, 2, 2, RGB(128, 92, 46));
}

// 返回配色编号对应的中文名称，供左侧鲸鱼娘站台名牌同步展示。
const wchar_t* paletteDisplayName(int palette) {
    switch (palette) {
    case 1: return L"海盐青";
    case 2: return L"暮光紫";
    case 6: return L"暖阳金";
    case 7: return L"玫瑰红";
    default: return L"深海蓝";
    }
}
}

void Menu::resetLogin(const std::vector<std::filesystem::path>& customDirs) {
    loginInput.clear();
    loginError.clear();
    loginFocusButton = 0;
    loginHoverButton = -1;
    loginPressedButton = -1;
    loginAnimTime = 0.0f;
    loginPreview = customDirs.empty() ? Account::preview(loginInput) : Account::previewInDirectories(loginInput, customDirs);
}

void Menu::loginSetInput(const std::wstring& value, const std::vector<std::filesystem::path>& customDirs) {
    std::wstring filtered;
    for (wchar_t ch : value) {
        if (ch >= 32 && ch != 127 && filtered.size() < 20) filtered.push_back(ch);
    }
    loginInput = filtered;
    loginError.clear();
    loginPreview = customDirs.empty() ? Account::preview(loginInput) : Account::previewInDirectories(loginInput, customDirs);
}

bool Menu::loginTypeChar(wchar_t ch, const std::vector<std::filesystem::path>& customDirs) {
    if (ch == L'\b') {
        if (loginInput.empty()) return false;
        loginInput.pop_back();
    } else if (ch >= 32 && ch != 127) {
        if (loginInput.size() >= 20) return false;
        loginInput.push_back(ch);
    } else {
        return false;
    }
    loginError.clear();
    loginPreview = customDirs.empty() ? Account::preview(loginInput) : Account::previewInDirectories(loginInput, customDirs);
    return true;
}

void Menu::loginMoveFocus(int delta) {
    if (delta == 0) return;
    loginFocusButton = (loginFocusButton + (delta > 0 ? 1 : 1)) % 2;
}

int Menu::loginHitButton(int x, int y) const {
    if (y < LoginBtnY || y >= LoginBtnY + LoginBtnH) return -1;
    if (x >= LoginStartBtnX && x < LoginStartBtnX + LoginBtnW) return 0;
    if (x >= LoginExitBtnX && x < LoginExitBtnX + LoginBtnW) return 1;
    return -1;
}

bool Menu::loginHitInput(int x, int y) const {
    return x >= LoginInputX && x < LoginInputX + LoginInputW && y >= LoginInputY && y < LoginInputY + LoginInputH;
}

void Menu::loginHover(int x, int y) {
    loginHoverButton = loginHitButton(x, y);
    if (loginHoverButton >= 0) loginFocusButton = loginHoverButton;
}

void Menu::loginMouseDown(int x, int y) {
    const int btn = loginHitButton(x, y);
    loginPressedButton = btn;
    if (btn >= 0) loginFocusButton = btn;
    else if (loginHitInput(x, y)) { loginFocusButton = 0; loginError.clear(); }
}

LoginResult Menu::loginMouseUp(int x, int y, Account& targetAccount, const std::vector<std::filesystem::path>& customDirs) {
    const int pressed = loginPressedButton;
    loginPressedButton = -1;
    if (pressed < 0) return LoginResult::Pending;
    const int released = loginHitButton(x, y);
    if (released != pressed) return LoginResult::Pending;
    if (released == 1) return LoginResult::Exit;
    return submitLogin(targetAccount, customDirs);
}

LoginResult Menu::submitLogin(Account& targetAccount, const std::vector<std::filesystem::path>& customDirs) {
    loginPreview = customDirs.empty() ? Account::preview(loginInput) : Account::previewInDirectories(loginInput, customDirs);
    if (loginPreview.empty || !loginPreview.validName) {
        loginError = L"昵称不能为空，请输入 1–20 字代号后再开始试炼！";
        return LoginResult::RejectedEmpty;
    }
    const bool ok = customDirs.empty() ? targetAccount.login(loginInput)
        : targetAccount.loginInDirectories(loginInput, customDirs);
    if (!ok) {
        loginError = loginPreview.corrupted
            ? L"该代号的本地存档已损坏，无法读取，请检查档案或更换代号！"
            : L"存档目录不可写或读取失败，请检查磁盘权限后重试！";
        return LoginResult::RejectedStorage;
    }
    loginError.clear();
    settings.playerPalette = targetAccount.equippedPalette;
    return LoginResult::LoggedIn;
}

int Menu::loginDisplayPalette() const {
    return loginPreview.exists ? loginPreview.palette : 0;
}

std::wstring Menu::loginBadgeText() const {
    if (loginPreview.exists) {
        return L"已通关 " + std::to_wstring(loginPreview.clearedLevels) + L"/15 关  |  累计 ★" +
            std::to_wstring(loginPreview.totalStars) + L"  |  金币 " + std::to_wstring(loginPreview.coins);
    }
    if (loginPreview.empty) return L"请输入 1–20 字昵称";
    if (loginPreview.corrupted) return L"档案异常 · 该昵称存档无法解析";
    return L"新冒险者档案 · 从第一关启程";
}

void Menu::renderLogin() const {
    setbkmode(TRANSPARENT);
    // 第一步：分段像素蓝天 + 4×4 棋盘像素抖动过渡带 + 左上暖阳。
    const COLORREF skyBands[]{
        RGB(86, 162, 228), RGB(104, 178, 236), RGB(126, 194, 244),
        RGB(150, 210, 248), RGB(176, 225, 252), RGB(198, 236, 252)
    };
    constexpr int bandH = 88;
    for (int b = 0; b < 6; ++b) {
        const int top = b * bandH;
        pxBox(0, top, ScreenWidth, bandH, skyBands[b]);
        if (b > 0) {
            for (int x = 0; x < ScreenWidth; x += 8) {
                pxBox(x + ((b & 1) ? 4 : 0), top, 4, 4, skyBands[b - 1]);
                pxBox(x + ((b & 1) ? 0 : 4), top - 4, 4, 4, skyBands[b]);
            }
        }
    }
    // 像素阶梯暖阳。
    pxBox(88, 52, 56, 56, RGB(255, 238, 158));
    pxBox(80, 60, 72, 40, RGB(255, 238, 158));
    pxBox(96, 44, 40, 72, RGB(255, 238, 158));
    pxBox(96, 60, 40, 40, RGB(255, 250, 212));

    // 第二步：视差卷动的远云、像素雪山、近山丘陵与低空流云（loginAnimTime 在失焦时冻结）。
    const int farCloudShift = static_cast<int>(std::fmod(loginAnimTime * 9.0f, 1120.0f));
    for (int i = 0; i < 4; ++i) {
        const int cx = 1120 - ((farCloudShift + i * 280) % 1120) - 140;
        drawPixelCloud(cx, 62 + (i % 2) * 38, i % 2 == 0 ? 2 : 1);
    }
    const int mountainShift = static_cast<int>(std::fmod(loginAnimTime * 4.5f, 320.0f));
    for (int base = -320; base < 1280; base += 320) {
        drawPixelMountain(base - mountainShift + 110, 290, 234, RGB(86, 134, 178), RGB(114, 164, 206), RGB(236, 247, 255));
        drawPixelMountain(base - mountainShift + 250, 326, 198, RGB(74, 120, 166), RGB(102, 150, 194), RGB(226, 240, 252));
    }
    const int hillShift = static_cast<int>(std::fmod(loginAnimTime * 11.0f, 240.0f));
    for (int base = -240; base < 1200; base += 240) {
        const int hx = base - hillShift;
        pxBox(hx + 16, 446, 144, 78, RGB(66, 134, 114));
        pxBox(hx + 36, 430, 104, 16, RGB(78, 150, 124));
        pxBox(hx + 56, 418, 64, 12, RGB(94, 168, 134));
        pxBox(hx + 140, 462, 112, 62, RGB(54, 116, 102));
        pxBox(hx + 160, 450, 72, 12, RGB(70, 138, 116));
    }
    const int nearCloudShift = static_cast<int>(std::fmod(loginAnimTime * 16.0f, 1160.0f));
    for (int i = 0; i < 3; ++i) {
        const int cx = 1160 - ((nearCloudShift + i * 386) % 1160) - 160;
        drawPixelCloud(cx, 156 + i * 44, 1);
    }

    // 第三步：底部贯穿画面的像素草地砖块平台（y = 524..640）。
    pxBox(0, LoginGroundY, ScreenWidth, 116, RGB(58, 38, 30));
    pxBox(0, LoginGroundY, ScreenWidth, 4, RGB(152, 232, 108));
    pxBox(0, LoginGroundY + 4, ScreenWidth, 10, RGB(96, 188, 76));
    pxBox(0, LoginGroundY + 14, ScreenWidth, 4, RGB(54, 126, 52));
    for (int x = 0; x < ScreenWidth; x += 24) {
        const int drop = (x / 24) % 2 == 0 ? 8 : 4;
        pxBox(x + 4, LoginGroundY + 14, 12, drop, RGB(96, 188, 76));
        pxBox(x + 4, LoginGroundY + 14 + drop, 12, 4, RGB(48, 104, 46));
        if ((x / 24) % 5 == 1) {
            // 草坪点缀像素小野花。
            const COLORREF petal = ((x / 24) % 2 == 0) ? RGB(255, 234, 108) : RGB(255, 168, 198);
            pxBox(x + 10, LoginGroundY - 4, 4, 4, petal);
            pxBox(x + 12, LoginGroundY, 2, 3, RGB(72, 152, 62));
        }
    }
    // 交错砖块层（带左上高光与右下阴影）。
    for (int row = 0; row < 4; ++row) {
        const int by = LoginGroundY + 22 + row * 24;
        const int offset = (row % 2) * 24;
        for (int bx = -offset; bx < ScreenWidth; bx += 48) {
            pxBox(bx + 2, by + 2, 44, 20, RGB(134, 88, 60));
            pxBox(bx + 2, by + 2, 44, 3, RGB(168, 118, 82));
            pxBox(bx + 2, by + 2, 3, 20, RGB(168, 118, 82));
            pxBox(bx + 2, by + 19, 44, 3, RGB(92, 58, 40));
            pxBox(bx + 43, by + 2, 3, 20, RGB(92, 58, 40));
            if (((bx + row * 17) / 48) % 3 == 0) pxBox(bx + 18, by + 9, 6, 4, RGB(112, 72, 48));
        }
    }

    // 第四步：平台左侧放大 2.8 倍的鲸鱼娘（DeepSeek）待机呼吸动画 + 冒热气像素粒子的白饭。
    const int activePalette = loginDisplayPalette();
    pxBox(86, LoginGroundY - 2, 84, 6, RGB(42, 92, 46));
    constexpr float WhaleScale = 2.8f;
    drawWhaleGirl(128.0f, static_cast<float>(LoginGroundY) - 29.0f * WhaleScale, WhaleScale, 1,
        activePalette, loginAnimTime, 0.0f, false, 0.0f, 0.0f, false, false);
    // 角色脚下像素配色铭牌，直观提示当前实时预览的服装色。
    pxBox(54, LoginGroundY + 28, 152, 26, RGB(40, 28, 24));
    pxBox(56, LoginGroundY + 30, 148, 22, RGB(242, 232, 210));
    const std::wstring outfitLabel = std::wstring(L"DeepSeek · ") + paletteDisplayName(activePalette);
    settextstyle(15, 0, L"Microsoft YaHei", 0, 0, FW_BOLD, false, false, false);
    pxText(130 - textwidth(outfitLabel.c_str()) / 2, LoginGroundY + 33, outfitLabel, 15, RGB(64, 46, 38));

    // 平台竹席托盘与白米饭（复用内嵌图集），上方飘起 4 缕像素热气粒子。
    pxBox(204, LoginGroundY - 6, 48, 6, RGB(196, 152, 88));
    pxBox(204, LoginGroundY - 6, 48, 2, RGB(232, 194, 124));
    constexpr float RiceScale = 1.45f;
    drawRiceBowl(228.0f, static_cast<float>(LoginGroundY + 3) - 23.0f * RiceScale, RiceScale);
    for (int p = 0; p < 4; ++p) {
        const float cycle = std::fmod(loginAnimTime * 0.85f + p * 0.25f, 1.0f);
        const int sy = (LoginGroundY - 48) - static_cast<int>(cycle * 40.0f);
        const int sway = static_cast<int>(std::round(std::sin(loginAnimTime * 3.4f + p * 1.5f) * 6.0f));
        const int sx = 218 + (p % 2) * 12 + (sway / 2) * 2;
        const int sz = cycle < 0.65f ? 6 : 4;
        const COLORREF steamCol = cycle < 0.5f ? RGB(255, 255, 255) : RGB(228, 242, 252);
        pxBox(sx, sy, sz, sz, steamCol);
        if (cycle < 0.55f) pxBox(sx + 2, sy - 3, sz - 2, 3, RGB(242, 250, 255));
    }

    // 第五步：平台右侧随风微摆的绿色像素存档旗帜。
    pxBox(886, LoginGroundY - 8, 20, 8, RGB(96, 108, 120));
    pxBox(888, LoginGroundY - 8, 16, 2, RGB(154, 168, 182));
    pxBox(894, LoginGroundY - 98, 4, 90, RGB(206, 222, 232));
    pxBox(894, LoginGroundY - 98, 2, 90, RGB(242, 248, 252));
    pxBox(892, LoginGroundY - 104, 8, 6, RGB(246, 198, 72));
    for (int slice = 0; slice < 5; ++slice) {
        const int wave = static_cast<int>(std::round(std::sin(loginAnimTime * 3.2f - slice * 0.65f))) * 2;
        const int fx = 898 + slice * 8;
        const int fy = LoginGroundY - 94 + wave;
        const int fh = 26 - slice * 2;
        pxBox(fx, fy, 8, fh, RGB(78, 218, 142));
        pxBox(fx, fy, 8, 4, RGB(152, 252, 196));
        pxBox(fx, fy + fh - 4, 8, 4, RGB(44, 146, 96));
    }

    // 第六步：双层像素阶梯边框对话框（经典 FC/GBA 冒险者名牌主体）。
    const int dx = LoginDialogX, dy = LoginDialogY, dw = LoginDialogW, dh = LoginDialogH;
    // 阶梯像素投影。
    pxBox(dx + 12, dy + 8, dw - 8, dh, RGB(52, 86, 118));
    pxBox(dx + 8, dy + 12, dw, dh - 8, RGB(52, 86, 118));
    // 外层深色像素阶梯边框（切角 6px）。
    pxBox(dx + 6, dy, dw - 12, dh, RGB(40, 32, 46));
    pxBox(dx, dy + 6, dw, dh - 12, RGB(40, 32, 46));
    // 中层古铜金装饰框线。
    pxBox(dx + 8, dy + 4, dw - 16, dh - 8, RGB(182, 140, 84));
    pxBox(dx + 4, dy + 8, dw - 8, dh - 16, RGB(182, 140, 84));
    pxBox(dx + 8, dy + 4, dw - 16, 3, RGB(230, 196, 134));
    // 内层深色像素线与浅米暖白底色。
    pxBox(dx + 12, dy + 8, dw - 24, dh - 16, RGB(66, 50, 60));
    pxBox(dx + 8, dy + 12, dw - 16, dh - 24, RGB(66, 50, 60));
    pxBox(dx + 14, dy + 12, dw - 28, dh - 24, RGB(248, 241, 224));
    pxBox(dx + 12, dy + 14, dw - 24, dh - 28, RGB(248, 241, 224));
    // 羊皮纸内侧立体高光与暗边。
    pxBox(dx + 14, dy + 12, dw - 28, 3, RGB(255, 252, 244));
    pxBox(dx + 14, dy + dh - 15, dw - 28, 3, RGB(224, 210, 184));
    // 四角像素铜铆钉。
    drawPixelRivet(dx + 18, dy + 18);
    drawPixelRivet(dx + dw - 26, dy + 18);
    drawPixelRivet(dx + 18, dy + dh - 26);
    drawPixelRivet(dx + dw - 26, dy + dh - 26);

    // 第七步：顶部大字标题“极限试炼”（像素立体硬投影）+ 两侧金、粉双色像素四芒星。
    const int centerX = dx + dw / 2;
    const std::wstring mainTitle = L"极限试炼";
    settextstyle(46, 0, L"Microsoft YaHei", 0, 0, FW_HEAVY, false, false, false);
    const int titleW = textwidth(mainTitle.c_str());
    const int titleX = centerX - titleW / 2;
    const int titleY = dy + 26;
    // 硬投影层 → 描边层 → 暖金主体层。
    pxText(titleX + 4, titleY + 4, mainTitle, 46, RGB(44, 32, 48), FW_HEAVY);
    pxText(titleX + 2, titleY + 2, mainTitle, 46, RGB(126, 76, 42), FW_HEAVY);
    for (int ox : {-2, 0, 2}) for (int oy : {-2, 0, 2})
        if (ox != 0 || oy != 0) pxText(titleX + ox, titleY + oy, mainTitle, 46, RGB(54, 38, 36), FW_HEAVY);
    pxText(titleX, titleY, mainTitle, 46, RGB(248, 190, 56), FW_HEAVY);

    const bool starPulse = (static_cast<int>(loginAnimTime * 2.5f) & 1) == 0;
    drawPixelFourStar(titleX - 36, titleY + 22, 3, RGB(246, 186, 44), RGB(255, 248, 190), starPulse);
    drawPixelFourStar(titleX - 64, titleY + 32, 2, RGB(238, 102, 172), RGB(255, 224, 242), !starPulse);
    drawPixelFourStar(titleX + titleW + 36, titleY + 22, 3, RGB(238, 102, 172), RGB(255, 224, 242), starPulse);
    drawPixelFourStar(titleX + titleW + 64, titleY + 32, 2, RGB(246, 186, 44), RGB(255, 248, 190), !starPulse);

    // 副标题装饰横线。
    pxBox(dx + 36, dy + 98, dw - 72, 2, RGB(196, 176, 146));
    const std::wstring subHeader = L"ADVENTURER CARD · 冒险者登录名牌";
    settextstyle(15, 0, L"Microsoft YaHei", 0, 0, FW_BOLD, false, false, false);
    const int subW = textwidth(subHeader.c_str());
    pxBox(centerX - subW / 2 - 12, dy + 90, subW + 24, 18, RGB(248, 241, 224));
    pxText(centerX - subW / 2, dy + 90, subHeader, 15, RGB(126, 98, 72));

    // 第八步：内凹像素牌匾样式昵称输入槽（1–20 字符）+ 定时闪烁方块光标 `_`。
    pxText(dx + 36, LoginInputY + 13, L"冒险者代号：", 21, RGB(58, 42, 36));
    // 内凹边框：上左深色内阴影，下右浅色高光，内部深色木石牌匾底。
    pxBox(LoginInputX - 3, LoginInputY - 3, LoginInputW + 6, LoginInputH + 6, RGB(96, 76, 58));
    pxBox(LoginInputX, LoginInputY, LoginInputW, LoginInputH, RGB(46, 40, 54));
    pxBox(LoginInputX, LoginInputY, LoginInputW, 4, RGB(26, 22, 32));
    pxBox(LoginInputX, LoginInputY, 4, LoginInputH, RGB(26, 22, 32));
    pxBox(LoginInputX, LoginInputY + LoginInputH, LoginInputW + 3, 3, RGB(255, 252, 242));
    pxBox(LoginInputX + LoginInputW, LoginInputY, 3, LoginInputH + 3, RGB(255, 252, 242));

    settextstyle(23, 0, L"Microsoft YaHei", 0, 0, FW_BOLD, false, false, false);
    const int textStartX = LoginInputX + 14;
    const int textStartY = LoginInputY + 13;
    pxText(textStartX, textStartY, loginInput, 23, RGB(255, 246, 218));
    const int inputPixels = loginInput.empty() ? 0 : textwidth(loginInput.c_str());
    // 方块像素下划线光标 `_`（定时闪烁，且未满 20 字时紧跟输入末尾）。
    const bool cursorOn = std::fmod(loginAnimTime, 1.0f) < 0.58f;
    if (cursorOn) {
        const int cursorX = std::min(LoginInputX + LoginInputW - 58, textStartX + inputPixels + 3);
        pxBox(cursorX, LoginInputY + 34, 14, 4, RGB(255, 206, 74));
    }
    const std::wstring countTag = std::to_wstring(loginInput.size()) + L"/20";
    settextstyle(14, 0, L"Microsoft YaHei", 0, 0, FW_NORMAL, false, false, false);
    pxText(LoginInputX + LoginInputW - textwidth(countTag.c_str()) - 10, LoginInputY + 18, countTag, 14, RGB(154, 142, 128), FW_NORMAL);

    // 第九步：实时本地存档预览像素徽章栏（只读检索结果或新档/空昵称提示）+ 错误红字一体化反馈。
    const int badgeX = dx + 36, badgeY = 278, badgeW = dw - 72, badgeH = 44;
    const COLORREF badgeBg = loginPreview.exists ? RGB(228, 243, 216)
        : (loginPreview.corrupted ? RGB(250, 224, 222) : RGB(238, 230, 210));
    const COLORREF badgeBorder = loginPreview.exists ? RGB(78, 148, 86)
        : (loginPreview.corrupted ? RGB(186, 68, 68) : RGB(178, 158, 126));
    const COLORREF badgeFg = loginPreview.exists ? RGB(36, 92, 48)
        : (loginPreview.corrupted ? RGB(168, 38, 42) : RGB(104, 82, 58));
    pxBox(badgeX, badgeY, badgeW, badgeH, badgeBorder);
    pxBox(badgeX + 2, badgeY + 2, badgeW - 4, badgeH - 4, badgeBg);
    // 左右两侧像素小徽标点缀。
    pxBox(badgeX + 10, badgeY + 17, 6, 10, badgeBorder);
    pxBox(badgeX + badgeW - 16, badgeY + 17, 6, 10, badgeBorder);

    const std::wstring badgeLine = loginBadgeText();
    settextstyle(18, 0, L"Microsoft YaHei", 0, 0, FW_BOLD, false, false, false);
    pxText(centerX - textwidth(badgeLine.c_str()) / 2, badgeY + 12, badgeLine, 18, badgeFg);

    if (!loginError.empty()) {
        pxBox(badgeX, 330, badgeW, 32, RGB(178, 46, 52));
        pxBox(badgeX + 2, 332, badgeW - 4, 28, RGB(253, 232, 232));
        settextstyle(16, 0, L"Microsoft YaHei", 0, 0, FW_BOLD, false, false, false);
        pxText(centerX - textwidth(loginError.c_str()) / 2, 337, loginError, 16, RGB(184, 32, 38));
    } else {
        const std::wstring subTip = loginPreview.exists
            ? L"已识别本地档案 · 按 Enter 读取进度并同步角色配色"
            : L"同名读取同一本地档案 · 预览阶段不会创建或修改文件";
        settextstyle(15, 0, L"Microsoft YaHei", 0, 0, FW_NORMAL, false, false, false);
        pxText(centerX - textwidth(subTip.c_str()) / 2, 338, subTip, 15, RGB(132, 108, 82), FW_NORMAL);
    }

    // 登录与主菜单共用木牌按钮，保留按下时轻微下沉的反馈。
    const wchar_t* btnLabels[]{L"开始试炼 (Enter)", L"退出游戏 (Esc)"};
    const int btnXs[]{LoginStartBtnX, LoginExitBtnX};
    for (int i = 0; i < 2; ++i) {
        const bool highlighted = (loginHoverButton >= 0 ? loginHoverButton : loginFocusButton) == i;
        int offset = loginPressedButton == i ? 2 : 0;
        DrawRetroButton(btnXs[i], LoginBtnY + offset, LoginBtnW, LoginBtnH - 3, btnLabels[i],
                        highlighted, true, i == 0 ? RGB(43, 101, 80) : RGB(124, 68, 57));
    }

    const std::wstring footerHint = L"键入代号实时预览存档  ·  ←/→ 切换按钮  ·  Enter 确认 / Esc 退出  ·  F11 全屏";
    settextstyle(14, 0, L"Microsoft YaHei", 0, 0, FW_NORMAL, false, false, false);
    pxText(centerX - textwidth(footerHint.c_str()) / 2, dy + dh - 34, footerHint, 14, RGB(126, 102, 78), FW_NORMAL);
}
}

