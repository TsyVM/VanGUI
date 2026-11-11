// =============================================================================
// VanGUI 2.0 — SVG import for icons and line art (1.x vangui_svg)
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// Parses SVG path data and the subset of SVG documents icon sets are published
// in, and draws them through the vector module (round caps / joins, fills with
// holes, anti-aliased, crisp at any size, tintable).
//
// Supported: <svg viewBox width height>, <g>, <path d>, <circle>, <ellipse>,
// <rect rx ry>, <line>, <polyline>, <polygon>; presentation attributes and
// style="..." for fill, stroke, stroke-width, stroke-linecap, stroke-linejoin,
// stroke-miterlimit, fill-rule, opacity, fill-opacity, stroke-opacity;
// transform (matrix, translate, scale, rotate, skewX, skewY), inherited through
// groups; colours #rgb #rgba #rrggbb #rrggbbaa rgb() rgba() named, none,
// currentColor (drawn with the tint you pass). Path data: every command,
// absolute and relative (M L H V C S Q T A Z).
//
// Not supported (ignored): gradients, patterns, masks, clip paths, text,
// <use>, CSS stylesheets, filters. For those, see VgSvgDocument / svg_parse /
// svg_draw in draw/vg_vector.h (the 2.0 SVG reader: gradients, text, simple
// CSS selectors). This one is what the icon registry imports with.
// =============================================================================
#pragma once

#include "vangui/vangui.h"
#include "vangui/draw/vg_vector.h"

namespace vg {

// One drawable element, flattened. Points live in the owning VanSvg.
struct VgSvgShape {
    i32           first_contour = 0;
    i32           contour_count = 0;
    VgColor        fill{0u};                    // straight RGBA; 0 alpha = no fill
    VgColor        stroke{0u};
    bool          fill_current = false;         // fill = currentColor (use the tint)
    bool          stroke_current = false;
    f32         stroke_width = 1.0f;
    f32         miter_limit = 4.0f;
    VgVectorCap  cap = VgVectorCap::Butt;
    VgVectorJoin join = VgVectorJoin::Miter;
    VgFillRule   fill_rule = VgFillRule::NonZero;
};

// A parsed SVG document (or a single path), in its own viewBox units.
struct VgSvg {
    VgVec4                  view_box = VgVec4(0, 0, 24, 24);   // x, y, w, h
    VgVector<VgVec2>       points;
    VgVector<i32>           contour_start;
    VgVector<u8> contour_closed;
    VgVector<VgSvgShape>   shapes;

    bool  empty() const { return shapes.size() == 0; }
    void  clear() { points.clear(); contour_start.clear(); contour_closed.clear(); shapes.clear(); view_box = VgVec4(0, 0, 24, 24); }
    i32   contour_size(i32 c) const { return (c + 1 < contour_start.size() ? contour_start[c + 1] : points.size()) - contour_start[c]; }
};

struct VgSvgDrawParams {
    VgColor current_color = VgColor(255, 255, 255, 255);   // what currentColor means (the tint)
    f32  opacity      = 1.0f;              // multiplies every fill and stroke
    f32  stroke_scale  = 1.0f;              // thicken/thin every stroke (1 = as authored)
    f32  trim_end      = 1.0f;              // draw-on: 0..1 of every stroke's length
    bool   pixel_snap    = false;             // snap the drawing origin to whole pixels
};


// Parse a whole SVG document. Returns false (and leaves `out` empty) on malformed input.
VG_API bool parse_svg(const char* text, VgSvg& out);
// Parse bare path data ("M4 4 L20 20 ...") as one stroked-and/or-filled shape
// in a viewBox of the given size. The style comes from `style`.
VG_API bool parse_svg_path(const char* d, VgSvg& out, const VgSvgShape& style = VgSvgShape(),
                             const VgVec4& view_box = VgVec4(0, 0, 24, 24));
// Append path data to a VanPath (in path units).
VG_API bool append_svg_path(const char* d, VgVectorPath& path);

// Draw into the rectangle [pos, pos + size], fitted (aspect kept, centred).
VG_API void draw_svg(VgDrawList* dl, const VgSvg& svg, VgVec2 pos, VgVec2 size,
                        const VgSvgDrawParams& params = VgSvgDrawParams());
// Widget: reserve `size` at the cursor and draw the SVG tinted with `tint`
// (auto = the current text colour).
VG_API void svg_image(const VgSvg& svg, VgVec2 size, VgColor tint = k_color_auto);

} // namespace vg
