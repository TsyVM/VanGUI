// =============================================================================
// VanGUI 2.0 — Icon-font code-point table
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

VG_API void icon_font_add(std::string_view name, u32 codepoint);
VG_API VG_NODISCARD bool icon_font_lookup(std::string_view name, u32* codepoint = nullptr);
/// UTF-8 glyph for `name`, or an empty string when unknown.
VG_API VG_NODISCARD std::string icon_glyph(std::string_view name);
VG_API VG_NODISCARD i32 icon_font_count();
VG_API void icon_font_clear();

} // namespace vg
