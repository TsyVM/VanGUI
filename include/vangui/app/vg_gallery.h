// =============================================================================
// VanGUI 2.0 — the Enhancement Suite gallery (1.x vangui_gallery)
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// Every loading indicator, the motion helpers, the draw-list effects, the
// vector strokes, the icon set, the feedback widgets, the everyday extras,
// the touch widgets and the gizmos, live, next to the knobs that drive them.
// It is where a change to the suite is looked at.
//
//     vg::show_enhance_gallery(&open);                         // a window with tabs
//     vg::show_gallery_section(vg::VgGallerySection::Icons);   // one section, in your own window
// =============================================================================
#pragma once

#include "vangui/vangui.h"

namespace vg {

enum class VgGallerySection : i32 {
    Loading = 0,   // spinners, progress, status, skeletons, overlay
    Motion,        // presence, springs, easing curves, transitions, stagger
    Effects,       // shadows, glow, gradients, opacity, clips, shimmer, backdrop blur
    Vector,        // caps and joins, fillets, dashes, draw-on, glow
    Icons,         // the set, styles, buttons, morphs, motion
    Feedback,      // toasts, snackbars, banners, toggles, ripples, reorder
    Everyday,      // small widgets, rolling numbers, cached regions
    Touch,         // pull to refresh, swipe rows, long press, pan / zoom canvas
    Gizmo,         // 3D and 2D transform handles, toolbar
    Count
};

/// All sections in one window with a tab per section.
VG_API void show_enhance_gallery(bool* p_open = nullptr);
/// One section into the current window. False for an invalid section.
VG_API bool show_gallery_section(VgGallerySection section);
/// "" for an invalid section.
VG_API VG_NODISCARD const char* get_gallery_section_name(VgGallerySection section) noexcept;
/// Every module is always compiled into 2.0, so this is true for every valid section.
VG_API VG_NODISCARD bool is_gallery_section_available(VgGallerySection section) noexcept;

} // namespace vg
