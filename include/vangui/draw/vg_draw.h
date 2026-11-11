// =============================================================================
// VanGUI 2.0 — Draw List & Draw Data
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// Renderer contract (what every backend must do with VgDrawData):
//   for each VgDrawList* in draw_lists:
//     upload vertices() / indices()  (indices are 32-bit, absolute within the list)
//     for each VgDrawCmd: if callback -> call it; else
//        set scissor = clip_rect (skip if empty), bind texture_id,
//        draw elem_count indices starting at idx_offset (+ vtx_offset base vertex)
//   Blending: straight alpha, src*a + dst*(1-a). Colors are 0xAABBGGRR.
//   Solid shapes sample the font atlas' white pixel, so a single texture
//   (the atlas) covers almost every command — few draw calls per window.
// =============================================================================
#pragma once

#include "vangui/core/vg_types.h"
#include "vangui/core/vg_math.h"

#include <cstdint>
#include <memory>
#include <span>
#include <string_view>
#include <vector>

namespace vg {

// ---------------------------------------------------------------------------
// Draw flags — path closing and per-corner rounding
// ---------------------------------------------------------------------------
/// Per-list rendering options (latched from VgStyle::anti_aliased_* at the
/// start of each frame; change them on a list for one frame).
enum class VgDrawListFlags : u32 {
    None                   = 0,
    AntiAliasedLines       = 1 << 0,   // 1 px fringe on strokes
    AntiAliasedLinesUseTex = 1 << 1,   // accepted: 2.0 lines never sample the atlas
    AntiAliasedFill        = 1 << 2,   // 1 px fringe on filled shapes
    AllowVtxOffset         = 1 << 3,   // accepted: 2.0 indices are 32-bit, vtx_offset is always 0
};
constexpr VgDrawListFlags operator|(VgDrawListFlags a, VgDrawListFlags b) noexcept { return static_cast<VgDrawListFlags>(static_cast<u32>(a) | static_cast<u32>(b)); }
constexpr bool has_flag(VgDrawListFlags f, VgDrawListFlags t) noexcept { return (static_cast<u32>(f) & static_cast<u32>(t)) != 0; }

enum class VgDrawFlags : u32 {
    None                    = 0,
    Closed                  = 1 << 0,
    RoundCornersTopLeft     = 1 << 4,
    RoundCornersTopRight    = 1 << 5,
    RoundCornersBottomLeft  = 1 << 6,
    RoundCornersBottomRight = 1 << 7,
    RoundCornersNone        = 1 << 8,
    RoundCornersTop    = RoundCornersTopLeft | RoundCornersTopRight,
    RoundCornersBottom = RoundCornersBottomLeft | RoundCornersBottomRight,
    RoundCornersLeft   = RoundCornersTopLeft | RoundCornersBottomLeft,
    RoundCornersRight  = RoundCornersTopRight | RoundCornersBottomRight,
    RoundCornersAll    = RoundCornersTop | RoundCornersBottom,
    RoundCornersMask   = RoundCornersAll | RoundCornersNone,
};
constexpr VgDrawFlags operator|(VgDrawFlags a, VgDrawFlags b) noexcept {
    return static_cast<VgDrawFlags>(static_cast<u32>(a) | static_cast<u32>(b));
}
constexpr VgDrawFlags operator&(VgDrawFlags a, VgDrawFlags b) noexcept {
    return static_cast<VgDrawFlags>(static_cast<u32>(a) & static_cast<u32>(b));
}
constexpr bool has_flag(VgDrawFlags f, VgDrawFlags t) noexcept {
    return (static_cast<u32>(f) & static_cast<u32>(t)) != 0;
}

// ---------------------------------------------------------------------------
// Draw command — one GPU draw call
// ---------------------------------------------------------------------------
struct VgDrawCmd {
    VgRect      clip_rect{};        // Scissor rectangle (screen space)
    VgTextureID texture_id{};       // Bound texture
    u32         elem_count  = 0;    // Number of indices
    u32         idx_offset  = 0;    // Offset into the index buffer
    u32         vtx_offset  = 0;    // Base vertex (always 0: indices are absolute)

