// =============================================================================
// VanGUI 2.0 — Math Utilities
// Copyright (c) 2026 TeamVanilla. All rights reserved.
// =============================================================================
#pragma once

#include "vg_types.h"
#include <cmath>
#include <numbers>
#include <algorithm>

namespace vg {

// ---------------------------------------------------------------------------
// Constants
// ---------------------------------------------------------------------------
inline constexpr f32 Pi      = std::numbers::pi_v<f32>;
inline constexpr f32 TwoPi   = Pi * 2.0f;
inline constexpr f32 HalfPi  = Pi * 0.5f;
inline constexpr f32 InvPi   = 1.0f / Pi;
inline constexpr f32 Epsilon = 1e-6f;

// ---------------------------------------------------------------------------
// Scalar utilities
// ---------------------------------------------------------------------------
constexpr f32 lerp(f32 a, f32 b, f32 t) noexcept { return a + (b - a) * t; }
constexpr f32 clamp01(f32 v) noexcept { return (v < 0.0f) ? 0.0f : (v > 1.0f) ? 1.0f : v; }
constexpr f32 remap(f32 v, f32 in_min, f32 in_max, f32 out_min, f32 out_max) noexcept {
    f32 t = (v - in_min) / (in_max - in_min);
    return lerp(out_min, out_max, t);
}
constexpr f32 snap(f32 v, f32 grid) noexcept {
    if (grid <= 0.0f) return v;
    return std::floor(v / grid + 0.5f) * grid;
}

// ---------------------------------------------------------------------------
// Vector utilities
// ---------------------------------------------------------------------------
constexpr VgVec2 lerp(VgVec2 a, VgVec2 b, f32 t) noexcept {
    return {lerp(a.x, b.x, t), lerp(a.y, b.y, t)};
}

constexpr VgVec2 vg_min(VgVec2 a, VgVec2 b) noexcept {
    return {std::min(a.x, b.x), std::min(a.y, b.y)};
}

constexpr VgVec2 vg_max(VgVec2 a, VgVec2 b) noexcept {
    return {std::max(a.x, b.x), std::max(a.y, b.y)};
}

inline f32 length(VgVec2 v) noexcept { return std::sqrt(length_sq(v)); }

inline VgVec2 normalize(VgVec2 v) noexcept {
    f32 len = length(v);
    if (len < Epsilon) return {0.0f, 0.0f};
    return v / len;
}

// ---------------------------------------------------------------------------
// Color conversion (HSV <-> RGB)
// ---------------------------------------------------------------------------
constexpr VgColor hsv_to_rgb(f32 h, f32 s, f32 v, f32 a = 1.0f) noexcept {
    if (s <= 0.0f) return VgColor::from_float(v, v, v, a);

    // Normalize hue to [0, 6)
    h = std::fmod(h, 1.0f);
    if (h < 0.0f) h += 1.0f;
    h *= 6.0f;

    int   sector = static_cast<int>(h);
    f32   frac   = h - static_cast<f32>(sector);
    f32   p      = v * (1.0f - s);
    f32   q      = v * (1.0f - s * frac);
    f32   t_val  = v * (1.0f - s * (1.0f - frac));

    switch (sector) {
        case 0:  return VgColor::from_float(v,     t_val, p,     a);
        case 1:  return VgColor::from_float(q,     v,     p,     a);
        case 2:  return VgColor::from_float(p,     v,     t_val, a);
        case 3:  return VgColor::from_float(p,     q,     v,     a);
        case 4:  return VgColor::from_float(t_val, p,     v,     a);
        default: return VgColor::from_float(v,     p,     q,     a);
    }
}

// ---------------------------------------------------------------------------
// Bézier evaluation (quadratic and cubic)
// ---------------------------------------------------------------------------
constexpr VgVec2 bezier_quadratic(VgVec2 p0, VgVec2 p1, VgVec2 p2, f32 t) noexcept {
    f32 u  = 1.0f - t;
    return p0 * (u * u) + p1 * (2.0f * u * t) + p2 * (t * t);
}

constexpr VgVec2 bezier_cubic(VgVec2 p0, VgVec2 p1, VgVec2 p2, VgVec2 p3, f32 t) noexcept {
    f32 u   = 1.0f - t;
    f32 u2  = u * u;
    f32 t2  = t * t;
    return p0 * (u2 * u) + p1 * (3.0f * u2 * t) + p2 * (3.0f * u * t2) + p3 * (t2 * t);
}

} // namespace vg
