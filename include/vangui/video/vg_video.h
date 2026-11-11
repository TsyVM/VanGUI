// =============================================================================
// VanGUI 2.0 — Video
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// Dependency-free playback of uncompressed AVI files (BI_RGB, 24/32-bit, plus
// an optional PCM audio track). Frames are decoded to RGBA for a renderer
// upload; the player owns its clock, seeking, looping and variable speed.
// No codec or multimedia dependency. Malformed files are rejected with an
// error; dimensions are capped (k_video_max_dimension) and every chunk is
// bounds-checked, so a hostile file cannot overflow or over-read.
//
//   VgVideoPlayer player;
//   player.open_avi_file("clip.avi");
//   player.play();
//   player.update(dt);
//   VgVideoTexture<MyRenderer> tex;              // re-uploads only on new frames
//   vg::video_image(tex.update(renderer, player), player, {320, 0});
// =============================================================================
#pragma once

#include "vangui/core/vg_types.h"
#include "vangui/audio/vg_audio.h"

#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace vg {

inline constexpr u32 k_video_max_dimension = 16384;
inline constexpr u64 k_video_max_pixels    = 64ull << 20;     // per frame
inline constexpr u64 k_video_max_file_bytes = 2048ull << 20;

struct VgVideoInfo {
    u32 width       = 0;
    u32 height      = 0;
    f32 fps         = 0.0f;
    u32 frame_count = 0;
    f64 duration    = 0.0;
    bool has_audio  = false;
};

struct VgVideoFrame {
    u32 width  = 0;
    u32 height = 0;
    std::vector<u8> rgba;      // tightly packed RGBA8

    VG_NODISCARD bool valid() const noexcept {
        return width > 0 && height > 0 && rgba.size() == static_cast<usize>(width) * height * 4;
    }
};

class VG_API VgVideoPlayer {
public:
    VgVideoPlayer();
    ~VgVideoPlayer();
    VgVideoPlayer(VgVideoPlayer&&) noexcept;
    VgVideoPlayer& operator=(VgVideoPlayer&&) noexcept;
    VgVideoPlayer(const VgVideoPlayer&) = delete;
    VgVideoPlayer& operator=(const VgVideoPlayer&) = delete;

    /// Parses an uncompressed AVI from memory. The bytes are copied.
    bool open_avi(std::string_view bytes, std::string* error = nullptr);
    bool open_avi_file(const char* path, std::string* error = nullptr);
    void close();

    VG_NODISCARD bool is_open() const noexcept;
    VG_NODISCARD VgVideoInfo info() const noexcept;
    VG_NODISCARD const VgVideoFrame& frame() const noexcept;
    VG_NODISCARD bool frame_changed() noexcept;
    VG_NODISCARD u32 frame_index() const noexcept;
    VG_NODISCARD f64 time() const noexcept;
    VG_NODISCARD bool playing() const noexcept;
    VG_NODISCARD bool looping() const noexcept;
    VG_NODISCARD f32  speed() const noexcept;
    VG_NODISCARD f64  duration() const noexcept;

    /// The file's PCM audio track (empty clip when there is none or it is
    /// compressed). Decoded on first call and cached. Play it with
    /// audio_play() and keep it in sync with time()/seek().
    VG_NODISCARD const VgAudioClip& audio_clip();

    void play() noexcept;
    void pause() noexcept;
    void stop();
    void seek(f64 seconds);
    void set_loop(bool loop) noexcept;
    void set_speed(f32 speed) noexcept;

    /// Advances the clock and decodes the new frame when the index changes.
    /// Non-finite or negative dt is ignored.
    void update(f32 dt);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;   // never null (a moved-from player is a closed player)
};

/// Draws the current frame of `player` using `texture`, fitted into `size`
/// with the video's aspect ratio (size.y <= 0 derives the height from the
/// width; both <= 0 uses the native size).
VG_API void video_image(VgTextureID texture, const VgVideoPlayer& player, VgVec2 size = {});

/// Keeps one renderer texture in sync with a player: uploads only when a new
/// frame was decoded and frees the old texture. Works with any renderer that
/// satisfies VgRendererConcept (create_texture / destroy_texture).
template <typename Renderer>
class VgVideoTexture {
public:
    VgTextureID update(Renderer& renderer, VgVideoPlayer& player) {
        const bool changed = player.frame_changed();
        const VgVideoFrame& frame = player.frame();
        if (!frame.valid()) { release(renderer); return VgTextureID::None; }
        if (changed || texture_ == VgTextureID::None) {
            const VgTextureID fresh = renderer.create_texture(frame.width, frame.height, frame.rgba.data());
            if (fresh != VgTextureID::None) {
                release(renderer);
                texture_ = fresh;
            }
        }
        return texture_;
    }
    void release(Renderer& renderer) {
        if (texture_ != VgTextureID::None) renderer.destroy_texture(texture_);
        texture_ = VgTextureID::None;
    }
    VG_NODISCARD VgTextureID texture() const noexcept { return texture_; }

private:
    VgTextureID texture_ = VgTextureID::None;
};

} // namespace vg
