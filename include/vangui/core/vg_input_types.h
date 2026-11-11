// =============================================================================
// VanGUI 2.0 — Input Types
// Copyright (c) 2026 TeamVanilla. All rights reserved.
// =============================================================================
#pragma once

#include "vg_types.h"
#include <algorithm>
#include <bitset>
#include <cmath>
#include <cstring>

namespace vg {

// ---------------------------------------------------------------------------
// Key codes — platform-agnostic, compact enum
// ---------------------------------------------------------------------------
enum class VgKey : u16 {
    None = 0,
    // Printable
    Space, Apostrophe, Comma, Minus, Period, Slash,
    Num0, Num1, Num2, Num3, Num4, Num5, Num6, Num7, Num8, Num9,
    Semicolon, Equal,
    A, B, C, D, E, F, G, H, I, J, K, L, M,
    N, O, P, Q, R, S, T, U, V, W, X, Y, Z,
    LeftBracket, Backslash, RightBracket, GraveAccent,
    // Function keys
    Escape, Enter, Tab, Backspace, Insert, Delete,
    RightArrow, LeftArrow, DownArrow, UpArrow,
    PageUp, PageDown, Home, End,
    CapsLock, ScrollLock, NumLock, PrintScreen, Pause,
    F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12,
    // Keypad
    Kp0, Kp1, Kp2, Kp3, Kp4, Kp5, Kp6, Kp7, Kp8, Kp9,
    KpDecimal, KpDivide, KpMultiply, KpSubtract, KpAdd, KpEnter, KpEqual,
    // Modifiers
    LeftShift, LeftControl, LeftAlt, LeftSuper,
    RightShift, RightControl, RightAlt, RightSuper,
    Menu,
    // Extended function keys and app navigation (appended: earlier values never move)
    F13, F14, F15, F16, F17, F18, F19, F20, F21, F22, F23, F24,
    AppBack, AppForward,   // browser / mouse back & forward keys
    Oem102,                // the extra key next to Left Shift on ISO keyboards ("<>" / "\\|")
    COUNT
};

// ---------------------------------------------------------------------------
// Mouse buttons
// ---------------------------------------------------------------------------
enum class VgMouseButton : u8 {
    Left   = 0,
    Right  = 1,
    Middle = 2,
    X1     = 3,
    X2     = 4,
    COUNT  = 5
};

// ---------------------------------------------------------------------------
// Controller / gamepad
// ---------------------------------------------------------------------------
enum class VgGamepadButton : u8 {
    A = 0, B, X, Y,
    Back, Guide, Start,
    LeftStick, RightStick,
    LeftShoulder, RightShoulder,
    DPadUp, DPadRight, DPadDown, DPadLeft,
    COUNT
};

inline constexpr usize k_gamepad_button_count = static_cast<usize>(VgGamepadButton::COUNT);

enum class VgGamepadAxis : u8 {
    LeftX = 0, LeftY, RightX, RightY, LeftTrigger, RightTrigger,
    COUNT
};

inline constexpr usize k_gamepad_axis_count = static_cast<usize>(VgGamepadAxis::COUNT);

/// Radial deadzone for both sticks. Triggers are never deadzoned.
inline constexpr f32 k_gamepad_deadzone = 0.25f;

/// Snapshot of one controller. A backend (or a test) fills this through the
/// vg::gamepad_* calls before new_frame(); `pressed`/`released` are then valid
/// for that frame and are recomputed on the next one.
struct VgGamepadState {
    bool connected = false;
    i32  index     = 0;
    f32  deadzone  = k_gamepad_deadzone;

    std::bitset<k_gamepad_button_count> down{};
    std::bitset<k_gamepad_button_count> prev{};      // previous frame (edges)
    std::bitset<k_gamepad_button_count> pressed{};   // this frame
    std::bitset<k_gamepad_button_count> released{};  // this frame

    f32 axes[k_gamepad_axis_count]{};

    // Latest rumble request, decayed by the frame clock; backends poll these.
    f32 rumble_low  = 0.0f;
    f32 rumble_high = 0.0f;
    f32 rumble_time = 0.0f;

