// =============================================================================
// VanGUI 2.0 — Panels / views / gallery
// Copyright (c) 2026 TeamVanilla. All rights reserved.
// =============================================================================
#pragma once

#include "vangui/vangui.h"

#include <array>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace vg {

/// Framed, scrollable panel with a title row. Pair with panel_end().
VG_API bool panel_begin(std::string_view id, std::string_view title, VgVec2 size,
                        bool* open = nullptr);
VG_API void panel_end();

/// Tab strip; returns the newly selected index or -1.
VG_API i32 view_tabs(std::string_view id, const char* const* names, i32 count,
                     i32* current);

struct VgGalleryItem {
    std::string label;
    VgColor     color = k_color_auto;
    std::string tooltip;
};

/// Thumbnail grid; returns true when the selection changed.
VG_API bool gallery(std::string_view id, const VgGalleryItem* items, i32 count,
                    i32* selected, VgVec2 tile = {96.0f, 72.0f}, f32 width = 0.0f);

} // namespace vg
