// =============================================================================
// VanGUI 2.0 — the 1.x "extras" widgets (vangui_extras)
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// Same behaviour and defaults as 1.x under snake_case names. Per-id state is
// per context and is collected when a widget stops being submitted.
// Screen/window capture and images from files need a PNG codec and a texture
// factory, so they live with the software backend: vg_image_tools.h.
// =============================================================================
#pragma once

#include "vangui/vangui.h"

#include <string>
#include <vector>

namespace vg {

/// A list of short strings for tag_input(): keeps insertion order and ignores
/// empty and duplicate (ASCII case-insensitive) entries.
class VG_API VgTags {
public:
    static constexpr usize k_max_tags = 1024;
    static constexpr usize k_max_tag_length = 256;
    VG_NODISCARD i32 size() const noexcept { return static_cast<i32>(items_.size()); }
    VG_NODISCARD const std::string& operator[](i32 i) const noexcept;
    VG_NODISCARD bool contains(std::string_view s) const noexcept;
    /// Trims spaces; false for an empty, duplicate or over-long tag or a full list.
    bool add(std::string_view s);
    void remove(i32 i);
    void clear() noexcept { items_.clear(); }
    VG_NODISCARD const std::vector<std::string>& items() const noexcept { return items_; }
private:
    std::vector<std::string> items_;
};

/// Copies `text` to the clipboard when clicked; shows a check for about a second.
VG_API bool copy_button(std::string_view id, std::string_view text, f32 size = 0.0f);
/// keycap("Ctrl+Shift+P") draws each key in its own cap. "+" alone, or "++" at
/// the end, is the plus key.
VG_API void keycap(std::string_view keys);
/// Round avatar: `image` clipped to a circle, or the initials of `name` on a
/// colour derived from the name. size 0 = two text lines. A non-transparent
/// `ring` draws a status ring.
VG_API void avatar_named(std::string_view name, f32 size = 0.0f, VgTextureID image = VgTextureID::None,
                         VgColor ring = VgColor(0, 0, 0, 0));
/// "Nothing here yet" block centred in the space left, with an action button.
/// Returns true when the action is clicked.
VG_API bool empty_state(std::string_view title, std::string_view hint, std::string_view action);
/// Password field with a show/hide button.
VG_API bool password_input(std::string_view label, std::string& text, VgInputTextFlags flags = VgInputTextFlags::None);
/// One line cut to `width` (0 = the space left) with an ellipsis; the whole
/// text shows in a tooltip when it was cut.
VG_API void text_ellipsis(std::string_view text, f32 width = 0.0f);
/// Dimmed key and its value in two columns (key_width 0 = 40% of the row).
VG_API void key_value(std::string_view key, std::string_view value, f32 key_width);
VG_API void key_value_f(std::string_view key, const char* fmt, ...) VG_FMTARGS(2);
/// Separator with a centred label: ------ OR ------
VG_API void divider_text(std::string_view text);
/// Notification badge on the corner of the last item: a dot when count <= 0,
/// else the count in a pill ("99+" past 99). Auto colour = red.
VG_API void badge_dot(i32 count = 0, VgColor color = k_color_auto);
/// A number whose digits roll like an odometer to each new value over `duration` seconds.
VG_API void rolling_number(std::string_view id, f64 value, i32 decimals = 0, const char* prefix = nullptr,
                           const char* suffix = nullptr, f32 duration = 0.6f);

/// Cached region: while it is not hovered, not dirty and nothing around it
/// changed, last frame's drawing is replayed and this returns false (skip the
/// contents). Otherwise draw them and call end_cached().
///     if (vg::begin_cached("stats", changed)) { draw_stats(); vg::end_cached(); }
/// The contents must draw into the current window with one texture (no child
/// windows, images or callbacks inside); regions that do are simply not cached.
VG_API bool begin_cached(std::string_view id, bool dirty = false);
VG_API void end_cached();
VG_API void clear_cached_regions();
VG_API void get_cached_region_stats(i32* out_regions, i32* out_replayed_this_frame);

/// Lazy section: off-screen (with half a window of margin) the contents are not
/// built; their last height (or `estimated_height`) is reserved instead.
///     if (vg::begin_lazy("advanced", 400.0f)) { draw_advanced(); vg::end_lazy(); }
VG_API bool begin_lazy(std::string_view id, f32 estimated_height = 0.0f);
VG_API void end_lazy();
/// Auto-height panel: the region's height eases to its contents'; what does not
/// fit yet is clipped. Always pair with end_auto_height().
VG_API void begin_auto_height(std::string_view id, f32 duration = 0.18f);
VG_API void end_auto_height();
/// While `ready` is false a skeleton of `skeleton_lines` lines is drawn and this
/// returns false. Call end_loading_swap() only when it returned true.
VG_API bool begin_loading_swap(std::string_view id, bool ready, i32 skeleton_lines = 3);
VG_API void end_loading_swap();

/// 2.0 bakes every glyph of a font when the font is added, so there is nothing
/// to pre-bake: these exist for 1.x source compatibility and return 0.
VG_API i32 prebake_glyphs(std::string_view text, f32 size = 0.0f);
VG_API i32 prebake_glyph_range(u32 first, u32 last, f32 size = 0.0f);

/// Two-handle slider: *lo <= *hi within [v_min, v_max]; the nearer handle is picked.
VG_API bool slider_range(std::string_view label, f32* lo, f32* hi, f32 v_min, f32 v_max, const char* format = "%.2f");
VG_API bool slider_range_int(std::string_view label, i32* lo, i32* hi, i32 v_min, i32 v_max);
/// Tags as chips followed by an input: Enter or a comma adds, a chip's x or
/// Backspace in the empty input removes. Returns true when the list changed.
VG_API bool tag_input(std::string_view id, VgTags* tags, std::string_view hint = "Add a tag");
/// Statistic with a change arrow: green when it goes the good way. Pass a
/// non-finite delta (or use the 2.0 stat_card in vg_widgets_pack.h) for none.
VG_API void stat_card(std::string_view label, std::string_view value, f32 delta, std::string_view delta_suffix = "%",
                      bool up_is_good = true, f32 width = 0.0f);
/// Text with every ASCII case-insensitive match of `query` marked. True on a match.
VG_API bool text_highlight(std::string_view text, std::string_view query, VgColor highlight = k_color_auto);

/// Draw data for one top-level window and its child windows, as rendered by
/// the last render(): what capture_window() rasterizes. `out_rect` receives
/// the window rectangle. False when no such window was drawn this frame. The
/// result points into the context and is valid until the next new_frame().
VG_API bool get_window_draw_data(std::string_view window_name, VgDrawData* out, VgRect* out_rect = nullptr);

/// Long lists: `draw_row(i)` is called for the rows in view only. row_height
/// <= 0 uses the text line height.
template <class Fn>
void virtual_list(i32 count, f32 row_height, Fn&& draw_row) {
    VgListClipper clipper;
    clipper.begin(count < 0 ? 0 : count, row_height > 0.0f ? row_height : get_text_line_height_with_spacing());
    while (clipper.step())
        for (i32 i = clipper.display_start; i < clipper.display_end; ++i) draw_row(i);
}

} // namespace vg
