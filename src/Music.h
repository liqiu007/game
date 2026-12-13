// 原创芯片音乐的乐谱与合成入口。只生成单声道采样，不依赖声卡或外部文件。
#pragma once
#include <cstdint>
#include <vector>

namespace game {
constexpr int MusicRate = 22050;
std::vector<std::int16_t> synthesizeAdventureMusic();
}
