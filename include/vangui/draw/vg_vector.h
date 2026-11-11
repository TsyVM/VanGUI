// =============================================================================
// VanGUI 2.0 — Vector paths / SVG
// Copyright (c) 2026 TeamVanilla. All rights reserved.
// =============================================================================
#pragma once

#include "vangui/vangui.h"
#include "vangui/core/vg_vector_container.h"

#include <span>

#include <array>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace vg {

enum class VgPathCommandType : u8 { MoveTo, LineTo, CubicTo, QuadTo, Close };

struct VgPathCommand {
    VgPathCommandType type = VgPathCommandType::LineTo;
    VgVec2 p1{};
    VgVec2 p2{};
    VgVec2 p3{};
};

struct VgPath {
    std::vector<VgPathCommand> commands;
    VgColor fill   = k_color_auto;   // k_color_auto = no fill
    VgColor stroke = k_color_auto;   // k_color_auto = no stroke
    f32     stroke_width = 1.0f;
    i32     gradient = -1;           // index into VgSvgDocument::gradients, -1 = solid
};

struct VgSvgGradientStop {
    f32     offset = 0.0f;
    VgColor color{};
};

struct VgSvgGradient {
    std::string id;
    VgVec2      p0{0.0f, 0.0f};      // objectBoundingBox units when both points are 0..1
    VgVec2      p1{1.0f, 0.0f};
    std::vector<VgSvgGradientStop> stops;
};

struct VgSvgText {
    std::string text;
    VgVec2      pos{};               // baseline start, in SVG user units
    f32         size = 16.0f;
    VgColor     color = VgColor(0, 0, 0, 255);
};

/// Flattened user-unit geometry for one path, built by svg_parse() and reused
/// by svg_draw() so repeated frames do not re-flatten curves.
struct VgSvgPathCache {
    std::vector<VgVec2> points;
    bool                closed = false;
};

struct VgSvgDocument {
    f32 width = 0.0f;
    f32 height = 0.0f;
    std::vector<VgPath> paths;
    std::vector<VgSvgText> texts;
    std::vector<VgSvgGradient> gradients;
    /// One entry per path, in path order. Empty when the document was built by
    /// hand rather than by svg_parse(); svg_draw() then flattens on the fly.
    std::vector<VgSvgPathCache> cached_geometry;
};

/// Parses an SVG path `d` string (M L H V C S Q T Z, absolute and relative).
VG_API bool path_parse_svg(const char* d, VgPath* out);
/// Draws at the current cursor without advancing layout.
VG_API void path_draw(const VgPath& path, f32 scale = 1.0f);
VG_API VG_NODISCARD VgRect path_bounds(const VgPath& path);

/// Parses a small SVG subset: svg, path, rect, circle, ellipse, line, polyline,
/// polygon and text, with fill/stroke/stroke-width, linear gradients and
/// translate/scale/rotate transforms. A <style> block supports simple
/// tag/class/id selectors and the fill, stroke, stroke-width and font-size
/// properties; inline style attributes override them. Nested groups are not
/// supported.
VG_API bool svg_parse(std::string_view svg, VgSvgDocument* out);
/// Draws the document scaled into `size`, advancing the layout by that size.
VG_API void svg_draw(const VgSvgDocument& document, VgVec2 size = {0, 0});

// ===========================================================================
// Vector drawing (1.x vangui_vector): strokes with real caps and joins,
// filleted corners, curves, fills with holes, dashes, draw-on trimming, glow.
//
// A stroke is tessellated as ONE mesh (round/bevel/miter joins, caps and the
// anti-aliasing fringe in the same strip), so a stroke drawn at 50% alpha is
// 50% everywhere — corners and ends included.
// ===========================================================================
enum class VgVectorCap : u8 { Butt = 0, Round, Square };
enum class VgVectorJoin : u8 { Miter = 0, Round, Bevel };
enum class VgFillRule : u8 { NonZero = 0, EvenOdd };

/// One stroke's appearance. Defaults are line-art: round ends and joins.
struct VgStroke {
    VgColor      color       = VgColor(255, 255, 255, 255);
    f32          thickness   = 2.0f;
    VgVectorCap  cap         = VgVectorCap::Round;
    VgVectorJoin join        = VgVectorJoin::Round;
    f32          miter_limit = 4.0f;
    VgColor      color_end   = k_color_auto;   // set: colour runs from `color` to `color_end` along the path
    f32          trim_start  = 0.0f;           // draw only this part of the length (0..1); closed paths wrap
    f32          trim_end    = 1.0f;           // animate 0 -> 1 to "draw on"

    VgStroke() = default;
    VgStroke(VgColor c, f32 t) : color(c), thickness(t) {}
    VgStroke(VgColor c, f32 t, VgVectorCap k, VgVectorJoin j) : color(c), thickness(t), cap(k), join(j) {}
};

/// A reusable path of contours (lines, curves and arcs flattened as they are
/// added). Reuse one across frames to avoid allocating. (1.x VanPath)
struct VgVectorPath {
    VgVector<VgVec2> points;        // every contour's points, back to back
    VgVector<i32>    starts;        // index into points where each contour begins
    VgVector<u8>     closed_flags;  // per contour
    f32              tolerance = 0.25f;   // curve flattening error, in path units