    using Callback = void(*)(const VgDrawCmd& cmd, void* user_data);
    Callback    callback   = nullptr;
    void*       user_data  = nullptr;
};

// ---------------------------------------------------------------------------
// Draw list — vertex/index buffers + commands for one layer or window.
// ---------------------------------------------------------------------------
/// A backdrop-blur request recorded in a draw list (see add_backdrop_blur).
struct VgBlurRequest {
    VgRect  rect{};             // panel, display coordinates
    VgRect  clip_rect{};        // clip in effect when it was recorded
    f32     radius = 12.0f;     // softness in pixels (about 2 sigma)
    f32     rounding = 0.0f;
    f32     saturation = 1.0f;  // 0 = greyscale .. 1 = unchanged
};

/// The callback value that marks a backdrop-blur command. Renderers that
/// support blur test VgDrawList::is_blur_command() before running callbacks;
/// others call it like any callback, and it does nothing.
VG_API void vg_blur_command_marker(const VgDrawCmd& cmd, void* user_data);

/// Texture filtering for the commands that follow (1.x
/// DrawCallback_SetSamplerLinear / SetSamplerNearest). Pixel art and
/// integer-scaled images use Nearest; the UI default is Linear.
enum class VgSamplerFilter : u8 { Linear = 0, Nearest = 1 };

/// The callback value that marks a sampler-filter command. Renderers that
/// support it test VgDrawList::sampler_command(); others call it like any
/// callback, and it does nothing (everything stays linear).
VG_API void vg_sampler_command_marker(const VgDrawCmd& cmd, void* user_data);

class VG_API VgDrawList {
public:
    VgDrawList() = default;
    ~VgDrawList() = default;
    VgDrawList(const VgDrawList&) = delete;
    VgDrawList& operator=(const VgDrawList&) = delete;
    VgDrawList(VgDrawList&&) noexcept = default;
    VgDrawList& operator=(VgDrawList&&) noexcept = default;

    // -- Buffer access (renderer backends) --
    VG_NODISCARD std::span<const VgDrawVert> vertices() const noexcept { return vtx_buffer_; }
    /// Writable vertices, for post-transforms of what was just drawn (anim scopes,
    /// effects transforms / opacity). Never resize through this span.
    VG_NODISCARD std::span<VgDrawVert> vertices_mut() noexcept { return vtx_buffer_; }
    VG_NODISCARD std::span<const VgDrawIdx>  indices()  const noexcept { return idx_buffer_; }
    VG_NODISCARD std::span<const VgDrawCmd>  commands() const noexcept { return cmd_buffer_; }
    // Aliases used by renderer backends.
    VG_NODISCARD std::span<const VgDrawVert> get_vtx_buffer() const noexcept { return vtx_buffer_; }
    VG_NODISCARD std::span<const VgDrawIdx>  get_idx_buffer() const noexcept { return idx_buffer_; }
    VG_NODISCARD std::span<const VgDrawCmd>  get_cmd_buffer() const noexcept { return cmd_buffer_; }
    VG_NODISCARD u32 vtx_count() const noexcept { return static_cast<u32>(vtx_buffer_.size()); }
    VG_NODISCARD u32 get_vtx_count() const noexcept { return vtx_count(); }
    VG_NODISCARD u32 idx_count() const noexcept { return static_cast<u32>(idx_buffer_.size()); }

    // -- Settings --
    /// Texture used by solid primitives (the font atlas) and its white texel UV.
    void set_default_texture(VgTextureID tex, VgVec2 white_uv) noexcept { default_tex_ = tex; white_uv_ = white_uv; }
    VG_NODISCARD VgVec2 white_uv() const noexcept { return white_uv_; }
    f32  global_alpha    = 1.0f;   // multiplied into every vertex color
    bool anti_aliased    = true;   // master switch for the AA fringe (false: none at all)
    VgDrawListFlags draw_list_flags = VgDrawListFlags::AntiAliasedLines | VgDrawListFlags::AntiAliasedFill;
    VG_NODISCARD bool aa_lines() const noexcept { return anti_aliased && has_flag(draw_list_flags, VgDrawListFlags::AntiAliasedLines); }
    VG_NODISCARD bool aa_fill() const noexcept  { return anti_aliased && has_flag(draw_list_flags, VgDrawListFlags::AntiAliasedFill); }
    f32  fringe_scale    = 1.0f;   // 1 px fringe at framebuffer scale 1

    // -- Clipping --
    void push_clip_rect(VgRect rect, bool intersect_with_current = true);
    void push_clip_rect(VgVec2 min, VgVec2 max, bool intersect_with_current = true) { push_clip_rect(VgRect{min, max}, intersect_with_current); }
    void push_clip_rect_full_screen();
    void pop_clip_rect();
    VG_NODISCARD VgRect clip_rect() const noexcept { return current_clip_rect(); }

    // -- Texture --
    void push_texture(VgTextureID id);
    void pop_texture();

