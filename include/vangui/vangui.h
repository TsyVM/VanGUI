// =============================================================================
// VanGUI 2.0 — Public API (Master Include)
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// VanGUI is an original immediate-mode GUI framework written from scratch
// in C++23 by TeamVanilla. No third-party GUI library code is used.
//
// Subsystem layout:
//   vangui/core/      — config, types, allocator, math, input, style
//   vangui/draw/      — draw lists, commands, vertices
//   vangui/text/      — font atlas, TrueType parser, text layout
//   vangui/platform/  — platform & renderer backend concepts
// =============================================================================
#pragma once

// ---------------------------------------------------------------------------
// Core subsystem
// ---------------------------------------------------------------------------
#include "vangui/core/vg_config.h"
#include "vangui/core/vg_types.h"
#include "vangui/core/vg_math.h"
#include "vangui/core/vg_allocator.h"
#include "vangui/core/vg_input_types.h"
#include "vangui/core/vg_style_types.h"

// ---------------------------------------------------------------------------
// Draw subsystem
// ---------------------------------------------------------------------------
#include "vangui/draw/vg_draw.h"

// ---------------------------------------------------------------------------
// Text subsystem
// ---------------------------------------------------------------------------
#include "vangui/text/vg_font.h"

// ---------------------------------------------------------------------------
// Platform subsystem (backend concepts)
// ---------------------------------------------------------------------------
// NOTE: Platform/renderer backends are opt-in. These headers define the
//       concepts that backends must satisfy; the concrete implementations
//       live under backends/<name>/.

#include <cstdarg>
#include <functional>
#include <string>
#include <string_view>
#include <span>
#include "vangui/core/vg_expected.h"
#include <memory>
#include <ranges>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace vg {

// ---------------------------------------------------------------------------
// Forward declarations
// ---------------------------------------------------------------------------
struct VgContext;
struct VgWindow;

// Bit operators + has_flag() for a u32 flag enum. has_flag() is true when
// every bit of `test` is set.
#define VG_FLAGS_ENUM(E) \
    constexpr E operator|(E a, E b) noexcept { return static_cast<E>(static_cast<u32>(a) | static_cast<u32>(b)); } \
    constexpr E operator&(E a, E b) noexcept { return static_cast<E>(static_cast<u32>(a) & static_cast<u32>(b)); } \
    constexpr E operator~(E a) noexcept { return static_cast<E>(~static_cast<u32>(a)); } \
    constexpr E& operator|=(E& a, E b) noexcept { a = a | b; return a; } \
    constexpr E& operator&=(E& a, E b) noexcept { a = a & b; return a; } \
    constexpr bool has_flag(E flags, E test) noexcept { return (static_cast<u32>(flags) & static_cast<u32>(test)) == static_cast<u32>(test) && static_cast<u32>(test) != 0; }

/// Default color argument meaning "use the current theme" (fully transparent).
inline constexpr VgColor k_color_auto{0u};

/// Item flags for push_item_flag(). Each bit applies to the items submitted
/// while it is pushed; the innermost push of a bit wins.
inline constexpr u32 k_item_flag_disabled             = 1u << 0;  // greyed out, no input
inline constexpr u32 k_item_flag_no_tab_stop          = 1u << 1;  // Tab / Shift+Tab skip it
inline constexpr u32 k_item_flag_no_nav               = 1u << 2;  // keyboard / gamepad nav skips it
inline constexpr u32 k_item_flag_no_nav_default_focus = 1u << 3;  // never the first auto-focused item
inline constexpr u32 k_item_flag_button_repeat        = 1u << 4;  // buttons fire repeatedly while held
inline constexpr u32 k_item_flag_auto_close_popups    = 1u << 5;  // selecting closes the popup (default on)
inline constexpr u32 k_item_flag_allow_duplicate_id   = 1u << 6;  // no ID-conflict warning for this item
/// The bits in effect when nothing is pushed.
inline constexpr u32 k_item_flags_default = k_item_flag_auto_close_popups;

/// Typed form of the k_item_flag_* bits: push_item_flag(VgItemFlags::NoNav, true).
enum class VgItemFlags : u32 {
    None              = 0,
    Disabled          = k_item_flag_disabled,
    NoTabStop         = k_item_flag_no_tab_stop,
    NoNav             = k_item_flag_no_nav,
    NoNavDefaultFocus = k_item_flag_no_nav_default_focus,
    ButtonRepeat      = k_item_flag_button_repeat,
    AutoClosePopups   = k_item_flag_auto_close_popups,
    AllowDuplicateId  = k_item_flag_allow_duplicate_id,
};
VG_FLAGS_ENUM(VgItemFlags)

/// Flags for invisible_button() and button_behavior().
enum class VgButtonFlags : u32 {
    None                 = 0,
    MouseButtonRight     = 1 << 0,   // react to the right button
    MouseButtonMiddle    = 1 << 1,   // react to the middle button
    PressedOnClick       = 1 << 2,   // fire on mouse down instead of release
    PressedOnDoubleClick = 1 << 3,
    Repeat               = 1 << 4,   // fire repeatedly while held
    NoKeyboardFocus      = 1 << 5,   // clicking does not focus the window
    AllowOverlap         = 1 << 6,
    FlattenChildren      = 1 << 7,
    MouseButtonLeft      = 1 << 8,   // react to the left button (the default when no button is named)
    EnableNav            = 1 << 9,   // accepted for 1.x code; buttons are always navigable
};
VG_FLAGS_ENUM(VgButtonFlags)

// ---------------------------------------------------------------------------
// Context creation / destruction
// ---------------------------------------------------------------------------

/// Owning handle for a context. The deleter lives in the library, so user
/// code never needs the (internal) definition of VgContext.
struct VG_API VgContextDeleter { void operator()(VgContext* ctx) const noexcept; };
using VgContextPtr = std::unique_ptr<VgContext, VgContextDeleter>;

/// Create a new VanGUI context; becomes current if none is. Throws
/// std::bad_alloc on allocation failure.
VG_API VG_NODISCARD VgContextPtr create_context();
/// Context that uses `shared_font_atlas` instead of its own (several contexts,
/// one set of glyphs). The atlas must outlive every context using it, and
/// those contexts share its render scale.
VG_API VG_NODISCARD VgContextPtr create_context(VgFontAtlas* shared_font_atlas);

/// Get the current thread-local context (set by set_current_context).
VG_API VG_NODISCARD VgContext* get_current_context() noexcept;

/// Set the current thread-local context.
VG_API void set_current_context(VgContext* ctx) noexcept;

/// Release a context's subsystem state and detach it (nullptr = current).
/// Memory is owned by the unique_ptr from create_context(); this never frees it.
VG_API void destroy_context(VgContext* ctx = nullptr);

// ---------------------------------------------------------------------------
// Frame lifecycle
// ---------------------------------------------------------------------------

/// Begin a new frame. Call after platform.new_frame() and feeding input.
VG_API void new_frame();

/// End the current frame and build draw data.
VG_API void end_frame();

/// Render — finalizes draw data. Call get_draw_data() after this.
VG_API void render();

/// Get the draw data for the current frame. Valid until next new_frame().
VG_API VG_NODISCARD const VgDrawData* get_draw_data() noexcept;

// ---------------------------------------------------------------------------
// Input feeding (called by platform backends)
// ---------------------------------------------------------------------------

/// Feed a batch of events into the context. Called between new_frame() calls.
VG_API void feed_events(std::span<const VgEvent> events);
VG_API void feed_event(const VgEvent& ev);

// One-liner input helpers (equivalent to feed_event(VgEvent::make_*(...))).
VG_API void add_mouse_pos_event(f32 x, f32 y);
VG_API void add_mouse_button_event(VgMouseButton button, bool down);
VG_API void add_mouse_wheel_event(f32 wheel_x, f32 wheel_y);
VG_API void add_key_event(VgKey key, bool down);
VG_API void add_input_character(u32 codepoint);
VG_API void add_input_characters_utf8(std::string_view utf8);
VG_API void add_focus_event(bool focused);
/// UTF-16 code unit (Win32 WM_CHAR): surrogate pairs are combined, lone
/// surrogates dropped.
VG_API void add_input_character_utf16(u16 unit);
/// Marks the mouse as outside every window (e.g. it left the OS window).
VG_API void add_mouse_pos_invalid_event();
/// Controller events, processed in order with the rest of the queue (same
/// one-transition-per-frame rule as keys and mouse buttons).
VG_API void add_gamepad_button_event(VgGamepadButton button, bool down);
VG_API void add_gamepad_axis_event(VgGamepadAxis axis, f32 value);
VG_API void add_gamepad_connection_event(bool connected, i32 index = 0);

/// Drops every queued, unprocessed event.
VG_API void clear_events_queue();
/// Releases all keys (no stuck keys after a modal OS dialog) / mouse buttons.
VG_API void clear_input_keys();
VG_API void clear_input_mouse();
/// While false, feed_event()/add_*_event() calls are ignored (e.g. while a
/// native file dialog owns input).
VG_API void set_app_accepting_events(bool accepting);
VG_API VG_NODISCARD bool is_app_focused() noexcept;

/// Display size in pixels (backends usually send WindowResize events instead).
VG_API void set_display_size(VgVec2 size) noexcept;
/// The display size last set (1.x GetIO().DisplaySize); {0,0} without a context.
VG_API VG_NODISCARD VgVec2 get_display_size() noexcept;
/// Framebuffer pixels per display unit (platform.get_framebuffer_scale(); 2 on Retina).
VG_API void set_framebuffer_scale(VgVec2 scale) noexcept;
VG_API VG_NODISCARD VgVec2 get_framebuffer_scale() noexcept;
/// > 0: every frame advances time by exactly `dt` (deterministic tests, replays,
/// headless rendering). 0 = use the real clock (default).
VG_API void set_fixed_delta_time(f32 dt) noexcept;

/// Should the application forward input to VanGUI only (e.g. not to the 3D scene)?
VG_API VG_NODISCARD bool want_capture_mouse() noexcept;
VG_API VG_NODISCARD bool want_capture_keyboard() noexcept;
VG_API VG_NODISCARD bool want_text_input() noexcept;
/// Overrides want_capture_mouse()/want_capture_keyboard() for the next frame.
VG_API void set_next_frame_want_capture_mouse(bool want) noexcept;
VG_API void set_next_frame_want_capture_keyboard(bool want) noexcept;

// ---------------------------------------------------------------------------
// Runtime configuration (per context)
// ---------------------------------------------------------------------------

enum class VgConfigFlags : u32 {
    None                = 0,
    NavEnableKeyboard   = 1 << 0,   // arrow keys / Tab move the focus (same as nav_enable())
    NavEnableGamepad    = 1 << 1,   // d-pad / left stick move the focus
    NoMouse             = 1 << 5,   // mouse events are dropped: nothing is hovered or clicked
    NoMouseCursorChange = 1 << 6,   // platform backends leave the OS cursor alone
    NoKeyboard          = 1 << 7,   // key and text events are dropped
    DockingEnable       = 1 << 8,   // windows can be docked (on by default)
    ViewportsEnable     = 1 << 10,  // mirrors enable_viewports()
    IsSRGB              = 1 << 20,  // for the application: the framebuffer is sRGB (not used by the core)
    IsTouchScreen       = 1 << 21,  // for the application: touch is the main input (not used by the core)
};
VG_FLAGS_ENUM(VgConfigFlags)

/// What the installed backends can do. Backends set these in init().
enum class VgBackendFlags : u32 {
    None                    = 0,
    HasGamepad              = 1 << 0,   // the platform backend feeds a controller
    HasMouseCursors         = 1 << 1,   // it honours get_mouse_cursor()
    HasSetMousePos          = 1 << 2,   // it moves the OS cursor when want_set_mouse_pos() is true
    RendererHasVtxOffset    = 1 << 3,   // the renderer honours VgDrawCmd::vtx_offset
    RendererHasTextures     = 1 << 4,   // the renderer creates / updates the font texture itself
    PlatformHasViewports    = 1 << 10,
    HasMouseHoveredViewport = 1 << 11,
    RendererHasViewports    = 1 << 12,
};
VG_FLAGS_ENUM(VgBackendFlags)

/// Settings an application changes once (get_config()). Everything here is
/// read by the core each frame, so a change takes effect on the next frame.
struct VgConfig {
    VgConfigFlags  flags = VgConfigFlags::DockingEnable;
    VgBackendFlags backend_flags = VgBackendFlags::None;
    std::string    backend_platform_name;       // set by the platform backend ("win32", "glfw", ...)
    std::string    backend_renderer_name;
    void*          user_data = nullptr;         // yours

    // Settings file: non-empty = loaded on the first frame and saved again
    // ini_saving_rate seconds after a window moved (and at destroy_context()).
    std::string    ini_filename;
    f32            ini_saving_rate = 5.0f;
    std::string    log_filename = "vangui_log.txt";   // log_to_file() without a path

    bool font_allow_user_scaling = false;       // Ctrl + mouse wheel scales the hovered window's text

    // Keyboard / gamepad navigation
    bool nav_swap_gamepad_buttons     = false;  // B activates, A cancels
    bool nav_move_set_mouse_pos       = false;  // moving the focus asks the backend to move the OS cursor
    bool nav_capture_keyboard         = true;   // want_capture_keyboard() while navigation has a focus
    bool nav_escape_clear_focus_item  = true;   // Escape drops the focused item
    bool nav_escape_clear_focus_window = false; // ...and the focused window
    bool nav_cursor_visible_auto      = true;   // the focus ring shows after keyboard / gamepad use, hides on mouse use
    bool nav_cursor_visible_always    = false;  // the focus ring is always drawn

    // Docking
    bool docking_no_split             = false;  // tabs only: no split drop targets
    bool docking_with_shift           = false;  // dock only while Shift is held (set_docking_with_shift())
    bool docking_always_tab_bar       = false;  // every floating window gets a tab strip
    bool docking_transparent_payload  = false;  // the dragged window turns translucent over a dock target

    // Viewports (see also VgPlatformIO::config_*)
    bool dpi_scale_fonts              = false;  // VgStyle::font_scale_dpi follows the monitor under the main viewport
    bool dpi_scale_viewports          = false;  // a window moved to another monitor is resized by the DPI ratio

    // Behaviour
    bool mouse_draw_cursor            = false;  // the core draws the cursor (backends then hide the OS one)
    bool mac_osx_behaviors            = VG_IS_APPLE;   // Cmd for shortcuts, Alt for word jumps, ...
    bool input_trickle_event_queue    = true;   // one transition per key / button per frame
    bool input_text_cursor_blink      = true;
    bool input_text_enter_keep_active = false;  // Enter in a single-line field keeps it focused (and selects all)
    bool drag_click_to_input_text     = false;  // a click without a drag turns a drag_* field into a text field
    bool windows_resize_from_edges    = true;   // windows resize from every edge, not only the corner grip
    bool windows_move_from_title_bar_only = true;   // false: dragging empty window space moves the window too
    bool windows_copy_contents_with_ctrl_c = false; // Ctrl+C on a focused window copies its text
    bool scrollbar_scroll_by_page     = true;   // clicking the track pages; false (or Shift) jumps to the click
    f32  memory_compact_timer         = 60.0f;  // seconds before an unused window's buffers are released (< 0: never)

    // Input timing
    f32  mouse_double_click_time      = 0.30f;
    f32  mouse_double_click_max_dist  = 6.0f;
    f32  mouse_drag_threshold         = 6.0f;
    f32  key_repeat_delay             = 0.275f;
    f32  key_repeat_rate              = 0.050f;

    // Error recovery (unbalanced push / pop, begin / end)
    bool error_recovery               = true;   // repair and carry on; false: assert only
    bool error_recovery_enable_assert = true;
    bool error_recovery_enable_debug_log = true;
    bool error_recovery_enable_tooltip = true;  // a tooltip names the problem

    // Debug
    bool debug_is_debugger_present    = false;  // a failed check breaks into the debugger
    bool debug_highlight_id_conflicts = true;   // two items with one ID are outlined (debug builds)
    bool debug_highlight_id_conflicts_show_item_picker = true;
    bool debug_begin_return_value_once = false; // the first begin() of each window returns false once (tests end() handling)
    bool debug_begin_return_value_loop = false; // ...cycles through every window, one per frame
    bool debug_ignore_focus_loss      = false;  // focus-lost events do not release keys (debugger attached)
    bool debug_ini_settings           = false;  // settings are written with comments
};

VG_API VG_NODISCARD VgConfig& get_config();

// Per-frame outputs (read after new_frame()).
/// True when the backend should move the OS cursor to get_mouse_pos()
/// (VgConfig::nav_move_set_mouse_pos and VgBackendFlags::HasSetMousePos).
VG_API VG_NODISCARD bool want_set_mouse_pos() noexcept;
/// True once when the settings changed and no ini_filename is set: call
/// save_ini_settings_to_memory() and store the text yourself. Reading clears it.
VG_API VG_NODISCARD bool want_save_ini_settings() noexcept;
/// True while a popup is open that closes on a click elsewhere: the click is
/// the application's as well.
VG_API VG_NODISCARD bool want_capture_mouse_unless_popup_close() noexcept;
VG_API VG_NODISCARD bool is_nav_active() noexcept;      // navigation has a focused item
VG_API VG_NODISCARD bool is_nav_visible() noexcept;     // ...and the focus ring is shown
/// Frames per second averaged over the last 60 frames.
VG_API VG_NODISCARD f32 get_framerate() noexcept;
VG_API VG_NODISCARD VgVec2 get_mouse_delta() noexcept;
VG_API VG_NODISCARD f32 get_mouse_wheel() noexcept;
VG_API VG_NODISCARD f32 get_mouse_wheel_h() noexcept;
/// Counters of the last rendered frame.
struct VgMetrics {
    i32 render_vertices = 0;
    i32 render_indices = 0;
    i32 render_windows = 0;     // windows with something to draw
    i32 active_windows = 0;     // windows submitted
};
VG_API VG_NODISCARD VgMetrics get_metrics() noexcept;

