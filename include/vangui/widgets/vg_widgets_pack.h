// =============================================================================
// VanGUI 2.0 — Remaining extras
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

VG_API VG_NODISCARD bool segmented_control(std::string_view label, i32* current,
                                            const char* const items[], i32 count);
VG_API VG_NODISCARD bool rating(const char* label, i32* value, i32 max_value = 5);
VG_API void stat_card(const char* label, const char* value, const char* delta = nullptr,
                      bool positive = true);
VG_API void key_value(const char* key, const char* value);
VG_API void empty_state(const char* title, const char* message);
VG_API void chip(const char* text, VgColor color = k_color_auto, bool* removed = nullptr);
VG_API void timeline_item(const char* title, const char* time, const char* body,
                          bool last = false);

} // namespace vg
