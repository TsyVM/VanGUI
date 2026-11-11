// =============================================================================
// VanGUI 2.0 — Backdrop blur: shared math for every renderer
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// Port of 1.x backends/vangui_impl_blur_common.h. The blur: the region behind
// a panel, grown by three sigma so the edges have something to blur with, is
// copied out of the render target, reduced by a power of two until sigma is at
// most k_max_sigma texels, blurred horizontally then vertically, and drawn
// back inside the panel's rounded rectangle. Downsampling keeps a 30 px blur
// as cheap as a 5 px one, and the blur itself hides it.
//
// Renderers see a blur as a draw command for which
// VgDrawList::is_blur_command(cmd) is true; VgDrawList::blur_request(cmd)
// returns the parameters. Header-only, no graphics API calls.
// =============================================================================
#pragma once

#include "vangui/draw/vg_draw.h"

#include <algorithm>
#include <cmath>

namespace vg::blur {

inline constexpr f32 k_max_sigma = 4.0f;   // texels, after downsampling
inline constexpr i32 k_max_taps  = 12;     // bilinear taps per side, centre included

/// Sigma in framebuffer pixels for a requested blur radius.
inline f32 sigma_for(f32 radius) noexcept { return std::max(radius, 0.0f) * 0.5f; }

/// The power of two the region is reduced by: sigma / factor <= k_max_sigma, at most 8.
inline i32 downsample(f32 sigma) noexcept {
    i32 f = 1;
    while (f < 8 && sigma / static_cast<f32>(f) > k_max_sigma) f *= 2;
    return f;
}

/// How far outside the panel the copy reaches, in framebuffer pixels.
inline f32 margin(f32 sigma) noexcept { return std::ceil(sigma * 3.0f) + 2.0f; }

/// A symmetric Gaussian as bilinear taps: offsets[0] is 0 (the centre texel)
/// and each later tap sits between two texels, weighted so one filtered fetch
/// returns both: weights[0]*s(0) + sum weights[i]*(s(+offsets[i]) + s(-offsets[i])).
struct Kernel {
    i32 taps = 1;
    f32 offsets[k_max_taps] = {};
    f32 weights[k_max_taps] = {};
};

inline Kernel make_kernel(f32 sigma) noexcept {
    Kernel k;
    if (!(sigma >= 0.3f)) { k.weights[0] = 1.0f; return k; }
    const i32 reach = static_cast<i32>(std::ceil(sigma * 3.0f));
    f32 w[64];
    const i32 n = std::min(reach, 63);
    f32 sum = 0.0f;
    for (i32 i = 0; i <= n; ++i) {
        w[i] = std::exp(-0.5f * static_cast<f32>(i * i) / (sigma * sigma));
        sum += i == 0 ? w[i] : 2.0f * w[i];
    }
    for (i32 i = 0; i <= n; ++i) w[i] /= sum;
    k.offsets[0] = 0.0f;
    k.weights[0] = w[0];
    i32 t = 1;
    for (i32 i = 1; i <= n && t < k_max_taps; i += 2, ++t) {
        const f32 a = w[i], b = (i + 1 <= n) ? w[i + 1] : 0.0f;
        k.weights[t] = a + b;
        k.offsets[t] = (a + b) > 0.0f ? (static_cast<f32>(i) * a + static_cast<f32>(i + 1) * b) / (a + b) : static_cast<f32>(i);
    }
    k.taps = t;
    return k;
}

/// The pixel rectangle to copy for a panel: the panel grown by the margin,
/// clipped to the framebuffer. Returns false when nothing of it is on screen.
struct Region { i32 x0 = 0, y0 = 0, x1 = 0, y1 = 0; };

inline bool region_for(f32 x0, f32 y0, f32 x1, f32 y1, f32 m, i32 fb_w, i32 fb_h, Region* out) noexcept {
    if (!std::isfinite(x0) || !std::isfinite(y0) || !std::isfinite(x1) || !std::isfinite(y1)) return false;
    const f32 lim = 1.0e7f;
    i32 ax = static_cast<i32>(std::floor(std::clamp(x0 - m, -lim, lim)));
    i32 ay = static_cast<i32>(std::floor(std::clamp(y0 - m, -lim, lim)));
    i32 bx = static_cast<i32>(std::ceil(std::clamp(x1 + m, -lim, lim)));
    i32 by = static_cast<i32>(std::ceil(std::clamp(y1 + m, -lim, lim)));
    ax = std::max(ax, 0); ay = std::max(ay, 0);
    bx = std::min(bx, fb_w); by = std::min(by, fb_h);
    if (bx - ax < 2 || by - ay < 2) return false;
    *out = {ax, ay, bx, by};
    return true;
}

/// Signed distance from p to a rounded rectangle (negative inside). Used for
/// the composite mask on the CPU; the GPU shaders use the same formula.
inline f32 rounded_rect_sdf(f32 px, f32 py, f32 x0, f32 y0, f32 x1, f32 y1, f32 r) noexcept {
    const f32 cx = (x0 + x1) * 0.5f, cy = (y0 + y1) * 0.5f;
    const f32 hx = (x1 - x0) * 0.5f, hy = (y1 - y0) * 0.5f;
    r = std::clamp(r, 0.0f, std::min(hx, hy));
    const f32 qx = std::abs(px - cx) - (hx - r), qy = std::abs(py - cy) - (hy - r);
    const f32 ox = std::max(qx, 0.0f), oy = std::max(qy, 0.0f);
    return std::sqrt(ox * ox + oy * oy) + std::min(std::max(qx, qy), 0.0f) - r;
}

/// A blur request mapped into framebuffer pixels (display_pos / scale applied)
/// with its panel clipped by the request's clip rect.
struct Pass {
    f32 x0, y0, x1, y1;        // panel, framebuffer pixels
    f32 cx0, cy0, cx1, cy1;    // scissor, framebuffer pixels
    f32 rounding;
    f32 sigma;
    f32 saturation;
};

inline bool make_pass(const VgBlurRequest& req, VgVec2 display_pos, VgVec2 scale, i32 fb_w, i32 fb_h, Pass* out) noexcept {
    Pass p{};
    p.x0 = (req.rect.min.x - display_pos.x) * scale.x;
    p.y0 = (req.rect.min.y - display_pos.y) * scale.y;
    p.x1 = (req.rect.max.x - display_pos.x) * scale.x;
    p.y1 = (req.rect.max.y - display_pos.y) * scale.y;
    p.cx0 = std::max(0.0f, (req.clip_rect.min.x - display_pos.x) * scale.x);
    p.cy0 = std::max(0.0f, (req.clip_rect.min.y - display_pos.y) * scale.y);
    p.cx1 = std::min(static_cast<f32>(fb_w), (req.clip_rect.max.x - display_pos.x) * scale.x);
    p.cy1 = std::min(static_cast<f32>(fb_h), (req.clip_rect.max.y - display_pos.y) * scale.y);
    p.rounding = req.rounding * std::min(scale.x, scale.y);
    p.sigma = sigma_for(req.radius * std::max(scale.x, scale.y));
    p.saturation = req.saturation;
    if (!(p.x1 > p.x0) || !(p.y1 > p.y0) || !(p.cx1 > p.cx0) || !(p.cy1 > p.cy0)) return false;
    if (std::max(p.x0, p.cx0) >= std::min(p.x1, p.cx1) || std::max(p.y0, p.cy0) >= std::min(p.y1, p.cy1)) return false;
    *out = p;
    return true;
}

} // namespace vg::blur
