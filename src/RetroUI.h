#pragma once
// RetroUI.h —— 复古 RPG / 羊皮纸像素风通用控件
// 供菜单、设置、选关、死亡结算、游戏内 HUD 共用，保证全项目风格一致。
// 颜色基准：
//   羊皮纸底 RGB(245,235,210) / 深棕边框 RGB(80,50,30)
//   选中绿 RGB(60,140,90) / 木头棕 RGB(120,82,48) / 高亮黄 RGB(255,242,176)

#pragma warning(push)
#pragma warning(disable: 4201)
#include <graphics.h>
#pragma warning(pop)
#include <string>

namespace game {

// ---------- 文字 ----------
void DrawRetroText(int x, int y, const std::wstring& text, int size,
                   COLORREF color, bool bold = true, int shadow = 0);
void DrawRetroTextCentered(int centerX, int y, const std::wstring& text, int size,
                           COLORREF color, bool bold = true, int shadow = 0);
void DrawRetroTextRight(int rightX, int y, const std::wstring& text, int size,
                        COLORREF color, bool bold = true, int shadow = 0);

// ---------- 面板 ----------
// 米黄底 + 深棕多层边框 + 四角像素小方块。
void DrawRetroPanel(int x, int y, int width, int height);

// 半透明底板：用于 HUD，不遮挡核心玩法；fill 默认羊皮纸色，alpha 越大越不透明。
void DrawTranslucentPanel(int x, int y, int width, int height,
                          COLORREF fill = RGB(245, 235, 210),
                          BYTE alpha = 150,
                          COLORREF border = RGB(80, 50, 30));

// ---------- 按钮 ----------
// 外框 + 内底色 + 居中文字；isSelected=true 时边框加粗/变色。
void DrawRetroButton(int x, int y, int width, int height,
                     const std::wstring& text, bool isSelected);

// 扩展重载：菜单里需要指定“开始=绿 / 退出=棕 / 商店=金”时用这个版本。
void DrawRetroButton(int x, int y, int width, int height,
                     const std::wstring& text, bool isSelected, bool enabled);

void DrawRetroButton(int x, int y, int width, int height,
                     const std::wstring& text, bool isSelected, bool enabled,
                     COLORREF body);

// ---------- 装饰 ----------
void DrawPixelStar(int cx, int cy, int arm, COLORREF color);
void DrawDivider(int x1, int x2, int y);

// 整屏半透明色罩：color=RGB(0,0,0) 即菜单用的黑幕；death 页用暗红。
void DrawScreenTint(COLORREF color, BYTE alpha);

} // namespace game