// ---------------------------------------------------------------------------
// Windows
// ---------------------------------------------------------------------------

enum class VgWindowFlags : u32 {
    None            = 0,
    NoTitleBar      = 1 << 0,
    NoResize        = 1 << 1,
    NoMove          = 1 << 2,
    NoScrollbar     = 1 << 3,
    NoCollapse      = 1 << 4,
    AlwaysAutoResize = 1 << 5,
    NoBackground    = 1 << 6,
    NoSavedSettings = 1 << 7,
    MenuBar         = 1 << 8,
    HorizontalScrollbar = 1 << 9,
    NoFocusOnAppearing  = 1 << 10,
    NoBringToFrontOnFocus = 1 << 11,
    NoNavInputs     = 1 << 12,
    NoNavFocus      = 1 << 13,
    NoDocking       = 1 << 14,
    NoScrollWithMouse = 1 << 15,   // the mouse wheel goes to the parent instead
    NoMouseInputs   = 1 << 16,     // the mouse passes through to whatever is behind
    AlwaysVerticalScrollbar   = 1 << 17,
    AlwaysHorizontalScrollbar = 1 << 18,
    UnsavedDocument = 1 << 19,     // dot next to the title (and on its dock tab)
    NoBringToDisplayOnFocus = 1 << 20,   // focusing it never pulls it back on screen
    NoNav           = NoNavInputs | NoNavFocus,
    NoDecoration    = NoTitleBar | NoResize | NoScrollbar | NoCollapse,
    NoInputs        = NoMouseInputs | NoNavInputs | NoNavFocus,
};

constexpr VgWindowFlags operator|(VgWindowFlags a, VgWindowFlags b) noexcept {
    return static_cast<VgWindowFlags>(static_cast<u32>(a) | static_cast<u32>(b));
}
constexpr VgWindowFlags operator&(VgWindowFlags a, VgWindowFlags b) noexcept {
    return static_cast<VgWindowFlags>(static_cast<u32>(a) & static_cast<u32>(b));
}
constexpr bool has_flag(VgWindowFlags flags, VgWindowFlags test) noexcept {
    return (static_cast<u32>(flags) & static_cast<u32>(test)) == static_cast<u32>(test);
}

/// Begin a window. Returns true if the window is not collapsed.
VG_API VG_NODISCARD bool begin(std::string_view name, bool* p_open = nullptr,
                                VgWindowFlags flags = VgWindowFlags::None);

/// End the current window.
VG_API void end();

// ---------------------------------------------------------------------------
// Child windows
// ---------------------------------------------------------------------------

enum class VgChildFlags : u32 {
    None                   = 0,
    Borders                = 1 << 0,   // outer border and window padding
    AlwaysUseWindowPadding = 1 << 1,   // window padding even without a border
    ResizeX                = 1 << 2,   // drag the right edge (the size is remembered)
    ResizeY                = 1 << 3,   // drag the bottom edge
    AutoResizeX            = 1 << 4,   // width follows the contents
    AutoResizeY            = 1 << 5,   // height follows the contents
    AlwaysAutoResize       = 1 << 6,   // with AutoResizeX/Y: measure even while clipped
    FrameStyle             = 1 << 7,   // looks like a framed item: FrameBg, frame rounding / border / padding
    NavFlattened           = 1 << 8,   // keyboard / gamepad navigation crosses into and out of the child
};
VG_FLAGS_ENUM(VgChildFlags)

VG_API VG_NODISCARD bool begin_child(const char* str_id, VgVec2 size = {0, 0}, bool border = false, VgWindowFlags flags = VgWindowFlags::None);
VG_API VG_NODISCARD bool begin_child(const char* str_id, VgVec2 size, VgChildFlags child_flags, VgWindowFlags flags = VgWindowFlags::None);
VG_API VG_NODISCARD bool begin_child(VgID id, VgVec2 size = {0, 0}, VgChildFlags child_flags = VgChildFlags::None, VgWindowFlags flags = VgWindowFlags::None);
VG_API void end_child();

// ---------------------------------------------------------------------------
// Window utilities
// ---------------------------------------------------------------------------

VG_API VG_NODISCARD f32   get_window_width() noexcept;
VG_API VG_NODISCARD f32   get_window_height() noexcept;
VG_API VG_NODISCARD VgVec2 get_window_pos() noexcept;
VG_API VG_NODISCARD VgVec2 get_window_size() noexcept;
enum class VgFocusedFlags : u32 {
    None              = 0,
    ChildWindows      = 1 << 0,
    RootWindow        = 1 << 1,
    AnyWindow         = 1 << 2,
    NoPopupHierarchy  = 1 << 3,
    RootAndChildWindows = RootWindow | ChildWindows,
};

constexpr VgFocusedFlags operator|(VgFocusedFlags a, VgFocusedFlags b) noexcept {
    return static_cast<VgFocusedFlags>(static_cast<u32>(a) | static_cast<u32>(b));
}

constexpr bool has_flag(VgFocusedFlags flags, VgFocusedFlags test) noexcept {
    return (static_cast<u32>(flags) & static_cast<u32>(test)) != 0;
}

enum class VgHoveredFlags : u32 {
    None                    = 0,
    ChildWindows            = 1 << 0,
    RootWindow              = 1 << 1,
    AnyWindow               = 1 << 2,
    NoPopupHierarchy        = 1 << 3,
    AllowWhenBlockedByPopup = 1 << 4,
    AllowWhenBlockedByActiveItem = 1 << 5,
    AllowWhenOverlappedByItem    = 1 << 6,
    AllowWhenOverlappedByWindow  = 1 << 7,
    AllowWhenDisabled       = 1 << 8,
    NoNavOverride           = 1 << 9,
    AllowWhenOverlapped     = AllowWhenOverlappedByItem | AllowWhenOverlappedByWindow,
    RectOnly                = AllowWhenBlockedByPopup | AllowWhenBlockedByActiveItem
                            | AllowWhenOverlappedByItem | AllowWhenOverlappedByWindow,
    RootAndChildWindows     = RootWindow | ChildWindows,
    // Delays
    DelayNone               = 1 << 10,
    DelayShort              = 1 << 11,
    DelayNormal             = 1 << 12,
    NoSharedDelay           = 1 << 13,
    ForTooltip              = 1 << 14,   // use VgStyle::hover_flags_for_tooltip_mouse / _nav
    Stationary              = 1 << 15,   // the mouse must have rested (VgStyle::hover_stationary_delay) at least once
};

constexpr VgHoveredFlags operator|(VgHoveredFlags a, VgHoveredFlags b) noexcept {
    return static_cast<VgHoveredFlags>(static_cast<u32>(a) | static_cast<u32>(b));
}

constexpr bool has_flag(VgHoveredFlags flags, VgHoveredFlags test) noexcept {
    return (static_cast<u32>(flags) & static_cast<u32>(test)) != 0;
}

VG_API VG_NODISCARD bool  is_window_focused(VgFocusedFlags flags = VgFocusedFlags::None) noexcept;
VG_API VG_NODISCARD bool  is_window_hovered(VgHoveredFlags flags = VgHoveredFlags::None) noexcept;
VG_API VG_NODISCARD bool  is_window_collapsed() noexcept;
VG_API VG_NODISCARD bool  is_window_appearing() noexcept;
VG_API void set_window_focus();
VG_API void set_window_focus(std::string_view window_name);
VG_API void set_window_font_scale(f32 scale);
VG_API void set_window_pos(VgVec2 pos);
VG_API void set_window_size(VgVec2 size);
VG_API void set_window_collapsed(bool collapsed);

// ---------------------------------------------------------------------------
// Next window overrides (call before begin())
// ---------------------------------------------------------------------------

/// When a set_next_window_*() call takes effect.
enum class VgCond : u8 {
    Always = 0,     // every frame (the window cannot be moved/resized by the user)
    Once,           // the first time per run
    FirstUseEver,   // only if the window has no saved settings yet (typical for defaults)
    Appearing,      // whenever the window becomes visible after being hidden
};

/// Conditional forms for the current window, and forms that name a window.
VG_API void set_window_pos(VgVec2 pos, VgCond cond);
VG_API void set_window_size(VgVec2 size, VgCond cond);
VG_API void set_window_collapsed(bool collapsed, VgCond cond);
VG_API void set_window_pos(std::string_view name, VgVec2 pos, VgCond cond = VgCond::Always);
VG_API void set_window_size(std::string_view name, VgVec2 size, VgCond cond = VgCond::Always);
VG_API void set_window_collapsed(std::string_view name, bool collapsed, VgCond cond = VgCond::Always);

VG_API void set_next_window_pos(VgVec2 pos);
/// pivot {0.5,0.5} centers the window on `pos`.
VG_API void set_next_window_pos(VgVec2 pos, VgVec2 pivot);
VG_API void set_next_window_pos(VgVec2 pos, VgCond cond, VgVec2 pivot = {0.0f, 0.0f});
VG_API void set_next_window_size(VgVec2 size, VgCond cond = VgCond::Always);
VG_API void set_next_window_collapsed(bool collapsed, VgCond cond = VgCond::Always);
VG_API void set_next_window_focus();
VG_API void set_next_window_bg_alpha(f32 alpha);
VG_API void set_next_window_content_size(VgVec2 size);
VG_API void set_next_window_size_constraints(VgVec2 size_min, VgVec2 size_max);
/// What a size-constraint callback sees; write desired_size to change the result.
struct VgSizeCallbackData {
    void*  user_data = nullptr;
    VgVec2 pos{};            // window position
    VgVec2 current_size{};   // size before this frame's request
    VgVec2 desired_size{};   // requested size, already clamped to [size_min, size_max]
};
using VgSizeCallback = std::function<void(VgSizeCallbackData&)>;
/// Limits plus a callback for constraints a min/max cannot express (aspect ratio, steps).
VG_API void set_next_window_size_constraints(VgVec2 size_min, VgVec2 size_max, VgSizeCallback callback,
                                             void* user_data = nullptr);
VG_API void set_next_window_scroll(VgVec2 scroll);

// ---------------------------------------------------------------------------
// Layout
// ---------------------------------------------------------------------------

/// Set the width of the next item.
VG_API void set_next_item_width(f32 width);

/// Push a width for items. -1 = use available width.
VG_API void push_button_repeat(bool repeat);
VG_API void pop_button_repeat();
VG_API void push_item_width(f32 item_width);

/// Pop the item width stack.
VG_API void pop_item_width();

/// Calculate the current effective item width.
VG_API VG_NODISCARD f32 calc_item_width() noexcept;

/// Vertically align upcoming text to match FramePadding.y.
VG_API void align_text_to_frame_padding();

/// Begin a horizontal layout group.
VG_API void same_line(f32 offset_from_start = 0.0f, f32 spacing = -1.0f);

/// Start a new line after same_line.
VG_API void new_line();

/// Add vertical spacing.
VG_API void spacing();

/// Add an invisible spacer of a given size.
VG_API void dummy(VgVec2 size);

/// Add a visual separator line.
VG_API void separator();

/// Add a separator with centered text.
VG_API void separator_text(const char* label);

/// Indent the layout cursor.
VG_API void indent(f32 indent_w = 0.0f);

/// Unindent the layout cursor.
VG_API void unindent(f32 indent_w = 0.0f);

/// Get the available content region.
VG_API VG_NODISCARD VgVec2 get_content_region_avail() noexcept;

/// Get the maximum content region extent.
VG_API VG_NODISCARD VgVec2 get_content_region_max() noexcept;
VG_API VG_NODISCARD VgVec2 get_window_content_region_min() noexcept;
VG_API VG_NODISCARD VgVec2 get_window_content_region_max() noexcept;

/// Get the current cursor position (layout position).
VG_API VG_NODISCARD VgVec2 get_cursor_pos() noexcept;

/// Get the cursor position in screen coordinates.
VG_API VG_NODISCARD VgVec2 get_cursor_screen_pos() noexcept;

/// Set the cursor position.
VG_API void set_cursor_pos(VgVec2 pos);

/// Set the cursor X position.
VG_API void set_cursor_pos_x(f32 x);

/// Set the cursor Y position.
VG_API void set_cursor_pos_y(f32 y);

/// Get the cursor X position.
VG_API VG_NODISCARD f32 get_cursor_pos_x() noexcept;

/// Get the cursor Y position.
VG_API VG_NODISCARD f32 get_cursor_pos_y() noexcept;

/// Get the initial cursor position at the start of the window.
VG_API VG_NODISCARD VgVec2 get_cursor_start_pos() noexcept;

/// Set the cursor position in screen coordinates.
VG_API void set_cursor_screen_pos(VgVec2 pos);

// ---------------------------------------------------------------------------
// Groups
// ---------------------------------------------------------------------------

VG_API void begin_group();
VG_API void end_group();
VG_API void begin_disabled(bool disabled = true);
VG_API void end_disabled();

// ---------------------------------------------------------------------------
// Columns (simple legacy system)
// ---------------------------------------------------------------------------

VG_API void columns(i32 count = 1, const char* id = nullptr, bool border = true);
VG_API void next_column();
VG_API VG_NODISCARD i32 get_columns_count() noexcept;

// ---------------------------------------------------------------------------
// Scrolling
// ---------------------------------------------------------------------------

VG_API VG_NODISCARD f32 get_scroll_x() noexcept;
VG_API VG_NODISCARD f32 get_scroll_y() noexcept;
VG_API VG_NODISCARD f32 get_scroll_max_x() noexcept;
VG_API VG_NODISCARD f32 get_scroll_max_y() noexcept;
VG_API void set_scroll_x(f32 scroll_x);
VG_API void set_scroll_y(f32 scroll_y);
VG_API void set_scroll_here_x(f32 center_ratio = 0.5f);
VG_API void set_scroll_here_y(f32 center_ratio = 0.5f);
VG_API void set_scroll_from_pos_x(f32 local_x, f32 center_ratio = 0.5f);
VG_API void set_scroll_from_pos_y(f32 local_y, f32 center_ratio = 0.5f);

// ---------------------------------------------------------------------------
// Clipping
// ---------------------------------------------------------------------------

VG_API void push_clip_rect(VgVec2 clip_min, VgVec2 clip_max, bool intersect_with_current = true);
VG_API void pop_clip_rect();

// ---------------------------------------------------------------------------
// Widgets — Text
// ---------------------------------------------------------------------------

// printf-style text. NEVER pass untrusted strings as `fmt` — use
// text_unformatted(str) or vg::text_fmt("{}", str) (type-safe, see one-liners).
VG_API void text(const char* fmt, ...);
VG_API void text_v(const char* fmt, va_list args);
VG_API void text_colored(VgColor col, const char* fmt, ...);
VG_API void text_disabled(const char* fmt, ...);
VG_API void text_wrapped(const char* fmt, ...);
VG_API void label_text(std::string_view label, const char* fmt, ...);
VG_API void bullet_text(const char* fmt, ...);
VG_API void text_unformatted(const char* text, const char* text_end = nullptr);
VG_API void text_unformatted(std::string_view text);
VG_API void bullet();

// ---------------------------------------------------------------------------
// Widgets — Buttons
// ---------------------------------------------------------------------------

VG_API VG_NODISCARD bool button(std::string_view label, VgVec2 size = {0, 0});
VG_API VG_NODISCARD bool small_button(std::string_view label);
VG_API VG_NODISCARD bool small_button(const char* label);
VG_API VG_NODISCARD bool invisible_button(std::string_view str_id, VgVec2 size);
/// invisible_button reacting to the buttons named in `flags` (e.g. MouseButtonRight).
VG_API VG_NODISCARD bool invisible_button(std::string_view str_id, VgVec2 size, VgButtonFlags flags);
VG_API VG_NODISCARD bool arrow_button(const char* str_id, VgDir dir);
VG_API VG_NODISCARD bool color_button(std::string_view desc_id, const f32 col[4],
                                       VgVec2 size = {0, 0});
VG_API VG_NODISCARD bool image_button(std::string_view str_id, VgTextureID tex, VgVec2 size,
                                       VgVec2 uv0 = {0, 0}, VgVec2 uv1 = {1, 1});

// ---------------------------------------------------------------------------
// Widgets — Checkboxes / Radio
// ---------------------------------------------------------------------------

VG_API VG_NODISCARD bool checkbox(std::string_view label, bool* v);
VG_API VG_NODISCARD bool checkbox_flags(std::string_view label, u32* flags, u32 flags_value);
VG_API VG_NODISCARD bool radio_button(std::string_view label, bool active);
VG_API VG_NODISCARD bool radio_button(std::string_view label, i32* v, i32 v_button);
VG_API VG_NODISCARD bool radio_button(const char* label, i32& v, i32 v_button);

// ---------------------------------------------------------------------------
// Widgets — Toggles
// ---------------------------------------------------------------------------

VG_API VG_NODISCARD bool toggle(const char* label, bool* value);
VG_API VG_NODISCARD bool toggle_ex(const char* label, bool* value, const char* description);

// ---------------------------------------------------------------------------
// Widgets — Sliders
// ---------------------------------------------------------------------------

