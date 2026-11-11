// =============================================================================
// VanGUI 2.0 — Curve editor / timeline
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

enum class VgCurveInterp : u8 { Step, Linear, Smooth };

struct VgCurveKey {
    f32           time  = 0.0f;
    f32           value = 0.0f;
    VgCurveInterp interp = VgCurveInterp::Linear;
};

struct VgCurve {
    std::string             name;
    std::vector<VgCurveKey> keys;
    VgColor                 color = k_color_auto;
};

VG_API VG_NODISCARD f32 curve_evaluate(const VgCurve& curve, f32 time) noexcept;

struct VgCurveEditorRange {
    f32 time_min  = 0.0f;
    f32 time_max  = 1.0f;
    f32 value_min = 0.0f;
    f32 value_max = 1.0f;
};

enum class VgCurveEditorFlags : u32 {
    None     = 0,
    ShowGrid = 1 << 0,
    ReadOnly = 1 << 1,
};

constexpr VgCurveEditorFlags operator|(VgCurveEditorFlags a, VgCurveEditorFlags b) noexcept {
    return static_cast<VgCurveEditorFlags>(static_cast<u32>(a) | static_cast<u32>(b));
}
constexpr bool has_flag(VgCurveEditorFlags f, VgCurveEditorFlags t) noexcept {
    return (static_cast<u32>(f) & static_cast<u32>(t)) != 0;
}

/// Drag keys (time + value), double-click to add, right-click to delete.
VG_API bool curve_editor(std::string_view id, VgCurve& curve, VgCurveEditorRange range,
                         VgVec2 size = {0, 0},
                         VgCurveEditorFlags flags = VgCurveEditorFlags::ShowGrid);

struct VgTimelineKey {
    f32  time = 0.0f;
    bool selected = false;
};

struct VgTimelineTrack {
    std::string                name;
    std::vector<VgTimelineKey> keys;
    bool                       muted = false;
};

struct VgTimeline {
    f32                        duration = 10.0f;
    f32                        playhead = 0.0f;
    bool                       playing  = false;
    std::vector<VgTimelineTrack> tracks;
};

enum class VgTimelineFlags : u32 { None = 0, ShowTracks = 1 << 0 };

constexpr VgTimelineFlags operator|(VgTimelineFlags a, VgTimelineFlags b) noexcept {
    return static_cast<VgTimelineFlags>(static_cast<u32>(a) | static_cast<u32>(b));
}
constexpr bool has_flag(VgTimelineFlags f, VgTimelineFlags t) noexcept {
    return (static_cast<u32>(f) & static_cast<u32>(t)) != 0;
}

/// Transport, draggable playhead and per-track keys (double-click adds,
/// right-click deletes, drag changes time).
VG_API bool timeline(std::string_view id, VgTimeline& timeline, VgVec2 size = {0, 0},
                     VgTimelineFlags flags = VgTimelineFlags::ShowTracks);

} // namespace vg