    void clear();
    VgVectorPath& move_to(VgVec2 p);
    VgVectorPath& line_to(VgVec2 p);
    VgVectorPath& quad_to(VgVec2 c, VgVec2 p);
    VgVectorPath& cubic_to(VgVec2 c1, VgVec2 c2, VgVec2 p);
    /// Arc around `centre` from a0 to a1 (radians, clockwise from +X, y down).
    VgVectorPath& arc_to(VgVec2 centre, f32 radius, f32 a0, f32 a1);
    /// SVG elliptical arc from the current point to `p`.
    VgVectorPath& svg_arc_to(f32 rx, f32 ry, f32 x_axis_rotation_deg, bool large_arc, bool sweep, VgVec2 p);
    VgVectorPath& close();
    VgVectorPath& rect(VgVec2 a, VgVec2 b, f32 rounding = 0.0f);
    VgVectorPath& circle(VgVec2 centre, f32 radius);
    VgVectorPath& ellipse(VgVec2 centre, VgVec2 radius);
    VgVectorPath& polygon(std::span<const VgVec2> pts, bool closed = true);
    /// p' = (a*x + c*y + e, b*x + d*y + f) for every point (SVG matrix order).
    void transform(f32 a, f32 b, f32 c, f32 d, f32 e, f32 f);
    void translate(VgVec2 t) { transform(1, 0, 0, 1, t.x, t.y); }
    void scale(f32 sx, f32 sy) { transform(sx, 0, 0, sy, 0, 0); }

    VG_NODISCARD i32 contour_count() const noexcept { return starts.size(); }
    VG_NODISCARD i32 contour_size(i32 i) const noexcept { return (i + 1 < starts.size() ? starts[i + 1] : points.size()) - starts[i]; }
    VG_NODISCARD std::span<const VgVec2> contour(i32 i) const noexcept {
        return {points.data() + starts[i], static_cast<usize>(contour_size(i))};
    }
    VG_NODISCARD f32 length() const;
    VG_NODISCARD bool empty() const noexcept { return points.empty(); }
    /// Stroke every contour (trim spans the whole path, contour by contour).
    void stroke(VgDrawList* dl, const VgStroke& s) const;
    /// Fill the contours together, so inner contours become holes.
    void fill(VgDrawList* dl, VgColor col, VgFillRule rule = VgFillRule::NonZero) const;

private:
    VgVec2 current() const noexcept { return points.empty() ? VgVec2{0, 0} : points.back(); }
    bool open_ = false;
};

// -- Strokes --
VG_API void stroke_path(VgDrawList* dl, std::span<const VgVec2> points, const VgStroke& s, bool closed = false);
VG_API void stroke_line(VgDrawList* dl, VgVec2 a, VgVec2 b, const VgStroke& s);
/// Angles in radians, clockwise from +X (like VgDrawList::path_arc_to).
VG_API void stroke_arc(VgDrawList* dl, VgVec2 centre, f32 radius, f32 a_min, f32 a_max, const VgStroke& s, i32 segments = 0);
VG_API void stroke_circle(VgDrawList* dl, VgVec2 centre, f32 radius, const VgStroke& s, i32 segments = 0);
VG_API void stroke_ellipse(VgDrawList* dl, VgVec2 centre, VgVec2 radius, const VgStroke& s, f32 rotation = 0.0f);
VG_API void stroke_rect(VgDrawList* dl, VgVec2 a, VgVec2 b, f32 rounding, const VgStroke& s);
VG_API void stroke_bezier_cubic(VgDrawList* dl, VgVec2 p0, VgVec2 p1, VgVec2 p2, VgVec2 p3, const VgStroke& s);
VG_API void stroke_bezier_quadratic(VgDrawList* dl, VgVec2 p0, VgVec2 p1, VgVec2 p2, const VgStroke& s);
/// A polyline whose corners are rounded by `radius` before stroking.
VG_API void stroke_fillet(VgDrawList* dl, std::span<const VgVec2> points, f32 radius, const VgStroke& s, bool closed = false);
/// The filleted outline itself; returns the number of points written to `out`.
VG_API i32 fillet_points(std::span<const VgVec2> points, f32 radius, bool closed, std::span<VgVec2> out);
/// A dashed run along a path; `offset` slides the pattern (animate it for marching ants).
VG_API void stroke_dashed(VgDrawList* dl, std::span<const VgVec2> points, f32 dash, f32 gap, const VgStroke& s,
                          bool closed = false, f32 offset = 0.0f);

// -- Fills --
/// A simple polygon (concave allowed, any winding), anti-aliased.
VG_API void fill_path(VgDrawList* dl, std::span<const VgVec2> points, VgColor col);
/// Several contours filled together; nested contours become holes. Anti-aliased.
VG_API void fill_contours(VgDrawList* dl, std::span<const std::span<const VgVec2>> contours, VgColor col,
                          VgFillRule rule = VgFillRule::NonZero);

// -- Measuring --
VG_API VG_NODISCARD f32 path_length(std::span<const VgVec2> points, bool closed = false);
/// The point `distance` along the path (clamped; closed paths wrap) and the direction there.
VG_API VG_NODISCARD VgVec2 point_at_length(std::span<const VgVec2> points, f32 distance, bool closed = false,
                                           VgVec2* out_direction = nullptr);

// -- Treatments and animation helpers (read the anim clock) --
VG_API void glow_path(VgDrawList* dl, std::span<const VgVec2> points, const VgStroke& s, VgColor glow_color, f32 spread,
                      i32 passes = 4, bool closed = false);
/// A smooth 0..1 rise and fall at `hz`, never below `floor_value`.
VG_API VG_NODISCARD f32 breathe(f32 hz = 1.0f, f32 floor_value = 0.0f);
/// A hue sweep at `hz`, as a colour.
VG_API VG_NODISCARD VgColor hue_cycle(f32 hz = 0.1f, f32 saturation = 0.7f, f32 value = 1.0f, f32 alpha = 1.0f);
/// `a` to `b` by `t`, per channel (sRGB). See anim::mix_color for OKLab.
VG_API VG_NODISCARD VgColor mix_color_rgb(VgColor a, VgColor b, f32 t);


} // namespace vg