    VG_NODISCARD bool is_down(VgGamepadButton b) const noexcept {
        const usize i = static_cast<usize>(b);
        return i < k_gamepad_button_count && down[i];
    }
    VG_NODISCARD bool is_pressed(VgGamepadButton b) const noexcept {
        const usize i = static_cast<usize>(b);
        return i < k_gamepad_button_count && pressed[i];
    }
    VG_NODISCARD bool is_released(VgGamepadButton b) const noexcept {
        const usize i = static_cast<usize>(b);
        return i < k_gamepad_button_count && released[i];
    }
    VG_NODISCARD f32 raw_axis(VgGamepadAxis a) const noexcept {
        const usize i = static_cast<usize>(a);
        return i < k_gamepad_axis_count ? axes[i] : 0.0f;
    }

    /// Deadzoned stick vector; magnitude is re-normalised past the deadzone.
    VG_NODISCARD VgVec2 stick(bool right = false) const noexcept {
        const f32 x = raw_axis(right ? VgGamepadAxis::RightX : VgGamepadAxis::LeftX);
        const f32 y = raw_axis(right ? VgGamepadAxis::RightY : VgGamepadAxis::LeftY);
        const f32 len2 = x * x + y * y;
        if (len2 <= deadzone * deadzone) return {};
        const f32 len = std::sqrt(len2);
        const f32 span = 1.0f - deadzone;
        const f32 scale = span > 0.0f ? std::min((len - deadzone) / span, 1.0f) / len : 1.0f;
        return {x * scale, y * scale};
    }

    /// Processed axis: sticks are deadzoned, triggers clamped to 0..1.
    VG_NODISCARD f32 axis(VgGamepadAxis a) const noexcept {
        switch (a) {
            case VgGamepadAxis::LeftX:        return stick(false).x;
            case VgGamepadAxis::LeftY:        return stick(false).y;
            case VgGamepadAxis::RightX:       return stick(true).x;
            case VgGamepadAxis::RightY:       return stick(true).y;
            case VgGamepadAxis::LeftTrigger:  return std::clamp(raw_axis(a), 0.0f, 1.0f);
            case VgGamepadAxis::RightTrigger: return std::clamp(raw_axis(a), 0.0f, 1.0f);
            case VgGamepadAxis::COUNT:        break;
        }
        return 0.0f;
    }

    VG_NODISCARD f32 trigger(bool right = false) const noexcept {
        return axis(right ? VgGamepadAxis::RightTrigger : VgGamepadAxis::LeftTrigger);
    }
};

// ---------------------------------------------------------------------------
// Modifier flags (bitmask)
// ---------------------------------------------------------------------------
enum class VgModFlags : u8 {
    None    = 0,
    Shift   = 1 << 0,
    Ctrl    = 1 << 1,
    Alt     = 1 << 2,
    Super   = 1 << 3,
};

constexpr VgModFlags operator|(VgModFlags a, VgModFlags b) noexcept {
    return static_cast<VgModFlags>(static_cast<u8>(a) | static_cast<u8>(b));
}
constexpr VgModFlags operator&(VgModFlags a, VgModFlags b) noexcept {
    return static_cast<VgModFlags>(static_cast<u8>(a) & static_cast<u8>(b));
}
constexpr VgModFlags& operator|=(VgModFlags& a, VgModFlags b) noexcept { return a = a | b; }
constexpr bool has_flag(VgModFlags flags, VgModFlags test) noexcept {
    return test != VgModFlags::None && (flags & test) == test;
}

// ---------------------------------------------------------------------------
// Mouse cursor shape — requested by widgets, set by the platform backend
// ---------------------------------------------------------------------------
enum class VgMouseCursor : u8 {
    None = 0,       // Hidden cursor
    Arrow,
    TextInput,
    ResizeNS,
    ResizeEW,
    ResizeNESW,
    ResizeNWSE,
    Move,           // All-direction resize / move
    Hand,
    NotAllowed,
    Wait,           // busy: input is not accepted
    Progress,       // busy in the background: input still works (arrow + spinner)
    Count,
    ResizeAll = Move,
};

// ---------------------------------------------------------------------------
// Input event types — queued by the platform backend, consumed by the core.
// ---------------------------------------------------------------------------
enum class VgEventType : u8 {
    KeyDown,
    KeyUp,
    TextInput,       // UTF-8 text input
    MouseMove,
    MouseDown,
    MouseUp,
    MouseWheel,      // Scroll wheel delta
    FocusGained,
    FocusLost,
    WindowResize,
    WindowClose,
    Quit,
    TouchDown,
    TouchUp,
    TouchMove,
    GamepadConnected,     // finger = device index
    GamepadDisconnected,
    GamepadButtonDown,    // pad_button
    GamepadButtonUp,      // pad_button
    GamepadAxis,          // pad_axis, value
};

// ---------------------------------------------------------------------------
// Input event — a small value type queued by platform backends (or tests) and
// consumed by vg::new_frame(). Build events with the make_* factories:
//
//     vg::feed_event(vg::VgEvent::make_mouse_move(x, y));
//     vg::feed_event(vg::VgEvent::make_mouse_button(vg::VgMouseButton::Left, true));
//
// Field usage per type:
//   KeyDown/KeyUp   : key, mods
//   TextInput       : codepoint
//   MouseMove       : pos
//   MouseDown/Up    : button, pos (pos may be {-FLT_MAX} = "unchanged")
//   MouseWheel      : delta (x = horizontal, y = vertical, +y scrolls up)
//   WindowResize    : delta (x = width, y = height)
//   FocusGained/Lost, WindowClose, Quit : no payload
//   GamepadConnected: finger = device index
//   GamepadButtonDown/Up : pad_button
//   GamepadAxis     : pad_axis, value (sticks -1..1, +y down; triggers 0..1)
//
// Non-finite positions, deltas and axis values are ignored by the core, and
// the queue is bounded (see k_event_queue_capacity), so a misbehaving backend
// cannot corrupt state or grow memory without limit.
// ---------------------------------------------------------------------------
struct VgEvent {
    VgEventType   type{};
    VgKey         key{};
    VgModFlags    mods{};
    VgMouseButton button{};
    VgVec2        pos{-3.4e38f, -3.4e38f};
    VgVec2        delta{};
    u32           codepoint = 0;
    i32           finger = 0;      // touch events: stable finger id
    VgGamepadButton pad_button = VgGamepadButton::COUNT;
    VgGamepadAxis   pad_axis   = VgGamepadAxis::COUNT;
    f32           value = 0.0f;    // gamepad axis value

