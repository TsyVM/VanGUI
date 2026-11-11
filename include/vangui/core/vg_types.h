// =============================================================================
// VanGUI 2.0 — Core Types
// Copyright (c) 2026 TeamVanilla. All rights reserved.
// =============================================================================
#pragma once

#include "vg_config.h"  // same directory

#include <cstdint>
#include <cstddef>
#include <limits>
#include <compare>

namespace vg {

// ---------------------------------------------------------------------------
// Scalar aliases
// ---------------------------------------------------------------------------
using u8    = std::uint8_t;
using u16   = std::uint16_t;
using u32   = std::uint32_t;
using u64   = std::uint64_t;
using i8    = std::int8_t;
using i16   = std::int16_t;
using i32   = std::int32_t;
using i64   = std::int64_t;
using f32   = float;
using f64   = double;
using usize = std::size_t;

// ---------------------------------------------------------------------------
// ID type — used for widget identity, hashing, and the ID stack.
// This is not the 1.x CRC32 scheme. VanGUI 2.0 uses a 64-bit hash.
// ---------------------------------------------------------------------------
enum class VgID : u64 { None = 0 };

constexpr bool is_valid(VgID id) noexcept {
    return id != VgID::None;
}

// ---------------------------------------------------------------------------
// 2D vector — value type, trivially copyable
// ---------------------------------------------------------------------------
struct VgVec2 {
    f32 x = 0.0f;
    f32 y = 0.0f;

    constexpr VgVec2() noexcept = default;
    constexpr VgVec2(f32 x_, f32 y_) noexcept : x{x_}, y{y_} {}

    constexpr VgVec2 operator+(VgVec2 rhs) const noexcept { return {x + rhs.x, y + rhs.y}; }
    constexpr VgVec2 operator-(VgVec2 rhs) const noexcept { return {x - rhs.x, y - rhs.y}; }
    constexpr VgVec2 operator*(f32 s)       const noexcept { return {x * s, y * s}; }
    constexpr VgVec2 operator/(f32 s)       const noexcept { return {x / s, y / s}; }

    constexpr VgVec2& operator+=(VgVec2 rhs) noexcept { x += rhs.x; y += rhs.y; return *this; }
    constexpr VgVec2& operator-=(VgVec2 rhs) noexcept { x -= rhs.x; y -= rhs.y; return *this; }
    constexpr VgVec2& operator*=(f32 s)       noexcept { x *= s; y *= s; return *this; }
    constexpr VgVec2  operator-()             const noexcept { return {-x, -y}; }

    // Comparisons are written out instead of `auto operator<=>(...) = default`:
    // a defaulted <=> makes every user of the type need <compare>, which code
    // that reaches it through `import vangui;` does not have (MSVC C3774). The
    // order is the same lexicographic one; with a NaN member all four are false.
    constexpr bool operator==(const VgVec2&) const noexcept = default;
    constexpr bool operator<(const VgVec2& o) const noexcept { return x < o.x || (x == o.x && y < o.y); }
    constexpr bool operator>(const VgVec2& o) const noexcept { return o < *this; }
    constexpr bool operator<=(const VgVec2& o) const noexcept { return *this < o || *this == o; }
    constexpr bool operator>=(const VgVec2& o) const noexcept { return o < *this || *this == o; }

    // C++23: multidimensional subscript
    constexpr f32  operator[](usize i) const noexcept { return i == 0 ? x : y; }
    constexpr f32& operator[](usize i)       noexcept { return i == 0 ? x : y; }
};

constexpr f32 dot(VgVec2 a, VgVec2 b) noexcept { return a.x * b.x + a.y * b.y; }
constexpr f32  length_sq(VgVec2 v)       noexcept { return dot(v, v); }
constexpr VgVec2 operator*(f32 s, VgVec2 v) noexcept { return {s * v.x, s * v.y}; }

// ---------------------------------------------------------------------------
// 4D vector (used for colors and clip rects)
// ---------------------------------------------------------------------------
struct VgVec4 {
    f32 x = 0.0f;
    f32 y = 0.0f;
    f32 z = 0.0f;
    f32 w = 0.0f;

    constexpr VgVec4() noexcept = default;
    constexpr VgVec4(f32 x_, f32 y_, f32 z_, f32 w_) noexcept
        : x{x_}, y{y_}, z{z_}, w{w_} {}

    // Lexicographic, written out for the same reason as VgVec2's.
    constexpr bool operator==(const VgVec4&) const noexcept = default;
    constexpr bool operator<(const VgVec4& o) const noexcept {
        return x < o.x || (x == o.x && (y < o.y || (y == o.y && (z < o.z || (z == o.z && w < o.w)))));
    }
    constexpr bool operator>(const VgVec4& o) const noexcept { return o < *this; }
    constexpr bool operator<=(const VgVec4& o) const noexcept { return *this < o || *this == o; }
    constexpr bool operator>=(const VgVec4& o) const noexcept { return o < *this || *this == o; }

    // C++23: subscript access
    constexpr f32  operator[](usize i) const noexcept {
        switch (i) { case 0: return x; case 1: return y; case 2: return z; default: return w; }
    }
    constexpr f32& operator[](usize i) noexcept {
        switch (i) { case 0: return x; case 1: return y; case 2: return z; default: return w; }
    }
};

// ---------------------------------------------------------------------------
// Rectangle (min/max corners)
// ---------------------------------------------------------------------------
struct VgRect {
    VgVec2 min{};
    VgVec2 max{};

    constexpr VgRect() noexcept = default;
    constexpr VgRect(VgVec2 min_, VgVec2 max_) noexcept : min{min_}, max{max_} {}
    constexpr VgRect(f32 x0, f32 y0, f32 x1, f32 y1) noexcept
        : min{x0, y0}, max{x1, y1} {}