// Slider flags
enum class VgSliderFlags : u32 {
    None            = 0,
    AlwaysClamp     = 1 << 4,
    Logarithmic     = 1 << 5,
    NoRoundToFormat = 1 << 6,
    NoInput         = 1 << 7,
    WrapAround      = 1 << 8,    // drags: past max wraps to min and back
    ClampOnInput    = 1 << 9,    // Ctrl+Click typed values are clamped (2.0 always clamps a valid range)
    ClampZeroRange  = 1 << 10,   // drags: min == max still clamps (pins the value)
    NoSpeedTweaks   = 1 << 11,   // drags: Shift / Alt do not change the speed
    ColorMarkers    = 1 << 12,   // multi-component: R / G / B / A marker on each field
};
constexpr VgSliderFlags operator|(VgSliderFlags a, VgSliderFlags b) noexcept {
    return static_cast<VgSliderFlags>(static_cast<u32>(a) | static_cast<u32>(b));
}
constexpr bool has_flag(VgSliderFlags f, VgSliderFlags t) noexcept {
    return (static_cast<u32>(f) & static_cast<u32>(t)) != 0;
}

VG_API VG_NODISCARD bool slider_float(std::string_view label, f32* v, f32 v_min, f32 v_max,
                                       std::string_view format = "%.3f", VgSliderFlags flags = VgSliderFlags::None);
VG_API VG_NODISCARD bool slider_int(std::string_view label, i32* v, i32 v_min, i32 v_max,
                                       std::string_view format = "%d", VgSliderFlags flags = VgSliderFlags::None);
VG_API VG_NODISCARD bool slider_float2(std::string_view label, f32 v[2], f32 v_min, f32 v_max,
                                        std::string_view format = "%.3f", VgSliderFlags flags = VgSliderFlags::None);
VG_API VG_NODISCARD bool slider_float3(std::string_view label, f32 v[3], f32 v_min, f32 v_max,
                                        std::string_view format = "%.3f", VgSliderFlags flags = VgSliderFlags::None);
VG_API VG_NODISCARD bool slider_float4(std::string_view label, f32 v[4], f32 v_min, f32 v_max,
                                        std::string_view format = "%.3f", VgSliderFlags flags = VgSliderFlags::None);
VG_API VG_NODISCARD bool slider_int2(std::string_view label, i32 v[2], i32 v_min, i32 v_max,
                                      std::string_view format = "%d", VgSliderFlags flags = VgSliderFlags::None);
VG_API VG_NODISCARD bool slider_int3(std::string_view label, i32 v[3], i32 v_min, i32 v_max,
                                      std::string_view format = "%d", VgSliderFlags flags = VgSliderFlags::None);
VG_API VG_NODISCARD bool slider_int4(std::string_view label, i32 v[4], i32 v_min, i32 v_max,
                                      std::string_view format = "%d", VgSliderFlags flags = VgSliderFlags::None);
VG_API VG_NODISCARD bool slider_angle(std::string_view label, f32* v_rad,
                                       f32 v_degrees_min = -360.0f, f32 v_degrees_max = 360.0f,
                                       std::string_view format = "%.0f deg", VgSliderFlags flags = VgSliderFlags::None);
VG_API VG_NODISCARD bool slider_float_ex(std::string_view label, f32* v, f32 v_min, f32 v_max,
                                          std::string_view format, VgSliderFlags flags);
VG_API VG_NODISCARD bool slider_int_ex(std::string_view label, i32* v, i32 v_min, i32 v_max,
                                        std::string_view format, VgSliderFlags flags);
VG_API VG_NODISCARD bool slider_double_ex(std::string_view label, f64* v, f64 v_min, f64 v_max,
                                           std::string_view format = "%.6f", VgSliderFlags flags = VgSliderFlags::None);
VG_API VG_NODISCARD bool vslider_float(std::string_view label, VgVec2 size, f32* v,
                                        f32 v_min, f32 v_max, std::string_view format = "%.3f", VgSliderFlags flags = VgSliderFlags::None);
VG_API VG_NODISCARD bool vslider_int(std::string_view label, VgVec2 size, i32* v,
                                      i32 v_min, i32 v_max, std::string_view format = "%d", VgSliderFlags flags = VgSliderFlags::None);

// ---------------------------------------------------------------------------
// Widgets — Knobs (rotary controls)
// ---------------------------------------------------------------------------

VG_API VG_NODISCARD bool knob(const char* label, f32* value, f32 v_min, f32 v_max, f32 radius_px = 24.0f);
VG_API VG_NODISCARD bool knob_int(const char* label, int* value, int v_min, int v_max, f32 radius_px = 24.0f);

// ---------------------------------------------------------------------------
// Widgets — Drag controls
// ---------------------------------------------------------------------------

VG_API VG_NODISCARD bool drag_float(std::string_view label, f32* v,
                                     f32 speed = 1.0f, f32 v_min = 0.0f, f32 v_max = 0.0f,
                                     std::string_view format = "%.3f", VgSliderFlags flags = VgSliderFlags::None);
VG_API VG_NODISCARD bool drag_int(std::string_view label, i32* v,
                                   f32 speed = 1.0f, i32 v_min = 0, i32 v_max = 0,
                                   std::string_view format = "%d", VgSliderFlags flags = VgSliderFlags::None);
VG_API VG_NODISCARD bool drag_int_range2(std::string_view label, i32* v_current_min, i32* v_current_max,
                                          f32 speed = 1.0f, i32 v_min = 0, i32 v_max = 0,
                                          const char* format = "%d", const char* format_max = nullptr, VgSliderFlags flags = VgSliderFlags::None);
VG_API VG_NODISCARD bool drag_double(std::string_view label, f64* v, f32 speed = 1.0f, f64 v_min = 0.0, f64 v_max = 0.0,
                                      std::string_view format = "%.6f", VgSliderFlags flags = VgSliderFlags::None);
VG_API VG_NODISCARD bool drag_float_range2(std::string_view label, f32* v_current_min, f32* v_current_max,
                                            f32 speed = 1.0f, f32 v_min = 0.0f, f32 v_max = 0.0f,
                                            const char* format = "%.3f", const char* format_max = nullptr, VgSliderFlags flags = VgSliderFlags::None);
VG_API VG_NODISCARD bool drag_float2(std::string_view label, f32 v[2],
                                      f32 speed = 1.0f, f32 v_min = 0.0f, f32 v_max = 0.0f,
                                      std::string_view format = "%.3f", VgSliderFlags flags = VgSliderFlags::None);
VG_API VG_NODISCARD bool drag_float3(std::string_view label, f32 v[3],
                                      f32 speed = 1.0f, f32 v_min = 0.0f, f32 v_max = 0.0f,
                                      std::string_view format = "%.3f", VgSliderFlags flags = VgSliderFlags::None);
VG_API VG_NODISCARD bool drag_float4(std::string_view label, f32 v[4],
                                      f32 speed = 1.0f, f32 v_min = 0.0f, f32 v_max = 0.0f,
                                      std::string_view format = "%.3f", VgSliderFlags flags = VgSliderFlags::None);
VG_API VG_NODISCARD bool drag_int2(std::string_view label, i32 v[2],
                                    f32 speed = 1.0f, i32 v_min = 0, i32 v_max = 0,
                                    std::string_view format = "%d", VgSliderFlags flags = VgSliderFlags::None);
VG_API VG_NODISCARD bool drag_int3(std::string_view label, i32 v[3],
                                    f32 speed = 1.0f, i32 v_min = 0, i32 v_max = 0,
                                    std::string_view format = "%d", VgSliderFlags flags = VgSliderFlags::None);
VG_API VG_NODISCARD bool drag_int4(std::string_view label, i32 v[4],
                                    f32 speed = 1.0f, i32 v_min = 0, i32 v_max = 0,
                                    std::string_view format = "%d", VgSliderFlags flags = VgSliderFlags::None);

// ---------------------------------------------------------------------------
// Widgets — Text input
// ---------------------------------------------------------------------------

enum class VgInputTextFlags : u32 {
    None             = 0,
    ReadOnly         = 1 << 0,
    Password         = 1 << 1,
    AllowTabInput    = 1 << 2,
    EnterReturnsTrue = 1 << 3,
    AutoSelectAll    = 1 << 4,
    Multiline        = 1 << 5,
    CharsDecimal     = 1 << 6,   // 0-9 . + - e E
    CharsHexadecimal = 1 << 7,
    CharsUppercase   = 1 << 8,
    CharsNoBlank     = 1 << 9,
    NoUndoRedo       = 1 << 10,
    EscapeClearsAll  = 1 << 11,
    // Edit callbacks (1.x InputTextFlags_Callback*): see VgInputTextCallback.
    CallbackCompletion = 1 << 12,   // Tab pressed (unless AllowTabInput)
    CallbackHistory    = 1 << 13,   // Up / Down pressed (single-line fields)
    CallbackAlways     = 1 << 14,   // every frame the field has focus
    CallbackCharFilter = 1 << 15,   // each typed character: replace event_char, or return 1 to drop it
    CallbackEdit       = 1 << 16,   // after any change to the text
    CharsScientific    = 1 << 17,   // 0-9 . + - e E (same set as CharsDecimal)
    CtrlEnterForNewLine= 1 << 18,   // multi-line: Enter finishes, Ctrl+Enter adds a line (default: the reverse)
    AlwaysOverwrite    = 1 << 19,   // typing replaces the character after the caret (Insert toggles it anyway)
    ParseEmptyRefVal   = 1 << 20,   // numeric inputs: an empty field means 0
    DisplayEmptyRefVal = 1 << 21,   // numeric inputs: show 0 as an empty field
    NoHorizontalScroll = 1 << 22,   // never scroll sideways to follow the caret
    ElideLeft          = 1 << 23,   // single-line, not editing: show "...tail" when too long
    CallbackResize     = 1 << 24,   // the callback hears when the text length changed (std::string grows by itself)
    WordWrap           = 1 << 25,   // multi-line: wrap long lines at the field width
};

constexpr VgInputTextFlags operator|(VgInputTextFlags a, VgInputTextFlags b) noexcept {
    return static_cast<VgInputTextFlags>(static_cast<u32>(a) | static_cast<u32>(b));
}

constexpr VgInputTextFlags operator&(VgInputTextFlags a, VgInputTextFlags b) noexcept {
    return static_cast<VgInputTextFlags>(static_cast<u32>(a) & static_cast<u32>(b));
}

constexpr bool has_flag(VgInputTextFlags flags, VgInputTextFlags test) noexcept {
    return (static_cast<u32>(flags) & static_cast<u32>(test)) != 0;
}

VG_API VG_NODISCARD bool input_text(std::string_view label, std::string& buf,
                                     VgInputTextFlags flags = VgInputTextFlags::None);

/// What an edit callback sees and may change. Positions are byte offsets into
/// the UTF-8 text. Edit through delete_chars() / insert_chars(): both clamp to
/// the text and keep the caret and selection valid.
struct VG_API VgInputTextCallbackData {
    VgInputTextFlags event_flag = VgInputTextFlags::None;   // which Callback* flag fired
    VgInputTextFlags flags      = VgInputTextFlags::None;   // the flags the field was created with
    void*  user_data  = nullptr;
    u32    event_char = 0;               // CallbackCharFilter: the character (write 0 or return 1 to drop it)
    VgKey  event_key  = VgKey::None;     // CallbackCompletion: Tab; CallbackHistory: UpArrow / DownArrow
    std::string* buf  = nullptr;         // the edited text
    bool   buf_dirty  = false;           // set by delete_chars / insert_chars
    i32    cursor_pos = 0;
    i32    selection_start = 0;
    i32    selection_end   = 0;

    VG_NODISCARD std::string_view text() const noexcept { return buf ? std::string_view(*buf) : std::string_view(); }
    VG_NODISCARD i32 text_len() const noexcept { return buf ? static_cast<i32>(buf->size() < 0x7FFFFFFFu ? buf->size() : 0x7FFFFFFFu) : 0; }
    void delete_chars(i32 pos, i32 bytes_count);
    void insert_chars(i32 pos, std::string_view text);
    void select_all() noexcept { selection_start = 0; selection_end = text_len(); cursor_pos = selection_end; }
    void clear_selection() noexcept { selection_start = selection_end = cursor_pos; }
    VG_NODISCARD bool has_selection() const noexcept { return selection_start != selection_end; }
};
/// Return 0; for CallbackCharFilter a non-zero result drops the character.
using VgInputTextCallback = std::function<i32(VgInputTextCallbackData&)>;

VG_API VG_NODISCARD bool input_text(std::string_view label, std::string& buf, VgInputTextFlags flags,
                                     const VgInputTextCallback& callback, void* user_data = nullptr);
VG_API VG_NODISCARD bool input_text_multiline(std::string_view label, std::string& buf, VgVec2 size,
                                               VgInputTextFlags flags, const VgInputTextCallback& callback,
                                               void* user_data = nullptr);
VG_API VG_NODISCARD bool input_text_with_hint(std::string_view label, std::string_view hint, std::string& buf,
                                               VgInputTextFlags flags, const VgInputTextCallback& callback,
                                               void* user_data = nullptr);
VG_API VG_NODISCARD bool input_float(std::string_view label, f32* v,
                                      f32 step = 0.0f, f32 step_fast = 0.0f,
                                      std::string_view format = "%.3f",
                                      VgInputTextFlags flags = VgInputTextFlags::None);
VG_API VG_NODISCARD bool input_int(std::string_view label, i32* v,
                                    i32 step = 1, i32 step_fast = 100,
                                    VgInputTextFlags flags = VgInputTextFlags::None);
VG_API VG_NODISCARD bool input_double(std::string_view label, f64* v,
                                       f64 step = 0.0, f64 step_fast = 0.0,
                                       std::string_view format = "%.6f",
                                       VgInputTextFlags flags = VgInputTextFlags::None);
VG_API VG_NODISCARD bool input_float2(std::string_view label, f32 v[2],
                                       std::string_view format = "%.3f",
                                       VgInputTextFlags flags = VgInputTextFlags::None);
VG_API VG_NODISCARD bool input_float3(std::string_view label, f32 v[3],
                                       std::string_view format = "%.3f",
                                       VgInputTextFlags flags = VgInputTextFlags::None);
VG_API VG_NODISCARD bool input_float4(std::string_view label, f32 v[4],
                                       std::string_view format = "%.3f",
                                       VgInputTextFlags flags = VgInputTextFlags::None);
VG_API VG_NODISCARD bool input_int2(std::string_view label, i32 v[2], VgInputTextFlags flags = VgInputTextFlags::None);
VG_API VG_NODISCARD bool input_int3(std::string_view label, i32 v[3], VgInputTextFlags flags = VgInputTextFlags::None);
VG_API VG_NODISCARD bool input_int4(std::string_view label, i32 v[4], VgInputTextFlags flags = VgInputTextFlags::None);
VG_API VG_NODISCARD bool input_text_multiline(std::string_view label, std::string& buf,
                                               VgVec2 size = {0, 0},
                                               VgInputTextFlags flags = VgInputTextFlags::None);
VG_API VG_NODISCARD bool input_text_with_hint(std::string_view label, std::string_view hint,
                                               std::string& buf,
                                               VgInputTextFlags flags = VgInputTextFlags::None);

// ---------------------------------------------------------------------------
// Widgets — Combo / ListBox
// ---------------------------------------------------------------------------

enum class VgComboFlags : u32 {
    None          = 0,
    PopupAlignLeft = 1 << 0,
    HeightSmall   = 1 << 1,
    HeightRegular = 1 << 2,
    HeightLarge   = 1 << 3,
    HeightLargest = 1 << 4,
    NoArrowButton = 1 << 5,
    NoPreview     = 1 << 6,
    WidthFitPreview = 1 << 7,   // frame as wide as the preview text (+ arrow)
};

constexpr VgComboFlags operator|(VgComboFlags a, VgComboFlags b) noexcept {
    return static_cast<VgComboFlags>(static_cast<u32>(a) | static_cast<u32>(b));
}

constexpr bool has_flag(VgComboFlags flags, VgComboFlags test) noexcept {
    return (static_cast<u32>(flags) & static_cast<u32>(test)) != 0;
}

VG_API VG_NODISCARD bool begin_combo(std::string_view label, std::string_view preview,
                                      VgComboFlags flags = VgComboFlags::None);
VG_API void end_combo();
// Selectable flags
enum class VgSelectableFlags : u32 {
    None              = 0,
    DontClosePopups   = 1 << 0,
    SpanAllColumns    = 1 << 1,
    AllowDoubleClick  = 1 << 2,
    Disabled          = 1 << 3,
    AllowOverlap      = 1 << 4,
    Highlight         = 1 << 5,   // draw as hovered
    SelectOnNav       = 1 << 6,   // keyboard / gamepad focus moving onto it selects it
    NoAutoClosePopups = DontClosePopups,
};
constexpr VgSelectableFlags operator|(VgSelectableFlags a, VgSelectableFlags b) noexcept {
    return static_cast<VgSelectableFlags>(static_cast<u32>(a) | static_cast<u32>(b));
}
constexpr bool has_flag(VgSelectableFlags f, VgSelectableFlags t) noexcept {
    return (static_cast<u32>(f) & static_cast<u32>(t)) != 0;
}

VG_API VG_NODISCARD bool selectable(std::string_view label, bool selected = false, VgSelectableFlags flags = VgSelectableFlags::None,
                                     VgVec2 size = {0, 0});
VG_API VG_NODISCARD bool selectable(const char* label, bool selected, VgSelectableFlags flags = VgSelectableFlags::None, VgVec2 size = {0, 0});
/// Toggles *p_selected when clicked.
VG_API bool selectable(std::string_view label, bool* p_selected, VgSelectableFlags flags = VgSelectableFlags::None, VgVec2 size = {0, 0});
VG_API bool selectable(const char* label, bool* p_selected, VgSelectableFlags flags = VgSelectableFlags::None, VgVec2 size = {0, 0});

VG_API VG_NODISCARD bool begin_list_box(std::string_view label, VgVec2 size = {0, 0});
VG_API void end_list_box();

