// =============================================================================
// VanGUI 2.0 — Inspector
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

/// Debug window: context/frame timing, draw-data counts, open windows, the ID
/// stack and navigation focus. Pass a bool* to get a close button.
VG_API void inspector(bool* open = nullptr);

} // namespace vg