    // -- Primitives (anti-aliased) --
    void add_line(VgVec2 p1, VgVec2 p2, VgColor col, f32 thickness = 1.0f);
    /// Pixel-aligned horizontal / vertical lines (crisp 1 px separators).
    void add_line_h(f32 x1, f32 x2, f32 y, VgColor col, f32 thickness = 1.0f);
    void add_line_v(f32 x, f32 y1, f32 y2, VgColor col, f32 thickness = 1.0f);
    void add_rect(VgVec2 min, VgVec2 max, VgColor col, f32 rounding = 0.0f, f32 thickness = 1.0f,
                  VgDrawFlags flags = VgDrawFlags::None);
    void add_rect_filled(VgVec2 min, VgVec2 max, VgColor col, f32 rounding = 0.0f,
                         VgDrawFlags flags = VgDrawFlags::None);
    void add_rect_filled_multicolor(VgVec2 min, VgVec2 max, VgColor top_left, VgColor top_right,
                                    VgColor bot_right, VgColor bot_left);
    void add_quad(VgVec2 p1, VgVec2 p2, VgVec2 p3, VgVec2 p4, VgColor col, f32 thickness = 1.0f);
    void add_quad_filled(VgVec2 p1, VgVec2 p2, VgVec2 p3, VgVec2 p4, VgColor col);
    void add_triangle(VgVec2 p1, VgVec2 p2, VgVec2 p3, VgColor col, f32 thickness = 1.0f);
    void add_triangle_filled(VgVec2 p1, VgVec2 p2, VgVec2 p3, VgColor col);
    /// Triangle with one colour per corner, blended across it.
    void add_triangle_filled_multicolor(VgVec2 p1, VgVec2 p2, VgVec2 p3, VgColor c1, VgColor c2, VgColor c3);
    void add_circle(VgVec2 center, f32 radius, VgColor col, i32 segments = 0, f32 thickness = 1.0f);
    void add_circle_filled(VgVec2 center, f32 radius, VgColor col, i32 segments = 0);
    void add_ngon(VgVec2 center, f32 radius, VgColor col, i32 num_segments, f32 thickness = 1.0f);
    void add_ngon_filled(VgVec2 center, f32 radius, VgColor col, i32 num_segments);
    void add_ellipse(VgVec2 center, f32 radius_x, f32 radius_y, VgColor col, f32 rotation = 0.0f,
                     i32 segments = 0, f32 thickness = 1.0f);
    void add_ellipse_filled(VgVec2 center, f32 radius_x, f32 radius_y, VgColor col, f32 rotation = 0.0f,
                            i32 segments = 0);
    void add_bezier_cubic(VgVec2 p0, VgVec2 p1, VgVec2 p2, VgVec2 p3, VgColor col, f32 thickness = 1.0f,
                          i32 segments = 0);
    void add_bezier_quadratic(VgVec2 p0, VgVec2 p1, VgVec2 p2, VgColor col, f32 thickness = 1.0f,
                              i32 segments = 0);
    void add_polyline(std::span<const VgVec2> points, VgColor col, bool closed, f32 thickness = 1.0f);
    void add_convex_poly_filled(std::span<const VgVec2> points, VgColor col);
    void add_concave_poly_filled(std::span<const VgVec2> points, VgColor col);

    /// UTF-8 text. wrap_width > 0 enables word wrapping. Glyphs fully outside
    /// the current clip rect are culled.
    void add_text(VgVec2 pos, VgColor col, const char* text, const char* text_end = nullptr,
                  f32 wrap_width = 0.0f);
    void add_text(VgVec2 pos, VgColor col, std::string_view text, f32 wrap_width = 0.0f) {
        add_text(pos, col, text.data(), text.data() + text.size(), wrap_width);
    }

    void add_image(VgTextureID id, VgVec2 min, VgVec2 max, VgVec2 uv_min = {0, 0}, VgVec2 uv_max = {1, 1},
                   VgColor col = {});
    void add_image_quad(VgTextureID id, VgVec2 p1, VgVec2 p2, VgVec2 p3, VgVec2 p4,
                        VgVec2 uv1 = {0, 0}, VgVec2 uv2 = {1, 0}, VgVec2 uv3 = {1, 1}, VgVec2 uv4 = {0, 1},
                        VgColor col = {});
    void add_image_rounded(VgTextureID id, VgVec2 min, VgVec2 max, VgVec2 uv_min, VgVec2 uv_max,
                           VgColor col, f32 rounding, VgDrawFlags flags = VgDrawFlags::None);
    void add_callback(VgDrawCmd::Callback callback, void* user_data);

