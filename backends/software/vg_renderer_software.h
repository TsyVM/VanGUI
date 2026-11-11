// =============================================================================
// VanGUI 2.0 — Software (CPU) Renderer Backend
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// Rasterizes VgDrawData into an RGBA8 framebuffer with no GPU and no external
// dependencies. Uses: headless rendering, CI screenshot tests, servers,
// embedded targets, or as a reference implementation for new backends.
//
//   vg::VgRendererSoftware r;
//   r.init();
//   r.resize(1280, 720);
//   r.upload_font_atlas(vg::get_font_atlas());
//   ... vg::new_frame(); ...; vg::render();
//   r.render_draw_data(*vg::get_draw_data());
//   r.write_png("frame.png");
//
// Satisfies VgRendererConcept.
// =============================================================================
#pragma once

#include "vangui/vangui.h"
#include "vangui/platform/vg_renderer.h"
#include "vangui/draw/vg_blur.h"

#include <span>
#include <unordered_map>
#include <vector>

namespace vg {

/// An RGBA8 image, row-major, straight alpha (1.x VanImage).
struct VgImage {
    u32             width = 0, height = 0;
    std::vector<u8> rgba;
    VG_NODISCARD bool empty() const noexcept { return width == 0 || height == 0; }
    /// Transparent black outside the image.
    VG_NODISCARD VgColor at(u32 x, u32 y) const noexcept;
};

/// PNG I/O and image comparison (1.x misc/vangui_raster): no dependencies.
/// The decoder takes 8-bit grey / grey+alpha / RGB / RGBA / palette PNGs (not
/// interlaced), up to 16384 x 16384, and rejects malformed or oversized data.
VG_NODISCARD std::vector<u8> encode_png(const VgImage& img);
bool write_png(const char* path, const VgImage& img);
bool decode_png(std::span<const u8> data, VgImage* out);
bool read_png(const char* path, VgImage* out);
/// The part of `src` inside the rectangle (clipped; empty when outside).
VG_NODISCARD VgImage crop_image(const VgImage& src, i32 x, i32 y, i32 w, i32 h);
/// Fraction of pixels whose largest channel difference exceeds `tolerance`
/// (1.0 when the sizes differ). Golden-image tests compare against a PNG.
VG_NODISCARD f32 compare_images(const VgImage& a, const VgImage& b, i32 tolerance = 8, i32* out_max_diff = nullptr);

class VgRendererSoftware {
public:
    // -- VgRendererConcept --
    bool init();
    void shutdown();
    void new_frame();
    void render_draw_data(const VgDrawData& draw_data);
    VgTextureID create_texture(u32 width, u32 height, const u8* rgba_pixels);
    void destroy_texture(VgTextureID id);
    /// Store pixels under an id chosen by the caller (replacing any texture
    /// with that id). Lets this renderer draw lists built for another
    /// renderer: register that renderer's font-atlas id here, then render.
    bool register_texture(VgTextureID id, u32 width, u32 height, const u8* rgba_pixels);

    // -- Software-specific --
    void resize(u32 width, u32 height);
    void set_clear_color(VgColor c) noexcept { clear_color_ = c; }
    /// Register the atlas texture and assign its ID (call after building fonts).
    void upload_font_atlas(VgFontAtlas& atlas);

    VG_NODISCARD u32 width() const noexcept { return width_; }
    VG_NODISCARD u32 height() const noexcept { return height_; }
    VG_NODISCARD std::span<const u8> pixels() const noexcept { return framebuffer_; }   // RGBA8, row-major
    VG_NODISCARD VgColor pixel(u32 x, u32 y) const noexcept;
    VG_NODISCARD u64 triangles_drawn() const noexcept { return triangles_; }
    VG_NODISCARD u64 blurs_drawn() const noexcept { return blurs_; }
    /// Backdrop blur is on by default; turn it off to get the tint-only look.
    void set_blur_enabled(bool on) noexcept { blur_enabled_ = on; }

    /// Write the framebuffer as a PNG (zlib-compressed, no dependencies).
    bool write_png(const char* path) const;
    /// Encode the framebuffer as PNG bytes.
    VG_NODISCARD std::vector<u8> encode_png() const;
    /// A copy of the framebuffer (1.x CaptureFrame / RasterizeDrawData result).
    VG_NODISCARD VgImage to_image() const;

private:
    struct Texture { u32 w = 0, h = 0; std::vector<u8> rgba; };
    u32 width_ = 0, height_ = 0;
    std::vector<u8> framebuffer_;
    std::unordered_map<u64, Texture> textures_;
    u64 next_texture_ = 1;
    VgColor clear_color_{20, 22, 28, 255};
    u64 triangles_ = 0;
    u64 blurs_ = 0;
    bool blur_enabled_ = true;
    bool nearest_ = false;           // current sampler filter (VgDrawList::add_sampler_filter)
    std::vector<f32> blur_a_, blur_b_;      // scratch, reused between blurs

    void apply_blur(const VgBlurRequest& req, VgVec2 display_pos, VgVec2 scale);

    void draw_triangle(const VgDrawVert& a, const VgDrawVert& b, const VgDrawVert& c,
                       const Texture* tex, i32 clip_x0, i32 clip_y0, i32 clip_x1, i32 clip_y1);
};

static_assert(VgRendererConcept<VgRendererSoftware>, "VgRendererSoftware must satisfy VgRendererConcept");

} // namespace vg
