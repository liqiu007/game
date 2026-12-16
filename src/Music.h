// 原创芯片音乐的乐谱与合成入口。只生成单声道采样，不依赖声卡或外部文件。
#pragma once
#include <cstdint>
#include <vector>

namespace game {
constexpr int MusicRate = 22050;
enum class MusicTheme { Adventure, Boss };
class World;
// 依据当前场景和上一首曲子决定是否换曲，切出窗口时由播放器单独处理暂停。
MusicTheme sceneMusic(const World& world, bool inGame, MusicTheme previous);
std::vector<std::int16_t> synthesizeAdventureMusic();
std::vector<std::int16_t> synthesizeBossMusic();
}
