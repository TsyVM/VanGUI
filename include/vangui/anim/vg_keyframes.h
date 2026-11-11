// =============================================================================
// VanGUI 2.0 — Keyframe animation clips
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

struct VgKeyframe {
    f32        time  = 0.0f;
    f32        value = 0.0f;
    VgEaseType ease  = VgEaseType::OutCubic;
};

struct VgAnimTrack {
    std::string            name;
    std::vector<VgKeyframe> keys;
    f32                    value = 0.0f;
};

struct VgAnimClip {
    std::string             name;
    f32                     duration = 1.0f;
    f32                     time     = 0.0f;
    f32                     speed    = 1.0f;
    bool                    playing  = false;
    bool                    loop     = true;
    std::vector<VgAnimTrack> tracks;
};

/// Inserts (or replaces) a key at `time` and keeps the track sorted.
VG_API void anim_clip_add_key(VgAnimClip& clip, std::string_view track, f32 time, f32 value,
                              VgEaseType ease = VgEaseType::OutCubic);
/// Advances the playhead (wrapping when looping) and samples every track.
VG_API void anim_clip_update(VgAnimClip& clip, f32 dt);
VG_API void anim_clip_set_time(VgAnimClip& clip, f32 time);
VG_API VG_NODISCARD f32 anim_clip_value(const VgAnimClip& clip, std::string_view track,
                                        f32 fallback = 0.0f);
VG_API VG_NODISCARD bool anim_clip_finished(const VgAnimClip& clip) noexcept;
/// One row per track with keys and the playhead.
VG_API void anim_clip_draw(const VgAnimClip& clip, VgVec2 size = {0, 60});
/// Interactive editor: drag keys on time/value axes, add/delete, play/pause.
/// Returns true when the clip changed.
VG_API bool anim_clip_editor(VgAnimClip& clip, VgVec2 size = {0, 180});

} // namespace vg
