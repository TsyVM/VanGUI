// =============================================================================
// VanGUI 2.0 — Property grid / reflection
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

enum class VgPropType : u8 {
    Bool, Int, Float, Double, String, Color3, Color4, Vec2, Vec3, Enum
};

/// One reflected property. `data` points at the bound value; `type` says how
/// to read and edit it. v_max > v_min turns a numeric editor into a slider.
struct VgProperty {
    std::string        label;
    VgPropType         type   = VgPropType::Float;
    void*              data   = nullptr;
    f32                v_min  = 0.0f;
    f32                v_max  = 0.0f;
    f32                speed  = 1.0f;
    const char* const* items  = nullptr;   // Enum labels
    i32                item_count = 0;
    std::string        tooltip;
    bool               read_only = false;
    /// Optional custom editor; return true when it changed the value.
    std::function<bool()> custom;
};

/// Draws a two-column property grid. Returns true when any value changed.
VG_API bool property_grid(std::string_view id, VgProperty* properties,
                          i32 count, f32 label_width = 0.0f);

} // namespace vg
