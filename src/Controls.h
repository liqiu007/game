// 按键映射：WASD 控制横版角色，跳跃只响应按下瞬间，J 可持续射击。
#pragma once
#include "World.h"
namespace game {
// 无尽道具栏的移速、弹跳按钮。绘制和鼠标命中共用同一组逻辑坐标。
inline constexpr Rect GrowthButtons[]{{530, 567, 94, 24}, {628, 567, 94, 24}};
inline int growthButtonAt(int x, int y) {
    for (int i = 0; i < 2; ++i) {
        const Rect& button = GrowthButtons[i];
        if (x >= button.x && x < button.right() && y >= button.y && y < button.bottom()) return i;
    }
    return -1;
}

// 药水按下瞬间触发，持续按住不会在药效结束后自动续喝。
inline bool potionPressed(const bool* current, const bool* previous) {
    return current['4'] && !previous['4'];
}
inline Input mapControls(const bool* current, const bool* previous) {
    // 水平方向与快速下落使用持续状态；松开 W 再按才能触发二段跳。
    return {current['A'], current['D'], current['W'] && !previous['W'], current['J'], current['S'], current['W']};
}
}
