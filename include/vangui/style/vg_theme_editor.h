// =============================================================================
// VanGUI 2.0 — Visual theme editor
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

VG_API void theme_editor(bool* open = nullptr);
VG_API bool theme_preset_save(std::string_view name);
VG_API bool theme_preset_load(std::string_view name);

} // namespace vg
