// =============================================================================
// VanGUI 2.0 — i18n / touch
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

VG_API void i18n_set_locale(std::string_view locale);
VG_API VG_NODISCARD std::string_view i18n_locale() noexcept;
VG_API void i18n_add(std::string_view locale, std::string_view key, std::string_view text);
VG_API void i18n_clear();
VG_API VG_NODISCARD bool i18n_has(std::string_view key) noexcept;
/// Translated text for the current locale, falling back to English, then `key`.
VG_API VG_NODISCARD std::string tr(std::string_view key);
VG_API VG_NODISCARD i32 i18n_language_count();

struct VgTouchState {
    VgVec2 pos{};
    VgVec2 delta{};
    f32    scale = 1.0f;      // platform pinch events, 1.0 when unavailable
    i32    taps = 0;
    bool   tapped = false;
    bool   double_tapped = false;
    bool   dragging = false;
    bool   released = false;
};

/// Tap/drag/double-tap derived from the pointer over `area`.
VG_API VgTouchState touch_poll(std::string_view id, VgRect area);

} // namespace vg
