// =============================================================================
// VanGUI 2.0 — Feedback widgets
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// 1:1 port of the 1.x vangui_feedback module: a count-up value, a Material
// ripple button, an elevated (lifting) button and a spring-animated
// drag-to-reorder list over an index permutation.
// =============================================================================
#pragma once

#include "vangui/vangui.h"

#include <span>
#include <string_view>

namespace vg {

/// Text that eases to `value` (0.5 s cubic-out) each time it changes.
VG_API void animated_value(std::string_view id, f32 value, const char* fmt = "%.0f");
/// A button with an ink ripple spreading from the press point.
VG_API VG_NODISCARD bool ripple_button(std::string_view label, VgVec2 size = {0, 0});
/// A button that rises with a soft shadow on hover and settles when pressed.
VG_API VG_NODISCARD bool elevated_button(std::string_view label, VgVec2 size = {0, 0});
/// Drag rows to reorder. `order` is a permutation of 0..count-1 indexing
/// `labels`; it is rewritten in place. Returns true on the frames it changes.
VG_API bool reorderable_list(std::string_view id, const char* const* labels, i32* order, i32 count);
VG_API bool reorderable_list(std::string_view id, std::span<const char* const> labels, std::span<i32> order);

} // namespace vg
