// 菜单、冒险和首领关共用芯片音色与混音，各自使用独立的速度和乐谱。
#include "Music.h"
#include "World.h"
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

// 《逆风决战》：150 BPM，D 小调。主奏从《云端启程》的上行三音变奏而来。
// 开头直接给出战斗动机，短时间击败首领也能听到完整的第一句。
constexpr int BossStep = MusicRate * 60 / 150 / 4;
constexpr Measure bossScore[]{
    // A：短促的号角与半音下行，A 大三和弦的升 C 把旋律引回 D。
    {38, true,  {62, 65, 69, 62, 74, -1, 73, 69}},
    {38, true,  {74, 69, 65, 64, 62,  0, 62, 64}},
    {34, false, {65, 70, 74, 65, 77, -1, 76, 74}},
    {33, false, {73, -1, 69, 64, 61, 64, 69, 73}},
    {38, true,  {74, 69, 77, 74, 81, -1, 79, 77}},
    {36, false, {76, 72, 79, -1, 76, 72, 67, 64}},
    {34, false, {65, -1, 70, 74, 77, 76, 74, 70}},
    {33, false, {69,  0, 69, 70, 69, 67, 65, 64}},
    // B：把长音交给高声部，低音持续追赶，末尾用滚奏收束。
    {31, true,  {67, -1, 70, 74, 79, -1, 77, 74}},
    {38, true,  {77, -1, 76, 74, 69, 65, 69, 74}},
    {39, false, {75, -1, 79, 82, 79, -1, 75, 70}},
    {33, false, {73, -1, -1, 69, 64, 67, 69, 73}},
    {34, false, {74, 77, 82, -1, 81, 77, 74, 70}},
    {36, false, {72, 76, 79, -1, 77, 76, 72, 67}},
    {38, true,  {69, 74, 77, 76, 74, 69, 65, 62}},
    {33, false, {61, -1, 64, 67, 69, -1,  0,  0}},
    // 间奏：前四小节鼓点减半，后四小节逐层加回琶音与军鼓。
    {34, false, {58, -1, -1, 62, 65, -1,  0, 69}},
    {36, false, {67, -1, -1, 64, 60, -1,  0, 64}},
    {38, true,  {65, -1, 69, -1, 74, -1, -1, 72}},
    {38, true,  {69, -1, -1, -1,  0, 65, 64, 62}},
    {31, true,  {67, 70, 74, -1, 70, 74, 79, -1}},
    {34, false, {70, 74, 77, -1, 74, 77, 82, -1}},
    {39, false, {79, 75, 70, 67, 63, 67, 70, 75}},
    {33, false, {76, 73, 69, 64, 69, 73, 76, 81}},
    // 再现：八度抬高，最后两拍留出休止，让循环首拍重新落在低音 D。
    {38, true,  {74, 77, 81, 74, 86, -1, 85, 81}},
    {38, true,  {86, 81, 77, 76, 74,  0, 74, 76}},
    {34, false, {77, 74, 70, 65, 70, 74, 77, 82}},
    {33, false, {81, 76, 73, 69, 64, 69, 73, 76}},
    {31, true,  {79, -1, 77, 74, 70, 74, 77, 79}},
    {38, true,  {81, -1, 77, 74, 69, -1, 65, 69}},
    {39, false, {70, 67, 63, 67, 75, 74, 70, 67}},
    {33, false, {69, 73, 76, 81, 69,  0, 64, 61}}
};

// 《星屿来信》用 G 大调和较慢的 105 BPM，让菜单提示音能从旋律的空拍中透出来。
constexpr int MenuStep = MusicRate * 60 / 105 / 4;
constexpr Measure menuScore[]{
    // 开头用四个下行音提问，下一句从低处轻轻回升。
    {43, false, {74, -1, 71, 69, 67, -1,  0,  0}},
    {38, false, { 0, 66, 69, -1, 74, -1,  0, 69}},
    {40, true,  {71, -1, 67, 69, 71, -1, 74, -1}},
    {35, true,  {66, -1, -1,  0,  0, 66, 67, 69}},
    {36, false, {72, -1, 71, 67, 64, -1,  0, 67}},
    {43, false, {71, -1, 69, 67, 62, -1,  0,  0}},
    {33, true,  { 0, 64, 67, 69, 72, -1, 71, 69}},
    {38, false, {69, -1, -1,  0, 66, -1,  0, 69}},
    // 第二遍把句尾托高，加上短促的弱拍回应。
    {43, false, {74, -1, 71, 69, 67, -1, 71, 74}},
    {38, false, {78, -1, 76, 74, 69, -1,  0, 74}},
    {40, true,  {76, -1, 74, 71, 67, -1, 69, 71}},
    {35, true,  {74, -1, -1,  0,  0, 71, 69, 66}},
    {36, false, {67, -1, 72, 76, 79, -1, 76, 72}},
    {38, false, {78, -1, 74, 69, 66, -1,  0, 69}},
    {43, false, {71, 69, 67, -1, 74, -1, 71, -1}},
    {43, false, {67, -1, -1, -1,  0,  0, 66, 67}},
    // 转入关系小调，拉长铃音，暂时收起高音伴奏。
    {40, true,  {71, -1, -1,  0, 67, -1, 64, -1}},
    {35, true,  {66, -1, -1,  0, 62, -1,  0, 66}},
    {36, false, {67, -1, 71, -1, 72, -1, 71, 67}},
    {43, false, {62, -1, -1, -1,  0, 62, 64, 67}},
    {33, true,  {69, -1, 72, 71, 69, -1,  0, 64}},
    {40, true,  {67, -1, 71, 74, 76, -1,  0, 71}},
    {36, false, {72, -1, 76, 79, 76, -1, 72, 71}},
    {38, false, {69, -1, -1,  0, 74, -1, 76, 78}},
    // 高音回应主旋律，末尾的 D 和弦接回第一小节。
    {43, false, {79, -1, 74, 71, 67, -1,  0, 71}},
    {38, false, {78, -1, 74, 69, 66, -1,  0, 69}},
    {40, true,  {76, -1, 74, 71, 67, -1, 71, 74}},
    {35, true,  {71, -1, -1,  0,  0, 66, 67, 69}},
    {36, false, {72, -1, 71, 67, 64, -1, 67, 72}},
    {43, false, {71, -1, 74, -1, 79, -1, 74, 71}},
    {33, true,  {69, -1, 67, 64, 69, -1, 72, 71}},
    {38, false, {69, -1, -1,  0, 66, 69,  0,  0}}
};

