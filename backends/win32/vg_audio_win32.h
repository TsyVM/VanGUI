// =============================================================================
// VanGUI 2.0 — Win32 audio output (waveOut)
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// Plays the VanGUI software mixer through the default Windows audio device.
// A dedicated thread refills a small ring of 16-bit PCM buffers through an
// VgAudioMixer handle, so it needs no current context and never touches
// UI-thread state. Available on every Windows version (winmm), no COM.
//
//   vg::VgAudioDeviceWin32 audio;
//   audio.open(vg::audio_mixer());      // after create_context()
//   ...
//   audio.close();                      // or let the destructor do it
//
// Header-only; links winmm (automatic with MSVC, or link winmm yourself).
// =============================================================================
#pragma once

#include "vangui/vangui.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <thread>
#include <vector>

#if defined(_MSC_VER)
#pragma comment(lib, "winmm.lib")
#endif

namespace vg {

class VgAudioDeviceWin32 {
public:
    static constexpr u32 k_buffer_count = 4;

    VgAudioDeviceWin32() = default;
    VgAudioDeviceWin32(const VgAudioDeviceWin32&) = delete;
    VgAudioDeviceWin32& operator=(const VgAudioDeviceWin32&) = delete;
    ~VgAudioDeviceWin32() { close(); }

    /// Opens the default output and starts pulling `mixer`. buffer_frames is
    /// the size of each of the k_buffer_count buffers (latency trade-off).
    bool open(VgAudioMixer mixer, u32 sample_rate = 48000, u32 channels = 2, u32 buffer_frames = 1024) {
        close();
        if (!mixer || channels == 0 || channels > 2 || sample_rate < 8000 || sample_rate > 192000) return false;
        buffer_frames = std::clamp<u32>(buffer_frames, 64u, 16384u);
        mixer_ = std::move(mixer);
        sample_rate_ = sample_rate;
        channels_ = channels;
        frames_ = buffer_frames;

        event_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!event_) { close(); return false; }

        WAVEFORMATEX fmt{};
        fmt.wFormatTag = WAVE_FORMAT_PCM;
        fmt.nChannels = static_cast<WORD>(channels);
        fmt.nSamplesPerSec = sample_rate;
        fmt.wBitsPerSample = 16;
        fmt.nBlockAlign = static_cast<WORD>(channels * 2u);
        fmt.nAvgBytesPerSec = sample_rate * fmt.nBlockAlign;
        fmt.cbSize = 0;
        if (waveOutOpen(&device_, WAVE_MAPPER, &fmt, reinterpret_cast<DWORD_PTR>(event_), 0, CALLBACK_EVENT) !=
            MMSYSERR_NOERROR) {
            device_ = nullptr;
            close();
            return false;
        }

        const usize samples = static_cast<usize>(frames_) * channels_;
        mix_.assign(samples, 0.0f);
        for (u32 i = 0; i < k_buffer_count; ++i) {
            pcm_[i].assign(samples, 0);
            WAVEHDR& h = headers_[i];
            h = WAVEHDR{};
            h.lpData = reinterpret_cast<LPSTR>(pcm_[i].data());
            h.dwBufferLength = static_cast<DWORD>(samples * sizeof(i16));
            if (waveOutPrepareHeader(device_, &h, static_cast<UINT>(sizeof(WAVEHDR))) != MMSYSERR_NOERROR) { close(); return false; }
            h.dwFlags |= WHDR_DONE;   // "free": the thread fills it first
        }

        running_.store(true);
        thread_ = std::thread([this] { run(); });
        return true;
    }

    void close() {
        if (thread_.joinable()) {
            running_.store(false);
            if (event_) SetEvent(event_);
            thread_.join();
        }
        if (device_) {
            waveOutReset(device_);                       // returns every queued buffer
            for (WAVEHDR& h : headers_)
                if (h.dwFlags & WHDR_PREPARED) waveOutUnprepareHeader(device_, &h, static_cast<UINT>(sizeof(WAVEHDR)));
            waveOutClose(device_);
            device_ = nullptr;
        }
        if (event_) { CloseHandle(event_); event_ = nullptr; }
        for (WAVEHDR& h : headers_) h = WAVEHDR{};
        mixer_.reset();
    }

    VG_NODISCARD bool is_open() const noexcept { return device_ != nullptr; }
    VG_NODISCARD u32 sample_rate() const noexcept { return sample_rate_; }
    VG_NODISCARD u64 underruns() const noexcept { return underruns_.load(); }

private:
    void run() {
        while (running_.load()) {
            bool queued_any = false;
            u32 free_buffers = 0;
            for (u32 i = 0; i < k_buffer_count && running_.load(); ++i) {
                WAVEHDR& h = headers_[i];
                if ((h.dwFlags & WHDR_DONE) == 0) continue;   // still playing
                ++free_buffers;
                audio_mix(mixer_, mix_.data(), frames_, channels_, sample_rate_);
                i16* out = pcm_[i].data();
                for (usize s = 0; s < mix_.size(); ++s)
                    out[s] = static_cast<i16>(std::lround(std::clamp(mix_[s], -1.0f, 1.0f) * 32767.0f));
                h.dwFlags &= ~static_cast<DWORD>(WHDR_DONE);
                if (waveOutWrite(device_, &h, static_cast<UINT>(sizeof(WAVEHDR))) != MMSYSERR_NOERROR) {
                    h.dwFlags |= WHDR_DONE;
                    running_.store(false);               // device lost: stop quietly
                    break;
                }
                queued_any = true;
            }
            if (free_buffers == k_buffer_count && queued_any) underruns_.fetch_add(1);
            WaitForSingleObject(event_, 100);
        }
    }

    VgAudioMixer mixer_;
    HWAVEOUT device_ = nullptr;
    HANDLE event_ = nullptr;
    WAVEHDR headers_[k_buffer_count]{};
    std::vector<i16> pcm_[k_buffer_count];
    std::vector<f32> mix_;
    std::thread thread_;
    std::atomic<bool> running_{false};
    std::atomic<u64> underruns_{0};
    u32 sample_rate_ = 48000, channels_ = 2, frames_ = 1024;
};

} // namespace vg
