// 《云端启程》：两段冒险主题、转入小调的桥段、最后回到主旋律，循环播放。
#include "Music.h"
#include <algorithm>
#include <cmath>
#include <iterator>

namespace game {
namespace {
// 126 BPM，每拍分四格，每小节 16 格。格长刚好是整数个采样，循环不会错拍。
constexpr int Step = MusicRate * 60 / 126 / 4;
constexpr int Bar = Step * 16;
struct Measure {
    int bass;       // 和弦根音，MIDI 音高编号，60 是中央 C
    bool minor;     // 小三和弦
    int melody[8];  // 每个数字占半拍，0 休止，-1 延长前一个音
};

constexpr Measure score[]{
    // A：D 大调上行号角，留出短暂的休止让琶音回应。
    {38, false, {62, 66, 69, -1, 71, 69, 66, 64}},
    {33, false, {61, 64, 69, -1,  0, 64, 66, 69}},
    {35, true,  {71, -1, 74, 73, 71, 69, 66, -1}},
    {31, false, {67, 66, 64, -1, 62, -1,  0, 69}},
    {38, false, {74, -1, 73, 69, 66, 69, 74, -1}},
    {33, false, {76, -1, 73, 69,  0, 71, 73, 76}},
    {31, false, {79, -1, 78, 74, 71, -1, 69, 67}},
    {33, false, {69, -1, -1,  0, 64, 66, 67, 69}},
    // A 变奏：后半段抬高旋律，低音增加切分。
    {38, false, {62, 66, 69, -1, 71, 69, 66, 64}},
    {33, false, {61, 64, 69, 73, 76, -1, 73, 69}},
    {35, true,  {71, -1, 74, 73, 71, 69, 66, 69}},
    {31, false, {67, -1, 71, 74, 79, -1, 78, 76}},
    {38, false, {78, 76, 74, -1, 69, 74, 76, 78}},
    {40, true,  {79, -1, 76, 71, 67, -1,  0, 71}},
    {33, false, {73, 71, 69, 73, 76, -1, 73, 69}},
    {38, false, {74, -1, -1, -1,  0, 69, 73, 74}},
    // B：小调桥段，前四小节减少鼓点，给持续跑跳留出听觉空间。
    {35, true,  {78, -1, -1, 74, 71, -1,  0, 73}},
    {30, true,  {73, -1, 69, -1, 66, -1,  0, 69}},
    {31, false, {71, -1, 74, -1, 79, 78, 76, 74}},
    {38, false, {78, -1, 76, 74, 69, -1, -1,  0}},
    {40, true,  {67, 71, 76, -1, 79, 78, 76, 74}},
    {35, true,  {78, 74, 71, -1, 66, 69, 71, 74}},
    {31, false, {79, -1, 78, 76, 74, 71, 74, 79}},
    {33, false, {76, -1, -1, 73, 69, 71, 73, 76}},
    // 回归：最后一小节以属和弦引回开头。
    {38, false, {74, 78, 81, -1, 78, 76, 74, 69}},
    {33, false, {73, 76, 81, -1,  0, 76, 73, 69}},
    {35, true,  {71, -1, 74, 73, 71, 69, 66, -1}},
    {31, false, {67, 71, 74, -1, 79, -1, 78, 76}},
    {38, false, {78, -1, 74, 69, 66, 69, 74, 78}},
    {31, false, {79, -1, 74, 71, 67, -1, 69, 71}},
    {40, true,  {76, -1, 74, 71, 67, 66, 64, -1}},
    {33, false, {69, -1, 73, 76, 69, -1, 64, 61}}
};

enum class Voice { Lead, Bass, Arpeggio };

// 方波主奏、窄脉冲琶音、阶梯三角波低音。音头和音尾稍作淡化，减少爆音。
void note(std::vector<float>& mix, int start, int length, int pitch, Voice voice, float gain) {
    const double frequency = 440.0 * std::pow(2.0, (pitch - 69) / 12.0);
    const int count = length * Step - Step / 5;
    double phase = 0;
    for (int i = 0; i < count; ++i) {
        phase += frequency / MusicRate;
        if (phase >= 1) phase -= 1;
        float wave = phase < 0.5 ? 1.0f : -1.0f;
        if (voice == Voice::Arpeggio) wave = phase < 0.25 ? 1.0f : -1.0f / 3;
        if (voice == Voice::Bass) {
            int level = static_cast<int>(phase * 32);
            wave = (std::min(level, 31 - level) - 7.5f) / 7.5f;
        }
        float envelope = std::min(1.0f, i / 70.0f) * std::min(1.0f, (count - i) / 410.0f);
        if (voice != Voice::Bass) envelope *= 1.0f - 0.48f * i / count;
        mix[start + i] += wave * gain * envelope;
    }
}

// 短促的降调底鼓配噪声军鼓和踩镲。噪声使用自己的种子，不影响关卡随机数。
void drums(std::vector<float>& mix, int start, int step, bool fill, std::uint32_t& seed) {
    bool kick = step == 0 || step == 8 || step == 11;
    bool snare = step == 4 || step == 12 || (fill && step >= 14);
    if (!kick && !snare && step % 2 != 0) return;
    double phase = 0;
    float lastNoise = 0;
    for (int i = 0; i < Step; ++i) {
        float decay = 1.0f - static_cast<float>(i) / Step;
        float sound = 0;
        if (kick) {
            phase += 6.2831853 * (55 + 115 * decay * decay * decay) / MusicRate;
            sound += static_cast<float>(std::sin(phase)) * 0.15f * decay * decay;
        }
        seed = seed * 1664525u + 1013904223u;
        float noise = static_cast<float>(seed >> 16) / 32767.5f - 1;
        if (snare) sound += noise * 0.105f * decay * decay;
        else if (i < 700) sound += (noise - lastNoise) * 0.035f * (1 - i / 700.0f);
        lastNoise = noise;
        mix[start + i] += sound;
    }
}
}

std::vector<std::int16_t> synthesizeAdventureMusic() {
    std::vector<float> mix(std::size(score) * Bar);
    std::uint32_t seed = 8612;
    for (int bar = 0; bar < static_cast<int>(std::size(score)); ++bar) {
        const Measure& m = score[bar];
        const int start = bar * Bar;
        const bool quiet = bar >= 16 && bar < 20;
        // 延音合并为一个音符，避免每半拍都重新起音。
        for (int i = 0; i < 8; ++i) {
            if (m.melody[i] <= 0) continue;
            int beats = 1;
            while (i + beats < 8 && m.melody[i + beats] == -1) ++beats;
            note(mix, start + i * Step * 2, beats * 2, m.melody[i], Voice::Lead, quiet ? 0.077f : 0.095f);
        }
        // 三和弦在弱拍上下展开，低音在根音、五度与八度之间跳动。
        const int chord[]{0, m.minor ? 3 : 4, 7, 12, 7, m.minor ? 3 : 4, 7, 12};
        for (int step = 0; step < 16; ++step) {
            const int at = start + step * Step;
            if (step % 2 == 1 || (bar >= 8 && !quiet && step % 4 == 2))
                note(mix, at, 1, m.bass + 24 + chord[(step / 2 + step % 2) % 8], Voice::Arpeggio, 0.052f);
            if (step % 4 == 0 || (!quiet && (step == 6 || step == 14))) {
                int pitch = m.bass + (step % 4 == 2 ? 12 : step == 8 ? 7 : 0);
                note(mix, at, quiet ? 4 : 2, pitch, Voice::Bass, 0.14f);
            }
            if (!quiet || step % 8 == 0) drums(mix, at, step, bar % 8 == 7, seed);
        }
    }
    // 保留 8 位台阶音色，平滑高频后交给 16 位播放设备，给跳跃等音效留出余量。
    std::vector<std::int16_t> pcm(mix.size());
    float smooth = 0;
    for (std::size_t i = 0; i < mix.size(); ++i) {
        float sample = std::round(mix[i] * 127) / 127;
        smooth += 0.55f * (sample - smooth);
        // 循环起点做约 1 毫秒淡入，避免首个鼓点从非零振幅开始。
        if (i < 24) smooth *= static_cast<float>(i) / 24;
        pcm[i] = static_cast<std::int16_t>(std::clamp(smooth, -1.0f, 1.0f) * 24576);
    }
    return pcm;
}
}
