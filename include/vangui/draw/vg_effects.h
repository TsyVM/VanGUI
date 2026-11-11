// =============================================================================
// VanGUI 2.0 — Draw-list effects
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// 1.x vangui_effects, 1:1, plus the 2.0 helpers (shadows, glass, ripples):
//   * Opacity groups  push_opacity / pop_opacity fade everything drawn between
//                     the two calls as one.
//   * Transforms      push_transform / pop_transform rotate, scale, move or skew
//                     everything drawn between the two calls.
//   * Shadows         soft (Gaussian profile) drop shadows, glows, inner shadows.
//   * Gradients       linear, radial and conic fills with up to 8 stops.
//   * Clip shapes     push_clip_rounded_rect / _circle / _convex: anti-aliased
//                     clipping to a shape (rounded images, avatar circles).
//   * Shimmer         one highlight sweeping across the screen in step.
//   * Backdrop blur   frosted glass, on the GPU in renderers that support it;
//                     set_blur_handler() lets a custom renderer do it.
// Group effects only see what goes into that draw list: a child window has
// its own list, so wrap its contents separately.
// =============================================================================
#pragma once

#include "vangui/vangui.h"

#include <span>

namespace vg {

/// A 2-D affine transform: p' = (a*x + c*y + e, b*x + d*y + f).
struct VgTransform {
    f32 a = 1.0f, b = 0.0f, c = 0.0f, d = 1.0f, e = 0.0f, f = 0.0f;
    VG_NODISCARD constexpr VgVec2 apply(VgVec2 p) const noexcept { return {a * p.x + c * p.y + e, b * p.x + d * p.y + f}; }
    /// `this` after `o`: (this * o).apply(p) == apply(o.apply(p)).
    VG_NODISCARD constexpr VgTransform operator*(const VgTransform& o) const noexcept {
        VgTransform r;
        r.a = a * o.a + c * o.b; r.b = b * o.a + d * o.b;
        r.c = a * o.c + c * o.d; r.d = b * o.c + d * o.d;
        r.e = a * o.e + c * o.f + e; r.f = b * o.e + d * o.f + f;
        return r;
    }
    VG_NODISCARD static constexpr VgTransform translation(VgVec2 t) noexcept { VgTransform m; m.e = t.x; m.f = t.y; return m; }
    VG_NODISCARD static VgTransform rotation(f32 radians, VgVec2 pivot = {0, 0}) noexcept;
    VG_NODISCARD static VgTransform scaling(VgVec2 s, VgVec2 pivot = {0, 0}) noexcept;
    VG_NODISCARD static VgTransform skewing(f32 x_radians, f32 y_radians, VgVec2 pivot = {0, 0}) noexcept;
};

enum class VgGradientKind : u8 {
    Linear = 0,   // p0 -> p1
    Radial,       // centre p0, radius
    Conic,        // centre p0, starting at angle (radians, clockwise from +X)
};

struct VgFillStop {
    f32     pos = 0.0f;   // 0..1
    VgColor col = k_color_auto;
};

struct VgGradient {
    VgGradientKind kind   = VgGradientKind::Linear;
    VgVec2         p0     = {0, 0};
    VgVec2         p1     = {1, 0};
    f32            radius = 1.0f;
    f32            angle  = 0.0f;
    VgFillStop     stops[8];
    i32            stop_count = 0;