enum class Voice { Lead, Bass, Arpeggio, Pulse, Bell };

// 方波主奏、窄脉冲琶音、阶梯三角波低音。音头和音尾稍作淡化，减少爆音。
void note(std::vector<float>& mix, int start, int length, int pitch, Voice voice, float gain, int stepSize = Step) {
    const double frequency = 440.0 * std::pow(2.0, (pitch - 69) / 12.0);
    const int count = length * stepSize - stepSize / 5;
    double phase = 0;
    for (int i = 0; i < count; ++i) {
        phase += frequency / MusicRate;
        if (phase >= 1) phase -= 1;
        float wave = phase < 0.5 ? 1.0f : -1.0f;
        // 战斗主奏用 3/8 占空比的脉冲波，正负电平保持平均值为零。
        if (voice == Voice::Pulse) wave = phase < 0.375 ? 1.0f : -0.6f;
        if (voice == Voice::Arpeggio) wave = phase < 0.25 ? 1.0f : -1.0f / 3;
        if (voice == Voice::Bass || voice == Voice::Bell) {
            int level = static_cast<int>(phase * 32);
            wave = (std::min(level, 31 - level) - 7.5f) / 7.5f;
            // 铃音在三角波上叠一个很快消退的高八度方波。
            if (voice == Voice::Bell) {
                const float tail = 1.0f - static_cast<float>(i) / count;
                const float octave = (level % 16 < 8) ? 1.0f : -1.0f;
                wave = (wave * 0.76f + octave * 0.24f * tail) * (0.35f + 0.65f * tail);
            }
        }
        float envelope = std::min(1.0f, i / 70.0f) * std::min(1.0f, (count - i) / 410.0f);
        if (voice != Voice::Bass) envelope *= 1.0f - 0.48f * i / count;
        mix[start + i] += wave * gain * envelope;
    }
}

// 菜单和冒险曲每半拍读一次谱，连续的延音合并为一个音符。
void playMelody(std::vector<float>& mix, int start, const Measure& m, Voice voice, float gain, int stepSize) {
    for (int i = 0; i < 8; ++i) {
        if (m.melody[i] <= 0) continue;
        int end = i + 1;
        while (end < 8 && m.melody[end] == -1) ++end;
        note(mix, start + i * 2 * stepSize, (end - i) * 2, m.melody[i], voice, gain, stepSize);
    }
}