/// Combo convenience — displays a combo box from items array.
VG_API VG_NODISCARD bool combo(std::string_view label, i32* current_item,
                                const char* const items[], i32 items_count, i32 popup_max_height = -1);

VG_API VG_NODISCARD bool combo(std::string_view label, i32* current_item,
                                std::span<const std::string_view> items, i32 popup_max_height = -1);

/// ListBox convenience — displays a list box from items array.
VG_API VG_NODISCARD bool list_box(std::string_view label, i32* current_item,
                                   const char* const items[], i32 items_count, i32 height_items = -1);

/// Items supplied by a callback (returns the label of item idx; nullptr = "").
using VgItemGetter = const char* (*)(void* user_data, i32 idx);
VG_API VG_NODISCARD bool combo(std::string_view label, i32* current_item, VgItemGetter getter, void* user_data,
                                i32 items_count, i32 popup_max_height = -1);
VG_API VG_NODISCARD bool list_box(std::string_view label, i32* current_item, VgItemGetter getter, void* user_data,
                                   i32 items_count, i32 height_items = -1);

// ---------------------------------------------------------------------------
// Widgets — Trees
// ---------------------------------------------------------------------------

enum class VgTreeNodeFlags : u32 {
    None              = 0,
    Selected          = 1 << 0,
    Framed            = 1 << 1,
    DefaultOpen       = 1 << 2,
    OpenOnDoubleClick = 1 << 3,
    OpenOnArrow       = 1 << 4,
    Leaf              = 1 << 5,
    Bullet            = 1 << 6,
    SpanFullWidth       = 1 << 7,
    NoTreePushOnOpen   = 1 << 8,
    NoAutoOpenOnLog    = 1 << 9,
    AllowOverlap         = 1 << 10,  // later items may overlap the hit area
    FramePadding         = 1 << 11,  // unframed node as tall as a framed one
    SpanAvailWidth       = 1 << 12,  // hit area runs to the right edge of the content
    SpanLabelWidth       = 1 << 13,  // hit area is just arrow + label (the default)
    SpanAllColumns       = 1 << 14,  // in a table: hit area and highlight cover the whole row
    LabelSpanAllColumns  = 1 << 15,  // in a table: label may draw over the following columns
    NavLeftJumpsToParent = 1 << 16,  // Left on a closed node moves focus to its parent
    DrawLinesNone        = 1 << 17,  // no hierarchy lines (overrides style.tree_lines_flags)
    DrawLinesFull        = 1 << 18,  // vertical line down the whole open subtree
    DrawLinesToNodes     = 1 << 19,  // vertical line to the last child node, with a stub to each
    CollapsingHeader   = Framed | NoTreePushOnOpen | NoAutoOpenOnLog,
};

constexpr VgTreeNodeFlags operator|(VgTreeNodeFlags a, VgTreeNodeFlags b) noexcept {
    return static_cast<VgTreeNodeFlags>(static_cast<u32>(a) | static_cast<u32>(b));
}

constexpr VgTreeNodeFlags operator&(VgTreeNodeFlags a, VgTreeNodeFlags b) noexcept {
    return static_cast<VgTreeNodeFlags>(static_cast<u32>(a) & static_cast<u32>(b));
}

constexpr bool has_flag(VgTreeNodeFlags flags, VgTreeNodeFlags test) noexcept {
    return (static_cast<u32>(flags) & static_cast<u32>(test)) != 0;
}

VG_API VG_NODISCARD bool tree_node(std::string_view label, VgTreeNodeFlags flags = VgTreeNodeFlags::None);
VG_API void tree_pop();
VG_API void tree_push(std::string_view str_id);
VG_API void tree_push_id(VgID id);
VG_API VG_NODISCARD bool tree_node_ex(std::string_view label, VgTreeNodeFlags flags);
VG_API VG_NODISCARD bool tree_node_get_open(VgID id) noexcept;
VG_API void tree_node_set_open(VgID id, bool open);
VG_API void set_next_item_open(bool is_open);
/// cond: Always, Once / FirstUseEver (only while the node has no stored state), Appearing.
VG_API void set_next_item_open(bool is_open, VgCond cond);
/// Tree node identified by a pointer, label from printf-style fmt.
VG_API VG_NODISCARD bool tree_node_ptr(const void* ptr_id, const char* fmt, ...) VG_FMTARGS(2);
VG_API VG_NODISCARD bool tree_node_ex_ptr(const void* ptr_id, VgTreeNodeFlags flags, const char* fmt, ...) VG_FMTARGS(3);

/// Collapsing header — a tree node that doesn't indent and doesn't push onto the ID stack.
VG_API VG_NODISCARD bool collapsing_header(std::string_view label, VgTreeNodeFlags flags = VgTreeNodeFlags::None);
VG_API VG_NODISCARD bool collapsing_header(std::string_view label, bool* p_visible, VgTreeNodeFlags flags = VgTreeNodeFlags::None);

// ---------------------------------------------------------------------------
// Widgets — Tabs
// ---------------------------------------------------------------------------

enum class VgTabBarFlags : u32 {
    None               = 0,
    Reorderable        = 1 << 0,
    AutoSelectNewTabs  = 1 << 1,
    TabListPopupButton = 1 << 2,
    NoCloseWithMiddleMouseButton = 1 << 3,
    NoTabListScrollingButtons = 1 << 4,
    FittingPolicyResizeDown   = 1 << 5,   // same as FittingPolicyShrink
    FittingPolicyScroll       = 1 << 6,   // keep widths, scroll the row
    FittingPolicyMixed        = 1 << 7,   // shrink to style.tab_min_width_shrink, then scroll (the default)
    FittingPolicyShrink       = 1 << 8,   // shrink tabs down to style.tab_min_width_base
    DrawSelectedOverline      = 1 << 9,   // line above the selected tab
    NoTooltip                 = 1 << 10,  // no tooltip for cut-off tab labels
};

constexpr VgTabBarFlags operator|(VgTabBarFlags a, VgTabBarFlags b) noexcept {
    return static_cast<VgTabBarFlags>(static_cast<u32>(a) | static_cast<u32>(b));
}

constexpr bool has_flag(VgTabBarFlags flags, VgTabBarFlags test) noexcept {
    return (static_cast<u32>(flags) & static_cast<u32>(test)) != 0;
}

enum class VgTabItemFlags : u32 {
    None                         = 0,
    UnsavedDocument              = 1 << 0,
    SetSelected                  = 1 << 1,
    NoCloseWithMiddleMouseButton = 1 << 2,
    NoPushId                     = 1 << 3,
    NoTooltip                    = 1 << 4,
    NoReorder                    = 1 << 5,
    Leading                      = 1 << 6,
    Trailing                     = 1 << 7,
    NoAssumedClosure             = 1 << 8,   // clicking X clears *p_open but the tab stays this frame
};

constexpr VgTabItemFlags operator|(VgTabItemFlags a, VgTabItemFlags b) noexcept {
    return static_cast<VgTabItemFlags>(static_cast<u32>(a) | static_cast<u32>(b));
}

constexpr bool has_flag(VgTabItemFlags flags, VgTabItemFlags test) noexcept {
    return (static_cast<u32>(flags) & static_cast<u32>(test)) != 0;
}

VG_API VG_NODISCARD bool begin_tab_bar(std::string_view str_id,
                                        VgTabBarFlags flags = VgTabBarFlags::None);
VG_API void end_tab_bar();
VG_API VG_NODISCARD bool begin_tab_item(std::string_view label, bool* p_open = nullptr,
                                         VgTabItemFlags flags = VgTabItemFlags::None);
VG_API void end_tab_item();
/// A button that sits in the tab row (e.g. "+" to add a tab).
VG_API VG_NODISCARD bool tab_item_button(std::string_view label, VgTabItemFlags flags = VgTabItemFlags::None);

// ---------------------------------------------------------------------------
// Widgets — Menus
// ---------------------------------------------------------------------------

VG_API VG_NODISCARD bool begin_menu_bar();
VG_API void end_menu_bar();
VG_API VG_NODISCARD bool begin_main_menu_bar();
VG_API void end_main_menu_bar();
VG_API VG_NODISCARD bool begin_menu(std::string_view label, bool enabled = true);
VG_API void end_menu();
VG_API VG_NODISCARD bool menu_item(std::string_view label, std::string_view shortcut = {},
                                    bool* p_selected = nullptr, bool enabled = true);
/// Shows a check mark when `selected` (does not toggle anything).
VG_API VG_NODISCARD bool menu_item(std::string_view label, std::string_view shortcut, bool selected, bool enabled = true);

// ---------------------------------------------------------------------------
// Widgets — Tooltips / Popups / Modals
// ---------------------------------------------------------------------------

VG_API void set_tooltip(const char* fmt, ...);
VG_API VG_NODISCARD bool begin_tooltip();
VG_API void end_tooltip();
/// Tooltip for the last item after a short hover delay.
VG_API VG_NODISCARD bool begin_item_tooltip();
VG_API void set_item_tooltip(const char* fmt, ...);

enum class VgPopupFlags : u32 {
    None                   = 0,
    MouseButtonLeft        = 0,
    MouseButtonRight       = 1,
    MouseButtonMiddle      = 2,
    NoReopen               = 1 << 4,   // open_popup(): keep an already-open popup where it is
    NoOpenOverExistingPopup = 1 << 5,
    NoOpenOverItems        = 1 << 6,
    AnyPopupId             = 1 << 7,
    AnyPopupLevel          = 1 << 8,
    AnyPopup               = AnyPopupId | AnyPopupLevel,
};

constexpr VgPopupFlags operator|(VgPopupFlags a, VgPopupFlags b) noexcept {
    return static_cast<VgPopupFlags>(static_cast<u32>(a) | static_cast<u32>(b));
}

constexpr bool has_flag(VgPopupFlags flags, VgPopupFlags test) noexcept {
    return (static_cast<u32>(flags) & static_cast<u32>(test)) != 0;
}

VG_API VG_NODISCARD bool begin_popup(std::string_view str_id, VgWindowFlags flags = VgWindowFlags::None);
VG_API VG_NODISCARD bool begin_popup_modal(std::string_view name, bool* p_open = nullptr,
                                             VgWindowFlags flags = VgWindowFlags::None);
VG_API void end_popup();
VG_API void open_popup(std::string_view str_id);
VG_API void open_popup(VgID id);
/// open_popup with NoReopen / NoOpenOverExistingPopup.
VG_API void open_popup(std::string_view str_id, VgPopupFlags flags);
/// Position for the next open_popup() call (default: mouse position).
VG_API void set_next_popup_pos(VgVec2 pos);
VG_API void close_current_popup();
VG_API VG_NODISCARD bool is_popup_open(std::string_view str_id) noexcept;
/// AnyPopupId: any popup at this level; AnyPopupLevel: at any level; AnyPopup: anything open.
VG_API VG_NODISCARD bool is_popup_open(std::string_view str_id, VgPopupFlags flags) noexcept;
VG_API VG_NODISCARD bool begin_popup_context_item(const char* str_id = nullptr, VgMouseButton mb = VgMouseButton::Right);
VG_API VG_NODISCARD bool begin_popup_context_window(const char* str_id = nullptr, VgMouseButton mb = VgMouseButton::Right);
/// Context menu for clicks on empty space (no window under the mouse).
VG_API VG_NODISCARD bool begin_popup_context_void(const char* str_id = nullptr, VgMouseButton mb = VgMouseButton::Right);
/// Mouse position when the current popup was opened.
VG_API VG_NODISCARD VgVec2 get_mouse_pos_on_opening_current_popup() noexcept;
VG_API void open_popup_on_item_click(const char* str_id = nullptr, VgMouseButton mb = VgMouseButton::Right);

// ---------------------------------------------------------------------------
// Widgets — Color picker
// ---------------------------------------------------------------------------

enum class VgColorEditFlags : u32 {
    None           = 0,
    NoAlpha        = 1 << 0,
    NoPicker       = 1 << 1,
    NoOptions      = 1 << 2,
    NoSmallPreview = 1 << 3,
    NoInputs       = 1 << 4,
    NoTooltip      = 1 << 5,
    NoLabel        = 1 << 6,
    NoSidePreview  = 1 << 7,
    NoDragDrop     = 1 << 8,
    NoBorder       = 1 << 9,
    // Display
    DisplayRGB     = 1 << 10,
    DisplayHSV     = 1 << 11,
    DisplayHex     = 1 << 12,
    InputRGB       = 1 << 13,
    InputHSV       = 1 << 14,
    Float          = 1 << 15,
    PickerHueBar   = 1 << 16,
    PickerHueWheel = 1 << 17,
    AlphaBar       = 1 << 18,
    AlphaPreview   = 1 << 19,
    AlphaPreviewHalf = 1 << 20,
    NoColorMarkers = 1 << 21,   // fields without the R/G/B/A markers
    AlphaOpaque    = 1 << 22,   // swatches ignore alpha
    AlphaNoBg      = 1 << 23,   // translucent swatches without the checkerboard
    HDR            = 1 << 24,   // Float fields may go above 1.0
    Uint8          = 1 << 25,   // fields show 0..255 (default; Float shows 0.0..1.0)
};

constexpr VgColorEditFlags operator|(VgColorEditFlags a, VgColorEditFlags b) noexcept {
    return static_cast<VgColorEditFlags>(static_cast<u32>(a) | static_cast<u32>(b));
}

constexpr bool has_flag(VgColorEditFlags flags, VgColorEditFlags test) noexcept {
    return (static_cast<u32>(flags) & static_cast<u32>(test)) != 0;
}

VG_API VG_NODISCARD bool color_edit3(std::string_view label, f32 col[3],
                                      VgColorEditFlags flags = VgColorEditFlags::None);
VG_API VG_NODISCARD bool color_edit4(std::string_view label, f32 col[4],
                                      VgColorEditFlags flags = VgColorEditFlags::None);
/// ref_col: the "original" colour shown in the side preview (click it to restore).
VG_API VG_NODISCARD bool color_picker4(std::string_view label, f32 col[4],
                                        VgColorEditFlags flags = VgColorEditFlags::None,
                                        const f32* ref_col = nullptr);
/// Swatch button: NoAlpha / AlphaOpaque / AlphaNoBg / AlphaPreviewHalf / NoTooltip / NoBorder / NoDragDrop.
VG_API VG_NODISCARD bool color_button(std::string_view desc_id, const f32 col[4], VgColorEditFlags flags,
                                       VgVec2 size = {0, 0});
VG_API VG_NODISCARD bool color_picker3(std::string_view label, f32 col[3], VgColorEditFlags flags = VgColorEditFlags::None);

// ---------------------------------------------------------------------------
// Widgets — Progress
// ---------------------------------------------------------------------------

VG_API void progress_bar(f32 fraction, VgVec2 size = {-1, 0}, std::string_view overlay = {});

// ---------------------------------------------------------------------------
// Widgets — Image
// ---------------------------------------------------------------------------

VG_API void image(VgTextureID tex, VgVec2 size,
                  VgVec2 uv0 = {0, 0}, VgVec2 uv1 = {1, 1}, VgColor tint = {});

// ---------------------------------------------------------------------------
// Widgets — Splitter
// ---------------------------------------------------------------------------

VG_API VG_NODISCARD bool splitter(bool vertical, f32 thickness, f32* size_a, f32* size_b,
                                   f32 min_a = 10.0f, f32 min_b = 10.0f);

// ---------------------------------------------------------------------------
// Widgets — Toolbar / Status bar
// ---------------------------------------------------------------------------

VG_API VG_NODISCARD bool begin_toolbar(const char* label, f32 height = 0.0f);
VG_API void end_toolbar();
VG_API VG_NODISCARD bool toolbar_button(const char* label, bool selected = false);
VG_API void toolbar_separator();
VG_API VG_NODISCARD bool begin_status_bar(f32 height = 0.0f);
VG_API void end_status_bar();
VG_API void status_bar_text(const char* text);
VG_API void status_bar_separator();

// Widgets — Toast notifications: see vangui/app/vg_notify.h (included via vg_modules.h)

// ---------------------------------------------------------------------------
// Widgets — Extras (breadcrumbs, pagination, avatars, cards, accordion, badges)
// ---------------------------------------------------------------------------

VG_API VG_NODISCARD bool breadcrumb_item(const char* label, bool is_last = false);
VG_API VG_NODISCARD bool pagination(int* current_page, int total_pages, int visible_range = 5);
VG_API void avatar(const char* initials, f32 radius = 16.0f, VgColor bg_color = k_color_auto);
VG_API void avatar_image(VgTextureID tex, f32 radius = 16.0f);
VG_API VG_NODISCARD bool begin_card(const char* label, f32 width = 0.0f);
VG_API void end_card();
VG_API VG_NODISCARD bool accordion(const char* label, bool* open);
VG_API void badge(const char* text, VgColor bg_color = k_color_auto);
VG_API void badge_overlay(int count);

// Widgets — Loading indicators: see vangui/widgets/vg_loading.h (included via vg_modules.h)

// ---------------------------------------------------------------------------
// Tables
// ---------------------------------------------------------------------------

