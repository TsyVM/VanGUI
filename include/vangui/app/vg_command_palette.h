// =============================================================================
// VanGUI 2.0 — Command palette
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

using VgCommandFn = std::function<void()>;

/// Register (or replace, by id) a command shown by command_palette_draw().
VG_API void command_palette_register(std::string_view id, std::string_view label,
                                     VgCommandFn fn, std::string_view category = {},
                                     std::string_view shortcut = {});
VG_API void command_palette_unregister(std::string_view id);
VG_API void command_palette_clear();
VG_API VG_NODISCARD i32  command_palette_count() noexcept;

VG_API void command_palette_open(std::string_view initial_query = {});
VG_API void command_palette_close();
VG_API void command_palette_toggle();
VG_API VG_NODISCARD bool command_palette_is_open() noexcept;

/// Ctrl+Shift+P by default. Pass VgKey::None to disable.
VG_API void command_palette_set_hotkey(VgModFlags mods, VgKey key);
VG_API void command_palette_set_hotkey_enabled(bool enabled);

/// Draws the palette (and handles its hotkey) when open. Call once per frame.
/// Returns true when a command was executed this frame.
VG_API VG_NODISCARD bool command_palette_draw();

} // namespace vg
