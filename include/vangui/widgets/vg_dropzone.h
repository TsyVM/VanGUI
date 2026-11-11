// =============================================================================
// VanGUI 2.0 — Drop zones / reorderable lists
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

struct VgDropEvent {
    std::string type;      // payload type that was accepted
    std::string data;      // copy of the payload bytes
};

/// A drop area that accepts drag-drop payloads of `payload_type` and copies
/// them into `out`. Highlights while a compatible payload hovers over it.
VG_API bool drop_zone(std::string_view id, VgVec2 size, const char* payload_type,
                      VgDropEvent* out = nullptr);

/// Drag rows to reorder them. Returns true on the frame the order changed.
VG_API bool reorder_list(std::string_view id, std::vector<std::string>& items,
                         VgVec2 size, i32* selected = nullptr);

} // namespace vg