enum class VgTableColumnFlags : u32 {
    None           = 0,
    DefaultSort    = 1 << 0,
    PreferSortAsc  = 1 << 1,
    PreferSortDesc = 1 << 2,
    WidthFixed     = 1 << 3,
    WidthStretch   = 1 << 4,
    NoResize       = 1 << 5,
    NoSort         = 1 << 6,
    NoHide         = 1 << 7,
    Disabled          = 1 << 8,    // never shown, not even in the context menu
    DefaultHide       = 1 << 9,    // hidden until the user shows it
    NoReorder         = 1 << 10,
    NoClip            = 1 << 11,   // cell content may draw outside the column
    NoSortAscending   = 1 << 12,
    NoSortDescending  = 1 << 13,
    NoHeaderLabel     = 1 << 14,   // table_headers_row() leaves the label out
    NoHeaderWidth     = 1 << 15,   // the label does not count for auto-fit
    IndentEnable      = 1 << 16,   // keep tree indentation in this column (default for column 0)
    IndentDisable     = 1 << 17,
    AngledHeader      = 1 << 18,   // label drawn rotated by table_angled_headers_row()
    PreferSortAscending  = PreferSortAsc,
    PreferSortDescending = PreferSortDesc,
    // Status, returned by table_get_column_flags():
    IsEnabled         = 1 << 24,
    IsVisible         = 1 << 25,
    IsSorted          = 1 << 26,
    IsHovered         = 1 << 27,
};

constexpr VgTableColumnFlags operator|(VgTableColumnFlags a, VgTableColumnFlags b) noexcept {
    return static_cast<VgTableColumnFlags>(static_cast<u32>(a) | static_cast<u32>(b));
}

constexpr VgTableColumnFlags operator&(VgTableColumnFlags a, VgTableColumnFlags b) noexcept {
    return static_cast<VgTableColumnFlags>(static_cast<u32>(a) & static_cast<u32>(b));
}

constexpr bool has_flag(VgTableColumnFlags flags, VgTableColumnFlags test) noexcept {
    return (static_cast<u32>(flags) & static_cast<u32>(test)) != 0;
}

enum class VgTableFlags : u32 {
    None              = 0,
    Resizable         = 1 << 0,
    Reorderable       = 1 << 1,
    Hideable          = 1 << 2,
    Sortable          = 1 << 3,
    NoSavedSettings   = 1 << 4,
    ContextMenuInBody = 1 << 5,
    // Decorations
    RowBg             = 1 << 6,
    BordersInnerH     = 1 << 7,
    BordersOuterH     = 1 << 8,
    BordersInnerV     = 1 << 9,
    BordersOuterV     = 1 << 10,
    BordersH          = BordersInnerH | BordersOuterH,
    BordersV          = BordersInnerV | BordersOuterV,
    BordersInner      = BordersInnerH | BordersInnerV,
    BordersOuter      = BordersOuterH | BordersOuterV,
    Borders           = BordersInner | BordersOuter,
    NoBordersInBody   = 1 << 11,
    // Sizing
    SizingFixedFit    = 1 << 12,
    SizingFixedSame   = 1 << 13,
    SizingStretchProp = 1 << 14,
    SizingStretchSame = 1 << 15,
    // Scrolling
    ScrollX           = 1 << 16,
    ScrollY           = 1 << 17,
    NoBordersInBodyUntilResize = 1 << 18,   // body column lines only while resizing
    NoHostExtendX     = 1 << 19,   // all-fixed table: as wide as its columns
    NoHostExtendY     = 1 << 20,   // outer_size.y is the exact height (default: a minimum)
    NoKeepColumnsVisible = 1 << 21,
    PreciseWidths     = 1 << 22,   // stretch widths are not rounded up to fill
    NoClip            = 1 << 23,   // cells may draw outside their column
    PadOuterX         = 1 << 24,   // padding at the left / right table edges
    NoPadOuterX       = 1 << 25,
    NoPadInnerX       = 1 << 26,   // no padding between columns
    SortMulti         = 1 << 27,   // Shift+click adds sort keys
    SortTristate      = 1 << 28,   // sorting can be switched off again
    HighlightHoveredColumn = 1 << 29,
};

constexpr VgTableFlags operator|(VgTableFlags a, VgTableFlags b) noexcept {
    return static_cast<VgTableFlags>(static_cast<u32>(a) | static_cast<u32>(b));
}

constexpr VgTableFlags operator&(VgTableFlags a, VgTableFlags b) noexcept {
    return static_cast<VgTableFlags>(static_cast<u32>(a) & static_cast<u32>(b));
}

constexpr bool has_flag(VgTableFlags flags, VgTableFlags test) noexcept {
    return (static_cast<u32>(flags) & static_cast<u32>(test)) != 0;
}

enum class VgSortDirection : u8 { None = 0, Ascending = 1, Descending = 2 };

struct VgTableColumnSortSpec {
    i32             column_index = 0;
    i32             sort_order   = 0;     // 0 = primary key, 1 = secondary...
    VgSortDirection direction    = VgSortDirection::Ascending;
    VgID            column_user_id = VgID::None;   // from table_setup_column()
};

enum class VgTableRowFlags : u32 {
    None    = 0,
    Headers = 1 << 0,   // drawn like the header row (TableHeaderBg)
};
VG_FLAGS_ENUM(VgTableRowFlags)
/// Which background table_set_bg_color() sets.
enum class VgTableBgTarget : i32 {
    None   = 0,
    RowBg0 = 1,   // replaces the RowBg alternating colour
    RowBg1 = 2,   // drawn over RowBg0 (e.g. selection)
    CellBg = 3,   // one cell
};

/// Returned by table_get_sort_specs(). When `dirty` is true, sort your data
/// and set dirty = false.
struct VgTableSortSpecs {
    const VgTableColumnSortSpec* specs = nullptr;
    i32  specs_count = 0;
    bool dirty = false;
};

VG_API VG_NODISCARD bool begin_table(std::string_view str_id, i32 column_count,
                                      VgTableFlags flags = VgTableFlags::None,
                                      VgVec2 outer_size = {0, 0});
/// inner_width: with ScrollX, the width the columns share (0 = the visible width).
VG_API VG_NODISCARD bool begin_table(std::string_view str_id, i32 column_count, VgTableFlags flags,
                                      VgVec2 outer_size, f32 inner_width);
VG_API void end_table();
VG_API void table_setup_column(std::string_view label,
                                VgTableColumnFlags flags = VgTableColumnFlags::None,
                                f32 init_width_or_weight = 0.0f);
/// user_id comes back in the sort specs (column_user_id).
VG_API void table_setup_column(std::string_view label, VgTableColumnFlags flags,
                                f32 init_width_or_weight, VgID user_id);
VG_API void table_headers_row();
VG_API void table_next_row(f32 min_row_height = 0.0f);
VG_API void table_next_row(VgTableRowFlags row_flags, f32 min_row_height = 0.0f);
VG_API VG_NODISCARD bool table_set_column_index(i32 column_n);
VG_API VG_NODISCARD bool table_next_column();
VG_API VG_NODISCARD bool table_needs_sort();
VG_API VG_NODISCARD VgTableSortSpecs* table_get_sort_specs() noexcept;
VG_API VG_NODISCARD const char* table_get_column_name(i32 column_n = -1) noexcept;
VG_API void table_setup_scroll_freeze(i32 cols, i32 rows);
VG_API void table_header(std::string_view label);
VG_API VG_NODISCARD i32 table_get_column_count() noexcept;
VG_API VG_NODISCARD i32 table_get_column_index() noexcept;
VG_API VG_NODISCARD i32 table_get_row_index() noexcept;
VG_API VG_NODISCARD u32 table_get_column_flags(i32 column_n = -1) noexcept;
VG_API void table_set_column_enabled(i32 column_n, bool enabled);

// ---------------------------------------------------------------------------
// Viewports / platform windows (1.x multi-viewport)
// ---------------------------------------------------------------------------
// With viewports enabled, a window dragged (partly) outside the main window
// gets its own OS window, created through the VgPlatformIO callbacks the
// platform and renderer backends install. Coordinates stay relative to the
// main viewport's client area: a secondary viewport at pos (x, y) is an OS
// window whose client origin is main_client_origin + (x, y); platform backends
// translate mouse positions from secondary windows by adding viewport->pos.
//
//   vg::enable_viewports(true);                // after the backends' init()
//   ... per frame: new_frame(); ui; render(); renderer.render_draw_data(*get_draw_data());
//   vg::update_platform_windows();
//   vg::render_platform_windows_default();
//   ... before shutting the backends down: vg::destroy_platform_windows();

enum class VgViewportFlags : u32 {
    None               = 0,
    IsPlatformWindow   = 1 << 0,
    IsPlatformMonitor  = 1 << 1,
    OwnedByApp         = 1 << 2,    // created/managed by the application (the main viewport)
    NoDecoration       = 1 << 3,    // no OS title bar / borders
    NoTaskBarIcon      = 1 << 4,
    NoFocusOnAppearing = 1 << 5,
    NoFocusOnClick     = 1 << 6,
    NoInputs           = 1 << 7,    // mouse passes through (while dragging it)
    NoRendererClear    = 1 << 8,
    NoAutoMerge        = 1 << 9,    // never merge back into the main viewport
    TopMost            = 1 << 10,   // tooltips
    CanHostOtherWindows= 1 << 11,
    IsMinimized        = 1 << 12,   // updated by update_platform_windows()
    IsFocused          = 1 << 13,
};
VG_FLAGS_ENUM(VgViewportFlags)

struct VgViewport {
    VgID            id = VgID::None;
    VgViewportFlags flags = VgViewportFlags::None;
    VgVec2          pos{};                 // main-viewport-relative coordinates
    VgVec2          size{};
    VgVec2          work_pos{};            // minus menu bars / task bars
    VgVec2          work_size{};
    f32             dpi_scale = 1.0f;
    VgID            parent_viewport_id = VgID::None;
    const VgDrawData* draw_data = nullptr; // valid after render()

    // Backend data
    void* renderer_user_data = nullptr;
    void* platform_user_data = nullptr;
    void* platform_handle = nullptr;       // GLFWwindow*, SDL_Window*, HWND...
    void* platform_handle_raw = nullptr;   // HWND / NSWindow* when platform_handle is a wrapper
    bool  platform_window_created = false;
    bool  platform_request_move = false;   // set by the platform backend when the OS moved it
    bool  platform_request_resize = false;
    bool  platform_request_close = false;

    VG_NODISCARD VgVec2 get_center() const noexcept { return {pos.x + size.x * 0.5f, pos.y + size.y * 0.5f}; }
    VG_NODISCARD VgVec2 get_work_center() const noexcept { return {work_pos.x + work_size.x * 0.5f, work_pos.y + work_size.y * 0.5f}; }
};

struct VgPlatformMonitor {
    VgVec2 main_pos{}, main_size{};        // main-viewport-relative
    VgVec2 work_pos{}, work_size{};
    f32    dpi_scale = 1.0f;
    void*  platform_handle = nullptr;
};

/// Callbacks the backends install to drive secondary OS windows. Every one is
/// optional except platform_create_window/platform_destroy_window, which
/// enable_viewports() requires.
struct VgPlatformIO {
    // Platform (window system)
    void   (*platform_create_window)(VgViewport* vp) = nullptr;
    void   (*platform_destroy_window)(VgViewport* vp) = nullptr;
    void   (*platform_show_window)(VgViewport* vp) = nullptr;
    void   (*platform_set_window_pos)(VgViewport* vp, VgVec2 pos) = nullptr;
    VgVec2 (*platform_get_window_pos)(VgViewport* vp) = nullptr;
    void   (*platform_set_window_size)(VgViewport* vp, VgVec2 size) = nullptr;
    VgVec2 (*platform_get_window_size)(VgViewport* vp) = nullptr;
    void   (*platform_set_window_focus)(VgViewport* vp) = nullptr;
    bool   (*platform_get_window_focus)(VgViewport* vp) = nullptr;
    bool   (*platform_get_window_minimized)(VgViewport* vp) = nullptr;
    void   (*platform_set_window_title)(VgViewport* vp, const char* title) = nullptr;
    void   (*platform_set_window_alpha)(VgViewport* vp, f32 alpha) = nullptr;
    void   (*platform_update_window)(VgViewport* vp) = nullptr;
    void   (*platform_render_window)(VgViewport* vp, void* render_arg) = nullptr;
    void   (*platform_swap_buffers)(VgViewport* vp, void* render_arg) = nullptr;
    f32    (*platform_get_window_dpi_scale)(VgViewport* vp) = nullptr;
    void   (*platform_on_changed_viewport)(VgViewport* vp) = nullptr;
    void*  platform_user_data = nullptr;
    // Renderer
    void   (*renderer_create_window)(VgViewport* vp) = nullptr;
    void   (*renderer_destroy_window)(VgViewport* vp) = nullptr;
    void   (*renderer_set_window_size)(VgViewport* vp, VgVec2 size) = nullptr;
    void   (*renderer_render_window)(VgViewport* vp, void* render_arg) = nullptr;
    void   (*renderer_swap_buffers)(VgViewport* vp, void* render_arg) = nullptr;
    void*  renderer_user_data = nullptr;

    std::vector<VgPlatformMonitor> monitors;   // optional; popups are kept on a monitor

    // Configuration (1.x ConfigViewports*)
    bool config_no_auto_merge = false;          // every floating window gets its own viewport
    bool config_no_task_bar_icon = false;
    bool config_no_decoration = true;
    bool config_no_default_parent = false;
};

VG_API VgPlatformIO& get_platform_io();
/// Turns multi-viewport on/off. Returns false (and stays off) when the
/// platform backend did not install platform_create_window/destroy_window.
VG_API bool enable_viewports(bool on);
VG_API VG_NODISCARD bool are_viewports_enabled() noexcept;
VG_API VG_NODISCARD VgViewport* get_main_viewport();
VG_API VG_NODISCARD VgViewport* get_window_viewport();
/// The viewport under the mouse (backend-reported when it can, else by rectangle).
VG_API VG_NODISCARD VgViewport* get_mouse_viewport();
VG_API VG_NODISCARD VgViewport* find_viewport_by_id(VgID id);
VG_API VG_NODISCARD VgViewport* find_viewport_by_platform_handle(void* platform_handle);
VG_API VG_NODISCARD std::vector<VgViewport*> get_viewports();
VG_API void set_next_window_viewport(VgID viewport_id);
/// Background / foreground draw lists of a specific viewport (nullptr = main).
VG_API VgDrawList* get_background_draw_list(VgViewport* viewport);
VG_API VgDrawList* get_foreground_draw_list(VgViewport* viewport);
/// The platform backend reports which viewport the mouse is over (None = unknown).
VG_API void add_mouse_viewport_event(VgID viewport_id);
/// Creates, moves, resizes and destroys the OS windows (call after render()).
VG_API void update_platform_windows();
/// Renders every visible secondary viewport through the callbacks.
VG_API void render_platform_windows_default(void* platform_render_arg = nullptr, void* renderer_render_arg = nullptr);
/// Destroys every secondary OS window (call before shutting the backends down).
VG_API void destroy_platform_windows();

// Docking
// ---------------------------------------------------------------------------

enum class VgDockDir : u8 {
    None  = 0,
    Left  = 1,
    Right = 2,
    Up    = 3,
    Down  = 4,
};

/// Flags for dock_space() / dock_space_over_viewport().
enum class VgDockNodeFlags : u32 {
    None                     = 0,
    KeepAliveOnly            = 1 << 0,   // don't display the dock space but keep it (and its windows) docked
    NoDockingOverCentralNode = 1 << 2,   // the central node stays empty: no tab drop target there
    PassthruCentralNode      = 1 << 3,   // central node draws no background (see the 3D scene behind)
    NoDockingSplit           = 1 << 4,   // no split drop targets
    NoResize                 = 1 << 5,   // splitters can't be dragged
    AutoHideTabBar           = 1 << 6,   // a node holding one window shows no tab strip
    NoUndocking              = 1 << 7,   // tabs can't be dragged out
};
VG_FLAGS_ENUM(VgDockNodeFlags)

/// Groups windows that may dock together (1.x VanGuiWindowClass). Windows only
/// dock into dock spaces/nodes of the same class; class 0 is the default.
struct VgWindowClass {
    VgID            class_id = VgID::None;
    VgID            parent_viewport_id = VgID::None;   // platform parent for its viewport (None: main)
    u32             viewport_flags_override_set = 0;   // VgViewportFlags added to its viewport
    u32             viewport_flags_override_clear = 0; // VgViewportFlags removed from its viewport
    VgDockNodeFlags dock_node_flags_override_set = VgDockNodeFlags::None;
    bool            docking_always_tab_bar = false;    // show a tab strip even for a single window
    bool            docking_allow_unclassed = true;    // may also dock with class-0 windows
};

/// Dock space inside the current window. Returns the root node ID.
VG_API VgID dock_space(VgVec2 size = {0, 0});
/// Dock space with an explicit ID (several per context), flags and class.
VG_API VgID dock_space(VgID dockspace_id, VgVec2 size, VgDockNodeFlags flags = VgDockNodeFlags::None,
                       const VgWindowClass* window_class = nullptr);
/// Full-screen dock space below the main menu bar (one-liner).
VG_API VgID dock_space_over_viewport();
/// Dock space covering `viewport` (nullptr: the main viewport).
VG_API VgID dock_space_over_viewport(VgID dockspace_id, const VgViewport* viewport,
                                      VgDockNodeFlags flags = VgDockNodeFlags::None,
                                      const VgWindowClass* window_class = nullptr);
VG_API VgID dock_space_over_viewport(VgID dockspace_id, VgDockNodeFlags flags = VgDockNodeFlags::None,
                                     const VgWindowClass* window_class = nullptr);