    // -- Backdrop blur (frosted glass) --
    /// Blurs what is already drawn behind [min, max] (rounded), then fills
    /// the panel with `tint` on top. Renderers without blur support show the
    /// tint only. radius is the softness in pixels.
    void add_backdrop_blur(VgVec2 min, VgVec2 max, f32 radius, f32 rounding = 0.0f,
                           VgColor tint = VgColor(255, 255, 255, 40), f32 saturation = 1.0f);
    VG_NODISCARD static bool is_blur_command(const VgDrawCmd& cmd) noexcept {
        return cmd.callback == &vg_blur_command_marker;
    }
    VG_NODISCARD const VgBlurRequest* blur_request(const VgDrawCmd& cmd) const noexcept;

    // -- Sampler filter --
    /// Switches texture filtering for the following commands of this list.
    /// Each draw list starts linear; renderers reset to linear per list.
    void add_sampler_filter(VgSamplerFilter filter);
    /// True for a sampler-filter command; `*out` receives its filter.
    VG_NODISCARD static bool sampler_command(const VgDrawCmd& cmd, VgSamplerFilter* out = nullptr) noexcept {
        if (cmd.callback != &vg_sampler_command_marker) return false;
        if (out) *out = reinterpret_cast<std::uintptr_t>(cmd.user_data) == 1u ? VgSamplerFilter::Nearest
                                                                              : VgSamplerFilter::Linear;
        return true;
    }

    /// Deep copy of the recorded output (vertices, indices, commands, blurs).
    VG_NODISCARD std::unique_ptr<VgDrawList> clone_output() const;
    /// Scales every command's clip rect (renderers working in framebuffer pixels).
    void scale_clip_rects(VgVec2 scale) noexcept;

    // -- Path API (build a path, then stroke or fill it) --
    void path_clear() noexcept { path_.clear(); }
    void path_line_to(VgVec2 p) { path_.push_back(p); }
    void path_line_to_merge_duplicate(VgVec2 p) { if (path_.empty() || path_.back() != p) path_.push_back(p); }
    void path_arc_to(VgVec2 center, f32 radius, f32 a_min, f32 a_max, i32 segments = 0);
    /// Arc in twelfths of a circle (0 = +x, 3 = +y, 12 = full turn), cheap and cached-angle like 1.x.
    void path_arc_to_fast(VgVec2 center, f32 radius, i32 a_min_of_12, i32 a_max_of_12);
    void path_elliptical_arc_to(VgVec2 center, VgVec2 radius, f32 rot, f32 a_min, f32 a_max, i32 segments = 0);
    void path_bezier_cubic_to(VgVec2 p1, VgVec2 p2, VgVec2 p3, i32 segments = 0);
    void path_bezier_quadratic_to(VgVec2 p1, VgVec2 p2, i32 segments = 0);
    void path_rect(VgVec2 min, VgVec2 max, f32 rounding = 0.0f, VgDrawFlags flags = VgDrawFlags::None);
    void path_stroke(VgColor col, bool closed, f32 thickness = 1.0f);
    void path_fill_convex(VgColor col);
    void path_fill_concave(VgColor col);
    // Back-compat aliases (2.0 pre-release names)
    void path_line_to_public(VgVec2 pos) { path_line_to(pos); }
    void path_arc_to_public(VgVec2 c, f32 r, f32 a0, f32 a1, i32 seg = 0) { path_arc_to(c, r, a0, a1, seg); }
    void path_clear_public() { path_clear(); }
    void path_stroke_public(VgColor col, bool closed, f32 thickness) { path_stroke(col, closed, thickness); }
    void path_fill_convex_public(VgColor col) { path_fill_convex(col); }

    // -- Raw buffers (effects: clip shapes, transforms, opacity groups) --
    /// Direct access to the recorded vertices, indices and commands of the
    /// current channel. Indices are absolute. After changing sizes, call
    /// raw_buffers_changed() so the next primitive continues at the end.
    struct RawBuffers {
        std::vector<VgDrawVert>& vtx;
        std::vector<VgDrawIdx>&  idx;
        std::vector<VgDrawCmd>&  cmd;
    };
    VG_NODISCARD RawBuffers raw_buffers() noexcept { return {vtx_buffer_, idx_buffer_, cmd_buffer_}; }
    void raw_buffers_changed() noexcept {
        vtx_write_pos_ = static_cast<u32>(vtx_buffer_.size());
        idx_write_pos_ = static_cast<u32>(idx_buffer_.size());
    }

