// =============================================================================
// VanGUI 2.0 — Notifications (toasts)
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// 1:1 port of the 1.x vangui_notify module: a per-context ring of up to 64
// toasts (default 8 live), stacked in a screen corner with a spring, sliding
// and fading in, pausing while hovered, with a type glyph, close button,
// optional progress bar and a remaining-time line.
//
// The 2.0 toast_* helpers are thin wrappers over this module (toast() adds an
// optional bold title line). Notifications are rendered automatically at
// end_frame(); calling render_notifications() yourself earlier in the frame
// (e.g. to control z-order) is also fine — it runs at most once per frame.
// =============================================================================
#pragma once

#include "vangui/vangui.h"

#include <cstdarg>

namespace vg {

enum class VgNotifyType : i32 {
    None = 0,
    Info,
    Success,
    Warning,
    Error,
};

enum class VgNotifyPos : i32 {
    BottomRight = 0,   // default
    BottomLeft,
    TopRight,
    TopLeft,
};

using VgNotifyID = i32;
inline constexpr VgNotifyID k_notify_id_invalid = 0;

VG_API void set_notifications_pos(VgNotifyPos pos);
VG_API VG_NODISCARD VgNotifyPos get_notifications_pos();
VG_API void set_notifications_max_count(i32 max_count);   // clamped to 1..64
VG_API VG_NODISCARD i32 get_notifications_max_count();
VG_API void render_notifications();
VG_API void clear_notifications();
VG_API VG_NODISCARD i32 get_notification_count();          // entries still on screen (incl. fading out)

/// duration_ms <= 0 uses the default (3000 ms). Returns the new id (never 0).
VG_API VgNotifyID insert_notification(VgNotifyType type, f32 duration_ms, const char* fmt, ...) VG_FMTARGS(3);
VG_API VgNotifyID insert_notification_v(VgNotifyType type, f32 duration_ms, const char* fmt, va_list args) VG_FMTLIST(3);
/// 2.0 extension: a toast with a title line above the message (title may be null).
VG_API VgNotifyID insert_notification_titled(VgNotifyType type, f32 duration_ms, const char* title, const char* message);
VG_API void dismiss_notification(VgNotifyID id);
/// progress < 0 hides the bar; 0..1 shows it.
VG_API void set_notification_progress(VgNotifyID id, f32 progress);
VG_API VG_NODISCARD bool is_notification_active(VgNotifyID id);

VG_API VgNotifyID notify_info   (const char* fmt, ...) VG_FMTARGS(1);
VG_API VgNotifyID notify_success(const char* fmt, ...) VG_FMTARGS(1);
VG_API VgNotifyID notify_warning(const char* fmt, ...) VG_FMTARGS(1);
VG_API VgNotifyID notify_error  (const char* fmt, ...) VG_FMTARGS(1);

VG_API VgNotifyID notify_info_for   (f32 duration_ms, const char* fmt, ...) VG_FMTARGS(2);
VG_API VgNotifyID notify_success_for(f32 duration_ms, const char* fmt, ...) VG_FMTARGS(2);
VG_API VgNotifyID notify_warning_for(f32 duration_ms, const char* fmt, ...) VG_FMTARGS(2);
VG_API VgNotifyID notify_error_for  (f32 duration_ms, const char* fmt, ...) VG_FMTARGS(2);

VG_API VgNotifyID notify_info_v   (const char* fmt, va_list args) VG_FMTLIST(1);
VG_API VgNotifyID notify_success_v(const char* fmt, va_list args) VG_FMTLIST(1);
VG_API VgNotifyID notify_warning_v(const char* fmt, va_list args) VG_FMTLIST(1);
VG_API VgNotifyID notify_error_v  (const char* fmt, va_list args) VG_FMTLIST(1);

// --- 2.0 toast helpers (wrappers; durations in seconds) -----------------------
enum class VgToastType : u8 {
    Info,
    Success,
    Warning,
    Error
};

VG_API void toast_info(const char* msg, f32 dur = 3.0f);
VG_API void toast_success(const char* msg, f32 dur = 3.0f);
VG_API void toast_warning(const char* msg, f32 dur = 5.0f);
VG_API void toast_error(const char* msg, f32 dur = 5.0f);
VG_API void toast(VgToastType type, const char* title, const char* msg, f32 dur = 3.0f);
VG_API void render_toasts();   // = render_notifications()
VG_API void clear_toasts();    // = clear_notifications()

} // namespace vg