/// Dock the next window into a node (cond: Always / Once / FirstUseEver / Appearing).
VG_API void set_next_window_dock_id(VgID dock_id, VgCond cond = VgCond::Always);
VG_API void set_next_window_class(const VgWindowClass* window_class);
/// Leaf node the current window is docked in (None when floating).
VG_API VG_NODISCARD VgID get_window_dock_id();
VG_API VG_NODISCARD bool is_window_dock_floating_host();
/// Docking only while Shift is held (1.x ConfigDockingWithShift).
VG_API void set_docking_with_shift(bool on);
/// ID used by docking for a window name (same as the window's own ID).
VG_API VG_NODISCARD VgID get_window_id(std::string_view window_name) noexcept;
/// Dock a window into `node_id` (dir None = as a tab, otherwise split that way).
VG_API bool dock_window(VgID window_id, VgID node_id, VgDockDir dir = VgDockDir::None);
VG_API bool dock_window(std::string_view window_name, VgID node_id, VgDockDir dir = VgDockDir::None);
/// Split a leaf node; returns the new node at `dir` and the remaining node.
VG_API bool dock_builder_split(VgID node_id, VgDockDir dir, f32 ratio, VgID* out_id_at_dir, VgID* out_id_opposite);
VG_API void dock_builder_clear();
VG_API bool undock_window(VgID window_id);
VG_API VG_NODISCARD bool is_window_docked(VgID window_id);
VG_API VG_NODISCARD VgRect get_dock_node_rect(VgID node_id);
VG_API void dock_set_split_ratio(VgID node_id, f32 ratio);
VG_API VG_NODISCARD std::string dock_layout_to_string();
VG_API void dock_layout_from_string(std::string_view layout_str);
VG_API void dock_shutdown();

// ---------------------------------------------------------------------------
// Icons — Procedural vector icons (draw directly into a VgDrawList)
// ---------------------------------------------------------------------------

// Icon draw function type
using IconDrawFn = void(*)(VgDrawList&, VgVec2, f32, VgColor, f32);

// Directional arrows (filled triangles)
VG_API void icon_arrow_right(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col);
VG_API void icon_arrow_left(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col);
VG_API void icon_arrow_up(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col);
VG_API void icon_arrow_down(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col);

// Chevrons (stroked angle brackets)
VG_API void icon_chevron_right(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, f32 thickness = 1.5f);
VG_API void icon_chevron_left(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, f32 thickness = 1.5f);
VG_API void icon_chevron_up(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, f32 thickness = 1.5f);
VG_API void icon_chevron_down(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, f32 thickness = 1.5f);

// Actions
VG_API void icon_close(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, f32 thickness = 1.5f);
VG_API void icon_plus(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, f32 thickness = 1.5f);
VG_API void icon_minus(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, f32 thickness = 1.5f);
VG_API void icon_check(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, f32 thickness = 1.5f);
VG_API void icon_search(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, f32 thickness = 1.5f);
VG_API void icon_gear(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, f32 thickness = 1.5f);
VG_API void icon_menu(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, f32 thickness = 1.5f);
VG_API void icon_more_vert(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col);
VG_API void icon_more_horiz(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col);
VG_API void icon_home(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, f32 thickness = 1.5f);
VG_API void icon_star(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, bool filled = false);
VG_API void icon_heart(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, bool filled = false);
VG_API void icon_eye(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, f32 thickness = 1.5f);
VG_API void icon_trash(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, f32 thickness = 1.5f);
VG_API void icon_edit(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, f32 thickness = 1.5f);
VG_API void icon_copy(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, f32 thickness = 1.5f);
VG_API void icon_lock(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, f32 thickness = 1.5f);
VG_API void icon_unlock(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, f32 thickness = 1.5f);
VG_API void icon_warning(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, f32 thickness = 1.5f);
VG_API void icon_info(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, f32 thickness = 1.5f);
VG_API void icon_refresh(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, f32 thickness = 1.5f);
VG_API void icon_download(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, f32 thickness = 1.5f);
VG_API void icon_upload(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, f32 thickness = 1.5f);
VG_API void icon_file(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, f32 thickness = 1.5f);
VG_API void icon_folder(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, f32 thickness = 1.5f);
VG_API void icon_user(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, f32 thickness = 1.5f);
VG_API void icon_power(VgDrawList& dl, VgVec2 pos, f32 sz, VgColor col, f32 thickness = 1.5f);

/// Icon button — draws an icon as a clickable button.
VG_API VG_NODISCARD bool icon_button(const char* label, IconDrawFn draw_fn, f32 sz = 0.0f);

// ---------------------------------------------------------------------------
// Animation system
// ---------------------------------------------------------------------------

enum class VgEaseType : u8 {
    Linear,
    InQuad, OutQuad, InOutQuad,
    InCubic, OutCubic, InOutCubic,
    InQuart, OutQuart, InOutQuart,
    InQuint, OutQuint, InOutQuint,
    InSine, OutSine, InOutSine,
    InExpo, OutExpo, InOutExpo,
    InCirc, OutCirc, InOutCirc,
    InElastic, OutElastic, InOutElastic,
    InBack, OutBack, InOutBack,
    InBounce, OutBounce, InOutBounce,
    Spring,          // damped oscillation settling at 1
    COUNT
};

/// A tween is advanced automatically every frame by new_frame(). The reference
/// returned by anim_tween() is valid until the next frame.
struct VgTween {
    VgID        id{};
    f32         from      = 0.0f;
    f32         to        = 0.0f;
    f32         current   = 0.0f;
    f32         duration  = 0.3f;    // seconds
    f32         elapsed   = 0.0f;
    f32         delay     = 0.0f;    // seconds before start
    VgEaseType  ease_type = VgEaseType::OutCubic;
    bool        active    = false;
    bool        finished  = false;
    bool        loop      = false;
    bool        ping_pong = false;
    bool        reversed  = false;
    bool        lerp_only = false;   // internal: created by anim_lerp()
    i32         loop_count = 0;      // 0 = infinite, >0 = N times
    u64         last_frame = 0;
    std::function<void(f32)> on_update;
    std::function<void()>    on_complete;
};

/// Evaluate an easing curve at t in [0,1].
VG_API VG_NODISCARD f32 ease_value(VgEaseType type, f32 t) noexcept;

VG_API VG_NODISCARD VgTween& anim_tween(VgID id, f32 from, f32 to, f32 duration,
                                          VgEaseType ease = VgEaseType::OutCubic);
VG_API VG_NODISCARD f32 anim_value(VgID id, f32 default_val = 0.0f);
VG_API VG_NODISCARD f32 anim_lerp(VgID id, f32 target, f32 speed);
VG_API VG_NODISCARD VgColor anim_color(VgID id, VgColor target, f32 speed);
VG_API void anim_cancel(VgID id);
VG_API void anim_set_time_scale(f32 scale);
VG_API void anim_update(f32 dt);
VG_API VG_NODISCARD f32 anim_hover(VgID id, bool is_hovered, f32 speed = 8.0f);
VG_API VG_NODISCARD f32 anim_active(VgID id, bool is_active, f32 speed = 8.0f);
VG_API void anim_clear_all();

// Visual effects (shadows, gradients, glass, ripples): vangui/draw/vg_effects.h

// ---------------------------------------------------------------------------
// Controller / gamepad
// ---------------------------------------------------------------------------
//
// Backends feed the controller snapshot before new_frame(); pressed/released
// edges are then valid during that frame. No device code or allocation lives
// here, so tests and tools can drive a controller headlessly.
//
//   vg::gamepad_connect();
//   vg::gamepad_set_stick(false, lx, ly);
//   vg::gamepad_set_button(vg::VgGamepadButton::A, a_down);
//   if (vg::gamepad_pressed(vg::VgGamepadButton::Start)) pause();

VG_API void gamepad_connect(i32 index = 0);
VG_API void gamepad_disconnect();
VG_API void gamepad_reset();
VG_API VG_NODISCARD bool gamepad_connected();
VG_API VG_NODISCARD i32  gamepad_index();

VG_API void gamepad_set_button(VgGamepadButton button, bool down);
VG_API void gamepad_set_axis(VgGamepadAxis axis, f32 value);
VG_API void gamepad_set_stick(bool right, f32 x, f32 y);
VG_API void gamepad_set_trigger(bool right, f32 value);

VG_API VG_NODISCARD bool gamepad_down(VgGamepadButton button);
VG_API VG_NODISCARD bool gamepad_pressed(VgGamepadButton button);
VG_API VG_NODISCARD bool gamepad_released(VgGamepadButton button);
VG_API VG_NODISCARD f32  gamepad_axis(VgGamepadAxis axis);
VG_API VG_NODISCARD VgVec2 gamepad_stick(bool right = false);
VG_API VG_NODISCARD f32  gamepad_trigger(bool right = false);

/// Stick deadzone (0..0.9), shared with spatial navigation.
VG_API void gamepad_set_deadzone(f32 deadzone);
VG_API VG_NODISCARD f32 gamepad_deadzone();
/// Live snapshot, including rumble levels for the backend to forward.
VG_API VG_NODISCARD const VgGamepadState& gamepad_state();
/// Requests rumble; false when no controller is connected.
VG_API bool gamepad_rumble(f32 low, f32 high, f32 seconds = 0.2f);

VG_API VG_NODISCARD const char* gamepad_button_name(VgGamepadButton button) noexcept;
/// Parses "A", "dpad up", "LB", "South", ...; COUNT when unknown.
VG_API VG_NODISCARD VgGamepadButton gamepad_button_from_string(std::string_view name);

// ---------------------------------------------------------------------------
// Keyboard / gamepad spatial navigation
// ---------------------------------------------------------------------------

VG_API void nav_enable();
VG_API void nav_disable();
VG_API VG_NODISCARD bool nav_is_enabled();
VG_API void nav_register_item(VgID id, VgRect rect);
VG_API VG_NODISCARD bool nav_is_focused(VgID id);
VG_API void nav_set_focus(VgID id);
VG_API void nav_update();
VG_API void nav_render_focus_ring();
VG_API VG_NODISCARD VgID nav_get_focused_id();
VG_API VG_NODISCARD bool nav_wants_capture_keyboard();
VG_API void nav_set_gamepad(f32 lx, f32 ly, bool a, bool b,
                             bool lb, bool rb, bool start, bool back);

// ---------------------------------------------------------------------------
// ID stack
// ---------------------------------------------------------------------------

VG_API void push_id(std::string_view str_id);
VG_API void push_id(const char* str_id);
VG_API void push_id(i32 int_id);
VG_API void push_id(const void* ptr_id);
/// ID from the characters [str_id_begin, str_id_end) (end nullptr: up to the terminator).
VG_API void push_id(const char* str_id_begin, const char* str_id_end);
VG_API void pop_id();
VG_API VG_NODISCARD VgID get_id(std::string_view str_id);
VG_API VG_NODISCARD VgID get_id(const char* str_id);
VG_API VG_NODISCARD VgID get_id(const char* str_id_begin, const char* str_id_end);

// ---------------------------------------------------------------------------
// Style
// ---------------------------------------------------------------------------

VG_API VG_NODISCARD VgStyle& get_style() noexcept;
VG_API VG_NODISCARD const char* get_style_color_name(VgStyleColor idx) noexcept;
VG_API void push_style_color(VgStyleColor idx, VgColor col);
VG_API void pop_style_color(i32 count = 1);
VG_API void push_style_var(VgStyleVar idx, f32 val);
VG_API void push_style_var(VgStyleVar idx, VgVec2 val);
VG_API void pop_style_var(i32 count = 1);
VG_API void push_style_var_x(VgStyleVar idx, f32 val);
VG_API void push_style_var_y(VgStyleVar idx, f32 val);
VG_API void push_font(usize font_index);   // index returned by VgFontAtlas::add_font*
/// Also sets the font size in pixels (0 keeps the current size); the glyphs are
/// scaled from the size the font was baked at.
VG_API void push_font(usize font_index, f32 size_pixels);
VG_API void push_font(void* font);         // legacy: pointer to a usize font index
VG_API void pop_font();
VG_API VG_NODISCARD f32 get_font_size() noexcept;
VG_API void push_text_wrap_pos(f32 wrap_pos_x = 0.0f);
VG_API void pop_text_wrap_pos();
VG_API void push_item_flag(u32 option, bool enabled);
inline void push_item_flag(VgItemFlags option, bool enabled) { push_item_flag(static_cast<u32>(option), enabled); }
VG_API void pop_item_flag();
VG_API VG_NODISCARD u32 get_color_u32(VgStyleColor idx, f32 alpha_mul = 1.0f) noexcept;
VG_API VG_NODISCARD u32 get_color_u32(VgColor col) noexcept;

// Color conversions (all channels 0..1)
VG_API void color_convert_rgb_to_hsv(f32 r, f32 g, f32 b, f32& out_h, f32& out_s, f32& out_v) noexcept;
VG_API void color_convert_hsv_to_rgb(f32 h, f32 s, f32 v, f32& out_r, f32& out_g, f32& out_b) noexcept;
/// HSL <-> RGB, every component 0..1 (hue wraps).
VG_API void color_convert_rgb_to_hsl(f32 r, f32 g, f32 b, f32& out_h, f32& out_s, f32& out_l) noexcept;
VG_API void color_convert_hsl_to_rgb(f32 h, f32 s, f32 l, f32& out_r, f32& out_g, f32& out_b) noexcept;
VG_API VG_NODISCARD VgVec4 color_convert_u32_to_float4(u32 in) noexcept;
VG_API VG_NODISCARD u32 color_convert_float4_to_u32(VgVec4 in) noexcept;

/// Style color presets
VG_API void style_colors_dark();
VG_API void style_colors_light();
VG_API void style_colors_classic();
/// Fill `dst` instead of the current style (nullptr: the current style).
VG_API void style_colors_dark(VgStyle* dst);
VG_API void style_colors_light(VgStyle* dst);
VG_API void style_colors_classic(VgStyle* dst);
/// Combo that switches between the built-in Dark/Light/Classic colors.
VG_API bool show_style_selector(std::string_view label);
/// Combo listing the fonts in the atlas; switches the default font.
VG_API void show_font_selector(std::string_view label);
/// Convenience aliases
VG_API void set_dark_theme();
VG_API void set_light_theme();

// ---------------------------------------------------------------------------
// Font atlas
// ---------------------------------------------------------------------------

VG_API VG_NODISCARD VgFontAtlas& get_font_atlas() noexcept;

// ---------------------------------------------------------------------------
// Draw list access
// ---------------------------------------------------------------------------

VG_API VG_NODISCARD VgDrawList* get_window_draw_list() noexcept;
VG_API VG_NODISCARD VgDrawList* get_foreground_draw_list() noexcept;
VG_API VG_NODISCARD VgDrawList* get_background_draw_list() noexcept;

// ---------------------------------------------------------------------------
// Item status queries
// ---------------------------------------------------------------------------

VG_API VG_NODISCARD bool is_item_hovered(VgHoveredFlags flags = VgHoveredFlags::None) noexcept;
VG_API VG_NODISCARD bool is_item_active() noexcept;
VG_API VG_NODISCARD bool is_item_focused() noexcept;
VG_API VG_NODISCARD bool is_item_clicked(VgMouseButton button = VgMouseButton::Left) noexcept;
VG_API VG_NODISCARD bool is_item_double_clicked(VgMouseButton button = VgMouseButton::Left) noexcept;
VG_API VG_NODISCARD bool is_item_toggled_open() noexcept;
VG_API VG_NODISCARD bool is_item_edited() noexcept;
VG_API VG_NODISCARD bool is_item_activated() noexcept;
VG_API VG_NODISCARD bool is_item_deactivated() noexcept;
VG_API VG_NODISCARD bool is_item_deactivated_after_edit() noexcept;
VG_API VG_NODISCARD VgID get_item_id() noexcept;
VG_API void set_next_item_allow_overlap() noexcept;
VG_API void set_item_default_focus() noexcept;
VG_API VG_NODISCARD bool is_any_item_hovered() noexcept;
VG_API VG_NODISCARD bool is_any_item_active() noexcept;
VG_API VG_NODISCARD bool is_any_item_focused() noexcept;
VG_API VG_NODISCARD bool is_item_visible() noexcept;
/// Would a rectangle of `size` at the cursor (or [min, max]) be visible?
VG_API VG_NODISCARD bool is_rect_visible(VgVec2 size) noexcept;
VG_API VG_NODISCARD bool is_rect_visible(VgVec2 rect_min, VgVec2 rect_max) noexcept;
VG_API VG_NODISCARD VgVec2 get_item_rect_min() noexcept;
VG_API VG_NODISCARD VgVec2 get_item_rect_max() noexcept;
VG_API VG_NODISCARD VgVec2 get_item_rect_size() noexcept;

// ---------------------------------------------------------------------------
// Mouse queries
// ---------------------------------------------------------------------------

VG_API VG_NODISCARD VgVec2 get_mouse_pos() noexcept;
VG_API VG_NODISCARD VgVec2 get_mouse_drag_delta(VgMouseButton btn = VgMouseButton::Left) noexcept;
/// {0,0} until the mouse moved lock_threshold pixels from the click (< 0: VgConfig::mouse_drag_threshold).
VG_API VG_NODISCARD VgVec2 get_mouse_drag_delta(VgMouseButton btn, f32 lock_threshold) noexcept;
VG_API VG_NODISCARD bool is_mouse_clicked(VgMouseButton btn) noexcept;
/// repeat: also true at the key-repeat rate while the button stays down.
VG_API VG_NODISCARD bool is_mouse_clicked(VgMouseButton btn, bool repeat) noexcept;
VG_API VG_NODISCARD bool is_mouse_double_clicked(VgMouseButton btn) noexcept;
VG_API VG_NODISCARD bool is_mouse_down(VgMouseButton btn) noexcept;
VG_API VG_NODISCARD bool is_mouse_released(VgMouseButton btn) noexcept;
VG_API VG_NODISCARD bool is_mouse_hovering_rect(VgVec2 r_min, VgVec2 r_max) noexcept;
/// clip = false tests the rectangle as given instead of its part inside the current clip rect.
VG_API VG_NODISCARD bool is_mouse_hovering_rect(VgVec2 r_min, VgVec2 r_max, bool clip) noexcept;
VG_API VG_NODISCARD bool is_mouse_dragging(VgMouseButton btn, f32 lock_threshold = -1.0f) noexcept;
VG_API VG_NODISCARD i32  get_mouse_clicked_count(VgMouseButton btn) noexcept;

