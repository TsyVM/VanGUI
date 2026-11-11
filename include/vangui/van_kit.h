// =============================================================================
// VanGUI 2.0 — van_kit.h (1.x include/vangui/van_kit.h)
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// In 1.x this was a generated amalgam of the header-only utilities: typed
// signals, undo stacks, the settings object, theme generation and the
// reflection editor. In 2.0 they are ordinary headers, so this file only
// gathers them under the names 1.x code looks for.
//
//   1.x                         2.0
//   VanSignal / VanConnection   vg::VgSignal / vg::VgConnection
//   VanUndoStack<T>             vg::VgUndoStack<T>
//   VanCommandStack             vg::VgCommandStack
//   VanSettings                 vg::VgSettings
//   GenerateTheme(accent, dark) vg::theme_generate_tokens(accent, dark)
//   van::Reflector / Inspect    vg::VgReflector / vg::inspect
//   VAN_REFLECT_BEGIN ...       VG_REFLECT_BEGIN ...
// =============================================================================
#pragma once

#include "vangui/vangui.h"
#include "vangui/util/vg_objects.h"
#include "vangui/style/vg_theme.h"

namespace vg {

/// 1.x GenerateTheme(): a token set from one accent colour.
VG_NODISCARD inline VgThemeTokenSet generate_theme(VgColor accent, bool dark = true) { return theme_generate_tokens(accent, dark); }

} // namespace vg
