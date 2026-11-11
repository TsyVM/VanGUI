// =============================================================================
// VanGUI 2.0 — screen / window capture and images from files
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// The 1.x CaptureScreen / CaptureWindow and GetImage / ImageFile features.
// They need the PNG codec and CPU rasterizer of the software backend, so they
// are part of it (link vangui_backend_software); they work whichever renderer
// draws the window.
//
//     vg::render();
//     vg::capture_screen("frame.png");
//     vg::capture_window("Settings", "settings.png");
//
//     vg::VgImageCache images(
//         [&](vg::u32 w, vg::u32 h, const vg::u8* rgba) { return renderer.create_texture(w, h, rgba); },
//         [&](vg::VgTextureID id) { renderer.destroy_texture(id); });
//     ...each frame:  images.new_frame();  images.image("logo.png", {64, 0});
// =============================================================================
#pragma once

#include "vangui/vangui.h"
#include "vg_renderer_software.h"

#include <functional>
#include <string>
#include <unordered_map>

namespace vg {

/// Rasterize draw data on the CPU. Text and shapes are drawn; images whose
/// textures belong to another renderer are left out (their pixels live on the
/// GPU). `background` fills what the UI leaves uncovered.
VG_NODISCARD VgImage rasterize_draw_data(const VgDrawData& draw_data, VgColor background = VgColor(0, 0, 0, 0));
/// Looks up the pixels of a texture the UI drew with image() and friends, so
/// the CPU rasterizer can draw it too. Return nullptr for an unknown id.
using VgRasterTextureResolver = std::function<const VgImage*(VgTextureID id)>;

/// Options of the VgImage-filling rasterize calls (1.x VanRasterOptions).
struct VgRasterOptions {
    VgColor clear_color = VgColor(0, 0, 0, 255);
    /// false: draw over what `out` already holds (when its size matches).
    bool    clear = true;
    VgRasterTextureResolver resolve;
};

/// Rasterizes into `out` (resized to the frame). False when the frame is
/// empty or larger than 16384 pixels on a side.
bool rasterize_draw_data(const VgDrawData& draw_data, VgImage& out, const VgRasterOptions& options);
/// One draw list into a `width` x `height` image: `origin` is the list
/// coordinate that lands on the image's top-left pixel, `scale` the pixels per
/// unit (1.x RasterizeDrawList).
bool rasterize_draw_list(const VgDrawList& draw_list, VgImage& out, u32 width, u32 height, VgVec2 origin,
                         f32 scale = 1.0f, const VgRasterOptions& options = {});
/// Coverage (0..255, vertex alpha only, 4 x 4 samples a pixel) of the list's
/// triangles from index `idx_begin` on, composited with "over" into a
/// `w` x `h` mask whose rows are `pitch` bytes apart (1.x RasterizeCoverage).
/// `dst` must hold h * pitch bytes; nothing is written when the arguments do
/// not describe such a buffer.
void rasterize_coverage(const VgDrawList& draw_list, u32 idx_begin, u8* dst, i32 w, i32 h, i32 pitch,
                        VgVec2 origin, f32 scale = 1.0f);
/// After render(): the frame as an image (1.x CaptureFrame).
bool capture_frame(VgImage& out, const VgRasterOptions& options = {});

/// After render(): the whole frame as a PNG. False when nothing was rendered
/// or the file cannot be written.
bool capture_screen(const char* png_path, VgColor background = VgColor(0, 0, 0, 255));
/// After render(): one window with its child windows as a PNG.
bool capture_window(std::string_view window_name, const char* png_path, VgColor background = VgColor(0, 0, 0, 0));

/// A picture loaded from a file. `texture` is valid once `ready`.
struct VgImageFile {
    VgTextureID texture = VgTextureID::None;
    VgVec2      size{};
    bool        ready = false;
    bool        failed = false;      // missing, unreadable, too large or not a PNG
};

/// PNG files as textures, loaded on first use and freed when not asked for in
/// about ten seconds. The textures are created through the functions given
/// here, so any renderer works. One cache per renderer; destroy it (or call
/// clear()) before the renderer shuts down.
class VgImageCache {
public:
    using CreateTexture = std::function<VgTextureID(u32 width, u32 height, const u8* rgba)>;
    using DestroyTexture = std::function<void(VgTextureID)>;
    static constexpr u64 k_max_file_bytes = 64ull << 20;     // a larger file is refused, not read
    static constexpr u32 k_max_dimension = 8192;
    static constexpr usize k_max_entries = 1024;

    VgImageCache(CreateTexture create, DestroyTexture destroy);
    ~VgImageCache();
    VgImageCache(const VgImageCache&) = delete;
    VgImageCache& operator=(const VgImageCache&) = delete;

    /// Call once per frame: frees images not asked for in `unused_frames` frames.
    void new_frame(u64 unused_frames = 600);
    /// The image for `path`, loading it on first use.
    VgImageFile get(std::string_view path);
    /// Draws it at `size` (0,0 = its own size; one axis 0 = keep the aspect),
    /// with a skeleton placeholder if it could not be loaded. True when showing.
    bool image(std::string_view path, VgVec2 size = {0, 0}, f32 rounding = 0.0f);
    void clear();
    VG_NODISCARD i32 size() const noexcept { return static_cast<i32>(entries_.size()); }

private:
    struct Entry { VgImageFile file; u64 last_used = 0; };
    std::unordered_map<std::string, Entry> entries_;
    CreateTexture create_;
    DestroyTexture destroy_;
    u64 frame_ = 0;
};

} // namespace vg