    // -- Low-level: direct vertex/index emission --
    /// Reserve space; returns the base vertex index for prim_write_idx.
    VgDrawIdx prim_reserve(u32 vtx_count, u32 idx_count);
    void prim_unreserve(u32 vtx_count, u32 idx_count);
    void prim_rect(VgVec2 a, VgVec2 c, VgColor col);
    void prim_rect_uv(VgVec2 a, VgVec2 c, VgVec2 uv_a, VgVec2 uv_c, VgColor col);
    void prim_quad_uv(VgVec2 a, VgVec2 b, VgVec2 c, VgVec2 d,
                      VgVec2 uv_a, VgVec2 uv_b, VgVec2 uv_c, VgVec2 uv_d, VgColor col);
    void prim_write_vtx(VgVec2 pos, VgVec2 uv, VgColor col) noexcept;
    void prim_write_idx(VgDrawIdx idx) noexcept;

    /// Number of segments used for a full circle of this radius (adaptive).
    VG_NODISCARD static i32 calc_circle_segments(f32 radius) noexcept;

    // -- Channels: record into separate layers, merged in channel order --
    // (e.g. channel 0 = backgrounds, channel 1 = content, drawn 0 then 1)
    void channels_split(i32 count);
    void channels_set_current(i32 index);
    void channels_merge();
    VG_NODISCARD i32 channels_count() const noexcept { return channel_count_; }

    // -- Frame management --
    void clear();
    /// clear() and give the buffers' memory back (used for long-unused windows).
    void release_memory();
    void reset_for_new_frame();

private:
    std::vector<VgDrawVert>  vtx_buffer_;
    std::vector<VgDrawIdx>   idx_buffer_;
    std::vector<VgDrawCmd>   cmd_buffer_;
    std::vector<VgRect>      clip_rect_stack_;
    std::vector<VgTextureID> texture_stack_;
    std::vector<VgVec2>      path_;
    std::vector<VgVec2>      scratch_;        // normals / temp points (no per-call allocs)
    std::vector<u32>         scratch_idx_;
    struct Channel { std::vector<VgDrawCmd> cmds; std::vector<VgDrawIdx> idx; };
    std::vector<Channel> channels_;
    i32 channel_count_ = 1;
    i32 channel_current_ = 0;
    VgTextureID default_tex_ = VgTextureID::None;
    VgVec2      white_uv_    = {0.0f, 0.0f};
    std::vector<VgBlurRequest> blurs_;
    u32 vtx_write_pos_ = 0;
    u32 idx_write_pos_ = 0;

    void add_draw_cmd();
    void on_state_changed();
    VG_NODISCARD VgRect current_clip_rect() const noexcept;
    VG_NODISCARD VgTextureID current_texture() const noexcept;
    VG_NODISCARD VgColor apply_alpha(VgColor c) const noexcept;
    void stroke_points(const VgVec2* pts, usize count, VgColor col, bool closed, f32 thickness);
    void fill_convex_points(const VgVec2* pts, usize count, VgColor col);
    void fill_concave_points(const VgVec2* pts, usize count, VgColor col);
};

// ---------------------------------------------------------------------------
// Draw list splitter (1.x API): records into channels and merges them back.
// ---------------------------------------------------------------------------
class VgDrawListSplitter {
public:
    void split(VgDrawList* list, i32 count) { if (list && count > 1) list->channels_split(count); }
    void set_current_channel(VgDrawList* list, i32 index) { if (list) list->channels_set_current(index); }
    void merge(VgDrawList* list) { if (list) list->channels_merge(); }
    void clear() noexcept {}
};

// ---------------------------------------------------------------------------
// Draw data — the final output of a frame, consumed by the renderer.
// ---------------------------------------------------------------------------
struct VG_API VgDrawData {
    std::vector<VgDrawList*> draw_lists;

    i32    total_vtx_count = 0;
    i32    total_idx_count = 0;
    VgVec2 display_pos{};
    VgVec2 display_size{};
    VgVec2 framebuffer_scale = {1.0f, 1.0f};

    VG_NODISCARD bool is_valid() const noexcept {
        return !draw_lists.empty() && display_size.x > 0.0f && display_size.y > 0.0f;
    }

    /// Flattened copies (convenience for simple backends; indices are rebased).
    VG_NODISCARD std::vector<VgDrawVert> get_vtx_data() const;
    VG_NODISCARD std::vector<VgDrawIdx>  get_idx_data() const;
    VG_NODISCARD std::vector<VgDrawCmd>  get_cmd_data() const;
    /// Vertices expanded per index (3 per triangle) for renderers without
    /// index buffers. Commands' idx_offset then index this array directly.
    VG_NODISCARD std::vector<VgDrawVert> get_deindexed_vtx_data() const;
    /// Appends a list to the output (e.g. an app-built overlay list).
    void add_draw_list(VgDrawList* list);
    /// Scales all clip rects (e.g. to framebuffer pixels) in place.
    void scale_clip_rects(VgVec2 scale);

    void clear();
};

} // namespace vg