    VgGradient& add(f32 pos, VgColor col) noexcept {
        if (stop_count < 8) { stops[stop_count].pos = pos; stops[stop_count].col = col; ++stop_count; }
        return *this;
    }
    VG_NODISCARD static VgGradient linear(VgVec2 a, VgVec2 b, VgColor c0, VgColor c1) noexcept {
        VgGradient g; g.kind = VgGradientKind::Linear; g.p0 = a; g.p1 = b; g.add(0.0f, c0).add(1.0f, c1); return g;
    }
    VG_NODISCARD static VgGradient radial(VgVec2 centre, f32 r, VgColor inner, VgColor outer) noexcept {
        VgGradient g; g.kind = VgGradientKind::Radial; g.p0 = centre; g.radius = r; g.add(0.0f, inner).add(1.0f, outer); return g;
    }
    VG_NODISCARD static VgGradient conic(VgVec2 centre, f32 start_angle, VgColor c0, VgColor c1) noexcept {
        VgGradient g; g.kind = VgGradientKind::Conic; g.p0 = centre; g.angle = start_angle; g.add(0.0f, c0).add(1.0f, c1); return g;
    }
};

/// Soft shadow parameters.
struct VgShadow {
    VgColor color  = VgColor(0, 0, 0, 110);
    f32     blur   = 12.0f;          // softness, pixels (about 2 sigma)
    VgVec2  offset = {0.0f, 4.0f};
    f32     spread = 0.0f;           // grow (+) or shrink (-) the shadow shape
    bool    hollow = false;          // leave the area under the shape empty (translucent shapes)
};

/// Custom blur hook for renderers without native blur: called with the
/// request where the panel sits. Native renderers (software, OpenGL 3,
/// DX9/10/11/12) blur by themselves and never call it.
using VgBlurHandler = void (*)(const VgDrawList& list, const VgDrawCmd& cmd, const VgBlurRequest& req, void* user_data);

// -- Opacity groups (`dl` defaults to the current window's draw list) --
VG_API void push_opacity(f32 alpha, VgDrawList* dl = nullptr);
VG_API void pop_opacity();

// -- Transforms --
VG_API void push_transform(const VgTransform& m, VgDrawList* dl = nullptr);
VG_API void pop_transform();
inline void push_rotation(f32 radians, VgVec2 pivot, VgDrawList* dl = nullptr) { push_transform(VgTransform::rotation(radians, pivot), dl); }
inline void push_scale(f32 s, VgVec2 pivot, VgDrawList* dl = nullptr) { push_transform(VgTransform::scaling({s, s}, pivot), dl); }
/// Apply to vertices [vtx_begin, end) of `dl` right now.
VG_API void transform_vertices(VgDrawList* dl, i32 vtx_begin, const VgTransform& m);
VG_API void scale_vertex_alpha(VgDrawList* dl, i32 vtx_begin, f32 alpha);
VG_API void tint_vertices(VgDrawList* dl, i32 vtx_begin, VgColor multiply);

// -- Shadows --
VG_API void draw_shadow_rect(VgDrawList* dl, VgVec2 min, VgVec2 max, f32 rounding, const VgShadow& s = {});
VG_API void draw_shadow_circle(VgDrawList* dl, VgVec2 centre, f32 radius, const VgShadow& s = {});
/// A glow is a centred shadow in a light colour.
VG_API void draw_glow_rect(VgDrawList* dl, VgVec2 min, VgVec2 max, f32 rounding, VgColor color, f32 blur);
/// Shading that falls inward from the edge of a rounded rectangle (inset fields, wells).
VG_API void draw_inner_shadow_rect(VgDrawList* dl, VgVec2 min, VgVec2 max, f32 rounding, VgColor color, f32 blur,
                                   VgVec2 offset = {0, 1});

// -- Gradients --
VG_API void fill_rect_gradient(VgDrawList* dl, VgVec2 min, VgVec2 max, f32 rounding, const VgGradient& g);
VG_API void fill_circle_gradient(VgDrawList* dl, VgVec2 centre, f32 radius, const VgGradient& g);
/// Convex polygon, any winding.
VG_API void fill_convex_gradient(VgDrawList* dl, std::span<const VgVec2> points, const VgGradient& g);
/// The gradient's colour at a point (match strokes or text to a fill).
VG_API VG_NODISCARD VgColor gradient_color_at(const VgGradient& g, VgVec2 p);

// -- Clip shapes: everything drawn to `dl` until pop_clip_shape() is clipped
//    to the shape with an anti-aliased edge. Nests. --
VG_API void push_clip_rounded_rect(VgVec2 min, VgVec2 max, f32 rounding, VgDrawList* dl = nullptr);
VG_API void push_clip_circle(VgVec2 centre, f32 radius, VgDrawList* dl = nullptr);
VG_API void push_clip_convex(std::span<const VgVec2> points, VgDrawList* dl = nullptr);
VG_API void pop_clip_shape();

// -- Shimmer: one highlight band sweeping across the display every `period`
//    seconds, in screen space, so every call shimmers in step. --
VG_API void draw_shimmer_rect(VgDrawList* dl, VgVec2 min, VgVec2 max, f32 rounding, VgColor base, VgColor highlight,
                              f32 period = 1.4f);

// -- Backdrop blur --
/// Frosted glass behind [min, max]. Quality Reduced halves the radius, Low draws a tint.
VG_API void draw_backdrop_blur(VgDrawList* dl, VgVec2 min, VgVec2 max, f32 radius, f32 rounding = 0.0f,
                               VgColor tint = VgColor(255, 255, 255, 40), f32 saturation = 1.0f);
VG_API void set_blur_handler(VgBlurHandler handler, void* user_data = nullptr);
VG_API VG_NODISCARD bool has_blur_handler();
/// Renderers without native blur call this for each blur command; it runs the
/// handler from set_blur_handler(), if any. Returns true when one ran.
VG_API bool run_blur_handler(const VgDrawList& list, const VgDrawCmd& cmd);

struct VgOpacityScope {
    explicit VgOpacityScope(f32 a, VgDrawList* dl = nullptr) { push_opacity(a, dl); }
    ~VgOpacityScope() { pop_opacity(); }
    VgOpacityScope(const VgOpacityScope&) = delete;
    VgOpacityScope& operator=(const VgOpacityScope&) = delete;
};
struct VgTransformScope {
    explicit VgTransformScope(const VgTransform& m, VgDrawList* dl = nullptr) { push_transform(m, dl); }
    ~VgTransformScope() { pop_transform(); }
    VgTransformScope(const VgTransformScope&) = delete;
    VgTransformScope& operator=(const VgTransformScope&) = delete;
};

// -- 2.0 helpers (draw-list by reference) --

VG_API void draw_shadow(VgDrawList& dl, VgVec2 min, VgVec2 max,
                         VgColor color = k_color_auto, f32 radius = 8.0f, VgVec2 offset = {0.0f, 0.0f}, f32 rounding = 0.0f);
VG_API void draw_drop_shadow(VgDrawList& dl, VgVec2 min, VgVec2 max, f32 rounding = 0.0f);
VG_API void draw_inner_shadow(VgDrawList& dl, VgVec2 min, VgVec2 max,
                               VgColor color = k_color_auto, f32 size = 4.0f, f32 rounding = 0.0f);
VG_API void draw_glow(VgDrawList& dl, VgVec2 min, VgVec2 max,
                       VgColor color = k_color_auto, f32 size = 8.0f, f32 rounding = 0.0f);
VG_API void draw_gradient_v(VgDrawList& dl, VgVec2 min, VgVec2 max,
                             VgColor top, VgColor bottom);
VG_API void draw_gradient_h(VgDrawList& dl, VgVec2 min, VgVec2 max,
                             VgColor left, VgColor right);
VG_API void draw_gradient_quad(VgDrawList& dl, VgVec2 min, VgVec2 max,
                                VgColor tl, VgColor tr, VgColor br, VgColor bl);
/// Frosted glass: blurs what is behind the panel (renderers with blur support:
/// software, OpenGL 3, DX11, DX12) and lays a translucent tint + edge on top.
VG_API void draw_glass_panel(VgDrawList& dl, VgVec2 min, VgVec2 max,
                              VgColor tint = k_color_auto, f32 rounding = 0.0f,
                              f32 opacity = 0.35f, f32 blur_radius = 12.0f);
/// Blur what is already drawn behind [min, max] and tint it. Renderers without
/// blur support draw only the tint. (1.x DrawBackdropBlur.)
VG_API void draw_backdrop_blur(VgDrawList& dl, VgVec2 min, VgVec2 max, f32 radius, f32 rounding = 0.0f,
                               VgColor tint = VgColor(255, 255, 255, 40), f32 saturation = 1.0f);
VG_API void trigger_ripple(VgID id, VgVec2 center, f32 max_radius, VgColor color, f32 duration = 0.4f);
VG_API void draw_ripple(VgDrawList& dl, VgID id);
VG_API VG_NODISCARD f32 pulse(f32 speed = 1.0f, f32 min_val = 0.0f, f32 max_val = 1.0f);
VG_API void draw_badge(VgDrawList& dl, VgVec2 pos, f32 size, VgColor color,
                        const char* text = nullptr);
VG_API void draw_underline(VgDrawList& dl, VgVec2 min, VgVec2 max,
                            VgColor color = k_color_auto, f32 thickness = 2.0f,
                            f32 rounding = 0.0f);
VG_API void draw_rect_dashed(VgDrawList& dl, VgVec2 min, VgVec2 max,
                              VgColor color = k_color_auto, f32 thickness = 1.0f,
                              f32 dash_length = 4.0f, f32 gap_length = 3.0f);
VG_API void effects_clear_all();

} // namespace vg
