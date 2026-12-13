// 模块说明：菜单与设置页。Menu 只负责导航状态，游戏规则仍由 World/Account 提供。
// 页面：首页 → 模式选择 → 选关（十五张卡片，显示关名、最高星、锁图标）→ 设置/商店。
// 选关卡片每次进入都从 account.bestStars 读取历史最高星，因此只会越玩越亮。
// 主页面实现：独立维护菜单状态，使用 EasyX 绘制可交互的游戏入口。
#include "Menu.h"
#include "Account.h"
#include "CharacterRenderer.h"
#include "StarSystem.h"
#include "World.h"
#pragma warning(push)
#pragma warning(disable: 4201)
#include <graphics.h>
#pragma warning(pop)
#include <algorithm>
#include <cmath>

namespace game {
namespace {
// 统一按钮位置，命中检测和绘制共用，避免显示与点击区域错位。
constexpr int ButtonX = 64, ButtonY = 242, ButtonWidth = 350, ButtonHeight = 46, ButtonStep = 58;
void text(int x, int y, const std::wstring& value, int size, COLORREF color) {
    settextstyle(size, 0, L"Microsoft YaHei");
    settextcolor(color);
    outtextxy(x, y, value.c_str());
}
void fill(int x, int y, int right, int bottom, COLORREF color) {
    setfillcolor(color);
    solidrectangle(x, y, right, bottom);
}
// 商品排列与点击区域共享同一组尺寸，返回入口位于顶栏。
constexpr int cardStart = 54, cardStep = 216, cardWidth = 204, cardTop = 135, cardHeight = 295;
const wchar_t* productNames[]{L"暖阳金配色", L"玫瑰红配色", L"手榴弹", L"咖啡因浓缩剂"};
const wchar_t* descriptions[]{L"将角色外观换成暖阳金。", L"将角色外观换成玫瑰红。", L"按 3 取出，点击鼠标投掷，对爆炸范围内的敌人造成伤害。", L"按 4 使用，抵挡接下来 3 次 GPT 眩晕弹幕，次数用完后可再喝。最多携带 2 瓶。"};
constexpr int prices[]{30,50,20,Account::PotionPrice};
bool owned(int i) { return i < 2 && (account.owned & (1 << i)); }
int dialogButton(int x,int y) {
    if (y < 350 || y >= 402) return -1;
    if (x >= 290 && x < 468) return 0;
    return x >= 492 && x < 670 ? 1 : -1;
}
void centeredShop(int cx,int y,const std::wstring& s,int size,COLORREF color) {
    settextstyle(size,0,L"Microsoft YaHei"); text(cx-textwidth(s.c_str())/2,y,s,size,color);
}
void shopCoin(int x,int y) {
    setfillcolor(RGB(245,180,57)); solidcircle(x,y,10);
    setlinecolor(RGB(255,231,150)); circle(x,y,7); line(x,y-4,x,y+4);
}
void spike(int x, int y, bool downward) {
    // 用相同底座宽度绘制正向或倒挂尖刺，作为菜单中的关卡示意。
    POINT points[3]{{x, y}, {x + 24, y}, {x + 12, y + (downward ? 48 : -48)}};
    setfillcolor(RGB(255, 105, 128));
    solidpolygon(points, 3);
}
}
int Menu::itemCount() const {
    // 闯关模式内有十五关和返回按钮；无尽模式直接启动持续生成的地图。
    return page == Page::Shop ? 5 : page == Page::Home ? 6 : (page == Page::Levels ? 16 : (page == Page::Settings ? 5 : (page == Page::Modes ? 3 : 0)));
}
bool Menu::enabled(int index) const {
    return index >= 0 && index < itemCount() && !(page == Page::Levels && index < 15 && index >= account.unlocked) && !(page == Page::Home && index == 1 && !hasSession);
}
std::wstring Menu::itemText(int index) const {
    // 先检查索引，避免无效选项访问页面名称数组。
    if (index < 0 || index >= itemCount()) return L"";
    // 为每种页面生成实际状态文字；设置按钮直接显示当前值。
    if (page == Page::Home) {
        const wchar_t* items[]{L"开始游戏", L"继续无尽模式", L"游戏模式", L"设置", L"退出游戏", L"游戏商店"};
        return index >= 0 && index < 6 ? items[index] : L"";
    }
    if (page == Page::Shop) {
        if (index == 3) return L"咖啡因浓缩剂 ×1    12 金币";
        if (index == 4) return shopFromPlay ? L"返回游戏" : L"返回主页面";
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
    if (page == Page::Settings) {
        if (index == 0) return std::wstring(L"操作提示   ") + (settings.showHints ? L"开启" : L"关闭");
        if (index == 1) {
            // 设置里只保留 DeepSeek 形象；商店购买的两种配色仍叠加在同一形象上。
            const std::wstring suffix = settings.playerPalette == 6 ? L"（暖阳金）" : (settings.playerPalette == 7 ? L"（玫瑰红）" : L"");
            return std::wstring(L"选择角色   DeepSeek") + suffix;
        }
        if (index == 2) return L"帧率上限   " + std::to_wstring(settings.frameLimit) + L" FPS";
        if (index == 3) {
            const wchar_t* sizes[]{L"960 × 640", L"1200 × 800", L"1440 × 960", L"全屏（无边框）"};
            return std::wstring(L"显示模式   ") + sizes[settings.windowSize];
        }
        return L"返回主页面";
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
        if (x >= 790 && x < 935 && y >= 20 && y < 85) return 4;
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
    if (x < ButtonX || x >= ButtonX + ButtonWidth || y < ButtonY) return -1;
    const int index = (y - ButtonY) / ButtonStep;
    return index < itemCount() && (y - ButtonY) % ButtonStep < ButtonHeight ? index : -1;
}
void Menu::hover(int x, int y) {
    if (shopModal) { int button=dialogButton(x,y); if(button>=0) confirmPurchase=button==0; return; }
    if (enabled(hit(x,y)) && hit(x,y)!=selected) shopMessage.clear();
    const int index = hit(x, y);
    if (enabled(index)) selected = index;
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
    shopFromPlay = true;
    shopModal = false;
    shopMessage.clear();
}
void Menu::home() { page = Page::Home; selected = hasSession ? 1 : 0; }
void Menu::back() {
    if (shopModal) { shopModal=false; return; }
    shopMessage.clear();
    if (page == Page::Shop && shopFromPlay) {
        shopFromPlay = false;
        page = Page::Playing;
        return;
    }
    // 选关返回模式页，其余菜单返回首页，保留正在进行的游戏。
    if (page == Page::Levels) { page = Page::Modes; selected = 0; } else home();
}
MenuAction Menu::activate() {
    // 第一步：禁止禁用项执行，主页面决定打开子页面还是启动游戏。
    if (!enabled(selected)) return MenuAction::None;
    if (page == Page::Home) {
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
            if (selected<2) { settings.playerPalette=6+selected; account.equipPalette(settings.playerPalette); }
            shopMessage=selected==3 ? L"购买成功，药水已入库" : selected==2 ? L"购买成功，库存已增加 1 枚" : L"购买成功，已装备";
        } else if (selected==3 && account.potions >= Account::PotionLimit) { shopMessage=L"已达上限"; return MenuAction::Denied; }
        else if (selected==4) back();
        else if (owned(selected)) { settings.playerPalette=6+selected; account.equipPalette(settings.playerPalette); shopMessage=L"已拥有，已装备"; return MenuAction::Owned; }
        else if (account.coins<prices[selected]) { shopMessage=L"金币不足，还差 " + std::to_wstring(prices[selected]-account.coins) + L" 金币"; return MenuAction::Denied; }
        else { shopMessage.clear(); shopModal=true; confirmPurchase=false; }
    } else if (page == Page::Settings) {
        // 第三步：修改可立即生效的设置，设置页面自身不改变世界状态。
        if (selected == 0) settings.showHints = !settings.showHints;
        // 角色固定为 DeepSeek，确认键不再切换形象；只有商店购买的配色会改变外观。
        else if (selected == 1) {}
        else if (selected == 2) settings.frameLimit = settings.frameLimit == 120 ? 60 : 120;
        else if (selected == 3) settings.windowSize = (settings.windowSize + 1) % 4;
        else home();
    }
    return MenuAction::None;
}
void Menu::renderShop() const {
    // 顶栏展示账户余额，商品区依次绘制图像、价格与拥有状态。
    const auto white=RGB(235,242,250), muted=RGB(160,180,200), gold=RGB(255,211,106), cyan=RGB(92,220,234);
    setbkmode(TRANSPARENT); fill(0,0,960,640,RGB(15,23,38)); fill(0,0,960,99,RGB(25,39,57));
    text(54,28,L"游戏商店",38,white); shopCoin(604,49); text(626,34,std::to_wstring(account.coins),24,gold);
    text(800,34,L"Esc 返回",22,selected==4 ? cyan : muted);
    for(int i=0;i<4;++i) {
        int x=cardStart+i*cardStep,cx=x+cardWidth/2;
        fill(x,cardTop,x+cardWidth,430,RGB(32,46,64)); fill(x+2,cardTop+2,x+cardWidth-2,297,RGB(37,55,73));
        if (i==3) {
            // 复用商店绘图接口绘制小瓶和青色药液。
            fill(cx-9,177,cx+9,201,muted); fill(cx-20,198,cx+20,238,white);
            fill(cx-16,214,cx+16,234,cyan); fill(cx-11,174,cx+11,182,gold);
        } else if(i==2) drawGrenadeIcon(cx,211,28); else drawWhaleGirl(static_cast<float>(cx),201,2,1,6+i,0,0,false,0,0);
        centeredShop(cx,264,productNames[i],20,white);
        shopCoin(cx-16,326); text(cx+2,311,std::to_wstring(prices[i]),25,account.coins<prices[i]?RGB(255,125,120):gold);
        std::wstring state=i==3 ? (account.potions >= Account::PotionLimit ? L"已达上限" : L"库存 "+std::to_wstring(account.potions)+L"/2") : i==2 ? (account.grenades ? L"已拥有 ×"+std::to_wstring(account.grenades) : L"未拥有") : (owned(i)?L"已拥有":L"未拥有");
        centeredShop(cx,377,state,21,(owned(i)||(i==2&&account.grenades))?cyan:muted);
        setlinestyle(PS_SOLID,selected==i?3:1); setlinecolor(selected==i?cyan:RGB(65,83,104)); rectangle(x,cardTop,x+cardWidth,430); setlinestyle(PS_SOLID,1);
    }
    // 底栏随选择更新。消耗品即便已有库存也可以补货。
    fill(54,463,906,610,RGB(25,39,57));
    if(selected<4) {
        text(80,480,productNames[selected],26,white); text(80,520,descriptions[selected],19,muted);
        text(80,561,!shopMessage.empty()?shopMessage:selected==3 && account.potions>=Account::PotionLimit?L"已达上限":owned(selected)?L"已拥有 · Enter 装备":account.coins<prices[selected]?L"金币不足":L"方向键选择 · Enter 或点击购买",19,cyan);
    } else text(80,512,shopFromPlay ? L"Enter 返回游戏" : L"Enter 返回主页面",22,white);
    if(!shopModal) return;
    // 将当前帧变暗，保留卡片轮廓，再绘制独占输入的确认框。
    auto pixels=GetImageBuffer(GetWorkingImage()); for(int j=0;j<960*640;++j) pixels[j]=(pixels[j]>>2)&0x003f3f3f;
    fill(234,211,726,431,RGB(36,52,72)); centeredShop(480,242,std::wstring(L"是否购买 ")+productNames[selected]+L"？",30,white);
    centeredShop(480,302,L"消耗 "+std::to_wstring(prices[selected])+L" 金币",21,gold);
    for(int i=0;i<2;++i) { int x=i?492:290; fill(x,350,x+178,402,((i==0)==confirmPurchase)?RGB(39,113,127):RGB(54,70,90)); centeredShop(x+89,363,i?L"取消":L"确认购买",21,white); }
}
void Menu::render() const {
    if (page == Page::Shop) { renderShop(); return; }
    // 绘制步骤一：沿用游戏的深色网格配色，菜单不会修改关卡背景。
    setbkcolor(RGB(15, 22, 38));
    cleardevice();
    setbkmode(TRANSPARENT);
    setlinecolor(RGB(25, 36, 54));
    for (int x = 0; x < 960; x += 40) line(x, 0, x, 640);
    for (int y = 0; y < 640; y += 40) line(0, y, 960, y);
    text(64, 42, L"GAME / " + (account.nickname.empty() ? L"I WANNA" : account.nickname) + L"    金币 " + std::to_wstring(account.coins), 17, RGB(95, 213, 255));
    // 当前关注的关卡：选关页看选中的卡片，其余页面看上次进入的关卡。
    const int chapter = std::clamp(page == Page::Levels && selected < 15 ? selected : chosenLevel, 0, 14);
    const LevelInfo info = levelInfo(chapter);
    const wchar_t* title = page == Page::Shop ? L"游戏商店" : page == Page::Home ? L"极限试炼" : (page == Page::Levels ? L"闯关 / 选择关卡" : (page == Page::Modes ? L"游戏模式" : L"游戏设置"));
    text(60, 86, title, 52, RGB(239, 245, 255));
    // 选关页在标题下直接给出当前关的关名、一句话玩法与难度星级，卡片只保留序号与星数，版面不挤。
    const std::wstring levelLine = std::to_wstring(chapter + 1) + L" 关 · " + info.name + L"    " + info.tagline +
        L"    难度 " + std::wstring(static_cast<std::size_t>(levelDifficulty(chapter)), L'★');
    text(64, 160, page == Page::Home ? L"每一次重来，都离终点更近。" :
        (page == Page::Levels ? levelLine :
        (page == Page::Modes ? L"完成十五关挑战，或不断突破自己的极限。" : L"设置即时生效；大窗口自动适配屏幕。")), 18, RGB(153, 178, 202));

    // 十五关以五列三行卡片排列，锁定关卡保持灰色。
    if (page == Page::Levels) {
        for (int i = 0; i < 15; ++i) {
            int x = 64 + i % 5 * 170, y = 210 + i / 5 * 108;
            fill(x,y,x+96,y+96,i == selected ? RGB(36,100,125) : RGB(24,36,53));
            text(x+12,y+18,itemText(i),24,enabled(i) ? RGB(239,245,255) : RGB(89,104,122));
            if (enabled(i)) {
                // 已解锁关卡在卡片中部显示历史最高星数，低于往次通关不会把星星抹掉。
                drawLevelStars(x + 22, y + 56, account.bestStars[i]);
                text(x+12,y+74,L"挑战",15,RGB(153,178,202));
            } else {
                // 锁定关卡只画一把几何锁
                const int cx = x + 48, top = y + 56;
                setlinecolor(RGB(150, 160, 175)); setfillcolor(RGB(100, 110, 125));
                arc(cx - 12, top, cx + 12, top + 26, 0, 3.14159265);
                solidrectangle(cx - 15, top + 12, cx + 15, top + 30);
            }
        }
        text(64,550,L"返回游戏模式",20,selected == 15 ? RGB(95,213,255) : RGB(153,178,202));
        if (selected < 15 && enabled(selected))
            text(300, 548, L"★  " + firstStarGoal(chapter), 18, RGB(255, 220, 117));
        text(300,580,L"W / S 选择 · Enter 确认 · Esc 返回",16,RGB(153,178,202));
        return;
    }
    // 绘制步骤二：按钮根据键盘选中或鼠标悬停显示高亮，无进度时继续按钮置灰。
    for (int i = 0; i < itemCount(); ++i) {
        const int y = ButtonY + i * ButtonStep;
        const bool active = enabled(i), focused = i == selected && active;
        fill(ButtonX, y, ButtonX + ButtonWidth, y + ButtonHeight, focused ? RGB(36, 68, 88) : RGB(24, 36, 53));
        setlinecolor(focused ? RGB(95, 213, 255) : RGB(48, 65, 82));
        rectangle(ButtonX, y, ButtonX + ButtonWidth, y + ButtonHeight);
        if (focused) fill(ButtonX, y, ButtonX + 4, y + ButtonHeight, RGB(95, 213, 255));
        text(ButtonX + 22, y + 10, itemText(i), 23, active ? RGB(239, 245, 255) : RGB(89, 104, 122));
        if (page == Page::Levels && i < 15 && i >= account.unlocked) {
            // 用几何线条画锁，不依赖字体是否包含锁字符。
            setlinecolor(RGB(150, 160, 175)); setfillcolor(RGB(100, 110, 125));
            arc(ButtonX + 307, y + 8, ButtonX + 327, y + 29, 0, 3.14159265);
            solidrectangle(ButtonX + 303, y + 21, ButtonX + 331, y + 38);
        }
        if (page == Page::Home && i == 1 && !hasSession) text(ButtonX + 205, y + 15, L"暂无无尽进度", 14, RGB(89, 104, 122));
    }

    // 绘制步骤三：右侧说明当前关卡主题或玩法，不把选关入口放回主页面。
    fill(492, 188, 900, 544, RGB(21, 32, 49));
    // 关名与一句话玩法都从 LevelDesign 的关卡身份表读取，选关页和关卡内 HUD 永远同一套说法。
    text(520, 210, page == Page::Modes && selected == 1 ? L"无尽模式" : info.name, 25, RGB(239, 245, 255));
    text(520, 250, page == Page::Modes && selected == 1 ? L"持续生成 / 距离与积分挑战" : info.tagline, 17, RGB(153, 178, 202));
    fill(536, 432, 860, 452, RGB(52, 71, 94));
    fill(650, 304, 850, 314, RGB(52, 71, 94));
    for (int i = 0; i < 4; ++i) { spike(674 + i * 26, 432, false); spike(674 + i * 26, 314, true); }
    drawWhaleGirl(595, 385, 2.1f, 1, settings.playerPalette, 0, 0, false, 0, 0);
    if (chapter == 10 && settings.showHints && !(page == Page::Modes && selected == 1))
        text(520, 470, L"被 Claude 击杀将退回第 11 关。", 16, RGB(255, 157, 170));
    text(520, 508, L"观察机关，找准时机，再跳一次。", 16, RGB(153, 178, 202));
    // 绘制步骤四：给出导航规则和继续游戏的实际存续范围。
    text(64, 591, L"W / S 选择 · D / Enter 确认 · A / Esc 返回", 16, RGB(153, 178, 202));
    text(585, 591, L"Esc 回主页面 · F11 切换全屏", 15, RGB(153, 178, 202));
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

    // 第十步：底部两个带立体按压高光/阴影、悬停高亮与点击下沉效果的像素按钮。
    const wchar_t* btnLabels[]{L"[ 开始试炼 (Enter) ]", L"[ 退出游戏 (Esc) ]"};
    const int btnXs[]{LoginStartBtnX, LoginExitBtnX};
    for (int i = 0; i < 2; ++i) {
        const bool hovered = (loginHoverButton == i);
        const bool focused = (loginFocusButton == i);
        const bool highlighted = hovered || focused;
        const bool pressed = (loginPressedButton == i);
        const int bx = btnXs[i] + (pressed ? 2 : 0);
        const int by = LoginBtnY + (pressed ? 3 : 0);
        const int faceH = LoginBtnH - 4;

        // 未按下时先画底部深色立体底座，按下时按钮面下沉贴合底座。
        if (!pressed) {
            pxBox(btnXs[i] + 2, LoginBtnY + 5, LoginBtnW, faceH, RGB(44, 34, 42));
        }
        const COLORREF borderCol = highlighted ? RGB(236, 174, 42) : RGB(48, 38, 44);
        const COLORREF faceCol = i == 0
            ? (pressed ? RGB(46, 122, 86) : (highlighted ? RGB(74, 172, 122) : RGB(56, 144, 100)))
            : (pressed ? RGB(104, 66, 64) : (highlighted ? RGB(156, 102, 96) : RGB(128, 82, 78)));
        const COLORREF topHi = i == 0 ? RGB(152, 236, 186) : RGB(218, 168, 160);
        const COLORREF botLo = i == 0 ? RGB(32, 92, 64) : RGB(78, 48, 46);

        pxBox(bx, by, LoginBtnW, faceH, borderCol);
        pxBox(bx + 3, by + 3, LoginBtnW - 6, faceH - 6, faceCol);
        // 立体倒角：按下时顶边转为内暗影，平时为明亮像素高光。
        pxBox(bx + 3, by + 3, LoginBtnW - 6, 3, pressed ? botLo : topHi);
        pxBox(bx + 3, by + 3, 3, faceH - 6, pressed ? botLo : topHi);
        pxBox(bx + 3, by + faceH - 6, LoginBtnW - 6, 3, pressed ? topHi : botLo);
        pxBox(bx + LoginBtnW - 6, by + 3, 3, faceH - 6, pressed ? topHi : botLo);

        settextstyle(19, 0, L"Microsoft YaHei", 0, 0, FW_BOLD, false, false, false);
        const int lw = textwidth(btnLabels[i]);
        const int lx = bx + (LoginBtnW - lw) / 2;
        const int ly = by + 13;
        pxText(lx + 1, ly + 2, btnLabels[i], 19, RGB(34, 26, 32));
        pxText(lx, ly, btnLabels[i], 19, highlighted ? RGB(255, 252, 224) : RGB(244, 240, 228));
    }

    const std::wstring footerHint = L"键入代号实时预览存档  ·  ←/→ 切换按钮  ·  Enter 确认 / Esc 退出  ·  F11 全屏";
    settextstyle(14, 0, L"Microsoft YaHei", 0, 0, FW_NORMAL, false, false, false);
    pxText(centerX - textwidth(footerHint.c_str()) / 2, dy + dh - 34, footerHint, 14, RGB(126, 102, 78), FW_NORMAL);
}
}

