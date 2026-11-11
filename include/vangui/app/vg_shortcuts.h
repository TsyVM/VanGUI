// =============================================================================
// VanGUI 2.0 — Shortcut registry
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

struct VgShortcutInfo {
    std::string id;
    std::string label;
    VgModFlags  mods = VgModFlags::None;
    VgKey       key  = VgKey::None;
    bool        enabled = true;
};

VG_API bool shortcut_register(std::string_view id, std::string_view label,
                              VgModFlags mods, VgKey key);
VG_API bool shortcut_unregister(std::string_view id);
VG_API bool shortcut_rebind(std::string_view id, VgModFlags mods, VgKey key);
VG_API VG_NODISCARD bool shortcut_triggered(std::string_view id);
VG_API VG_NODISCARD std::string shortcut_display(std::string_view id);
VG_API VG_NODISCARD i32 shortcut_count();
/// Id of another shortcut using the same chord, or an empty string.
VG_API VG_NODISCARD std::string shortcut_conflict(std::string_view id);

} // namespace vg