    VG_NODISCARD static constexpr VgEvent make_key(VgKey k, bool down, VgModFlags m = VgModFlags::None) noexcept {
        VgEvent e; e.type = down ? VgEventType::KeyDown : VgEventType::KeyUp; e.key = k; e.mods = m; return e;
    }
    VG_NODISCARD static constexpr VgEvent make_char(u32 cp) noexcept {
        VgEvent e; e.type = VgEventType::TextInput; e.codepoint = cp; return e;
    }
    VG_NODISCARD static constexpr VgEvent make_mouse_move(f32 x, f32 y) noexcept {
        VgEvent e; e.type = VgEventType::MouseMove; e.pos = {x, y}; return e;
    }
    VG_NODISCARD static constexpr VgEvent make_mouse_button(VgMouseButton b, bool down) noexcept {
        VgEvent e; e.type = down ? VgEventType::MouseDown : VgEventType::MouseUp; e.button = b; return e;
    }
    VG_NODISCARD static constexpr VgEvent make_mouse_wheel(f32 dx, f32 dy) noexcept {
        VgEvent e; e.type = VgEventType::MouseWheel; e.delta = {dx, dy}; return e;
    }
    VG_NODISCARD static constexpr VgEvent make_resize(f32 w, f32 h) noexcept {
        VgEvent e; e.type = VgEventType::WindowResize; e.delta = {w, h}; return e;
    }
    VG_NODISCARD static constexpr VgEvent make_focus(bool gained) noexcept {
        VgEvent e; e.type = gained ? VgEventType::FocusGained : VgEventType::FocusLost; return e;
    }
    VG_NODISCARD static constexpr VgEvent make_touch(i32 finger, f32 x, f32 y, bool down) noexcept {
        VgEvent e; e.type = down ? VgEventType::TouchDown : VgEventType::TouchUp;
        e.finger = finger; e.pos = {x, y}; return e;
    }
    VG_NODISCARD static constexpr VgEvent make_touch_move(i32 finger, f32 x, f32 y) noexcept {
        VgEvent e; e.type = VgEventType::TouchMove; e.finger = finger; e.pos = {x, y}; return e;
    }
    VG_NODISCARD static constexpr VgEvent make_gamepad_connected(bool connected, i32 index = 0) noexcept {
        VgEvent e; e.type = connected ? VgEventType::GamepadConnected : VgEventType::GamepadDisconnected;
        e.finger = index; return e;
    }
    VG_NODISCARD static constexpr VgEvent make_gamepad_button(VgGamepadButton b, bool down) noexcept {
        VgEvent e; e.type = down ? VgEventType::GamepadButtonDown : VgEventType::GamepadButtonUp;
        e.pad_button = b; return e;
    }
    VG_NODISCARD static constexpr VgEvent make_gamepad_axis(VgGamepadAxis a, f32 v) noexcept {
        VgEvent e; e.type = VgEventType::GamepadAxis; e.pad_axis = a; e.value = v; return e;
    }
};

// ---------------------------------------------------------------------------
// Input state snapshot — rebuilt each frame from queued events
// ---------------------------------------------------------------------------
inline constexpr usize k_key_count   = static_cast<usize>(VgKey::COUNT);
inline constexpr usize k_mouse_count = static_cast<usize>(VgMouseButton::COUNT);

inline constexpr usize k_touch_count = 8;

/// Maximum number of queued, unprocessed input events. When a backend feeds
/// faster than frames consume (a minimised window, a stalled frame), mouse
/// moves are coalesced first and then the oldest events are dropped.
inline constexpr usize k_event_queue_capacity = 4096;

struct VgTouchPoint {
    VgVec2 pos{};
    i32    finger = -1;
    bool   down   = false;
};

struct VgInputState {
    VgVec2 mouse_pos{-3.4e38f, -3.4e38f};
    VgVec2 mouse_pos_prev{-3.4e38f, -3.4e38f};
    VgVec2 mouse_delta{};
    VgVec2 scroll_delta{};

