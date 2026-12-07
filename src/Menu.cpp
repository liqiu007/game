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
            if (selected<2) settings.playerPalette=6+selected;
            shopMessage=selected==3 ? L"购买成功，药水已入库" : selected==2 ? L"购买成功，库存已增加 1 枚" : L"购买成功，已装备";
        } else if (selected==3 && account.potions >= Account::PotionLimit) { shopMessage=L"已达上限"; return MenuAction::Denied; }
        else if (selected==4) back();
        else if (owned(selected)) { settings.playerPalette=6+selected; shopMessage=L"已拥有，已装备"; return MenuAction::Owned; }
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
                // 锁定关卡只画一把几何锁，不再用“未解锁”文字占用卡片空间。
                const int cx = x + 48, top = y + 56;
                setlinecolor(RGB(150, 160, 175)); setfillcolor(RGB(100, 110, 125));
                arc(cx - 12, top, cx + 12, top + 26, 0, 3.14159265);
                solidrectangle(cx - 15, top + 12, cx + 15, top + 30);
            }
        }
        text(64,550,L"返回游戏模式",20,selected == 15 ? RGB(95,213,255) : RGB(153,178,202));
        text(300,560,L"W / S 选择 · Enter 确认 · Esc 返回",16,RGB(153,178,202));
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
    text(520, 470, info.hint, 16, RGB(255, 157, 170));
    text(520, 508, L"观察机关，找准时机，再跳一次。", 16, RGB(153, 178, 202));
    // 绘制步骤四：给出导航规则和继续游戏的实际存续范围。
    text(64, 591, L"W / S 选择 · D / Enter 确认 · A / Esc 返回", 16, RGB(153, 178, 202));
    text(585, 591, L"Esc 回主页面 · F11 切换全屏", 15, RGB(153, 178, 202));
}
}

