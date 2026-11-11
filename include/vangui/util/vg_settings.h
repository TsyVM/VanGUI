// =============================================================================
// VanGUI 2.0 — Settings store (per context, INI-serialisable)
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

VG_API void settings_set(std::string_view key, std::string_view value);
VG_API VG_NODISCARD std::string settings_get(std::string_view key,
                                             std::string_view default_value = {});
VG_API void settings_set_float(std::string_view key, f32 value);
VG_API VG_NODISCARD f32  settings_get_float(std::string_view key, f32 default_value = 0.0f);
VG_API void settings_set_int(std::string_view key, i32 value);
VG_API VG_NODISCARD i32  settings_get_int(std::string_view key, i32 default_value = 0);
VG_API void settings_set_bool(std::string_view key, bool value);
VG_API VG_NODISCARD bool settings_get_bool(std::string_view key, bool default_value = false);
VG_API VG_NODISCARD bool settings_has(std::string_view key);
VG_API void settings_erase(std::string_view key);
VG_API void settings_clear();
VG_API VG_NODISCARD i32  settings_count() noexcept;

/// `key=value` lines; bounded parsing, malformed lines are ignored.
VG_API VG_NODISCARD std::string settings_to_string();
VG_API bool settings_from_string(std::string_view data);

} // namespace vg
