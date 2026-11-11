// =============================================================================
// VanGUI 2.0 — Audio
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// Dependency-free WAV I/O and a small software mixer. The library owns no
// audio device; a backend calls audio_mix() from its audio callback. Clips use
// shared sample storage, so copies are cheap and voices stay valid.
//
//   VgAudioClip clip;
//   audio_load_wav_file("hit.wav", &clip);
//   audio_play(clip, 0.8f, -0.2f);
//   audio_mix(buffer, frames, 2, 48000);
//
// Threading: play/stop/info run on the UI thread; the device callback mixes
// through an VgAudioMixer handle (audio_mixer()), which is reference-counted and
// locked, so the two sides never race and the mixer never dangles.
// =============================================================================
#pragma once

#include "vangui/core/vg_types.h"

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace vg {

/// Interleaved float32 PCM in [-1, 1]. Copies share the sample buffer.
struct VgAudioClip {
    std::shared_ptr<const std::vector<f32>> pcm;
    u32 sample_rate = 44100;
    u32 channels    = 1;
    u64 frames      = 0;

    /// Also checks that the buffer really holds frames * channels samples, so
    /// a hand-built clip with a wrong frame count can never be read past its end.
    VG_NODISCARD bool valid() const noexcept {
        return pcm && frames > 0 && channels > 0 && channels <= 64 && sample_rate > 0 &&
               frames <= pcm->size() / channels;
    }
    VG_NODISCARD f64 duration() const noexcept {
        return sample_rate ? static_cast<f64>(frames) / static_cast<f64>(sample_rate) : 0.0;
    }
};

/// Builds a clip from interleaved samples (non-finite samples become 0).
VG_API VG_NODISCARD VgAudioClip audio_make_clip(std::vector<f32> interleaved, u32 channels,
                                                u32 sample_rate);

struct VgAudioInfo {
    u32 active_voices = 0;
    u64 mixed_frames  = 0;
    f32 master_gain   = 1.0f;
    f32 peak          = 0.0f;
    bool muted        = false;
};

/// The mixer of the current context. An audio thread keeps this handle and
/// mixes through it, so it needs no current context and stays valid even if
/// the context is destroyed before the audio device is stopped.
struct VgAudioState;
using VgAudioMixer = std::shared_ptr<VgAudioState>;

/// Limits applied by the loaders (anything larger is rejected, not truncated).
inline constexpr u64 k_audio_max_file_bytes = 512ull << 20;
inline constexpr u64 k_audio_max_samples    = 256ull << 20;   // 1 GiB of float32

/// Loads RIFF/WAVE PCM (8/16/24/32-bit) or IEEE float32/float64, including
/// WAVE_FORMAT_EXTENSIBLE. Returns false and fills `error` (when non-null) for
/// unsupported/compressed/malformed input.
VG_API bool audio_load_wav(std::string_view bytes, VgAudioClip* out,
                           std::string* error = nullptr);
VG_API bool audio_load_wav_file(const char* path, VgAudioClip* out,
                                std::string* error = nullptr);
/// Encodes 16-bit PCM WAV, useful for saving clips and for tests. Returns an
/// empty vector for clips a WAV header cannot describe (> 4 GiB of data).
VG_API VG_NODISCARD std::vector<u8> audio_encode_wav(const VgAudioClip& clip);

/// Starts a voice; returns its id (0 on an invalid clip). Gain is clamped to
/// [0, 4], pan to [-1, 1]; NaN becomes the default.
VG_API u64 audio_play(const VgAudioClip& clip, f32 gain = 1.0f, f32 pan = 0.0f,
                      bool loop = false);
VG_API void audio_stop(u64 voice);
VG_API void audio_stop_all();
VG_API VG_NODISCARD bool audio_is_playing(u64 voice);
VG_API void audio_pause(u64 voice, bool paused);
VG_API void audio_set_voice_gain(u64 voice, f32 gain);
VG_API void audio_set_voice_pan(u64 voice, f32 pan);
/// Playback position of a voice in seconds (0 when the voice is gone).
VG_API VG_NODISCARD f64 audio_voice_position(u64 voice);
VG_API void audio_seek(u64 voice, f64 seconds);

VG_API void audio_set_master_gain(f32 gain);
VG_API VG_NODISCARD f32 audio_master_gain() noexcept;
VG_API void audio_set_muted(bool muted);

/// Pulls the mixer of the current context. `output` is interleaved float32
/// with `channels` channels (1 = mono, 2+ = stereo in the first two, the rest
/// silent); sample-rate conversion is linear.
VG_API void audio_mix(f32* output, u32 frames, u32 channels, u32 sample_rate);
/// Same, through a mixer handle: this is the call for an audio thread.
VG_API void audio_mix(const VgAudioMixer& mixer, f32* output, u32 frames, u32 channels,
                      u32 sample_rate);
VG_API VG_NODISCARD VgAudioMixer audio_mixer();
/// Reclaims finished voices (new_frame() calls it; safe to call any time).
VG_API void audio_update();

VG_API VG_NODISCARD VgAudioInfo audio_info();

/// Waveform preview (mono mix, min/max per column) in a framed child area.
VG_API void audio_waveform(const VgAudioClip& clip, VgVec2 size = {0, 80});

} // namespace vg
