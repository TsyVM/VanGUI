// =============================================================================
// VanGUI 2.0 — Animation & transition substrate
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// 1:1 port of 1.x misc/vangui_anim (VanGui::Anim): the single place that turns
// "a target value" into "a value that moves toward the target over time".
// Notifications, loading effects, dialogs, theme cross-fades and widget motion
// are built on it.
//
//   f32 a = vg::anim::anim_bool(vg::get_id("panel"), show_panel, {.duration = 0.18f});
//
// Differences from 1.x:
//   - always compiled (no VANGUI_ENABLE_ANIM shims) and advanced by new_frame();
//   - state lives in the current VgContext, so several contexts can animate
//     side by side (1.x reset its single global pool on every context switch);
//   - VgID keys are 64-bit.
// =============================================================================
#pragma once

#include "vangui/vangui.h"

namespace vg::anim {

// ---------------------------------------------------------------------------
// Easing curves. The first twelve values are frozen (stored in .vss files and
// settings); new curves are appended — same numbering as 1.x VanEasing.
// ---------------------------------------------------------------------------
enum class Easing : i32 {
    Linear = 0,
    QuadIn, QuadOut, QuadInOut,
    CubicIn, CubicOut, CubicInOut,
    ExpoOut, CircOut,
    BackOut, ElasticOut, BounceOut,
    // --- appended ---
    SineIn, SineOut, SineInOut,
    QuartIn, QuartOut, QuartInOut,
    QuintIn, QuintOut, QuintInOut,
    ExpoIn, ExpoInOut,
    CircIn, CircInOut,
    BackIn, BackInOut,
    ElasticIn, ElasticInOut,
    BounceIn, BounceInOut,
    CubicBezier,   // CSS cubic-bezier(x1, y1, x2, y2): AnimParams::bezier
    Steps,         // CSS steps(n, jump-end): AnimParams::steps
    COUNT
};

/// How a tween interrupted mid-flight by a new target continues.
enum class Retarget : i32 {
    Proportional = 0,   // the new segment runs duration scaled by how far it has to go
    Restart,            // the new segment always runs the full duration
};

/// The space colours are blended in.
enum class ColorSpace : i32 { sRGB = 0, Linear, OKLab };

/// How keyframe tracks and loop helpers behave past their end.
enum class Loop : i32 { None = 0, Repeat, PingPong };

constexpr f32 ease_linear(f32 t) noexcept { return t; }
constexpr f32 ease_quad_in(f32 t) noexcept { return t * t; }
constexpr f32 ease_quad_out(f32 t) noexcept { return t * (2.0f - t); }
constexpr f32 ease_cubic_in(f32 t) noexcept { return t * t * t; }
constexpr f32 ease_cubic_out(f32 t) noexcept { const f32 u = t - 1.0f; return u * u * u + 1.0f; }
constexpr f32 ease_quart_in(f32 t) noexcept { return t * t * t * t; }
constexpr f32 ease_quart_out(f32 t) noexcept { const f32 u = 1.0f - t; return 1.0f - u * u * u * u; }
constexpr f32 ease_quint_in(f32 t) noexcept { return t * t * t * t * t; }
constexpr f32 ease_quint_out(f32 t) noexcept { const f32 u = 1.0f - t; return 1.0f - u * u * u * u * u; }

// ---------------------------------------------------------------------------
// Parameters
// ---------------------------------------------------------------------------
struct AnimParams {
    f32        duration       = 0.20f;               // seconds for a tween segment
    Easing     easing         = Easing::CubicOut;
    f32        delay          = 0.0f;                // seconds to wait before moving
    bool       unscaled       = false;               // ignore MotionConfig scale / time_scale / reduce_motion
    bool       animate_appear = false;               // first call animates in from appear_from
    VgVec4     appear_from    = {0, 0, 0, 0};        // .x floats, .xy Vec2; anim_color: all zero = target at alpha 0
    Retarget   retarget       = Retarget::Proportional;
    ColorSpace color_space    = ColorSpace::sRGB;    // anim_color blending space
    f32        bezier[4]      = {0.25f, 0.10f, 0.25f, 1.0f};   // Easing::CubicBezier (CSS "ease")
    i32        steps          = 4;                   // Easing::Steps
};

struct SpringParams {
    f32    stiffness      = 170.0f;   // higher = snappier
    f32    damping        = 26.0f;    // higher = less overshoot
    f32    mass           = 1.0f;
    f32    eps            = 0.001f;   // settle threshold (value and velocity)
    bool   unscaled       = false;
    bool   animate_appear = false;
    VgVec4 appear_from    = {0, 0, 0, 0};
};

/// Built-in widget motion and the global knobs every animation honours.
struct MotionConfig {
    // global
    f32  scale            = 1.0f;    // multiplies every duration; 0 = everything snaps
    f32  time_scale       = 1.0f;    // speed of the animation clock (0.25 = slow motion, 0 = frozen)
    bool reduce_motion    = false;   // accessibility: movement snaps, decorative loops hold, fades stay (shortened)
    // built-in durations (seconds)
    f32  hover_in         = 0.08f;
    f32  hover_out        = 0.16f;
    f32  press            = 0.05f;
    f32  window_appear    = 0.12f;
    f32  window_disappear = 0.10f;
    f32  popup_slide      = 4.0f;    // pixels
    f32  scroll_duration  = 0.12f;
    f32  tree_reveal      = 0.14f;
    f32  tab_slide        = 0.16f;
    f32  check_mark       = 0.12f;
    f32  dim_fade         = 0.15f;
    f32  nav_glide        = 0.10f;
    f32  tab_content      = 0.16f;
    f32  tab_content_slide= 10.0f;   // pixels
    f32  press_scale      = 0.96f;   // 1 = off
    bool smooth_scroll_to = false;
    // touch scrolling
    f32  touch_friction   = 3.5f;
    f32  touch_bounce     = 0.30f;
    f32  touch_overscroll = 0.55f;
    // switches
    bool widgets          = true;
    bool windows          = true;
    bool scrolling        = true;
    bool trees            = true;
    bool tabs             = true;
    bool checks           = true;
    bool focus            = true;
    bool tab_contents     = true;
    bool touch_scroll     = true;
    bool drag_scroll_mouse= false;
    bool follow_system    = false;   // keep reduce_motion in step with the OS setting (Windows)
};

/// How much the effects module may spend.
enum class Quality : i32 { Full = 0, Reduced, Low };
enum class PowerMode : i32 { Auto = 0, Normal, Low };

struct PerfConfig {
    f32       max_idle_wait          = 1.0f;
    PowerMode power                  = PowerMode::Auto;
    f32       low_power_fps          = 20.0f;
    bool      background_is_low_power= true;
    bool      auto_quality           = true;
    Quality   quality                = Quality::Full;   // fixed level / ceiling with auto_quality
    f32       frame_budget           = 1.0f / 50.0f;
};

struct TransitionParams {
    f32    duration = 0.20f;
    Easing easing   = Easing::CubicOut;
    VgVec2 offset   = {0, 0};   // 0,0 = default: appear rises 8 px, transition slides 16 px
    bool   fade     = true;
};

struct Keyframe {
    f32    time   = 0.0f;
    f32    value  = 0.0f;
    Easing easing = Easing::Linear;   // shapes the segment that starts here
};

struct Presence {
    f32  t       = 0.0f;
    bool visible = false;
    explicit operator bool() const noexcept { return visible; }
};

// --- Easing ------------------------------------------------------------------
VG_API VG_NODISCARD f32 ease(Easing fn, f32 t) noexcept;
VG_API VG_NODISCARD f32 ease(const AnimParams& p, f32 t) noexcept;   // honours bezier / steps
VG_API VG_NODISCARD f32 ease_bezier(f32 x1, f32 y1, f32 x2, f32 y2, f32 t) noexcept;
VG_API VG_NODISCARD f32 ease_steps(i32 steps, f32 t) noexcept;
VG_API VG_NODISCARD const char* easing_name(Easing fn) noexcept;

// --- Animated values, keyed by ID --------------------------------------------
VG_API VG_NODISCARD f32    anim_float(VgID id, f32 target, const AnimParams& p = {});
VG_API VG_NODISCARD VgVec2 anim_vec2(VgID id, VgVec2 target, const AnimParams& p = {});
VG_API VG_NODISCARD VgVec4 anim_vec4(VgID id, VgVec4 target, const AnimParams& p = {});
VG_API VG_NODISCARD VgVec4 anim_color(VgID id, VgVec4 target, const AnimParams& p = {});   // clamped 0..1
VG_API VG_NODISCARD VgColor anim_color(VgID id, VgColor target, const AnimParams& p = {});
VG_API VG_NODISCARD f32    anim_bool(VgID id, bool open, const AnimParams& p = {});
/// Like anim_bool, animates in on first appearance and stays visible until the exit fade ends:
///   if (auto pr = anim::anim_presence(id, show)) draw(pr.t);
VG_API VG_NODISCARD Presence anim_presence(VgID id, bool present, const AnimParams& p = {});

// Springs (fixed 1/240 s sub-steps: stable at any frame rate).
VG_API VG_NODISCARD f32    spring_float(VgID id, f32 target, const SpringParams& p = {});
VG_API VG_NODISCARD VgVec2 spring_vec2(VgID id, VgVec2 target, const SpringParams& p = {});
VG_API void spring_impulse(VgID id, f32 velocity);
VG_API void spring_impulse(VgID id, VgVec2 velocity);
VG_API VG_NODISCARD f32 spring_velocity(VgID id);

// --- Clocks, loops and keyframes ---------------------------------------------
VG_API VG_NODISCARD f64 get_anim_time();
VG_API VG_NODISCARD f32 get_anim_delta_time();
/// 0..1 within a repeating cycle of `period` seconds. Decorative loops hold under reduce_motion.
VG_API VG_NODISCARD f32 phase(f32 period, f32 offset = 0.0f, bool decorative = false);
VG_API VG_NODISCARD f32 loop(f32 period, Loop mode = Loop::PingPong, Easing e = Easing::SineInOut, bool decorative = true);
VG_API VG_NODISCARD f32 anim_clock(VgID id, bool playing = true, f32 rate = 1.0f, bool restart = false);
VG_API VG_NODISCARD f32 eval_keyframes(std::span<const Keyframe> keys, f32 time, Loop loop_mode = Loop::None);
VG_API VG_NODISCARD f32 anim_keyframes(VgID id, std::span<const Keyframe> keys, bool playing = true, Loop loop_mode = Loop::None);
VG_API VG_NODISCARD bool keyframes_playing(VgID id, std::span<const Keyframe> keys);

// --- Colour ------------------------------------------------------------------
VG_API VG_NODISCARD VgVec4 mix_color(const VgVec4& a, const VgVec4& b, f32 t, ColorSpace space = ColorSpace::OKLab);
VG_API VG_NODISCARD VgColor mix_color(VgColor a, VgColor b, f32 t, ColorSpace space = ColorSpace::OKLab);
VG_API VG_NODISCARD VgVec4 color_to_space(const VgVec4& srgb, ColorSpace space);
VG_API VG_NODISCARD VgVec4 color_from_space(const VgVec4& c, ColorSpace space);

// --- Widget motion -----------------------------------------------------------
VG_API VG_NODISCARD MotionConfig& get_motion_config();
VG_API VG_NODISCARD f32 scaled_duration(f32 seconds, bool unscaled = false);
VG_API VG_NODISCARD f32 scaled_fade_duration(f32 seconds, bool unscaled = false);
VG_API VG_NODISCARD bool is_motion_reduced();
/// Rest-aware colour easing for elements drawn every frame (no slot held at rest).
VG_API VG_NODISCARD VgVec4 state_color(VgID key, const VgVec4& target, const VgVec4& rest, f32 duration);
VG_API VG_NODISCARD f32 state_float(VgID key, f32 target, f32 rest, f32 duration, Easing easing = Easing::CubicOut);
/// Mark this frame as animating without a pooled tween.
VG_API void keep_animating();
VG_API VG_NODISCARD bool system_prefers_reduced_motion();
VG_API void set_system_reduced_motion(bool reduced);

// --- Transitions -------------------------------------------------------------
VG_API void begin_appear(VgID id, const TransitionParams& p = {});
VG_API void end_appear();
VG_API void begin_transition(VgID id, i32 key, const TransitionParams& p = {});
VG_API void end_transition();
VG_API void begin_glide(VgID id, f32 duration = 0.22f);
VG_API void end_glide();

// --- Frame pacing, power and quality -----------------------------------------
VG_API VG_NODISCARD PerfConfig& get_perf_config();
VG_API VG_NODISCARD f32 idle_wait_timeout(bool wants_redraw);
/// Windows: sleeps in the message queue up to idle_wait_timeout(); true when input arrived.
VG_API bool wait_for_events(bool wants_redraw);
VG_API VG_NODISCARD bool is_low_power();
VG_API VG_NODISCARD bool system_on_battery();
VG_API void set_system_on_battery(bool on_battery);
VG_API VG_NODISCARD Quality get_quality();
VG_API void report_frame_time(f32 seconds);

// --- Lifecycle / queries -----------------------------------------------------
/// new_frame() calls this; call it yourself only when driving the substrate without a frame.
VG_API void new_frame_update();
VG_API VG_NODISCARD bool is_animating();
VG_API void reset(VgID id);
VG_API void shutdown();
VG_API void set_eviction_frames(i32 frames);
VG_API void set_delta_time_override_for_testing(f32 dt);
VG_API VG_NODISCARD i32 pool_active_count();
VG_API VG_NODISCARD i32 pool_capacity();

} // namespace vg::anim
