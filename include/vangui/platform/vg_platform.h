// =============================================================================
// VanGUI 2.0 — Platform Backend Concept
// Copyright (c) 2026 TeamVanilla. All rights reserved.
// =============================================================================
#pragma once

#include "vangui/core/vg_types.h"
#include "vangui/core/vg_input_types.h"
#include <concepts>
#include <span>
#include <string_view>

namespace vg {

// ---------------------------------------------------------------------------
// VgPlatformConcept — compile-time polymorphic platform interface.
// ---------------------------------------------------------------------------
template <typename T>
concept VgPlatformConcept = requires(T platform, VgMouseCursor cursor) {
    { platform.init() }                     -> std::same_as<bool>;
    { platform.shutdown() }                 -> std::same_as<void>;
    { platform.new_frame() }                -> std::same_as<void>;
    { platform.poll_events() }              -> std::same_as<std::span<const VgEvent>>;
    { platform.get_display_size() }         -> std::same_as<VgVec2>;
    { platform.get_framebuffer_scale() }    -> std::same_as<VgVec2>;
    { platform.get_time_seconds() }         -> std::same_as<f64>;
    { platform.set_cursor(cursor) }         -> std::same_as<void>;
    { platform.set_clipboard_text(std::string_view{}) } -> std::same_as<void>;
    { platform.get_clipboard_text() }       -> std::convertible_to<std::string_view>;
};

} // namespace vg
