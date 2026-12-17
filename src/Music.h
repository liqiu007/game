// 原创芯片音乐的乐谱与合成入口。只生成单声道采样，不依赖声卡或外部文件。
#pragma once
#include <cstdint>
#include <vector>

namespace game {
constexpr int MusicRate = 22050;
enum class MusicTheme { Menu, Adventure, Boss };
class World;
// 按页面和关卡类型选曲，同曲续播和失焦暂停由播放器处理。
MusicTheme sceneMusic(const World& world, bool inGame);
std::vector<std::int16_t> synthesizeMenuMusic();
std::vector<std::int16_t> synthesizeAdventureMusic();
std::vector<std::int16_t> synthesizeBossMusic();
}
