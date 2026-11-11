// =============================================================================
// VanGUI 2.0 — application helpers ported from 1.x
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
//   VgConsole            1.x VanConsole (a log window the app owns)
//   VgRepl               1.x VanRepl (command line with history and completion)
//   VgToolbar            1.x vgu::Toolbar (overflow menu when it does not fit)
//   VgHexEditor          1.x VanHexEditor (memory viewer object)
//   data_grid(model)     1.x DataGrid(VanDataGridModel): filter, sort, select
//   actions::            1.x VanGui::Actions registry
//   chord shortcuts      1.x RegisterShortcut / DispatchShortcuts
//   file drops           1.x vgu::NotifyFilesDropped / DropZone
//   file dialogs         1.x GetOpenFileName / GetSaveFileName
//   rich_text_tagged     1.x RichText ("<b>", "<c=RRGGBB>", ...)
//   thread_pool_*        1.x InitThreadPool / Async / PostToMainThread
//   enhance helpers      1.x vangui_enhance.h
//
// The context-scoped console (console_log), the palette (command_palette_*)
// and the id-based shortcuts (shortcut_register) are the 2.0-native versions
// and are unchanged.
// =============================================================================
#pragma once

#include "vangui/vangui.h"
#include "vangui/app/vg_command_palette.h"
#include "vangui/util/vg_thread.h"
#include "vangui/widgets/vg_data_grid.h"
#include "vangui/widgets/vg_forms.h"
#include "vangui/widgets/vg_hex_editor.h"

#include <cstdarg>
#include <functional>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace vg {

// ---------------------------------------------------------------------------
// Console
// ---------------------------------------------------------------------------
enum class VgLogLevel : u8 { Trace = 0, Debug, Info, Warn, Error, Count };

/// A filterable log view. Lines are kept up to k_max_lines; the oldest are
/// dropped first. Not thread-safe: log from the UI thread (or post to it).
class VG_API VgConsole {
public:
    static constexpr usize k_max_lines = 100000;
    static constexpr usize k_max_line_bytes = 4096;

    VgConsole();
    ~VgConsole();
    VgConsole(VgConsole&&) noexcept;
    VgConsole& operator=(VgConsole&&) noexcept;
    VgConsole(const VgConsole&) = delete;
    VgConsole& operator=(const VgConsole&) = delete;

    void clear();
    void add_log(VgLogLevel level, const char* fmt, ...) VG_FMTARGS(3);
    void add_log_v(VgLogLevel level, const char* fmt, va_list args);
    void add_log_text(VgLogLevel level, std::string_view text);
    VG_NODISCARD usize line_count() const noexcept;

    /// A window with the console in it.
    void draw(std::string_view title, bool* p_open = nullptr);
    /// The console into the current window.
    void draw_contents();

    bool auto_scroll = true;
    bool show_level[static_cast<usize>(VgLogLevel::Count)] = {true, true, true, true, true};
    f32  row_min_height = 0.0f;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

// ---------------------------------------------------------------------------
// REPL
// ---------------------------------------------------------------------------
using VgReplExecFn = std::function<void(std::string_view line)>;

/// Scrolling output plus an input line with history (Up / Down) and Tab
/// completion. Output, history and the input line are all bounded.
class VG_API VgRepl {
public:
    static constexpr usize k_max_output = 10000;
    static constexpr usize k_max_history = 1000;
    static constexpr usize k_max_input_bytes = 4096;

    VgRepl();
    ~VgRepl();
    VgRepl(VgRepl&&) noexcept;
    VgRepl& operator=(VgRepl&&) noexcept;
    VgRepl(const VgRepl&) = delete;
    VgRepl& operator=(const VgRepl&) = delete;

    void add_output(const char* fmt, ...) VG_FMTARGS(2);
    void add_output_v(const char* fmt, va_list args);
    void add_output_text(std::string_view text);
    void clear();
    /// Words offered by Tab (copied).
    void set_completions(std::span<const char* const> words);
    void set_completions(const std::vector<std::string>& words);
    VG_NODISCARD usize output_count() const noexcept;
    VG_NODISCARD usize history_count() const noexcept;

    /// Draws the console; `on_exec` receives each line the user enters.
    void draw(std::string_view id, VgVec2 size, const VgReplExecFn& on_exec);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

// ---------------------------------------------------------------------------
// Toolbar
// ---------------------------------------------------------------------------

/// A row of buttons, toggles, labels and separators. What does not fit moves
/// into a ">>" overflow menu. Build it and render() it each frame:
///
///     vg::VgToolbar tb("main");
///     tb.button("New", [&] { new_doc(); });
///     tb.toggle("Grid", &show_grid);
///     tb.sep();
///     tb.text("Zoom 100%");
///     tb.render();
class VG_API VgToolbar {
public:
    static constexpr usize k_max_items = 256;

