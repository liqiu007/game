// 冒险扩展：参考 JubilWanna 的跳跃容错、移动平台、弹簧、落刺和星羽设计。
// 上游来源与 MIT 许可见 THIRD_PARTY_NOTICES.md，规则层保持不依赖 EasyX。
#pragma once
#include "World.h"
namespace game {
// 加载时建立支线；重生只复位机关，不清除已经收集的星羽。
void buildAdventureRoute(Level& level);
void resetAdventure(World& world);
// 先移动平台并带动乘客，再应用输入；物理后处理单向落地、弹簧和危险。
void advanceAdventure(World& world, float dt);
// jumpScale 默认 1.0；养成系统用基础 10 点属性换算出的倍率放大普通起跳。
void updateJumpFeel(Player& player, const Input& input, float dt, float jumpScale = 1.0f);
void landOnSky(World& world, float previousBottom);
bool finishAdventure(World& world, float dt);
bool skyActive(const SkyPlatform& platform, float elapsed);
}