// ---------------------------------------------------------------------------
// Column queries (simple columns)
// ---------------------------------------------------------------------------
VG_API VG_NODISCARD i32 get_column_index() noexcept;
VG_API VG_NODISCARD f32 get_column_width(i32 column_index = -1) noexcept;
VG_API void set_column_width(i32 column_index, f32 width) noexcept;
VG_API VG_NODISCARD f32 get_column_offset(i32 column_index = -1) noexcept;
VG_API void set_column_offset(i32 column_index, f32 offset_x) noexcept;
VG_API VG_NODISCARD i32 get_columns_count() noexcept;

// ---------------------------------------------------------------------------
// Keyboard queries
// ---------------------------------------------------------------------------

VG_API VG_NODISCARD bool is_key_pressed(VgKey key) noexcept;
VG_API VG_NODISCARD bool is_key_pressed(VgKey key, bool repeat) noexcept;
/// True on the press frame and then at the OS-like repeat rate while held.
VG_API VG_NODISCARD bool is_key_pressed_repeat(VgKey key) noexcept;
/// One-liner keyboard shortcut: shortcut(VgModFlags::Ctrl, VgKey::S).
VG_API VG_NODISCARD bool shortcut(VgModFlags mods, VgKey key) noexcept;

/// Who gets a shortcut when several places ask for the same chord. The best
/// route from the previous frame wins: the active item, then the focused
/// window (deepest first), then global routes.
enum class VgInputFlags : u32 {
    None                 = 0,
    Repeat               = 1 << 0,    // also fire on key repeat
    RouteActive          = 1 << 10,   // only for the active item
    RouteFocused         = 1 << 11,   // when the current window is focused (the default)
    RouteGlobal          = 1 << 12,   // anywhere, below focused routes
    RouteAlways          = 1 << 13,   // no routing at all
    RouteOverFocused     = 1 << 14,   // global, but above focused routes
    RouteOverActive      = 1 << 15,   // even while another item is active
    RouteUnlessBgFocused = 1 << 16,   // global, except when no window is focused
    RouteFromRootWindow  = 1 << 17,   // judge focus by the root window
    Tooltip              = 1 << 18,   // set_next_item_shortcut(): show the chord in the item's tooltip
};
VG_FLAGS_ENUM(VgInputFlags)
/// Routed shortcut: shortcut(VgModFlags::Ctrl, VgKey::S, VgInputFlags::RouteGlobal).
VG_API VG_NODISCARD bool shortcut(VgModFlags mods, VgKey key, VgInputFlags flags) noexcept;
VG_API VG_NODISCARD bool is_key_released(VgKey key) noexcept;
VG_API VG_NODISCARD bool is_key_down(VgKey key) noexcept;
/// True when `key` was pressed this frame with exactly `mods` held.
VG_API VG_NODISCARD bool is_key_chord_pressed(VgModFlags mods, VgKey key, bool repeat = false) noexcept;
/// Number of repeat ticks for a held key this frame (0, 1, or more on a hitch).
VG_API VG_NODISCARD i32  get_key_pressed_amount(VgKey key, f32 repeat_delay, f32 rate) noexcept;
VG_API VG_NODISCARD VgModFlags get_key_mods() noexcept;
VG_API VG_NODISCARD bool is_any_mouse_down() noexcept;
/// False while the mouse is outside the OS window / not yet known.
VG_API VG_NODISCARD bool is_mouse_pos_valid(const VgVec2* pos = nullptr) noexcept;
VG_API VG_NODISCARD const char* get_key_name(VgKey key) noexcept;
VG_API void reset_mouse_drag_delta(VgMouseButton btn = VgMouseButton::Left) noexcept;
VG_API void set_mouse_cursor(i32 cursor_type) noexcept;
VG_API void set_mouse_cursor(VgMouseCursor cursor) noexcept;
VG_API VG_NODISCARD VgMouseCursor get_mouse_cursor() noexcept;
VG_API void set_keyboard_focus_here(i32 offset = 0) noexcept;

// ---------------------------------------------------------------------------
// Frame / timing utilities
// ---------------------------------------------------------------------------

VG_API VG_NODISCARD f32 get_time() noexcept;
VG_API VG_NODISCARD f64 get_time_f64() noexcept;
VG_API VG_NODISCARD u64 get_frame_count() noexcept;
VG_API VG_NODISCARD f32 get_delta_time() noexcept;
VG_API VG_NODISCARD f32 get_frame_height() noexcept;
VG_API VG_NODISCARD f32 get_frame_height_with_spacing() noexcept;
VG_API VG_NODISCARD f32 get_text_line_height() noexcept;
VG_API VG_NODISCARD f32 get_text_line_height_with_spacing() noexcept;
/// Text extent. By default the "##id" suffix of labels is not measured.
VG_API VG_NODISCARD VgVec2 calc_text_size(const char* text, const char* text_end = nullptr,
                                           bool hide_text_after_double_hash = true,
                                           f32 wrap_width = -1.0f) noexcept;
VG_API VG_NODISCARD VgVec2 calc_text_size(std::string_view text, bool hide_text_after_double_hash = true,
                                           f32 wrap_width = -1.0f) noexcept;
VG_API VG_NODISCARD const char* get_version() noexcept;
VG_API VG_NODISCARD const char* get_clipboard_text() noexcept;
VG_API void set_clipboard_text(const char* text) noexcept;
/// Route clipboard access to the OS (backends call this once).
VG_API void set_clipboard_handlers(std::function<const char*()> get, std::function<void(const char*)> set);
/// Handler used by text_link_open_url().
VG_API void set_open_url_handler(std::function<void(const char*)> fn);
/// Where the IME candidate window should appear (set by text fields).
VG_API void set_ime_input_pos(VgVec2 pos) noexcept;
VG_API VG_NODISCARD VgVec2 get_ime_input_pos() noexcept;

// ---------------------------------------------------------------------------
// Value display helpers
// ---------------------------------------------------------------------------

VG_API void value(const char* prefix, bool b);
VG_API void value(const char* prefix, i32 v);
VG_API void value(const char* prefix, u32 v);
VG_API void value(const char* prefix, f32 v, const char* fmt = nullptr);

// ---------------------------------------------------------------------------
// Drag & drop
// ---------------------------------------------------------------------------

enum class VgDragDropFlags : u32 {
    None                    = 0,
    // Source flags
    SourceNoPreviewTooltip  = 1 << 0,
    SourceNoDisableHover    = 1 << 1,
    SourceNoHoldToOpenOthers = 1 << 2,
    SourceAllowNullID       = 1 << 3,
    SourceExtern            = 1 << 4,   // not from an item: starts a drag whenever called (e.g. OS file drag)
    SourceAutoExpirePayload = 1 << 5,   // the drag ends when the source stops being submitted
    PayloadAutoExpire       = SourceAutoExpirePayload,
    PayloadNoCrossContext   = 1 << 6,   // hint: 2.0 payloads never leave their context
    PayloadNoCrossProcess   = 1 << 7,   // hint: 2.0 payloads never leave the process
    // Accept flags
    AcceptBeforeDelivery    = 1 << 10,
    AcceptNoDrawDefaultRect = 1 << 11,
    AcceptNoPreviewTooltip  = 1 << 12,  // hide the source's preview while over this target
    AcceptDrawAsHovered     = 1 << 13,  // the target also gets a hover tint
    AcceptPeekOnly          = AcceptBeforeDelivery | AcceptNoDrawDefaultRect,
};

constexpr VgDragDropFlags operator|(VgDragDropFlags a, VgDragDropFlags b) noexcept {
    return static_cast<VgDragDropFlags>(static_cast<u32>(a) | static_cast<u32>(b));
}

constexpr bool has_flag(VgDragDropFlags flags, VgDragDropFlags test) noexcept {
    return (static_cast<u32>(flags) & static_cast<u32>(test)) != 0;
}

VG_API VG_NODISCARD bool begin_drag_drop_source(VgDragDropFlags flags = VgDragDropFlags::None);
VG_API VG_NODISCARD bool set_drag_drop_payload(const char* type, const void* data, u64 size, VgDragDropFlags flags = VgDragDropFlags::None);
VG_API void end_drag_drop_source();
VG_API VG_NODISCARD bool begin_drag_drop_target();
VG_API void end_drag_drop_target();
VG_API VG_NODISCARD const void* accept_drag_drop_payload(const char* type, u64* out_size = nullptr, VgDragDropFlags flags = VgDragDropFlags::None);
VG_API VG_NODISCARD bool is_drag_drop_active() noexcept;
VG_API VG_NODISCARD const char* get_drag_drop_payload_type() noexcept;

// ---------------------------------------------------------------------------
// Logging / text capture
// ---------------------------------------------------------------------------

VG_API void log_text(const char* text);
VG_API void log_to_buffer();      // start capturing text emitted by widgets
VG_API void log_to_clipboard();   // ...and copy it to the clipboard on log_finish()
VG_API void log_to_file(const char* path = nullptr);   // appended to the file on log_finish()
VG_API void log_to_tty();                               // written to stdout on log_finish()
/// auto_open_depth: tree nodes up to this depth open while logging (-1: none).
VG_API void log_to_buffer(i32 auto_open_depth);
VG_API void log_to_clipboard(i32 auto_open_depth);
VG_API void log_to_file(i32 auto_open_depth, const char* path = nullptr);
VG_API void log_to_tty(i32 auto_open_depth);
/// printf-style log_text().
VG_API void log_textf(const char* fmt, ...) VG_FMTARGS(1);
VG_API void log_finish();
VG_API VG_NODISCARD const char* get_log_buffer() noexcept;

// ---------------------------------------------------------------------------
// Demo window (built-in showcase of all widgets)
// ---------------------------------------------------------------------------

VG_API void show_demo_window(bool* p_open = nullptr);
VG_API void show_metrics_window(bool* p_open = nullptr);
VG_API void show_about_window(bool* p_open = nullptr);
VG_API void show_style_editor(VgStyle* ref = nullptr);
VG_API void show_user_guide();

/// Plot helpers
VG_API void plot_lines(std::string_view label, const f32* values, i32 values_count,
                       i32 values_offset = 0, std::string_view overlay = {},
                       f32 scale_min = 3.4e+38f, f32 scale_max = 3.4e+38f,
                       VgVec2 graph_size = {0, 0});
VG_API void plot_histogram(std::string_view label, const f32* values, i32 values_count,
                           i32 values_offset = 0, std::string_view overlay = {},
                           f32 scale_min = 3.4e+38f, f32 scale_max = 3.4e+38f,
                           VgVec2 graph_size = {0, 0});


// ===========================================================================
// State Storage — generic key-value store per window/ID
// ===========================================================================

struct VgStateStorage {
    std::unordered_map<u64, i32>    ints;
    std::unordered_map<u64, f32>    floats;
    std::unordered_map<u64, bool>   bools;
    std::unordered_map<u64, void*>  ptrs;

    [[nodiscard]] i32   get_int(VgID key, i32 default_val = 0) const noexcept;
    void                set_int(VgID key, i32 val) noexcept;
    [[nodiscard]] f32   get_float(VgID key, f32 default_val = 0.0f) const noexcept;
    void                set_float(VgID key, f32 val) noexcept;
    [[nodiscard]] bool  get_bool(VgID key, bool default_val = false) const noexcept;
    void                set_bool(VgID key, bool val) noexcept;
    [[nodiscard]] void* get_void_ptr(VgID key) const noexcept;
    void                set_void_ptr(VgID key, void* val) noexcept;
    void                clear() noexcept;
    // References stay valid until the key is erased or the storage cleared.
    [[nodiscard]] i32*   get_int_ref(VgID key, i32 default_val = 0);
    [[nodiscard]] bool*  get_bool_ref(VgID key, bool default_val = false);
    [[nodiscard]] f32*   get_float_ref(VgID key, f32 default_val = 0.0f);
    [[nodiscard]] void** get_void_ptr_ref(VgID key, void* default_val = nullptr);
    void                 set_all_int(i32 val) noexcept;
    void                 build_sort_by_key() noexcept {}   // hashed storage: nothing to sort (1.x compatibility)
};

VG_API VgStateStorage* get_state_storage() noexcept;

// ===========================================================================
// Scalar generics — type-erased drag/slider/input for any numeric type
// ===========================================================================

enum class VgDataType : i32 {
    S8, U8, S16, U16, S32, U32, S64, U64, Float, Double,
    Bool,     // not a scalar: the *_scalar functions reject it safely
    String,   // not a scalar: the *_scalar functions reject it safely
    Count
};

VG_API VG_NODISCARD bool drag_scalar(std::string_view label, VgDataType data_type,
                                      void* p_data, f32 speed = 1.0f,
                                      const void* p_min = nullptr,
                                      const void* p_max = nullptr,
                                      const char* format = nullptr,
                                      VgSliderFlags flags = VgSliderFlags::None);
VG_API VG_NODISCARD bool drag_scalar_n(std::string_view label, VgDataType data_type,
                                        void* p_data, i32 components, f32 speed = 1.0f,
                                        const void* p_min = nullptr,
                                        const void* p_max = nullptr,
                                        const char* format = nullptr,
                                        VgSliderFlags flags = VgSliderFlags::None);
VG_API VG_NODISCARD bool slider_scalar(std::string_view label, VgDataType data_type,
                                        void* p_data,
                                        const void* p_min, const void* p_max,
                                        const char* format = nullptr,
                                        VgSliderFlags flags = VgSliderFlags::None);
VG_API VG_NODISCARD bool vslider_scalar(std::string_view label, VgVec2 size, VgDataType data_type,
                                         void* p_data, const void* p_min, const void* p_max,
                                         const char* format = nullptr,
                                         VgSliderFlags flags = VgSliderFlags::None);
VG_API VG_NODISCARD bool slider_scalar_n(std::string_view label, VgDataType data_type,
                                          void* p_data, i32 components,
                                          const void* p_min, const void* p_max,
                                          const char* format = nullptr,
                                          VgSliderFlags flags = VgSliderFlags::None);
VG_API VG_NODISCARD bool input_scalar(std::string_view label, VgDataType data_type,
                                       void* p_data,
                                       const void* p_step = nullptr,
                                       const void* p_step_fast = nullptr,
                                       const char* format = nullptr,
                                       VgInputTextFlags flags = VgInputTextFlags::None);
VG_API VG_NODISCARD bool input_scalar_n(std::string_view label, VgDataType data_type,
                                         void* p_data, i32 components,
                                         const void* p_step = nullptr,
                                         const void* p_step_fast = nullptr,
                                         const char* format = nullptr,
                                         VgInputTextFlags flags = VgInputTextFlags::None);

// ===========================================================================
// Multi-Select — batch selection for lists and tables
// ===========================================================================

enum class VgMultiSelectFlags : u32 {
    None                  = 0,
    SingleSelect          = 1 << 0,   // one item at a time (Ctrl / Shift / Ctrl+A / box off)
    NoSelectAll           = 1 << 1,   // no Ctrl+A
    NoRangeSelect         = 1 << 2,   // no Shift+click ranges
    NoAutoSelect          = 1 << 3,   // keyboard focus moving does not select
    NoAutoClear           = 1 << 4,   // a click toggles the item, others stay (checkbox lists)
    NoAutoClearOnReselect = 1 << 5,   // clicking a selected item keeps the others (drag them together)
    BoxSelect1d           = 1 << 6,   // drag in the void to select rows
    BoxSelect2d           = 1 << 7,   // drag a free rectangle (grids)
    BoxSelectNoScroll     = 1 << 8,   // the box does not scroll the window at its edges
    ClearOnEscape         = 1 << 9,
    ClearOnClickVoid      = 1 << 10,  // clicking where there is no item clears
    ScopeWindow           = 1 << 11,  // void clicks / box anywhere in the window (default)
    ScopeRect             = 1 << 12,  // ...only inside the area the items cover
    SelectOnAuto          = 1 << 13,  // press selects an unselected item, release a selected one (default)
    SelectOnClickAlways   = 1 << 14,  // always on press
    SelectOnClickRelease  = 1 << 15,  // always on release
    NavWrapX              = 1 << 16,  // Left / Right wrap to the previous / next line
    NoSelectOnRightClick  = 1 << 17,  // right-click does not select (default: it does, for context menus)
};
VG_FLAGS_ENUM(VgMultiSelectFlags)

enum class VgSelectionRequestType : u8 { None = 0, SetAll = 1, SetRange = 2 };

/// One selection change: SetAll (selected = select everything / clear) or
/// SetRange (items range_first_item..range_last_item become `selected`).
struct VgSelectionRequest {
    VgSelectionRequestType type = VgSelectionRequestType::None;
    bool selected = false;
    i8   range_direction = 1;          // +1: first -> last was the click order, -1: reversed
    i64  range_first_item = -1;
    i64  range_last_item  = -1;
};

struct VgMultiSelectIO {
    std::vector<VgSelectionRequest> requests;   // apply in order (VgSelectionStorage does)
    i32  items_count = -1;
    i64  nav_id_item = -1;              // item keyboard focus is on (when it moved this frame)
    bool nav_id_selected = false;
    bool range_src_reset = false;
    // The same requests, flattened (the last range only):
    bool range_src_item_set = false;
    i64  range_src_item     = -1;
    bool request_clear      = false;
    bool request_select_all = false;
    bool request_set_range  = false;
    i64  range_first_item   = -1;
    i64  range_last_item    = -1;
    bool range_selected     = false;
};

