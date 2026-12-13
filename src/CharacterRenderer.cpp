// 像素鲸鱼娘与米饭绘制：使用内嵌图集，运行时无需外部图片文件。
#include "CharacterRenderer.h"
#include "CharacterSprites.h"
#include "AiSprites.h"
#include "GeminiSprites.h"
#pragma warning(push)
#pragma warning(disable: 4201)
#include <graphics.h>
#pragma warning(pop)
#include <algorithm>
#include <cmath>

namespace game {
// 小号手榴弹像素图标：橄榄绿弹体、菠萝纹、木柄和引线，手持/飞行共用。
void drawGrenadeIcon(int x, int y, int r) {
    setfillcolor(RGB(24, 38, 27));
    solidcircle(x, y, r + 2);
    setfillcolor(RGB(64,112,70));
    solidcircle(x, y, r);
    setfillcolor(RGB(102, 154, 96));
    solidcircle(x - r / 3, y - r / 3, std::max(1, r / 3));
    // 弹体刻线：让图标一眼区别于普通圆球。
    setlinecolor(RGB(37, 65, 36));
    setlinestyle(PS_SOLID, std::max(1, r / 14));
    line(x - r + 3, y - r / 3, x + r - 3, y - r / 3);
    line(x - r + 3, y + r / 3, x + r - 3, y + r / 3);
    line(x - r / 3, y - r + 3, x - r / 3, y + r - 3);
    line(x + r / 3, y - r + 3, x + r / 3, y + r - 3);
    setfillcolor(RGB(70, 58, 38));
    solidrectangle(x - r / 3, y + r - 2, x + r / 3, y + r + 3);
    setlinecolor(RGB(44, 38, 28));
    setlinestyle(PS_SOLID, 2);
    line(x + r / 2, y - r / 3, x + r, y - r);
    setfillcolor(RGB(236, 186, 76));
    solidcircle(x + r, y - r, 2);
}

namespace {
// 最近邻绘制保留像素边缘；镜像、形变与配色仅改变外观。
// spriteSet: 0=鲸鱼娘与米饭，1=Claude/GPT/Grok，2=Gemini。
void drawSprite(int frame, float cx, float bottom, float sx, float sy, int facing, int palette, int spriteSet = 0) {
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 64; ++x) {
        const char ch = spriteSet == 2 ? geminiSprites::Frames[frame][y][x]
            : (spriteSet == 1 ? aiSprites::Frames[frame][y][x] : sprites::Frames[frame][y][x]);
        const int index = sprites::index(ch);
        if (!index) continue;
        const auto color = spriteSet == 2 ? geminiSprites::Palette[index]
            : (spriteSet == 1 ? aiSprites::Palette[index] : sprites::Palette[index]);
        int r = (color >> 16) & 255, g = (color >> 8) & 255, b = color & 255;
        // 只染蓝色区域。商店配色按原像素亮度保留发丝和衣褶的阴影。
        if (spriteSet == 0 && palette && b > r + 25 && b > g + 10) {
            if (palette == 6 || palette == 7) {
                int light = (r + g + b) / 3;
                r = std::min(255, light * 3 / 2);
                g = palette == 6 ? light : light * 2 / 3;
                b = palette == 6 ? light / 3 : light * 9 / 10;
            } else if (palette == 1) { g = std::min(255, g + 55); b = std::max(g, b - 10); }
            else { r = std::min(255, r + 45); }
        }
        const int px = facing >= 0 ? x : 63 - x;
        const int left = static_cast<int>(std::round(cx + (px - 32) * sx));
        const int top = static_cast<int>(std::round(bottom + (y - 58) * sy));
        const int right = static_cast<int>(std::round(cx + (px - 31) * sx));
        const int lower = static_cast<int>(std::round(bottom + (y - 57) * sy));
        if (right <= left || lower <= top) continue;
        setfillcolor(RGB(r, g, b));
        solidrectangle(left, top, right - 1, lower - 1);
    }
}
}
void drawWhaleGirl(float cx, float cy, float scale, int facing, int palette,
    float time, float runPhase, bool airborne, float squash, float stretch, bool running, bool falling) {
    // Gemini 使用独立 64×64 三姿图集（0 待机、1 奔跑、2 跳跃）。
    if (palette == 8) {
        const float bob = airborne ? 0 : std::sin(running ? runPhase * 4 : time * 3) * scale;
        drawSprite(airborne ? 2 : (running ? 1 : 0), cx, cy + 29 * scale + bob,
            scale * (1 + squash * 0.16f), scale * (1 - squash * 0.14f + stretch * 0.08f), facing, 0, 2);
        return;
    }
    // AI 娘分别使用待机、奔跑、跳跃三组图，空中统一使用跳跃姿势。
    if (palette >= 3 && palette <= 5) {
        const int role = std::clamp(palette - 3, 0, 2);
        const float bob = airborne ? 0 : std::sin(running ? runPhase * 4 : time * 3) * scale;
        drawSprite(role + (airborne ? 6 : (running ? 3 : 0)), cx, cy + 29 * scale + bob,
            scale * (1 + squash * 0.16f), scale * (1 - squash * 0.14f + stretch * 0.08f), facing, 0, 1);
        return;
    }
    // 待机轻微呼吸；跑步交替两帧，空中区分上升和下落姿势。
    const int frame = airborne ? (falling ? 4 : 3) : (running ? 1 + (static_cast<int>(runPhase * 2) & 1) : 0);
    const float bob = airborne ? 0 : std::sin(running ? runPhase * 4 : time * 3) * scale;
    drawSprite(frame, cx, cy + 29 * scale + bob,
        scale * (1 + squash * 0.16f - stretch * 0.04f),
        scale * (1 - squash * 0.14f + stretch * 0.08f), facing, palette);
}
void drawRiceBowl(float cx, float cy, float scale) {
    // 碗的内容是白米饭；与角色共用像素图集，悬浮位置由场景层提供。
    drawSprite(5, cx, cy + 23 * scale, scale, scale, 1, 0);
}
namespace {
// 头顶属性条：速度在下、弹跳在上；长度以角色碰撞盒宽度为基准按属性线性增长。
// 图标使用与条同色的简化剪影，保证 960×640 逻辑分辨率下仍能辨认。
void drawGrowthBar(int x, int y, int length, COLORREF color, bool jump) {
    // 深色底框让蓝色/红色条在任意背景上都清晰。
    setfillcolor(RGB(18, 27, 38));
    solidrectangle(x - 1, y - 1, x + length + 1, y + 6);
    setfillcolor(color);
    solidrectangle(x, y, x + length, y + 5);
    // 顶部高光只提亮 1 px，避免属性条看起来像实心色块。
    setlinecolor(RGB(std::min(255, GetRValue(color) + 55),
        std::min(255, GetGValue(color) + 55), std::min(255, GetBValue(color) + 55)));
    line(x, y, x + length, y);

    // 图标位于条的最前方；移速用闪电，弹跳用向上箭头，1× 状态下也能一眼区分。
    const int ix = x - 18, iy = y - 7;
    setfillcolor(color); setlinecolor(color);
    if (!jump) {
        // 神速：小闪电。折线轮廓比靴子更简洁，也更容易在 14 像素内看清。
        POINT bolt[]{{ix + 8, iy + 1}, {ix + 3, iy + 8}, {ix + 7, iy + 8},
            {ix + 5, iy + 14}, {ix + 12, iy + 6}, {ix + 8, iy + 6}};
        solidpolygon(bolt, 6);
    } else {
        // 跳跳：向上箭头。粗箭杆 + 三角箭头，和“弹跳”语义直接对应。
        POINT head[]{{ix + 8, iy + 1}, {ix + 3, iy + 8}, {ix + 13, iy + 8}};
        solidpolygon(head, 3);
        solidrectangle(ix + 6, iy + 7, ix + 10, iy + 14);
    }
}
void drawGrowthBars(const World& w) {
    const Player& p = w.player;
    const int cx = static_cast<int>(std::round(p.body.x + p.body.w / 2 - w.cameraX()));
    const int speedLength = std::max(24, static_cast<int>(std::round(p.body.w * w.speedStat / 10.0f)));
    const int jumpLength = std::max(24, static_cast<int>(std::round(p.body.w * w.jumpStat / 10.0f)));
    const int speedY = static_cast<int>(p.body.y) - 42;
    const int jumpY = speedY - 11;
    drawGrowthBar(cx - speedLength / 2, speedY, speedLength, RGB(76, 154, 255), false);
    drawGrowthBar(cx - jumpLength / 2, jumpY, jumpLength, RGB(255, 86, 94), true);
}
}

void drawPlayer(const World& w, int palette) {
    // 脚底与原碰撞盒对齐，长发与鲸鱼尾巴不扩大受伤范围。
    const auto& p = w.player;
    const float cx = p.body.x + p.body.w / 2 - w.cameraX();
    if (p.grounded) {
        setfillcolor(RGB(25, 31, 39));
        solidellipse(static_cast<int>(cx - 14), static_cast<int>(p.body.bottom() - 3),
            static_cast<int>(cx + 14), static_cast<int>(p.body.bottom() + 2));
    }
    constexpr float scale = 0.85f;
    drawWhaleGirl(cx, p.body.bottom() - 29 * scale, scale, w.facing, palette,
        p.animTime, p.runPhase, !p.grounded, p.squash, p.stretch, std::abs(p.vx) > 1, p.vy > 0);
    // 属性条跟随头顶，死亡闪烁时随整只角色一起隐藏。
    drawGrowthBars(w);
}
}
