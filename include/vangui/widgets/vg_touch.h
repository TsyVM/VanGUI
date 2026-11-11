// =============================================================================
// VanGUI 2.0 — touch and gesture widgets (1.x vangui_touch)
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// Pull-to-refresh, swipe rows, long press and a pannable / zoomable canvas.
// They work with the mouse as well as with touch (the first finger is the
// primary pointer). touch_poll() for raw taps and drags is in text/vg_i18n.h.
// =============================================================================
#pragma once

#include "vangui/vangui.h"

namespace vg {

/// What a swipe reveals: `leading` sits on the left (swipe right), `trailing`
/// on the right (swipe left).
struct VgSwipeAction {
    const char* label = nullptr;         // nullptr = no action on that side
    VgColor     color = k_color_auto;    // auto: green leading, red trailing
};
enum class VgSwipe : u8 { None = 0, Leading, Trailing };

/// A pannable, zoomable view. `offset` and `zoom` are yours to keep between
/// frames; `origin` is set by begin_canvas().
struct VgCanvasView {
    VgVec2 offset{0.0f, 0.0f};           // canvas point shown at the canvas' top-left corner
    f32    zoom = 1.0f;
    VgVec2 origin{0.0f, 0.0f};
    VG_NODISCARD VgVec2 to_screen(VgVec2 p) const noexcept { return {origin.x + (p.x - offset.x) * zoom, origin.y + (p.y - offset.y) * zoom}; }
    VG_NODISCARD VgVec2 to_canvas(VgVec2 s) const noexcept { const f32 z = zoom != 0.0f ? zoom : 1.0f; return {offset.x + (s.x - origin.x) / z, offset.y + (s.y - origin.y) / z}; }
};

/// Call first inside the scrollable window or child. Pulled down past the top
/// by `threshold` pixels (0 = 4 lines) and released, it returns true once and
/// sets *refreshing; while *refreshing stays true a spinner row is shown.
///     if (vg::pull_to_refresh("inbox", &loading)) start_reload();
VG_API bool pull_to_refresh(std::string_view id, bool* refreshing, f32 threshold = 0.0f);
/// A row that can be swiped. Draw its contents between begin and end; they
/// slide with the pointer and the action colour shows behind them. Past 40% of
/// the width on release, end_swipe_row() returns which side fired (the row
/// springs back either way). A sideways drag takes over any press on the row.
VG_API void begin_swipe_row(std::string_view id, const VgSwipeAction& leading = {}, const VgSwipeAction& trailing = {});
VG_API VgSwipe end_swipe_row();
/// The last item has been held for `seconds` without moving: true once, and
/// its press is cancelled so letting go does not also click it.
VG_API bool is_item_long_pressed(f32 seconds = 0.5f);
/// begin_popup_context_item() that a long press opens too.
VG_API bool begin_popup_context_item_touch(const char* str_id = nullptr);
/// A canvas of `size` (0 = the space left). Drag to pan (it keeps drifting
/// after a flick), wheel or pinch to zoom about the pointer. Draw with
/// view->to_screen(). Returns true when visible; ALWAYS call end_canvas().
VG_API bool begin_canvas(std::string_view id, VgCanvasView* view, VgVec2 size = {0, 0}, f32 min_zoom = 0.1f,
                         f32 max_zoom = 8.0f, bool grid = true);
VG_API void end_canvas();
/// A two-finger pinch reported by the platform (Android MotionEvent,
/// WM_GESTURE): the scale since the previous event, about `centre` (screen).
/// The hovered canvas takes it next frame.
VG_API void add_pinch_event(f32 scale, VgVec2 centre);

} // namespace vg
