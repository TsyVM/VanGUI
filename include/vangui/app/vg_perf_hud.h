// =============================================================================
// VanGUI 2.0 — Performance HUD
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

struct VgPerfStats {
    f32 frame_ms   = 0.0f;
    f32 average_ms = 0.0f;
    f32 min_ms     = 0.0f;
    f32 max_ms     = 0.0f;
    f32 fps        = 0.0f;
    u64 frames     = 0;
};

VG_API VG_NODISCARD VgPerfStats perf_stats();
VG_API void perf_hud(bool* open = nullptr);
/// The HUD's numbers and frame-time plot into the current window (1.x PerfHUDContents).
VG_API void perf_hud_contents();
VG_API void perf_hud_reset();

} // namespace vg