    std::bitset<k_key_count>   keys_down{};
    std::bitset<k_key_count>   keys_down_prev{};
    std::bitset<k_key_count>   keys_pressed{};   // this frame
    std::bitset<k_key_count>   keys_released{};  // this frame
    std::bitset<k_mouse_count> mouse_down{};
    std::bitset<k_mouse_count> mouse_clicked{};        // this frame
    std::bitset<k_mouse_count> mouse_double_clicked{}; // this frame
    std::bitset<k_mouse_count> mouse_released{};       // this frame

    VgVec2 mouse_clicked_pos[k_mouse_count]{};
    f64    mouse_clicked_time[k_mouse_count]{-1e9, -1e9, -1e9, -1e9, -1e9};
    f32    mouse_down_duration[k_mouse_count]{-1.0f, -1.0f, -1.0f, -1.0f, -1.0f};
    i32    mouse_clicked_count[k_mouse_count]{};
    f32    key_down_duration[k_key_count]{};

    VgModFlags mod_flags = VgModFlags::None;
    bool       has_focus = true;

    // Touch (fed by backends or tests; the first finger mirrors the mouse).
    VgTouchPoint touches[k_touch_count]{};
    i32          touch_count = 0;
    f32          pinch_scale = 1.0f;
    f32          pinch_last_distance = 0.0f;
    u64          pinch_frame = 0;

    // Bounds-checked queries (out-of-range values return false, never throw).
    VG_NODISCARD bool is_key_down(VgKey k)    const noexcept { auto i = static_cast<usize>(k); return i < k_key_count && keys_down[i]; }
    VG_NODISCARD bool is_key_pressed(VgKey k) const noexcept { auto i = static_cast<usize>(k); return i < k_key_count && keys_pressed[i]; }
    VG_NODISCARD bool is_key_released(VgKey k) const noexcept { auto i = static_cast<usize>(k); return i < k_key_count && keys_released[i]; }
    VG_NODISCARD bool is_mouse_down(VgMouseButton b)     const noexcept { auto i = static_cast<usize>(b); return i < k_mouse_count && mouse_down[i]; }
    VG_NODISCARD bool is_mouse_clicked(VgMouseButton b)  const noexcept { auto i = static_cast<usize>(b); return i < k_mouse_count && mouse_clicked[i]; }
    VG_NODISCARD bool is_mouse_released(VgMouseButton b) const noexcept { auto i = static_cast<usize>(b); return i < k_mouse_count && mouse_released[i]; }
    VG_NODISCARD bool is_mouse_double_clicked(VgMouseButton b) const noexcept { auto i = static_cast<usize>(b); return i < k_mouse_count && mouse_double_clicked[i]; }
    VG_NODISCARD bool key_ctrl()  const noexcept { return has_flag(mod_flags, VgModFlags::Ctrl); }
    VG_NODISCARD bool key_shift() const noexcept { return has_flag(mod_flags, VgModFlags::Shift); }
    VG_NODISCARD bool key_alt()   const noexcept { return has_flag(mod_flags, VgModFlags::Alt); }
};

} // namespace vg
