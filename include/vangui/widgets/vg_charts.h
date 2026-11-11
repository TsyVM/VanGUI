// =============================================================================
// VanGUI 2.0 — Charts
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

VG_API void bar_chart(std::string_view label, const f32* values, i32 count,
                      VgVec2 size = {0, 120}, f32 max_value = 0.0f);
VG_API void pie_chart(std::string_view label, const f32* values, i32 count,
                      VgVec2 size = {0, 140});
/// `points.x` is normalised to [0,1]; `points.y` uses min/max (auto when equal).
VG_API void scatter_chart(std::string_view label, const VgVec2* points, i32 count,
                          VgVec2 size = {0, 140}, f32 min_value = 0.0f, f32 max_value = 0.0f);
/// Line chart with value tweening, a min/max legend and hover readout. The
/// label doubles as the tween state key.
VG_API void line_chart(std::string_view label, const f32* values, i32 count,
                       VgVec2 size = {0, 150}, bool animated = true);

} // namespace vg