/// A ready-made selection container that applies VgMultiSelectIO requests.
class VG_API VgSelectionStorage {
public:
    void apply_requests(const VgMultiSelectIO* io, i32 items_count);
    VG_NODISCARD bool contains(i64 index) const noexcept { return items_.contains(index); }
    VG_NODISCARD i32  size() const noexcept { return static_cast<i32>(items_.size()); }
    void clear() noexcept { items_.clear(); sorted_dirty_ = true; }
    void set(i64 index, bool selected) { if (selected) items_.insert(index); else items_.erase(index); sorted_dirty_ = true; }
    void set_item_selected(i64 index, bool selected) { set(index, selected); }
    /// Iterates the selection: start with *it = 0; returns false at the end.
    bool get_next_selected_item(usize* it, i64* out_index) const;
    void swap(VgSelectionStorage& other) noexcept { items_.swap(other.items_); sorted_dirty_ = other.sorted_dirty_ = true; }
private:
    void rebuild_sorted() const;
    std::unordered_set<i64> items_;
    mutable std::vector<i64> sorted_;   // ordered copy for get_next_selected_item()
    mutable bool sorted_dirty_ = true;
};

VG_API VG_NODISCARD VgMultiSelectIO* begin_multi_select(VgMultiSelectFlags flags, i32 selection_size = -1, i32 items_count = -1);
VG_API VG_NODISCARD VgMultiSelectIO* begin_multi_select(i32 flags, i32 selection_size = -1, i32 items_count = -1);
VG_API VgMultiSelectIO*              end_multi_select();
VG_API void                          set_next_item_selection_user_data(i64 selection_user_data);

// ===========================================================================
// INI Settings — persist layout, window positions, column widths
// ===========================================================================

VG_API bool   load_ini_settings_from_disk(const char* filename);
VG_API bool   load_ini_settings_from_memory(const char* data, usize size = 0);
VG_API bool   save_ini_settings_to_disk(const char* filename);
VG_API const char* save_ini_settings_to_memory(usize* out_size = nullptr);

// ===========================================================================
// Additional table functions missing from v1 parity
// ===========================================================================

VG_API void table_set_bg_color(i32 target, VgColor color, i32 column_n = -1);
VG_API void table_set_bg_color(VgTableBgTarget target, VgColor color, i32 column_n = -1);
VG_API i32  table_get_hovered_column() noexcept;
/// Row under the mouse (as of the previous frame), -1 when none.
VG_API i32  table_get_hovered_row() noexcept;
VG_API void table_angled_headers_row();

// ===========================================================================
// Debug / diagnostic windows (v1 parity)
// ===========================================================================

VG_API void show_debug_log_window(bool* p_open = nullptr);
VG_API void show_id_stack_tool_window(bool* p_open = nullptr);
VG_API void debug_log(const char* fmt, ...);

// ===========================================================================
// Misc v1 parity: TextLink, Shortcut, font scale
// ===========================================================================

VG_API bool text_link(std::string_view label);
VG_API bool text_link_open_url(std::string_view label, const char* url = nullptr);
VG_API void set_window_font_scale(f32 scale);

// ===========================================================================
// VgListClipper — only submit the rows that are visible (millions of rows at
// constant cost). All rows must have the same height.
//
//   vg::VgListClipper clip;
//   clip.begin(row_count);
//   while (clip.step())
//       for (int i = clip.display_start; i < clip.display_end; ++i) vg::text("Row %d", i);
// ===========================================================================
enum class VgListClipperFlags : u32 {
    None = 0,
    NoSetTableRowCounters = 1 << 0,   // inside a table, leave table_get_row_index() alone when rows are skipped
};
VG_FLAGS_ENUM(VgListClipperFlags)

class VG_API VgListClipper {
public:
    VgListClipperFlags flags = VgListClipperFlags::None;
    i32 display_start = 0;
    i32 display_end   = 0;
    i32 items_count   = 0;
    f32 items_height  = -1.0f;

    VgListClipper() = default;
    ~VgListClipper();
    VgListClipper(const VgListClipper&) = delete;
    VgListClipper& operator=(const VgListClipper&) = delete;

    void begin(i32 count, f32 item_height = -1.0f);
    bool step();
    void end();
    /// Make sure `item_index` is part of the submitted range (e.g. keyboard focus).
    void include_item(i32 item_index) noexcept { force_ = item_index; force_end_ = item_index < 0x7FFFFFFF ? item_index + 1 : item_index; }
    /// Make sure items [begin, end) are submitted.
    void include_items_by_index(i32 item_begin, i32 item_end) noexcept {
        if (item_end > item_begin) { force_ = item_begin; force_end_ = item_end; }
    }
    /// Moves the cursor to where item `item_index` starts (begin(INT_MAX) use).
    void seek_cursor_for_item(i32 item_index);
private:
    i32  step_no_ = 0;
    f32  start_y_ = 0.0f;
    i32  force_   = -1;
    i32  force_end_ = -1;
    i32  ranges_[4]{};          // up to two [begin, end) ranges: visible + forced
    i32  range_count_ = 0;
    i32  range_next_  = 0;
    bool active_  = false;
};

// ===========================================================================
// VgTextFilter — "inc1,inc2,-exclude" case-insensitive substring filter.
//
//   static vg::VgTextFilter filter;
//   filter.draw("Filter");
//   for (auto& line : lines) if (filter.pass_filter(line)) vg::text_unformatted(line);
// ===========================================================================
class VG_API VgTextFilter {
public:
    explicit VgTextFilter(std::string_view default_filter = {});
    bool draw(std::string_view label = "Filter (inc,-exc)", f32 width = 0.0f);
    VG_NODISCARD bool pass_filter(std::string_view text) const noexcept;
    void build();
    void clear() { input_.clear(); build(); }
    VG_NODISCARD bool is_active() const noexcept { return !ranges_.empty(); }
    VG_NODISCARD const std::string& text() const noexcept { return input_; }
    void set_text(std::string_view t) { input_ = std::string(t); build(); }
private:
    std::string input_;
    struct Range { usize begin, end; bool exclude; };
    std::vector<Range> ranges_;
    usize include_count_ = 0;
};

// ===========================================================================
// 1.x parity — the remaining API of VanGUI 1.x
// ===========================================================================

// --- Scrolling (smooth variants ease over ~0.2 s; instant under fixed dt 0) --
VG_API void set_scroll_x_smooth(f32 scroll_x);
VG_API void set_scroll_y_smooth(f32 scroll_y);
VG_API void set_scroll_here_y_smooth(f32 center_y_ratio = 0.5f);
/// Bring the last item into view (center_y_ratio: 0 top, 0.5 centre, 1 bottom).
VG_API void scroll_to_item(f32 center_y_ratio = 0.5f);
VG_API void scroll_to_item_smooth(f32 center_y_ratio = 0.5f);
/// Touch "rubber band": how far the current window is pulled past its scroll
/// limits (y < 0 = pulled down past the top). Drag empty space with a finger
/// or pen to scroll; releasing springs back.
VG_API VG_NODISCARD VgVec2 get_window_overscroll() noexcept;
/// Drop the press the last/active item got (gestures that take over a press).
VG_API void cancel_item_press();
/// A hit area over earlier items: does not move the cursor, takes the mouse
/// from items under it, activates on mouse down (true then).
VG_API bool overlay_hit_area(VgID id, VgVec2 p_min, VgVec2 p_max, bool* out_hovered = nullptr,
                             bool* out_held = nullptr);

// --- Tabs / trees / colours / images --------------------------------------
/// Notify that the tab `label` was closed by code (not by its close button):
/// it disappears this frame without flicker and the selection moves on.
VG_API void set_tab_item_closed(std::string_view label);
VG_API VG_NODISCARD f32 get_tree_node_to_label_spacing() noexcept;
/// Default flags used by color_edit*/color_picker* calls that pass None.
VG_API void set_color_edit_options(VgColorEditFlags flags);
VG_API void image_with_bg(VgTextureID tex, VgVec2 size, VgVec2 uv0 = {0, 0}, VgVec2 uv1 = {1, 1},
                          VgColor bg_col = VgColor(0, 0, 0, 0), VgColor tint_col = VgColor(255, 255, 255, 255));
VG_API VG_NODISCARD VgVec4 get_style_color_vec4(VgStyleColor idx) noexcept;
VG_API VG_NODISCARD usize get_font() noexcept;               // current font index
VG_API VG_NODISCARD VgVec2 get_font_tex_uv_white_pixel() noexcept;

// --- Multi-select -----------------------------------------------------------
/// Did the last item's selection toggle this frame (before end_multi_select)?
VG_API VG_NODISCARD bool is_item_toggled_selection() noexcept;

// --- Input routing ----------------------------------------------------------
enum class VgMouseSource : u8 { Mouse = 0, TouchScreen, Pen, COUNT };
VG_API void add_mouse_source_event(VgMouseSource source);
VG_API VG_NODISCARD VgMouseSource get_mouse_source() noexcept;
/// Analog key (e.g. a pressure-sensitive pad key): down state + 0..1 value.
VG_API void add_key_analog_event(VgKey key, bool down, f32 value);
VG_API VG_NODISCARD f32 get_key_analog_value(VgKey key) noexcept;
/// Records the platform's native key/scan code of the last key event (debug tools).
VG_API void set_key_event_native_data(VgKey key, i32 native_keycode, i32 native_scancode);
/// The platform codes last reported for `key` (false when none were).
VG_API bool get_key_native_data(VgKey key, i32* native_keycode, i32* native_scancode) noexcept;
VG_API VG_NODISCARD VgKey get_key_index(VgKey key) noexcept;   // identity (1.x compatibility)
/// is_mouse_chord_pressed(Ctrl, Left): the button was clicked with exactly `mods` held.
VG_API VG_NODISCARD bool is_mouse_chord_pressed(VgModFlags mods, VgMouseButton button) noexcept;
/// True once, `delay` seconds after a release that was not followed by another click.
VG_API VG_NODISCARD bool is_mouse_released_with_delay(VgMouseButton button, f32 delay) noexcept;
/// The next item is activated when the chord is pressed while its window is
/// focused (or anywhere with global = true).
VG_API void set_next_item_shortcut(VgModFlags mods, VgKey key, bool global = false);
VG_API void set_next_item_shortcut(VgModFlags mods, VgKey key, VgInputFlags flags);
/// Lets the backend skip changing the OS cursor (VgConfigFlags::NoMouseCursorChange).
VG_API VG_NODISCARD bool backend_may_change_cursor() noexcept;
/// Claims `key` for the last item while it is hovered or active: shortcut(),
/// keyinput actions and navigation then ignore it. Returns true when claimed.
VG_API bool set_item_key_owner(VgKey key);
VG_API VG_NODISCARD bool is_key_owned(VgKey key) noexcept;
VG_API void set_nav_cursor_visible(bool visible);

// --- Storage ------------------------------------------------------------------
/// Replace the context's widget state storage (nullptr restores the built-in one).
VG_API void set_state_storage(VgStateStorage* storage);
/// The next item (tree node, collapsing header) keeps its open state under `id`.
VG_API void set_next_item_storage_id(VgID id);
/// Keeps the next window's last drawing while it is neither hovered nor
/// focused: begin() then returns false (skip the contents, still call end()).
/// It is redrawn every `interval` seconds (0 = never), when it appears, and
/// when set_next_window_pos / size change it.
VG_API void set_next_window_refresh_when_idle();
VG_API void set_next_window_refresh_when_idle(f32 interval, bool refresh_on_hover = true, bool refresh_on_focus = true);

// --- Allocator ----------------------------------------------------------------
using VgMemAllocFunc = void* (*)(usize size, void* user_data);
using VgMemFreeFunc  = void  (*)(void* ptr, void* user_data);
/// Routes VanGUI's own allocations (contexts, large scratch buffers) through
/// the given functions. Set before create_context(); nullptr restores malloc/free.
VG_API void set_allocator_functions(VgMemAllocFunc alloc_func, VgMemFreeFunc free_func, void* user_data = nullptr);
VG_API void get_allocator_functions(VgMemAllocFunc* p_alloc_func, VgMemFreeFunc* p_free_func, void** p_user_data);
VG_API VG_NODISCARD void* mem_alloc(usize size);
VG_API void mem_free(void* ptr);

// --- Text ---------------------------------------------------------------------
/// Byte offset where a line of `text` should wrap for `wrap_width` pixels.
VG_API VG_NODISCARD usize calc_word_wrap_position(std::string_view text, f32 wrap_width);

// --- Logging / debug ------------------------------------------------------------
/// "Log To TTY / File / Clipboard" buttons plus a max-depth field.
VG_API void log_buttons();
/// Starts the item picker: the next clicked item's ID is reported by
/// debug_item_picker_result() and logged; Escape cancels.
VG_API void debug_start_item_picker();
VG_API VG_NODISCARD VgID debug_item_picker_result() noexcept;
/// Flashes a style colour for half a second (find where it is used).
VG_API void debug_flash_style_color(VgStyleColor idx);
/// Detects header/library mismatches: compares the version string and struct sizes.
VG_API bool debug_check_version_and_data_layout(const char* version, usize sz_style, usize sz_vec2,
                                                usize sz_vec4, usize sz_drawvert, usize sz_drawidx);
/// Asserts (debug builds) when the headers the app was built with do not match the library.
#define VG_CHECKVERSION() ([]() -> bool { \
    const bool vg_layout_ok_ = ::vg::debug_check_version_and_data_layout(VANGUI_VERSION_STR, sizeof(::vg::VgStyle), \
        sizeof(::vg::VgVec2), sizeof(::vg::VgVec4), sizeof(::vg::VgDrawVert), sizeof(::vg::VgDrawIdx)); \
    VG_ASSERT_MSG(vg_layout_ok_, "Header/library mismatch (see stderr)"); \
    return vg_layout_ok_; }())
/// Shows each code point of a UTF-8 string with its bytes (encoding debugging).
VG_API void debug_text_encoding(const char* text);

// ===========================================================================
// 1.x entry points with no other 2.0 spelling (src/core/vg_compat_1x.vg)
// ===========================================================================

// va_list forms of the printf-style text functions. A null format draws
// nothing; the result is capped at 64 KiB.
VG_API void text_colored_v(VgColor col, const char* fmt, va_list args);
VG_API void text_disabled_v(const char* fmt, va_list args);
VG_API void text_wrapped_v(const char* fmt, va_list args);
VG_API void label_text_v(std::string_view label, const char* fmt, va_list args);
VG_API void bullet_text_v(const char* fmt, va_list args);
VG_API void set_tooltip_v(const char* fmt, va_list args);
VG_API void set_item_tooltip_v(const char* fmt, va_list args);
VG_API void log_text_v(const char* fmt, va_list args);
VG_API void debug_log_v(const char* fmt, va_list args);
/// Tree node with a formatted label and a separate, stable id.
VG_API VG_NODISCARD bool tree_node_v(const char* str_id, const char* fmt, va_list args);
VG_API VG_NODISCARD bool tree_node_ex_v(const char* str_id, VgTreeNodeFlags flags, const char* fmt, va_list args);
VG_API VG_NODISCARD bool tree_node_fmt(const char* str_id, const char* fmt, ...) VG_FMTARGS(2);
VG_API VG_NODISCARD bool tree_node_ex_fmt(const char* str_id, VgTreeNodeFlags flags, const char* fmt, ...) VG_FMTARGS(3);

/// Tab / Shift+Tab skip the items submitted while tab_stop is false.
VG_API void push_tab_stop(bool tab_stop);
VG_API void pop_tab_stop();
/// The k_item_flag_* bits in effect for the next item (k_item_flags_default
/// when nothing is pushed).
VG_API VG_NODISCARD u32 get_item_flags() noexcept;
/// Items submitted this frame whose ID was already used by another item
/// (debug builds with VgConfig::debug_highlight_id_conflicts; 0 otherwise).
VG_API VG_NODISCARD u32 debug_id_conflict_count() noexcept;

/// The payload being dragged (1.x GetDragDropPayload / VanGuiPayload).
struct VgPayload {
    const void* data = nullptr;
    u64         data_size = 0;
    const char* data_type = "";      // valid until the end of the frame
    bool        preview = false;     // hovering a target that accepted it this frame
    bool        delivery = false;    // the mouse button was released this frame
    VG_NODISCARD bool is_data_type(std::string_view type) const noexcept { return type == data_type; }
    VG_NODISCARD bool is_preview() const noexcept { return preview; }
    VG_NODISCARD bool is_delivery() const noexcept { return delivery; }
};
/// Peek at the payload from anywhere; false when nothing is being dragged.
VG_API VG_NODISCARD bool get_drag_drop_payload(VgPayload* out) noexcept;

/// 1.x VanColor::HSV / SetHSV. Inputs are clamped to 0..1 (NaN counts as 0).
VG_API VG_NODISCARD VgColor color_from_hsv(f32 h, f32 s, f32 v, f32 a = 1.0f) noexcept;

/// Checkboxes for a font's VgFreeTypeFlags (1.x VanGuiFreeType::DebugEditFontLoaderFlags).
/// True when a flag changed; rebuild the atlas for it to take effect.
VG_API bool debug_edit_font_loader_flags(u32* freetype_flags);

} // namespace vg

// Standalone subsystems: rebindable actions, audio mixing, video playback.
#include "vangui/keyinput/vg_keyinput.h"
#include "vangui/audio/vg_audio.h"
#include "vangui/video/vg_video.h"

// Enhancement Suite modules (command palette, console, banners, grids,
// editors, theming, i18n, touch, declarative UI).
#include "vangui/vg_modules.h"

// C++23 one-liners, RAII scopes and generic widgets.
#include "vangui/vg_oneliners.h"
