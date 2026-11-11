// =============================================================================
// VanGUI 2.0 — plots, inline charts, gradients, array curves, timeline rows
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// The 1.x vangui_plot, vangui_charts, vangui_curve_editor (array + gradient
// API) and vangui_timeline entry points, with the same behaviour and defaults.
// Draw-list only; the caller owns all data.
//
//     if (vg::begin_plot("cpu", {0, 150}, 0, N, 0, 100)) {
//         vg::plot_values("load", history, N);
//         vg::plot_hline(80.0f);
//         vg::end_plot();
//     }
//     vg::sparkline("fps", fps, 64, {120, 24});
//     vg::gauge("disk", 0.42f, 36.0f);
// =============================================================================
#pragma once

#include "vangui/vangui.h"

namespace vg {

// ---- XY plot (1.x vangui_plot) ---------------------------------------------
/// Framed plot with a grid, min/max labels and a hover crosshair with a value
/// readout. size.x <= 0 fills the available width, size.y <= 0 is 140 px. One
/// plot is active at a time. Returns true; call end_plot() when it does.
VG_API bool begin_plot(std::string_view id, VgVec2 size, f32 x_min, f32 x_max, f32 y_min, f32 y_max);
VG_API void plot_xy(std::string_view label, const f32* xs, const f32* ys, i32 count, VgColor color = k_color_auto);
/// x = index.
VG_API void plot_values(std::string_view label, const f32* values, i32 count, VgColor color = k_color_auto);
VG_API void plot_hline(f32 y, VgColor color = k_color_auto);
VG_API void end_plot();

// ---- Inline charts (1.x vangui_charts) -------------------------------------
/// Minimal line trace, auto-scaled to the data range.
VG_API void sparkline(std::string_view id, const f32* values, i32 count, VgVec2 size, VgColor color = k_color_auto);
/// Bars growing from a zero baseline (1.x BarChart; the 2.0 bar_chart with
/// labels and a legend is in vg_charts.h).
VG_API void bar_chart(std::string_view id, const f32* values, i32 count, VgVec2 size, VgColor color);
/// Framed line with an explicit range (auto when v_max <= v_min).
VG_API void line_chart(std::string_view id, const f32* values, i32 count, VgVec2 size,
                       f32 v_min, f32 v_max, VgColor color = k_color_auto);
/// Radial gauge for a 0..1 fraction (270 degree sweep) with the value, or
/// `center_label`, in the middle.
VG_API void gauge(std::string_view id, f32 fraction, f32 radius, const char* center_label = nullptr,
                  VgColor color = k_color_auto);
/// Horizontal strip, each value mapped cool (low) to warm (high).
VG_API void heat_strip(std::string_view id, const f32* values, i32 count, VgVec2 size);

// ---- Array curves and gradients (1.x vangui_curve_editor) ------------------
struct VgCurvePoint   { f32 x = 0.0f, y = 0.0f; };
struct VgGradientStop { f32 t = 0.0f; VgVec4 color{1.0f, 1.0f, 1.0f, 1.0f}; };

/// Editable piecewise-linear curve over a caller-owned array. `count` is
/// in/out and the points stay sorted by x. Double-click empty space adds a
/// point, right-click a point removes it (two are always kept). Returns true
/// the frame a point is added, moved or removed.
VG_API bool curve_editor(std::string_view id, VgVec2 size, VgCurvePoint* points, i32* count, i32 max_points,
                         f32 x_min = 0.0f, f32 x_max = 1.0f, f32 y_min = 0.0f, f32 y_max = 1.0f,
                         VgColor color = k_color_auto);
/// Piecewise-linear sample, clamped to the end points.
VG_API VG_NODISCARD f32 curve_value(const VgCurvePoint* points, i32 count, f32 x) noexcept;

/// Editable colour gradient. Double-click the bar adds a stop, double-click a
/// marker opens a colour picker, right-click a marker removes it (two kept).
VG_API bool gradient_editor(std::string_view id, VgVec2 size, VgGradientStop* stops, i32* count, i32 max_stops);
VG_API void gradient_bar(std::string_view id, VgVec2 size, const VgGradientStop* stops, i32 count);
/// Colour at t in [0,1]; stops need not be sorted.
VG_API VG_NODISCARD VgVec4 gradient_sample(const VgGradientStop* stops, i32 count, f32 t) noexcept;

// ---- Timeline rows (1.x vangui_timeline) -----------------------------------
/// Ruler + playhead; `current_time` is scrubbed by dragging the ruler. Returns
/// true; call end_timeline() when it does.
VG_API bool begin_timeline(std::string_view id, VgVec2 size, f32 t_min, f32 t_max, f32* current_time);
/// One row of keyframes (times in [t_min, t_max]) over a caller-owned array.
/// Drag a key to move it, double-click the row to add one, right-click a key
/// to remove it. Returns true on change.
VG_API bool timeline_track(std::string_view name, f32* keys, i32* count, i32 max_keys);
VG_API void end_timeline();

} // namespace vg
