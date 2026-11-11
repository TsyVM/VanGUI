// =============================================================================
// VanGUI 2.0 — Banners / feedback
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

enum class VgBannerType : u8 { Info, Success, Warning, Error };

/// Queue a dismissible banner at the top of the viewport (banner_draw()).
VG_API void banner_show(VgBannerType type, std::string_view message,
                        f32 duration = 4.0f, bool dismissible = true);
VG_API void banner_clear();
VG_API VG_NODISCARD i32  banner_count() noexcept;
/// Draw queued banners as an overlay. Returns true when one was dismissed.
VG_API VG_NODISCARD bool banner_draw();

/// Inline banner inside the current window. Set *p_open = false to dismiss.
/// Returns false on the frame it is dismissed.
VG_API VG_NODISCARD bool banner(VgBannerType type, std::string_view title,
                                std::string_view message, bool* p_open = nullptr);

// --- 1.x Banner / Snackbar ---------------------------------------------------
/// Inline full-width banner (1.x Banner): tinted background, accent stripe,
/// type glyph, optional action button (returns true when pressed) and an
/// optional close button that clears *p_open.
VG_API VG_NODISCARD bool banner(std::string_view id, VgBannerType type, const char* text,
                                const char* action_label = nullptr, bool* p_open = nullptr);
/// Queue a bottom-centre snackbar (max 6, oldest dropped). duration <= 0 -> 4 s.
VG_API i32  snackbar(const char* text, const char* action_label = nullptr, f32 duration = 4.0f);
VG_API void dismiss_snackbar(i32 id);
/// Draws the snackbars (once per frame; also called automatically at end_frame).
/// Returns the id whose action button was clicked this frame, or -1.
VG_API i32  render_snackbars();
VG_API VG_NODISCARD i32 snackbar_count() noexcept;

} // namespace vg
