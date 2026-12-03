#pragma once

#include <windows.h>
#include <mmsystem.h>
#include <filesystem>

#pragma comment(lib, "winmm.lib")

// One short, premixed Foley track follows the visible entrance clock, including focus pauses.
class TitleEntranceAudio {
public:
    TitleEntranceAudio() {
        wchar_t module[32768]{};
        if (!GetModuleFileNameW(nullptr, module, 32768)) return;
        const auto file = std::filesystem::path(module).parent_path() / L"assets" / L"title-entrance.wav";
        MCI_OPEN_PARMSW open{};
        open.lpstrDeviceType = L"waveaudio";
        open.lpstrElementName = file.c_str();
        if (mciSendCommandW(0, MCI_OPEN, MCI_OPEN_TYPE | MCI_OPEN_ELEMENT,
                            reinterpret_cast<DWORD_PTR>(&open)) == 0)
            device_ = open.wDeviceID;
    }

    TitleEntranceAudio(const TitleEntranceAudio&) = delete;
    TitleEntranceAudio& operator=(const TitleEntranceAudio&) = delete;
    ~TitleEntranceAudio() {
        if (device_) mciSendCommandW(device_, MCI_CLOSE, MCI_WAIT, 0);
    }

    void pause() {
        if (playing_) mciSendCommandW(device_, MCI_PAUSE, MCI_WAIT, 0);
        playing_ = false;
    }

    void follow(double seconds) {
        if (!device_) return;
        const DWORD target = static_cast<DWORD>(seconds * 1000.0);
        if (playing_) {
            if (target < nextCheck_) return;
            nextCheck_ = target + 200;
            MCI_STATUS_PARMS state{};
            state.dwItem = MCI_STATUS_POSITION;
            if (mciSendCommandW(device_, MCI_STATUS, MCI_STATUS_ITEM, reinterpret_cast<DWORD_PTR>(&state))) return;
            const DWORD position = static_cast<DWORD>(state.dwReturn);
            if (position <= target + 100 && target <= position + 100) return;
        }
        MCI_PLAY_PARMS play{};
        play.dwFrom = target;
        playing_ = mciSendCommandW(device_, MCI_PLAY, MCI_FROM, reinterpret_cast<DWORD_PTR>(&play)) == 0;
        nextCheck_ = target + 200;
    }

private:
    MCIDEVICEID device_ = 0;
    DWORD nextCheck_ = 0;
    bool playing_ = false;
};