    explicit VgToolbar(std::string_view id);
    void button(std::string_view label, std::function<void()> run);
    void toggle(std::string_view label, bool* value);
    void text(std::string_view text);
    void sep();
    void render();
    VG_NODISCARD usize item_count() const noexcept { return items_.size(); }

private:
    enum class Kind : u8 { Button, Toggle, Sep, Text };
    struct Item {
        Kind kind = Kind::Button;
        std::string label;
        std::function<void()> run;
        bool* value = nullptr;
        f32 width = 0.0f;
    };
    void draw_item(Item& item);
    std::string id_;
    std::vector<Item> items_;
};

// ---------------------------------------------------------------------------
// Hex editor object
// ---------------------------------------------------------------------------
struct VG_API VgHexEditor {
    static constexpr usize k_none = static_cast<usize>(-1);

    bool  read_only = false;
    i32   cols = 16;
    bool  show_ascii = true;
    bool  show_address = true;
    usize highlight_min = k_none;        // [min, max) is tinted when max > min
    usize highlight_max = k_none;
    VgHexEditorState state;              // caret and selection

    /// The editor into the current window (fills the remaining space).
    /// Returns true when a byte changed.
    bool draw_contents(void* mem, usize size, usize base_display_addr = 0);
    /// A window with the editor in it.
    bool draw(std::string_view title, void* mem, usize size, bool* p_open = nullptr, usize base_display_addr = 0);
};

// ---------------------------------------------------------------------------
// Model-driven data grid
// ---------------------------------------------------------------------------
struct VgDataGridModel {
    std::function<i32()> row_count;
    /// Fill `out` with the text of one cell (it arrives empty).
    std::function<void(i32 row, i32 column, std::string& out)> get_cell;
};

/// A read-only grid over a model: a filter box, sortable columns (numbers
/// sort as numbers when a whole column is numeric), row selection. Returns the
/// model row clicked this frame, or -1. At most k_data_grid_max_rows rows are
/// shown.
inline constexpr i32 k_data_grid_max_rows = 1 << 22;
VG_API i32 data_grid(std::string_view id, std::span<const VgDataGridColumn> columns, const VgDataGridModel& model,
                     VgVec2 size = {0, 0}, i32* selected_row = nullptr);

// ---------------------------------------------------------------------------
// Key chords, actions and chord shortcuts
// ---------------------------------------------------------------------------
struct VgKeyChord {
    VgModFlags mods = VgModFlags::None;
    VgKey      key = VgKey::None;
    VG_NODISCARD constexpr bool valid() const noexcept { return key != VgKey::None; }
    constexpr bool operator==(const VgKeyChord&) const noexcept = default;
};

/// "Ctrl+Shift+S", "Cmd+K", "Alt+F4", "Ctrl+PageUp" ... (case-insensitive).
/// An unknown token or a chord without a key gives an invalid chord.
VG_API VG_NODISCARD VgKeyChord parse_shortcut(std::string_view text) noexcept;
/// "Ctrl+Shift+S" for display (1.x GetShortcutLabel).
VG_API VG_NODISCARD std::string get_shortcut_label(VgKeyChord chord);
VG_API VG_NODISCARD bool is_key_chord_pressed(VgKeyChord chord, bool repeat = false) noexcept;
/// Routed shortcut from text: if (vg::shortcut("Ctrl+S")) save();
inline bool shortcut(std::string_view chord, VgInputFlags flags = VgInputFlags::None) noexcept {
    const VgKeyChord c = parse_shortcut(chord);
    return c.valid() && shortcut(c.mods, c.key, flags);
}

struct VgAction {
    std::string id;                  // required, unique
    std::string label;
    std::string category;
    std::string icon;
    std::string shortcut;            // parsed with parse_shortcut()
    std::function<void()> run;
    bool enabled = true;
};

namespace actions {
inline constexpr usize k_max_actions = 4096;
/// Adds the action, or replaces the one with the same id. False when the id
/// is empty or the registry is full.
VG_API bool register_action(const VgAction& action);
/// Runs it. False when unknown, disabled or without a callback.
VG_API bool invoke(std::string_view id);
VG_API void set_enabled(std::string_view id, bool enabled);
/// Valid until the registry changes.
VG_API VG_NODISCARD const VgAction* find(std::string_view id);
VG_API VG_NODISCARD i32 count();
VG_API VG_NODISCARD const VgAction* at(i32 index);
VG_API void clear();
/// Runs every enabled action whose shortcut was pressed this frame. Call once
/// a frame. Ignored while a text field has the keyboard.
VG_API void process_shortcuts();
} // namespace actions

inline constexpr usize k_max_chord_shortcuts = 256;
/// A chord bound to a callback; it is also listed in the command palette
/// under `name`. False when the chord is invalid, the callback is empty or
/// the table is full.
VG_API bool register_shortcut(VgKeyChord chord, std::string_view name, std::function<void()> action);
VG_API void clear_shortcuts();
/// Runs the callbacks of the chords pressed this frame. Call once a frame.
VG_API void dispatch_shortcuts();
VG_API VG_NODISCARD i32 chord_shortcut_count();

// ---------------------------------------------------------------------------
// Command palette, 1.x spelling
// ---------------------------------------------------------------------------
struct VgCommand {
    std::string name;                // shown and matched
    std::string keywords;            // extra search terms
    std::function<void()> action;
};
VG_API void register_command(const VgCommand& command);
inline void clear_commands() { command_palette_clear(); }
inline void open_command_palette() { command_palette_open(); }
inline void close_command_palette() { command_palette_close(); }
VG_NODISCARD inline bool is_command_palette_open() { return command_palette_is_open(); }
inline void render_command_palette() { (void)command_palette_draw(); }

// ---------------------------------------------------------------------------
// Files dropped on the window
// ---------------------------------------------------------------------------
inline constexpr usize k_max_dropped_files = 128;
inline constexpr usize k_max_dropped_path_bytes = 32768;
/// Call from the platform's file-drop event (WM_DROPFILES, SDL_EVENT_DROP_FILE,
/// glfwSetDropCallback, ...) with UTF-8 paths. Replaces an earlier pending drop.
VG_API void notify_files_dropped(std::span<const std::string_view> paths);
VG_API void notify_files_dropped(const char* const* paths, i32 count);
VG_API VG_NODISCARD bool has_pending_drop();
/// A dashed target area. True on the frame files were dropped while the mouse
/// was over it; `out_paths` then holds them and the pending drop is consumed.
VG_API bool drop_zone_files(std::string_view label, std::vector<std::string>& out_paths, VgVec2 size = {0, 0});

// ---------------------------------------------------------------------------
// File dialogs (an in-app browser, as in 1.x; no OS dialog is opened)
// ---------------------------------------------------------------------------

/// Call every frame while the dialog should be up. Holds the chosen path once
/// the user confirms; otherwise the error is VgDialogResult::None (still open)
/// or VgDialogResult::Cancel. `filters` names one extension: "*.txt", ".txt"
/// or "txt".
VG_API VG_NODISCARD vg::expected<std::string, VgDialogResult> get_open_file_name(std::string_view filters = {});
VG_API VG_NODISCARD vg::expected<std::string, VgDialogResult> get_save_file_name(std::string_view default_name = {},
                                                                                 std::string_view filters = {});

// ---------------------------------------------------------------------------
// Tagged rich text
// ---------------------------------------------------------------------------

/// One line of text with inline tags: <b> <i> <u> <code> <c=RRGGBB> and their
/// closing forms (</c> restores the colour). Unknown tags are skipped.
VG_API void rich_text_tagged(std::string_view tagged);
/// Size of the text with the tags removed.
VG_API VG_NODISCARD VgVec2 calc_rich_text_size(std::string_view tagged);

// ---------------------------------------------------------------------------
// Default thread pool (1.x InitThreadPool / Async / PostToMainThread)
// ---------------------------------------------------------------------------

/// Starts the context's default pool (threads == 0: one per hardware thread).
/// Calling it again while one is running does nothing. The pool is shut down
/// with the context.
VG_API void thread_pool_init(u32 threads = 0);
VG_API void thread_pool_shutdown();
VG_API VG_NODISCARD bool thread_pool_running();
VG_API VG_NODISCARD i32 thread_pool_size();
/// Jobs waiting or running on the default pool.
VG_API VG_NODISCARD i32 thread_pool_pending();
/// The default pool, or nullptr before thread_pool_init().
VG_API VG_NODISCARD VgThreadPool* thread_pool();
/// Work on the default pool (started on first use). The work must not call
/// vg:: functions; `on_complete` runs on the UI thread at a later new_frame().
VG_API bool thread_async(std::function<void()> work);
VG_API bool thread_async(std::function<void()> work, std::function<void()> on_complete);
template <class T>
bool thread_async(std::function<T()> work, std::function<void(T)> on_complete) {
    thread_pool_init();
    VgThreadPool* pool = thread_pool();
    return pool && pool->async<T>(std::move(work), std::move(on_complete));
}
template <class T>
VG_NODISCARD VgFuture<T> thread_async_future(std::function<T()> work) {
    thread_pool_init();
    VgThreadPool* pool = thread_pool();
    return pool ? pool->async_future<T>(std::move(work)) : VgFuture<T>();
}
/// 1.x spellings of the task-queue calls.
inline void post_to_main_thread(std::function<void()> fn) { thread_post(std::move(fn)); }
inline void drain_main_thread_queue() { (void)thread_drain(); }
VG_NODISCARD inline i32 pending_main_thread_callbacks() { return thread_pending(); }

// ---------------------------------------------------------------------------
// 1.x vangui_enhance.h
// ---------------------------------------------------------------------------

/// 2.0 drains the task queue and advances theme transitions inside
/// new_frame(); what is left of the 1.x call is the file polling.
VG_API void new_frame_extras();
/// 2.0 draws toasts and snackbars itself at end_frame(); this draws the
/// command palette.
VG_API void render_extras();
/// Tween pool, icon cache and thread-pool counters.
VG_API void show_enhance_metrics(bool* p_open = nullptr);
/// True while an animation runs or a completion is waiting: a backend that
/// sleeps between events should draw another frame.
VG_API VG_NODISCARD bool enhance_wants_redraw();

} // namespace vg
