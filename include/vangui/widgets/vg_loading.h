// =============================================================================
// VanGUI 2.0 — Loading & activity indicators
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// 1:1 port of the 1.x vangui_loading module (spinners, progress rings and
// bars, countdowns, busy buttons, skeletons, loading overlays and the splash
// screen), built on vg::anim, the vector stroker and the effects layer, plus
// the original 2.0 indicators (loading_bar, circular_progress, skeleton_rect,
// spinner_ring, bounce_dots, typing_indicator, pulse_dots).
//
// Every widget takes an id string; text after "##" is never drawn. Colour
// parameters left at k_color_auto pick the style default (text colour for
// spinners, PlotHistogram — or VgLoadingStyle::accent — for progress fills,
// FrameBg for tracks). Radius / thickness / size parameters of 0 derive from
// the current font size, as in 1.x.
// =============================================================================
#pragma once

#include "vangui/vangui.h"

#include <string_view>

namespace vg {

namespace detail {
/// Plain track + fill bar used by several modules (toasts, banners, data grid).
inline void progress_bar_prim(VgDrawList* dl, VgVec2 p_min, VgVec2 p_max, f32 fraction,
                              VgColor track_col, VgColor fill_col, f32 rounding = 2.0f) {
    if (!dl) return;
    if (fraction < 0.0f) fraction = 0.0f;
    if (fraction > 1.0f) fraction = 1.0f;
    dl->add_rect_filled(p_min, p_max, track_col, rounding);
    if (fraction > 0.0f) {
        const VgVec2 fill_max{p_min.x + (p_max.x - p_min.x) * fraction, p_max.y};
        dl->add_rect_filled(p_min, fill_max, fill_col, rounding);
    }
}
} // namespace detail

enum class VgSpinnerStyle : i32 {
    Arc = 0,     // growing/shrinking arc (the default spinner)
    Classic,     // fixed three-quarter arc turning at a steady rate
    Comet,       // arc with a fading tail
    Dots,        // ring of dots, brightness chasing round
    Bars,        // row of pulsing bars
    Pulse,       // rings rippling outward
    Typing,      // three bouncing dots
    Orbit,       // dots orbiting at different speeds
    DualRing,    // two arcs turning opposite ways
    Ring,        // indeterminate progress ring (with track)
    COUNT
};

enum class VgBusyState : i32 {
    Idle = 0,
    Busy,
    Success,
    Error,
};

struct VgSpinnerParams {
    VgSpinnerStyle style      = VgSpinnerStyle::Arc;
    f32            radius     = 0.0f;          // 0 = half the font size
    f32            thickness  = 0.0f;          // 0 = radius / 5
    VgColor        color      = k_color_auto;  // auto = text colour
    VgColor        color2     = k_color_auto;  // second colour (dual ring, orbit); auto = accent
    f32            speed      = 1.0f;
    bool           keep_space = true;          // reserve layout space while hidden (spinner_ex)
};

struct VgProgressRingParams {
    f32         radius        = 0.0f;          // 0 = font size
    f32         thickness     = 0.0f;          // 0 = radius / 6
    VgColor     color         = k_color_auto;  // auto = accent (PlotHistogram)
    VgColor     color_end     = k_color_auto;  // set: gradient along the arc
    VgColor     track_color   = k_color_auto;  // auto = FrameBg
    const char* format        = nullptr;       // centre label, e.g. "%.0f%%" (gets fraction*100)
    bool        indeterminate = false;         // also implied by fraction < 0
};

using VgSplashLogoFn = void (*)(VgDrawList* dl, VgVec2 min, VgVec2 max, f32 alpha, void* user);

struct VgSplashParams {
    const char*    title      = nullptr;
    const char*    subtitle   = nullptr;
    const char*    status     = nullptr;
    f32            progress   = -1.0f;         // < 0 = indeterminate
    VgColor        background = k_color_auto;  // auto = WindowBg, opaque
    VgColor        accent     = k_color_auto;  // auto = PlotHistogram
    f32            fade_out   = 0.35f;         // seconds
    VgSplashLogoFn draw_logo  = nullptr;
    void*          user_data  = nullptr;
};

struct VgLoadingStyle {
    VgColor accent      = k_color_auto;        // auto = PlotHistogram
    VgColor success     = VgColor(63, 185, 80, 255);
    VgColor error       = VgColor(248, 81, 73, 255);
    VgColor warning     = VgColor(210, 153, 34, 255);
    f32     overlay_dim = 0.6f;                // overlay background alpha
};

VG_API VgLoadingStyle& get_loading_style();

// --- Spinners ----------------------------------------------------------------
VG_API void spinner(std::string_view id, f32 radius = 0.0f, f32 thickness = 0.0f, VgColor color = k_color_auto, f32 speed = 1.0f);
VG_API void spinner_classic(std::string_view id, f32 radius = 0.0f, f32 thickness = 0.0f, VgColor color = k_color_auto, f32 speed = 1.0f);
VG_API void spinner_comet(std::string_view id, f32 radius = 0.0f, f32 thickness = 0.0f, VgColor color = k_color_auto, f32 speed = 1.0f);
VG_API void spinner_dots(std::string_view id, f32 radius = 0.0f, i32 count = 8, VgColor color = k_color_auto);
VG_API void spinner_bars(std::string_view id, VgVec2 size = {0, 0}, VgColor color = k_color_auto);
VG_API void spinner_pulse(std::string_view id, f32 radius = 0.0f, VgColor color = k_color_auto);
VG_API void typing_dots(std::string_view id, VgVec2 size = {0, 0}, VgColor color = k_color_auto);
VG_API void spinner_orbit(std::string_view id, f32 radius = 0.0f, VgColor color = k_color_auto, VgColor color2 = k_color_auto);
VG_API void spinner_dual_ring(std::string_view id, f32 radius = 0.0f, f32 thickness = 0.0f, VgColor color = k_color_auto, VgColor color2 = k_color_auto);
/// Fades/scales in while `busy`, out when it clears. Returns true while anything is drawn.
VG_API bool spinner_ex(std::string_view id, bool busy, const VgSpinnerParams& p = {});
/// Paints a spinner at `centre` without touching layout (for custom widgets).
VG_API void draw_spinner(VgDrawList* dl, VgVec2 centre, const VgSpinnerParams& p, f32 alpha = 1.0f);

// --- Progress ----------------------------------------------------------------
VG_API void indeterminate_bar(std::string_view id, VgVec2 size = {0, 0}, VgColor color = k_color_auto);
VG_API void progress_ring(std::string_view id, f32 fraction, f32 radius = 0.0f, f32 thickness = 0.0f, VgColor color = k_color_auto);
VG_API void progress_ring(std::string_view id, f32 fraction, const VgProgressRingParams& p);
VG_API void progress_bar_smooth(std::string_view id, f32 fraction, VgVec2 size = {0, 0}, const char* overlay = nullptr, VgColor color = k_color_auto);
VG_API void progress_bar_buffered(std::string_view id, f32 value, f32 buffer, VgVec2 size = {0, 0}, VgColor color = k_color_auto);
VG_API void progress_segments(std::string_view id, f32 value, i32 segments, VgVec2 size = {0, 0}, VgColor color = k_color_auto);
VG_API void countdown_ring(std::string_view id, f32 remaining, f32 total, f32 radius = 0.0f, f32 thickness = 0.0f, VgColor color = k_color_auto);

// --- Busy state --------------------------------------------------------------
VG_API void spinner_status(std::string_view id, VgBusyState state, f32 radius = 0.0f, VgColor color = k_color_auto);
/// A button that turns into a spinner / tick / cross. Returns true only when clicked while Idle.
VG_API VG_NODISCARD bool busy_button(std::string_view label, VgBusyState state, VgVec2 size = {0, 0});

// --- Skeletons ---------------------------------------------------------------
VG_API void skeleton(VgVec2 size = {0, 0}, f32 rounding = 4.0f);
VG_API void skeleton_text(i32 lines, f32 line_height = 0.0f);
VG_API void skeleton_circle(f32 radius = 0.0f);

// --- Overlays & splash -------------------------------------------------------
VG_API bool begin_loading_overlay(std::string_view id, bool busy);
VG_API void end_loading_overlay(const char* label = nullptr);
/// Dims the whole current window with a spinner while busy. Returns true while visible.
VG_API bool loading_overlay(std::string_view id, bool busy, const char* label = nullptr);
/// Full-viewport splash. Returns true while visible (including the fade-out).
VG_API bool splash_screen(std::string_view id, bool show, const VgSplashParams& p = {});

struct VgLoadingOverlayScope {
    bool        visible = false;
    const char* label   = nullptr;
    explicit VgLoadingOverlayScope(std::string_view id, bool busy, const char* lbl = nullptr) : label(lbl) {
        visible = begin_loading_overlay(id, busy);
    }
    ~VgLoadingOverlayScope() { end_loading_overlay(label); }
    explicit operator bool() const noexcept { return visible; }
    VgLoadingOverlayScope(const VgLoadingOverlayScope&) = delete;
    VgLoadingOverlayScope& operator=(const VgLoadingOverlayScope&) = delete;
};

// --- Original 2.0 indicators -------------------------------------------------
VG_API void pulse_dots(std::string_view label, f32 dot_radius = 3.0f, f32 spacing = 8.0f, VgColor color = k_color_auto);
VG_API void loading_bar(std::string_view label, VgVec2 size = {200, 4},
                        VgColor bar_color = k_color_auto, VgColor bg_color = k_color_auto);
VG_API void circular_progress(std::string_view label, f32 fraction, f32 radius = 16.0f,
                              f32 thickness = 3.0f, VgColor color = k_color_auto, VgColor bg_color = k_color_auto);
VG_API void skeleton_rect(VgVec2 size, f32 rounding = 4.0f);
VG_API void skeleton_circle_pulse(f32 radius);
VG_API void skeleton_text(f32 width = 200.0f, i32 lines = 3, f32 line_height = 14.0f);
VG_API void spinner_ring(std::string_view label, f32 radius = 12.0f, f32 thickness = 2.0f,
                         VgColor color = k_color_auto, VgColor bg_color = k_color_auto,
                         f32 speed = 1.0f);
VG_API void bounce_dots(std::string_view label, i32 dot_count = 3, f32 dot_radius = 3.0f,
                        f32 spacing = 8.0f, VgColor color = k_color_auto,
                        f32 bounce_height = 6.0f);
VG_API void typing_indicator(f32 dot_radius = 3.0f, f32 spacing = 6.0f, VgColor color = k_color_auto);

} // namespace vg