// 短促的降调底鼓配噪声军鼓和踩镲。噪声使用自己的种子，不影响关卡随机数。
void drumHit(std::vector<float>& mix, int start, int stepSize, bool kick, bool snare, std::uint32_t& seed) {
    double phase = 0;
    float lastNoise = 0;
    for (int i = 0; i < stepSize; ++i) {
        float decay = 1.0f - static_cast<float>(i) / stepSize;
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

// 三首曲子采用相同的量化与淡入，循环首尾都落在零电平。
std::vector<std::int16_t> finishMusic(const std::vector<float>& mix) {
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

MusicTheme sceneMusic(const World& world, bool inGame) {
    // 菜单优先，避免离开关卡后残留的首领信息影响选曲。
    if (!inGame) return MusicTheme::Menu;
    // 从进关到离开都沿用关卡曲目，复活、击败首领或结算时不切歌。
    if (!world.endless && world.level.boss) return MusicTheme::Boss;
    return MusicTheme::Adventure;
}

std::vector<std::int16_t> synthesizeMenuMusic() {
    constexpr int barSize = MenuStep * 16;
    std::vector<float> mix(std::size(menuScore) * barSize);
    for (int bar = 0; bar < static_cast<int>(std::size(menuScore)); ++bar) {
        const Measure& m = menuScore[bar];
        const int start = bar * barSize;
        playMelody(mix, start, m, Voice::Bell, 0.19f, MenuStep);

        // 低音在第一、三拍交替奏出根音和五度，其余拍子留给轻柔的分解和弦。
        note(mix, start, 6, m.bass, Voice::Bass, 0.11f, MenuStep);
        note(mix, start + 8 * MenuStep, 5, m.bass + 7, Voice::Bass, 0.085f, MenuStep);
        const int third = m.minor ? 3 : 4;
        const int chord[]{7, 12, third + 12, 12};
        for (int i = 0; i < 4; ++i) {
            const int at = start + (2 + 4 * i) * MenuStep;
            note(mix, at, 2, m.bass + 12 + chord[i], Voice::Arpeggio, 0.042f, MenuStep);
        }
        // 第二段和尾段各加一对短铃声，避开主旋律的起音。
        if ((bar >= 8 && bar < 16) || bar >= 24) {
            note(mix, start + 5 * MenuStep, 1, m.bass + 31, Voice::Bell, 0.064f, MenuStep);
            note(mix, start + 13 * MenuStep, 1, m.bass + 24 + third, Voice::Bell, 0.064f, MenuStep);
        }
    }
    return finishMusic(mix);
}

std::vector<std::int16_t> synthesizeAdventureMusic() {
    std::vector<float> mix(std::size(score) * Bar);
    std::uint32_t seed = 8612;
    for (int bar = 0; bar < static_cast<int>(std::size(score)); ++bar) {
        const Measure& m = score[bar];
        const int start = bar * Bar;
        const bool quiet = bar >= 16 && bar < 20;
        playMelody(mix, start, m, Voice::Lead, quiet ? 0.077f : 0.095f, Step);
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
            bool kick = step == 0 || step == 8 || step == 11;
            bool snare = step == 4 || step == 12 || (bar % 8 == 7 && step >= 14);
            if ((!quiet || step % 8 == 0) && (kick || snare || step % 2 == 0))
                drumHit(mix, at, Step, kick, snare, seed);
        }
    }
    return finishMusic(mix);
}

std::vector<std::int16_t> synthesizeBossMusic() {
    constexpr int barSize = BossStep * 16;
    std::vector<float> mix(std::size(bossScore) * barSize);
    std::uint32_t seed = 150;
    for (int bar = 0; bar < static_cast<int>(std::size(bossScore)); ++bar) {
        const Measure& m = bossScore[bar];
        const int start = bar * barSize;
        const bool bridge = bar >= 16 && bar < 20;
        const bool fill = bar % 8 == 7;

        // 首尾主题把第二个音推迟一格，让主奏咬住低音的切分节奏。
        int onset[]{0, 2, 4, 6, 8, 10, 12, 14, 16};
        if (bar < 8 || bar >= 24) onset[1] = 3;
        for (int i = 0; i < 8; ++i) {
            if (m.melody[i] <= 0) continue;
            int end = i + 1;
            while (end < 8 && m.melody[end] == -1) ++end;
            int length = onset[end] - onset[i];
            int at = start + onset[i] * BossStep;
            note(mix, at, length, m.melody[i], Voice::Pulse, bridge ? 0.095f : 0.125f, BossStep);
            // 长音下方补低八度，在高音再现段加厚主奏。
            if (length >= 4 || bar >= 24)
                note(mix, at, length, m.melody[i] - 12, Voice::Lead, 0.034f, BossStep);
        }

        // 三角波低音按 3+3+2 分组，琶音在空隙中回答。间奏减少一半鼓点。
        const int third = m.minor ? 3 : 4;
        const int chord[]{0, 7, third, 12, 7, third, 12, 7};
        for (int step = 0; step < 16; ++step) {
            const int at = start + step * BossStep;
            const int beat = step % 8;
            if (beat == 0 || (!bridge && (beat == 3 || beat == 6))) {
                int pitch = m.bass + (beat == 3 ? 12 : beat == 6 ? 7 : 0);
                note(mix, at, bridge ? 7 : 2, pitch, Voice::Bass, 0.17f, BossStep);
            }
            if (step % 2 == 1 || (!bridge && bar >= 20 && step % 4 == 2)) {
                int offset = chord[(step / 2 + (step % 2 == 0 ? 3 : 0)) % 8];
                note(mix, at, 1, m.bass + 24 + offset, Voice::Arpeggio, 0.059f, BossStep);
            }
            if (bridge && step % 4 != 0) continue;
            bool kick = beat == 0 || (!bridge && (beat == 3 || step == 6));
            bool snare = bridge ? step == 8 : (beat == 4 || (fill && step >= 13));
            drumHit(mix, at, BossStep, kick, snare, seed);
        }
    }
    return finishMusic(mix);
}
}
