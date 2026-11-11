// =============================================================================
// VanGUI 2.0 — shorthand helpers (1.x vangui_shorthand, vangui_widgets_pack)
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// One-line conveniences on top of the core API: key caps, spacers, badges,
// label + auto-picked editor, ask/confirm message boxes, debounce / throttle
// gates, a background-task helper with a busy overlay.
//
//     if (vg::button("Delete")) vg::ask_confirm("delete");
//     if (vg::confirm("delete", "Delete this item?")) do_delete();
//
//     vg::kbd("Ctrl", "Shift", "P");
//     vg::property("Gain", &gain, 0.0f, 2.0f);
//     if (vg::debounced("search", 0.25f, query_changed)) run_search(query);
// =============================================================================
#pragma once

#include "vangui/vangui.h"
#include "vangui/app/vg_notify.h"
#include "vangui/util/vg_thread.h"
#include "vangui/widgets/vg_forms.h"

#include <atomic>
#include <memory>
#include <string>

namespace vg {

// ---- Text and spacing -------------------------------------------------------
/// One key cap; kbd("Ctrl", "Shift", "P") draws caps joined by "+".
VG_API void kbd(std::string_view key);
inline void kbd(std::string_view a, std::string_view b) { kbd(a); same_line(0.0f, 2.0f); text_unformatted("+"); same_line(0.0f, 2.0f); kbd(b); }
inline void kbd(std::string_view a, std::string_view b, std::string_view c) { kbd(a, b); same_line(0.0f, 2.0f); text_unformatted("+"); same_line(0.0f, 2.0f); kbd(c); }
inline void kbd(std::string_view a, std::string_view b, std::string_view c, std::string_view d) { kbd(a, b, c); same_line(0.0f, 2.0f); text_unformatted("+"); same_line(0.0f, 2.0f); kbd(d); }
VG_API void centered_text(std::string_view text);
inline void spacer(f32 height = 4.0f) { dummy({1.0f, height}); }
inline void hspacer(f32 width = 4.0f) { dummy({width, 1.0f}); same_line(0.0f, 0.0f); }
/// Small coloured pill for status labels ("New", "Beta", counts).
VG_API void text_badge(std::string_view label, VgColor bg = VgColor(204, 127, 63, 255));
/// A button that toggles a bool and looks pressed while it is true.
VG_API bool toggle_button(std::string_view label, bool* v, VgVec2 size = {0, 0});
/// "Label   [widget]" on one line: labeled("Name", [&] { input_text("##n", name); });
template <class Fn>
void labeled(std::string_view label, Fn&& draw_widget, f32 label_width = 120.0f) {
    const f32 x0 = get_cursor_screen_pos().x;
    align_text_to_frame_padding();
    text_unformatted(label);
    same_line();
    set_cursor_screen_pos({x0 + (label_width > 0.0f ? label_width : 120.0f), get_cursor_screen_pos().y});
    draw_widget();
}

// ---- Label + auto-picked editor ---------------------------------------------
inline bool property(std::string_view label, bool* v) { return v && checkbox(label, v); }
inline bool property(std::string_view label, i32* v) { return v && drag_int(label, v); }
inline bool property(std::string_view label, f32* v) { return v && drag_float(label, v); }
inline bool property(std::string_view label, i32* v, i32 mn, i32 mx) { return v && slider_int(label, v, mn, mx); }
inline bool property(std::string_view label, f32* v, f32 mn, f32 mx) { return v && slider_float(label, v, mn, mx); }
inline bool property(std::string_view label, VgVec4* v) { return v && color_edit4(label, &v->x); }
inline bool property(std::string_view label, std::string& v) { return input_text(label, v); }
/// Synonym of property().
template <class... A> bool bind(std::string_view label, A&&... a) { return property(label, std::forward<A>(a)...); }

// ---- Toast shortcuts over vg_notify ------------------------------------------
/// Creates (notify_id 0) or updates a persistent toast with a progress bar and
/// returns its id. fraction < 0 hides the bar without dismissing the toast.
VG_API VgNotifyID toast_progress(VgNotifyID notify_id, f32 fraction, const char* fmt, ...) VG_FMTARGS(3);
inline void toast_dismiss(VgNotifyID notify_id) { dismiss_notification(notify_id); }

// ---- Ask / confirm message boxes ---------------------------------------------
/// Opens the box drawn by confirm()/prompt()/alert() with the same id. Call
/// once, from a button or event handler.
VG_API void open_message_box(std::string_view id);
inline void ask_confirm(std::string_view id) { open_message_box(id); }
inline void ask_yes_no(std::string_view id) { open_message_box(id); }
inline void ask_prompt(std::string_view id) { open_message_box(id); }
/// Draws the box while it is open. Call every frame; returns the answer on
/// the frame the user gives it, None otherwise.
VG_API VgDialogResult message_box_asked(std::string_view id, std::string_view message,
                                        VgDialogButtons buttons = VgDialogButtons::Ok);
/// Yes + No. True on the frame the user clicks Yes.
inline bool confirm(std::string_view id, std::string_view message) { return message_box_asked(id, message, VgDialogButtons::YesNo) == VgDialogResult::Yes; }
inline bool ask_yes_no(std::string_view id, std::string_view message) { return confirm(id, message); }
/// Ok + Cancel. True on the frame the user clicks Ok.
inline bool prompt(std::string_view id, std::string_view message) { return message_box_asked(id, message, VgDialogButtons::OkCancel) == VgDialogResult::Ok; }
/// Ok only. True on the frame it is dismissed with Ok.
inline bool alert(std::string_view id, std::string_view message) { return message_box_asked(id, message, VgDialogButtons::Ok) == VgDialogResult::Ok; }

// ---- Time gates ---------------------------------------------------------------
/// True once, after `delay_seconds` without another `changed_now == true` call.
VG_API bool debounced(std::string_view key, f32 delay_seconds, bool changed_now);
/// True at most once per `interval_seconds`.
VG_API bool throttled(std::string_view key, f32 interval_seconds);

/// Tray window for the live toasts: how many there are and a "Dismiss all" button.
VG_API void notification_center(std::string_view title = "Notifications", bool* open = nullptr);

// ---- Background task with a busy overlay --------------------------------------
/// One task at a time on a VgThreadPool, with the state the UI needs.
///     vg::VgAsyncTask load{pool};                       // a member of your view
///     if (vg::button("Load")) load.run([] { expensive(); });
///     load.draw_overlay("Loading model...");            // inside the window
///     if (load.just_finished()) on_loaded();
class VG_API VgAsyncTask {
public:
    explicit VgAsyncTask(VgThreadPool& pool) : pool_(&pool), state_(std::make_shared<State>()) {}
    VgAsyncTask(const VgAsyncTask&) = delete;
    VgAsyncTask& operator=(const VgAsyncTask&) = delete;
    /// Starts `work` on the pool. False (and nothing runs) while a task is
    /// still running or when the pool refuses it.
    bool run(std::function<void()> work);
    VG_NODISCARD bool is_running() const noexcept { return state_->running.load(std::memory_order_acquire); }
    /// True on the one call following completion, then false again.
    VG_NODISCARD bool just_finished() noexcept;
    /// Dims the current window with a spinner and `label` while the task runs.
    void draw_overlay(const char* label = "Working...");
private:
    struct State { std::atomic<bool> running{false}; std::atomic<bool> finished{false}; };
    VgThreadPool* pool_;
    std::shared_ptr<State> state_;       // shared with the worker: the task may outlive this object
};

} // namespace vg
