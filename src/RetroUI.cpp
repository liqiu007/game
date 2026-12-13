// RetroUI.cpp —— 复古 RPG / 羊皮纸像素风通用控件实现
// 依赖：EasyX + Msimg32.lib（AlphaBlend 用）

#include "RetroUI.h"
#include <algorithm>

#pragma comment(lib, "Msimg32.lib")

namespace game {
namespace {

void SetRetroFont(int size, bool bold) {
    settextstyle(size, 0, L"Microsoft YaHei", 0, 0, bold ? FW_BOLD : FW_NORMAL, false, false, false);
}

void FillRetroRect(int x, int y, int right, int bottom, COLORREF color) {
    setfillcolor(color);
    solidrectangle(x, y, right, bottom);
}

// 通用 GDI 透明混合：把一块纯色按 alpha 混到当前 EasyX 画布的指定区域。
void BlendSolidColor(int x, int y, int w, int h, COLORREF color, BYTE alpha) {
    if (w <= 0 || h <= 0 || alpha == 0) return;
    // 在逻辑画布上混合纯色，用单个像素铺满区域，避免每帧分配整屏位图。
    HDC dest = GetImageHDC(GetWorkingImage());
    HDC src = CreateCompatibleDC(dest);
    if (!src) return;
    HBITMAP pixel = CreateCompatibleBitmap(dest, 1, 1);
    if (pixel) {
        HGDIOBJ previous = SelectObject(src, pixel);
        SetPixelV(src, 0, 0, color);
        BLENDFUNCTION blend{AC_SRC_OVER, 0, alpha, 0};
        AlphaBlend(dest, x, y, w, h, src, 0, 0, 1, 1, blend);
        SelectObject(src, previous);
        DeleteObject(pixel);
    }
    DeleteDC(src);
}

// 测宽和输出共用已经设置的字体，居中和右对齐无需重复设置。
void PrintText(int x, int y, const std::wstring& text, COLORREF color, int shadow) {
    setbkmode(TRANSPARENT);
    if (shadow) {
        settextcolor(RGB(70, 45, 28));
        outtextxy(x + shadow, y + shadow, text.c_str());
    }
    settextcolor(color);
    outtextxy(x, y, text.c_str());
}
} // namespace

void DrawRetroText(int x, int y, const std::wstring& text, int size,
                   COLORREF color, bool bold, int shadow) {
    SetRetroFont(size, bold);
    PrintText(x, y, text, color, shadow);
}

void DrawRetroTextCentered(int centerX, int y, const std::wstring& text, int size,
                           COLORREF color, bool bold, int shadow) {
    SetRetroFont(size, bold);
    const int x = centerX - textwidth(text.c_str()) / 2;
    PrintText(x, y, text, color, shadow);
}

void DrawRetroTextRight(int rightX, int y, const std::wstring& text, int size,
                        COLORREF color, bool bold, int shadow) {
    SetRetroFont(size, bold);
    const int x = rightX - textwidth(text.c_str());
    PrintText(x, y, text, color, shadow);
}

// 复古面板
void DrawRetroPanel(int x, int y, int width, int height) {
    setlinestyle(PS_SOLID, 1);
    const int right = x + width, bottom = y + height;

    // 投影 + 多层木框（深棕 → 浅棕 → 羊皮纸）
    FillRetroRect(x + 8, y + 8, right + 8, bottom + 8, RGB(28, 18, 12));
    FillRetroRect(x - 4, y - 4, right + 4, bottom + 4, RGB(58, 36, 22));
    FillRetroRect(x - 1, y - 1, right + 1, bottom + 1, RGB(120, 82, 48));
    FillRetroRect(x, y, right, bottom, RGB(245, 235, 210));

    // 轻微纸纹（确定性图案，不会每帧闪烁）
    for (int j = y + 14; j < bottom - 14; j += 7)
        for (int i = x + 14; i < right - 14; i += 9)
            if ((i * 13 + j * 7) % 11 == 0) putpixel(i, j, RGB(226, 212, 182));

    // 多层 rectangle 模拟像素木框 / 纸边
    setlinecolor(RGB(80, 50, 30));    rectangle(x,      y,      right,      bottom);
    setlinecolor(RGB(160, 125, 75));  rectangle(x + 4,  y + 4,  right - 4,  bottom - 4);
    setlinecolor(RGB(80, 50, 30));    rectangle(x + 8,  y + 8,  right - 8,  bottom - 8);
    setlinecolor(RGB(205, 185, 145)); rectangle(x + 12, y + 12, right - 12, bottom - 12);

    // 四角像素小方块 + 铆钉
    const int s = 10;
    FillRetroRect(x + 4, y + 4, x + 4 + s, y + 4 + s, RGB(80, 50, 30));
    FillRetroRect(right - 4 - s, y + 4, right - 4, y + 4 + s, RGB(80, 50, 30));
    FillRetroRect(x + 4, bottom - 4 - s, x + 4 + s, bottom - 4, RGB(80, 50, 30));
    FillRetroRect(right - 4 - s, bottom - 4 - s, right - 4, bottom - 4, RGB(80, 50, 30));
    FillRetroRect(x + 7, y + 7, x + 10, y + 10, RGB(218, 198, 150));
    FillRetroRect(right - 10, y + 7, right - 7, y + 10, RGB(218, 198, 150));
    FillRetroRect(x + 7, bottom - 10, x + 10, bottom - 7, RGB(218, 198, 150));
    FillRetroRect(right - 10, bottom - 10, right - 7, bottom - 7, RGB(218, 198, 150));
}

// 半透明小底板：HUD 专用，不遮挡核心玩法
void DrawTranslucentPanel(int x, int y, int width, int height,
                          COLORREF fill, BYTE alpha, COLORREF border) {
    setlinestyle(PS_SOLID, 1);
    const int right = x + width, bottom = y + height;
    BlendSolidColor(x, y, width, height, fill, alpha);
    setlinecolor(border);              rectangle(x, y, right, bottom);
    setlinecolor(RGB(160, 125, 75));   rectangle(x + 2, y + 2, right - 2, bottom - 2);
}

// 木牌采用切角轮廓和低对比度木纹，选中时用琥珀色镶边提示焦点。
void DrawRetroButton(int x, int y, int width, int height,
                     const std::wstring& text, bool isSelected, bool enabled,
                     COLORREF body) {
    setlinestyle(PS_SOLID, 1);
    const int right = x + width, bottom = y + height;

    const bool focus = enabled && isSelected;
    if (!enabled) body = RGB(203, 189, 163);

    // 两个交叠的矩形形成像素切角，不做亮白倒角和黑色厚底。
    auto board = [&](int inset, int offset, COLORREF color) {
        int l = x + inset, t = y + inset + offset;
        int r = right - inset, b = bottom - inset + offset;
        FillRetroRect(l + 4, t, r - 4, b, color);
        FillRetroRect(l, t + 4, r, b - 4, color);
    };
    board(0, 2, RGB(145, 112, 79));
    board(0, 0, enabled ? RGB(84, 55, 36) : RGB(151, 128, 102));
    if (focus) board(2, 0, RGB(239, 180, 76));
    board(focus ? 4 : 2, 0, body);

    // 每行木纹长短不同，随按钮位置固定，移动光标时不会闪动。
    const COLORREF grain = RGB(GetRValue(body) + 9, GetGValue(body) + 7, GetBValue(body) + 4);
    for (int row = 0; row * 6 + 14 < height; ++row) {
        int top = y + 7 + row * 6;
        for (int left = x + 9 + (row * 23 + y) % 47; left < right - 12; left += 59)
            FillRetroRect(left, top, std::min(left + 12 + (left + row) % 22, right - 9), top, grain);
    }
    if (focus && width >= 160) {
        for (int cx : {x + 17, right - 17}) {
            int cy = y + height / 2;
            FillRetroRect(cx - 4, cy - 1, cx + 4, cy + 1, RGB(255, 215, 128));
            FillRetroRect(cx - 2, cy - 4, cx + 2, cy + 4, RGB(255, 215, 128));
        }
    }
    const COLORREF fg = enabled ? RGB(255, 247, 220) : RGB(84, 69, 55);
    const int size = height < 40 ? 16 : 20;
    DrawRetroTextCentered(x + width / 2, y + (height - size) / 2, text, size, fg, true, enabled ? 1 : 0);
}

void DrawRetroButton(int x, int y, int width, int height,
                     const std::wstring& text, bool isSelected, bool enabled) {
    const COLORREF body = isSelected ? RGB(44, 101, 80) : RGB(128, 81, 51); // 绿 / 木头棕
    DrawRetroButton(x, y, width, height, text, isSelected, enabled, body);
}

void DrawRetroButton(int x, int y, int width, int height,
                     const std::wstring& text, bool isSelected) {
    DrawRetroButton(x, y, width, height, text, isSelected, true);
}

// 装饰与色罩
void DrawPixelStar(int cx, int cy, int arm, COLORREF color) {
    setfillcolor(color);
    solidrectangle(cx - 2, cy - 2, cx + 1, cy + 1);
    solidrectangle(cx - 1, cy - arm, cx, cy - 3);
    solidrectangle(cx - 1, cy + 3, cx, cy + arm);
    solidrectangle(cx - arm, cy - 1, cx - 3, cy);
    solidrectangle(cx + 3, cy - 1, cx + arm, cy);
    solidrectangle(cx - arm / 2, cy - arm / 2, cx + arm / 2 - 1, cy + arm / 2 - 1);
}

void DrawDivider(int x1, int x2, int y) {
    setlinecolor(RGB(150, 120, 80));  line(x1, y, x2, y);
    setlinecolor(RGB(215, 195, 155)); line(x1, y + 1, x2, y + 1);
    const int cx = (x1 + x2) / 2;
    setfillcolor(RGB(150, 120, 80));   solidrectangle(cx - 4, y - 2, cx + 3, y + 4);
    setfillcolor(RGB(215, 195, 155));  solidrectangle(cx - 2, y, cx + 1, y + 2);
}

void DrawScreenTint(COLORREF color, BYTE alpha) {
    BlendSolidColor(0, 0, getwidth(), getheight(), color, alpha);
}

} // namespace game
