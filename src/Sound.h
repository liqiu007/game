// Windows 播放器：背景乐交给 waveOut 循环，短音效沿用 PlaySound，互不打断。
#pragma once
#include "Feedback.h"
#include "Music.h"
#include <windows.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")

namespace game {
class Sound {
    const std::vector<unsigned char> jump = synthesizeSound(false);
    const std::vector<unsigned char> death = synthesizeSound(true);
    bool effectsEnabled = true;
    bool musicEnabled = false;
    // 系统异步读取采样和缓冲头，播放期间这两个对象不能移动或释放。
    std::vector<std::int16_t> track;
    HWAVEOUT device = nullptr;
    WAVEHDR buffer{};

    // 首次开启时合成整首曲子，由声卡循环同一个缓冲区，不依赖游戏帧率。
    bool startMusic() {
        if (track.empty()) track = synthesizeAdventureMusic();
        WAVEFORMATEX format{WAVE_FORMAT_PCM, 1, MusicRate, MusicRate * 2, 2, 16, 0};
        if (waveOutOpen(&device, WAVE_MAPPER, &format, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) {
            device = nullptr;
            return false;
        }
        buffer = {};
        buffer.lpData = reinterpret_cast<LPSTR>(track.data());
        buffer.dwBufferLength = static_cast<DWORD>(track.size() * sizeof(track[0]));
        buffer.dwFlags = WHDR_BEGINLOOP | WHDR_ENDLOOP;
        buffer.dwLoops = 0xffffffffu;
        if (waveOutPrepareHeader(device, &buffer, sizeof(buffer)) != MMSYSERR_NOERROR ||
            waveOutWrite(device, &buffer, sizeof(buffer)) != MMSYSERR_NOERROR) {
            closeMusic();
            return false;
        }
        return true;
    }

    // 先停止循环并收回缓冲，再释放设备。没有声卡时游戏照常运行。
    void closeMusic() {
        if (!device) return;
        waveOutReset(device);
        if (buffer.dwFlags & WHDR_PREPARED) waveOutUnprepareHeader(device, &buffer, sizeof(buffer));
        waveOutClose(device);
        device = nullptr;
    }
public:
    Sound() = default;
    Sound(const Sound&) = delete;
    Sound& operator=(const Sound&) = delete;
    ~Sound() {
        closeMusic();
        PlaySoundW(nullptr, nullptr, 0);
    }

    // 仅在开关或焦点变化时调用系统接口。重新开启后从刚才的位置继续。
    bool setMusic(bool enabled) {
        if (enabled == musicEnabled) return !enabled || device != nullptr;
        musicEnabled = enabled;
        if (!device) return !enabled || startMusic();
        MMRESULT result = enabled ? waveOutRestart(device) : waveOutPause(device);
        if (result == MMSYSERR_NOERROR) return true;
        closeMusic();
        return !enabled || startMusic();
    }

    // 关闭音效时立即停止正在播放的短音，背景音乐不受影响。
    void setEffects(bool enabled) {
        if (effectsEnabled && !enabled) PlaySoundW(nullptr, nullptr, 0);
        effectsEnabled = enabled;
    }
    void play(bool died) const {
        if (!effectsEnabled) return;
        const auto& wav = died ? death : jump;
        PlaySoundW(reinterpret_cast<LPCWSTR>(wav.data()), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
    }
};
}