    constexpr bool operator==(const VgRect&) const noexcept = default;

    VG_NODISCARD constexpr f32    width()    const noexcept { return max.x - min.x; }
    VG_NODISCARD constexpr f32    height()   const noexcept { return max.y - min.y; }
    VG_NODISCARD constexpr VgVec2 size()     const noexcept { return max - min; }
    VG_NODISCARD constexpr VgVec2 center()   const noexcept { return {(min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f}; }
    VG_NODISCARD constexpr bool   is_empty() const noexcept { return min.x >= max.x || min.y >= max.y; }

    VG_NODISCARD constexpr bool contains(VgVec2 p) const noexcept {
        return p.x >= min.x && p.x < max.x && p.y >= min.y && p.y < max.y;
    }

    VG_NODISCARD constexpr VgRect intersect(VgRect other) const noexcept {
        return {
            {(min.x > other.min.x) ? min.x : other.min.x,
             (min.y > other.min.y) ? min.y : other.min.y},
            {(max.x < other.max.x) ? max.x : other.max.x,
             (max.y < other.max.y) ? max.y : other.max.y}
        };
    }

    constexpr void expand(f32 amount) noexcept {
        min.x -= amount; min.y -= amount;
        max.x += amount; max.y += amount;
    }

    /// Clamp a point to lie within this rect
    VG_NODISCARD constexpr VgVec2 clamp_point(VgVec2 p) const noexcept {
        return {p.x < min.x ? min.x : (p.x > max.x ? max.x : p.x),
                p.y < min.y ? min.y : (p.y > max.y ? max.y : p.y)};
    }

    /// Union of two rects (smallest rect containing both)
    VG_NODISCARD constexpr VgRect unite(VgRect other) const noexcept {
        if (is_empty()) return other;
        if (other.is_empty()) return *this;
        return {
            {min.x < other.min.x ? min.x : other.min.x,
             min.y < other.min.y ? min.y : other.min.y},
            {max.x > other.max.x ? max.x : other.max.x,
             max.y > other.max.y ? max.y : other.max.y}
        };
    }

    /// Translate the rect by an offset
    VG_NODISCARD constexpr VgRect translate(VgVec2 offset) const noexcept {
        return {min + offset, max + offset};
    }
};

// ---------------------------------------------------------------------------
// Packed RGBA color (u32, 0xAABBGGRR layout matching D3D/Vulkan vertex format)
// ---------------------------------------------------------------------------
struct VgColor {
    u32 value = 0xFFFFFFFF;  // opaque white

    constexpr VgColor() noexcept = default;
    constexpr explicit VgColor(u32 rgba) noexcept : value{rgba} {}
    constexpr VgColor(u8 r, u8 g, u8 b, u8 a = 255) noexcept
        : value{static_cast<u32>(r) | (static_cast<u32>(g) << 8) |
                (static_cast<u32>(b) << 16) | (static_cast<u32>(a) << 24)} {}

    VG_NODISCARD constexpr u8 r() const noexcept { return static_cast<u8>(value); }
    VG_NODISCARD constexpr u8 g() const noexcept { return static_cast<u8>(value >> 8); }
    VG_NODISCARD constexpr u8 b() const noexcept { return static_cast<u8>(value >> 16); }
    VG_NODISCARD constexpr u8 a() const noexcept { return static_cast<u8>(value >> 24); }

    static constexpr VgColor from_float(f32 r, f32 g, f32 b, f32 a = 1.0f) noexcept {
        auto clamp = [](f32 v) -> u8 {
            if (v <= 0.0f) return 0;
            if (v >= 1.0f) return 255;
            return static_cast<u8>(v * 255.0f + 0.5f);
        };
        return VgColor{clamp(r), clamp(g), clamp(b), clamp(a)};
    }

    // By packed value, written out for the same reason as VgVec2's.
    constexpr bool operator==(const VgColor&) const noexcept = default;
    constexpr bool operator<(const VgColor& o) const noexcept { return value < o.value; }
    constexpr bool operator>(const VgColor& o) const noexcept { return value > o.value; }
    constexpr bool operator<=(const VgColor& o) const noexcept { return value <= o.value; }
    constexpr bool operator>=(const VgColor& o) const noexcept { return value >= o.value; }

    /// Blend with another color by a factor [0..1]
    VG_NODISCARD constexpr VgColor blend(VgColor other, f32 t) const noexcept {
        auto mix = [](u8 a, u8 b, f32 k) -> u8 {
            f32 v = static_cast<f32>(a) + (static_cast<f32>(b) - static_cast<f32>(a)) * k;
            return static_cast<u8>(v + 0.5f);
        };
        return VgColor{mix(r(), other.r(), t), mix(g(), other.g(), t),
                       mix(b(), other.b(), t), mix(a(), other.a(), t)};
    }

    /// Return a copy with modified alpha
    VG_NODISCARD constexpr VgColor with_alpha(u8 new_a) const noexcept {
        return VgColor{r(), g(), b(), new_a};
    }
};

// ---------------------------------------------------------------------------
// Draw vertex — the fundamental unit sent to the GPU.
// Layout: position (2 floats), UV (2 floats), color (1 u32).
// ---------------------------------------------------------------------------
struct VgDrawVert {
    VgVec2  pos{};
    VgVec2  uv{};
    VgColor col{};
};
static_assert(sizeof(VgDrawVert) == 20, "VgDrawVert must be 20 bytes for GPU alignment");

// Index type — 32-bit for large draw lists
using VgDrawIdx = u32;

// ---------------------------------------------------------------------------
// Texture handle — opaque, backend-defined
// ---------------------------------------------------------------------------
enum class VgTextureID : u64 { None = 0 };

} // namespace vg
