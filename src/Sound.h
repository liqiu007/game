// Windows 播放器：背景乐交给 waveOut 循环，短音效沿用 PlaySound，互不打断。
#pragma once
#include "Feedback.h"
#include "Music.h"
#include <windows.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")

namespace game {
class Sound {
    const std::vector<unsigned char> jump = synthesizeSound(SoundEffect::Jump);
    const std::vector<unsigned char> death = synthesizeSound(SoundEffect::Death);
    const std::vector<unsigned char> grenadeThrow = synthesizeSound(SoundEffect::Throw);
    const std::vector<unsigned char> grenadeBlast = synthesizeSound(SoundEffect::Blast);
    bool effectsEnabled = true;
    bool musicEnabled = false;
    // 系统异步读取采样和缓冲头，播放期间这两个对象不能移动或释放。
    std::vector<std::int16_t> menuTrack, adventure, boss;
    MusicTheme current = MusicTheme::Menu;
    HWAVEOUT device = nullptr;
    WAVEHDR buffer{};

    // 直接返回对应曲目的缓存，切歌时不用复制整段声音。
    std::vector<std::int16_t>& currentTrack() {
        if (current == MusicTheme::Menu) return menuTrack;
        if (current == MusicTheme::Boss) return boss;
        return adventure;
    }

    // 首次播放时准备好三首曲子，进关时复用设备，避免临场合成拖慢游戏。
    bool startMusic() {
        if (menuTrack.empty()) {
            menuTrack = synthesizeMenuMusic();
            adventure = synthesizeAdventureMusic();
            boss = synthesizeBossMusic();
        }
        if (!device) {
            WAVEFORMATEX format{WAVE_FORMAT_PCM, 1, MusicRate, MusicRate * 2, 2, 16, 0};
            if (waveOutOpen(&device, WAVE_MAPPER, &format, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) {
                device = nullptr;
                return false;
            }
        } else {
            // 换曲前先收回旧缓冲，系统不再使用它之后才能改写缓冲头。
            if (waveOutReset(device) != MMSYSERR_NOERROR ||
                waveOutUnprepareHeader(device, &buffer, sizeof(buffer)) != MMSYSERR_NOERROR) {
                closeMusic();
                return false;
            }
        }
        auto& track = currentTrack();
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

    // 换曲从第一拍开始。同一首曲子只在开关或窗口焦点变化时暂停、续播。
    bool setMusic(bool enabled, MusicTheme theme) {
        if (enabled && theme != current) {
            current = theme;
            musicEnabled = true;
            return startMusic();
        }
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
    // 异步播放期间保持采样有效，沿用统一的“游戏音效”开关。
    void play(SoundEffect effect) const {
        if (!effectsEnabled) return;
        const auto* wav = &jump;
        if (effect == SoundEffect::Death) wav = &death;
        if (effect == SoundEffect::Throw) wav = &grenadeThrow;
        if (effect == SoundEffect::Blast) wav = &grenadeBlast;
        PlaySoundW(reinterpret_cast<LPCWSTR>(wav->data()), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
    }
};
}
