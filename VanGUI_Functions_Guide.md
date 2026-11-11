# VanGUI 2.0 — Functions Guide

The complete public surface of VanGUI 2.0: the immediate-mode core, the
one-liners, the fluent `van::` facade, and every module, with the header each
lives in. Header paths are relative to `include/vangui/`. The header is
authoritative for exact signatures and defaults.

- Everything is in namespace **`vg`** (`vg::anim` for the animation substrate),
  except the facade, which is **`van`**.
- Names are snake_case: 1.x `VanGui::BeginTable` is `vg::begin_table`. Types are
  `Vg`-prefixed (`VgVec2`, `VgColor`, `VgID`) and flags are scoped enums
  (`VgWindowFlags::NoTitleBar`) that combine with `|`.
- Every module is part of `vangui.lib` and always available. There are no
  enable macros. `#include <vangui/vangui.h>` declares all of it; including a
  single module header is enough when you only need that module.
- All state belongs to the current `VgContext`. Nothing is global.

---

## 1. Context and frame

`vangui.h`

```cpp
VgContextPtr create_context();                          // owning handle; the context is destroyed with it
VgContextPtr create_context(VgFontAtlas* shared_atlas); // several contexts, one font atlas
VgContext*   get_current_context();
void         set_current_context(VgContext* ctx);
void         destroy_context(VgContext* ctx);           // only for contexts you released from the handle

void new_frame();                 // also advances animations, theme transitions and worker-thread results
void end_frame();                 // optional: render() calls it
void render();
const VgDrawData* get_draw_data();
```

**Input.** `feed_events(span<const VgEvent>)` takes what a platform backend's
`poll_events()` returns, or feed events one at a time:
`add_mouse_pos_event`, `add_mouse_button_event`, `add_mouse_wheel_event`,
`add_mouse_source_event`, `add_key_event`, `add_key_analog_event`,
`add_input_character`, `add_input_characters_utf8`,
`add_input_character_utf16`, `add_focus_event`, `add_gamepad_button_event`,
`add_gamepad_axis_event`, `add_gamepad_connection_event`,
`clear_events_queue`, `clear_input_keys`, `clear_input_mouse`.
Build events with `VgEvent::make_key / make_char / make_mouse_move /
make_mouse_button / make_mouse_wheel / make_resize / make_focus / make_touch /
make_gamepad_*` (`core/vg_input_types.h`).

**Display and time.** `set_display_size`, `get_display_size`,
`set_framebuffer_scale`, `get_framebuffer_scale`, `set_fixed_delta_time`
(reproducible frames for tests), `get_time`, `get_delta_time`,
`get_frame_count`, `get_framerate`.

**What VanGUI wants from the app.** `want_capture_mouse`,
`want_capture_keyboard`, `want_text_input`, `want_set_mouse_pos`,
`want_save_ini_settings`, `want_capture_mouse_unless_popup_close`,
`set_next_frame_want_capture_mouse/keyboard`, `is_app_focused`,
`set_app_accepting_events`.

**Configuration.** `get_config()` returns `VgConfig&`: the 1.x `io` settings
(`flags` such as `NavEnableKeyboard`, `DockingEnable`, `ViewportsEnable`;
double-click time, drag threshold, key repeat, `ini_filename`,
`mouse_draw_cursor`, `config_mac_osx_behaviors`, error-recovery switches and
the rest). `get_metrics()` returns `VgMetrics` (vertices, indices, windows,
allocations). `backend_may_change_cursor()` tells a platform backend whether
it may set the OS cursor.

**Settings file.** `load_ini_settings_from_disk/memory`,
`save_ini_settings_to_disk/memory`. Saves window positions and sizes, table
column settings and the dock layout.

**Memory.** `set_allocator_functions`, `get_allocator_functions`, `mem_alloc`,
`mem_free`.

---

## 2. Windows and layout

`vangui.h`

**Windows.** `begin(name, bool* open, VgWindowFlags)` / `end()`,
`begin_child(id, size, VgChildFlags, VgWindowFlags)` / `end_child()`.
Queries: `is_window_appearing`, `is_window_collapsed`,
`is_window_focused(VgFocusedFlags)`, `is_window_hovered(VgHoveredFlags)`,
`get_window_pos`, `get_window_size`, `get_window_width/height`,
`get_window_draw_list`, `get_window_id`.
Next-window setters: `set_next_window_pos(pos, VgCond, pivot)`,
`set_next_window_size`, `set_next_window_size_constraints` (with a callback),
`set_next_window_content_size`, `set_next_window_collapsed`,
`set_next_window_focus`, `set_next_window_scroll`, `set_next_window_bg_alpha`,
`set_next_window_viewport`, `set_next_window_refresh_when_idle`.
Current or named window: `set_window_pos`, `set_window_size`,
`set_window_collapsed`, `set_window_focus`, `set_window_font_scale`.

**Cursor and layout.** `same_line`, `new_line`, `spacing`, `dummy`,
`separator`, `separator_text`, `indent`, `unindent`, `begin_group` /
`end_group`, `begin_disabled` / `end_disabled`, `align_text_to_frame_padding`,
`get_cursor_pos(_x/_y)`, `set_cursor_pos(_x/_y)`, `get_cursor_screen_pos`,
`set_cursor_screen_pos`, `get_cursor_start_pos`, `get_content_region_avail`,
`get_window_content_region_min/max`, `get_frame_height(_with_spacing)`,
`get_text_line_height(_with_spacing)`, `calc_text_size`, `calc_item_width`,
`set_next_item_width`, `push_item_width` / `pop_item_width`,
`push_text_wrap_pos` / `pop_text_wrap_pos`, `get_center`, `get_work_center`.

**Scrolling.** `get_scroll_x/y`, `get_scroll_max_x/y`, `set_scroll_x/y`,
`set_scroll_here_x/y`, `set_scroll_from_pos_x/y`, `scroll_to_item`, and the
eased versions `set_scroll_x_smooth`, `set_scroll_y_smooth`,
`set_scroll_here_y_smooth`, `scroll_to_item_smooth`.
`get_window_overscroll()` gives the rubber-band stretch of touch scrolling.

**Legacy columns.** `columns`, `next_column`, `get_column_index`,
`get_column_width` / `set_column_width`, `get_column_offset` /
`set_column_offset`, `get_columns_count`.

**Clipping.** `push_clip_rect` / `pop_clip_rect`, `is_rect_visible`.

---

## 3. Widgets

`vangui.h`

**Text.** `text`, `text_colored`, `text_disabled`, `text_wrapped`,
`text_unformatted`, `label_text`, `bullet_text`, `bullet`, `text_link`,
`text_link_open_url`, `value`. Every formatting function has a `_v`
(`va_list`) form. Format strings use `printf` rules; pass data as arguments,
never as the format.

**Buttons.** `button(label, size)`, `small_button`, `invisible_button(id,
size, VgButtonFlags)`, `arrow_button`, `image_button`, `color_button`,
`checkbox`, `checkbox_flags`, `radio_button`, `toggle`, `toggle_ex`,
`progress_bar`, `image`, `image_with_bg`.

**Sliders.** `slider_float`, `slider_float2/3/4`, `slider_int`,
`slider_int2/3/4`, `slider_angle`, `vslider_float`, `vslider_int`,
`slider_scalar`, `slider_scalar_n`, `vslider_scalar`, `knob`, `knob_int`.
All take `format` and `VgSliderFlags` (`Logarithmic`, `AlwaysClamp`,
`WrapAround`, `NoInput`, `NoRoundToFormat`, `ClampOnInput`, …).

**Drags.** `drag_float`, `drag_float2/3/4`, `drag_float_range2`, `drag_int`,
`drag_int2/3/4`, `drag_int_range2`, `drag_double`, `drag_scalar`,
`drag_scalar_n`.

**Text input.** `input_text` (char buffer or `std::string`),
`input_text_multiline`, `input_text_with_hint`, `input_float`,
`input_float2/3/4`, `input_int`, `input_int2/3/4`, `input_double`,
`input_scalar`, `input_scalar_n`. `VgInputTextFlags` covers the 1.x set
including `CallbackResize`, `WordWrap`, `ElideLeft`, `CtrlEnterForNewLine`,
`AlwaysOverwrite` and `CharsScientific`.

**Combos and lists.** `begin_combo` / `end_combo`, `combo` (array, separated
string or getter), `begin_list_box` / `end_list_box`, `list_box`,
`selectable` (`VgSelectableFlags`).

**Trees.** `tree_node`, `tree_node_ex`, `tree_node_ptr`, `tree_node_ex_ptr`,
`tree_push`, `tree_pop`, `collapsing_header`, `set_next_item_open(open,
VgCond)`, `get_tree_node_to_label_spacing`. `VgTreeNodeFlags` includes
`SpanAvailWidth`, `SpanAllColumns`, `DrawLinesFull`, `DrawLinesToNodes`.

**Colour.** `color_edit3`, `color_edit4`, `color_picker3`, `color_picker4`
(with reference colour), `color_button`, `set_color_edit_options`.
Conversions: `color_convert_rgb_to_hsv`, `color_convert_hsv_to_rgb`,
`color_convert_rgb_to_hsl`, `color_convert_hsl_to_rgb`,
`color_convert_u32_to_float4`, `color_convert_float4_to_u32`, `get_color_u32`.

**Plots.** `plot_lines`, `plot_histogram`.

**Built-in extras.** `splitter`, `begin_toolbar` / `end_toolbar`,
`toolbar_button`, `toolbar_separator`, `begin_status_bar` / `end_status_bar`,
`status_bar_text`, `status_bar_separator`, `breadcrumb_item`, `pagination`,
`avatar`, `avatar_image`, `begin_card` / `end_card`, `accordion`, `badge`,
`badge_overlay`, and the drawn icons `icon_arrow_*`, `icon_chevron_*`,
`icon_close`, `icon_plus`, `icon_check`, `icon_search`, `icon_gear`, … with
`icon_button`.

---

## 4. Menus, popups, tooltips, tabs

`vangui.h`

**Menus.** `begin_menu_bar` / `end_menu_bar`, `begin_main_menu_bar` /
`end_main_menu_bar`, `begin_menu` / `end_menu`, `menu_item`.

**Popups.** `open_popup(id, VgPopupFlags)`, `open_popup_on_item_click`,
`begin_popup`, `begin_popup_modal`, `end_popup`, `close_current_popup`,
`is_popup_open(id, VgPopupFlags)`, `begin_popup_context_item`,
`begin_popup_context_window`, `begin_popup_context_void`,
`set_next_popup_pos`, `get_mouse_pos_on_opening_current_popup`.

**Tooltips.** `set_tooltip`, `begin_tooltip` / `end_tooltip`,
`set_item_tooltip`, `begin_item_tooltip`.

**Tabs.** `begin_tab_bar(id, VgTabBarFlags)` / `end_tab_bar`,
`begin_tab_item(label, bool* open, VgTabItemFlags)` / `end_tab_item`,
`tab_item_button`, `set_tab_item_closed`. Tab bars shrink, scroll or mix
(`FittingPolicy*`), reorder by dragging, and offer a tab-list popup.

---

## 5. Tables, multi-select and list clipping

`vangui.h`

**Tables.** `begin_table(id, columns, VgTableFlags, outer_size, inner_width)`
/ `end_table`, `table_setup_column(label, VgTableColumnFlags, width,
user_id)`, `table_setup_scroll_freeze`, `table_headers_row`,
`table_angled_headers_row`, `table_header`, `table_next_row(VgTableRowFlags,
min_height)`, `table_next_column`, `table_set_column_index`,
`table_set_bg_color(VgTableBgTarget, color, column)`.
Queries: `table_get_sort_specs`, `table_needs_sort`, `table_get_column_count`,
`table_get_column_index`, `table_get_row_index`, `table_get_column_name`,
`table_get_column_flags`, `table_get_hovered_column`,
`table_get_hovered_row`, `table_set_column_enabled`.
Sorting supports multiple columns and tri-state; the header context menu
fits, resets and hides columns; column settings persist in the `.ini`.

**Multi-select.** `begin_multi_select(VgMultiSelectFlags, selection_size,
items_count)` returns `VgMultiSelectIO*` with a request list;
`end_multi_select`; `set_next_item_selection_user_data`;
`is_item_toggled_selection`. `VgSelectionStorage` applies the requests and
iterates the selection in order. Box-select (1D and 2D), Ctrl/Shift rules,
`ClearOnEscape`, `ClearOnClickVoid`, `NavWrapX` and the other 1.x flags.

**List clipper.** `VgListClipper` (`begin`, `step`, `display_start`,
`display_end`, `include_items_by_index`) draws only the visible rows of a
long list.

**Text filter.** `VgTextFilter` (`draw`, `pass_filter`, `is_active`) with
1.x include/exclude syntax.

---

## 6. Items, IDs, focus and input queries

`vangui.h`

**IDs.** `push_id` (string, range, pointer, integer) / `pop_id`, `get_id`.
`push_item_flag(VgItemFlags, bool)` / `pop_item_flag` (`NoNav`,
`NoNavDefaultFocus`, `ButtonRepeat`, `AutoClosePopups`, `AllowDuplicateId`),
`push_tab_stop` / `pop_tab_stop`, `push_button_repeat` / `pop_button_repeat`.
Debug builds count clashing IDs: `debug_id_conflict_count()`.

**Last item.** `is_item_hovered(VgHoveredFlags)`, `is_item_active`,
`is_item_focused`, `is_item_clicked`, `is_item_double_clicked`,
`is_item_visible`, `is_item_edited`, `is_item_activated`,
`is_item_deactivated`, `is_item_deactivated_after_edit`,
`is_item_toggled_open`, `get_item_rect_min/max/size`, `get_item_id`,
`get_item_flags`, `set_item_default_focus`, `set_next_item_allow_overlap`,
`is_any_item_hovered/active/focused`, `cancel_item_press`.

**Keyboard.** `is_key_down`, `is_key_pressed(key, repeat)`,
`is_key_pressed_repeat`, `is_key_released`, `is_key_chord_pressed`,
`get_key_pressed_amount`, `get_key_mods`, `get_key_name`,
`get_key_analog_value`, `set_keyboard_focus_here`, `set_item_key_owner`,
`is_key_owned`.

**Shortcuts with routing.** `shortcut(mods, key, VgInputFlags)` routes to
the active item, then the focused window, then globals, and ignores typing.
`set_next_item_shortcut(mods, key, flags)` gives the next item a shortcut,
with an optional tooltip.

**Mouse.** `get_mouse_pos`, `is_mouse_down`, `is_mouse_clicked`,
`is_mouse_double_clicked`, `is_mouse_released`,
`is_mouse_released_with_delay`, `is_mouse_dragging`, `get_mouse_drag_delta`,
`reset_mouse_drag_delta`, `get_mouse_clicked_count`, `is_mouse_hovering_rect`,
`is_any_mouse_down`, `is_mouse_pos_valid`, `get_mouse_source`,
`set_mouse_cursor` / `get_mouse_cursor`, `get_mouse_delta`,
`get_mouse_wheel(_h)`.

**Navigation.** `is_nav_active`, `is_nav_visible`, `set_nav_cursor_visible`,
`nav_enable` / `nav_disable`, `nav_set_focus`, `nav_get_focused_id`,
`nav_set_gamepad`.

**Overlays.** `overlay_hit_area(id, min, max, flags, &hovered, &held)`: a hit
area over something the window already drew (used by the gizmo).

**Clipboard, URLs, IME.** `get_clipboard_text`, `set_clipboard_text`,
`set_clipboard_handlers`, `set_open_url_handler`, `set_ime_input_pos`.

**State storage.** `get_state_storage`, `set_state_storage`,
`set_next_item_storage_id` (`VgStateStorage`: per-ID ints, floats, pointers).

---

## 7. Style and fonts

`vangui.h`, `core/vg_style_types.h`, `text/vg_font.h`

**Style.** `get_style()` returns `VgStyle&` (every 1.x style field, plus
`scale_all_sizes(factor)`). `push_style_color(VgStyleColor, color)` /
`pop_style_color(count)`, `push_style_var` / `push_style_var_x` /
`push_style_var_y` / `pop_style_var`, `get_style_color_vec4`,
`get_style_color_name`. Presets: `style_colors_dark`, `style_colors_light`,
`style_colors_classic`, `set_dark_theme`, `set_light_theme`. Selectors:
`show_style_selector`, `show_font_selector`, `show_style_editor`.
`style.anti_aliased_lines` / `anti_aliased_fill` reach every draw list.

**Fonts.** `get_font_atlas()` returns `VgFontAtlas&`: `add_default_font`,
`add_font(VgFontConfig)` (merge mode, glyph ranges, oversampling),
`add_font_from_file`, `add_font_from_memory_compressed`,
`add_font_from_memory_compressed_base85`, `remove_font`, `clear_fonts`,
glyph ranges (`glyph_ranges_default / greek / cyrillic / japanese / korean /
chinese_* / thai / vietnamese`, `VgGlyphRangesBuilder`), `build()` (returns
`vg::expected<void, VgFontError>`), `pixel_data`, `tex_width`, `tex_height`,
`set_tex_id`, `tex_status`. The `add_font*` calls return
`vg::expected<usize, VgFontError>` (the font index). `push_font(index, size)`
/ `pop_font`, `get_font`, `get_font_size`. Helpers: `font_compress`,
`font_decompress`, `base85_encode`, `base85_decode`. FreeType is optional
(`VgFontRasterizer`, source builds with `VG_ENABLE_FREETYPE`).

---

## 8. Docking and viewports

`vangui.h`

**Docking.** `dock_space(id, size, VgDockNodeFlags)`,
`dock_space_over_viewport`, `set_next_window_dock_id`,
`set_next_window_class(VgWindowClass)`, `get_window_dock_id`,
`is_window_docked`, `dock_window`, `undock_window`, `dock_builder_split`,
`dock_builder_clear`, `dock_set_split_ratio`, `get_dock_node_rect`,
`set_docking_with_shift`, `dock_layout_to_string`,
`dock_layout_from_string`. The layout is saved in the `.ini`.

**Viewports.** `enable_viewports`, `are_viewports_enabled`,
`get_main_viewport`, `get_window_viewport`, `get_mouse_viewport`,
`get_viewports`, `find_viewport_by_id`, `find_viewport_by_platform_handle`,
`get_platform_io` (`VgPlatformIO` callbacks), `update_platform_windows`,
`render_platform_windows_default`, `destroy_platform_windows`,
`get_background_draw_list`, `get_foreground_draw_list`.

---

## 9. Drag and drop

`vangui.h`

`begin_drag_drop_source(VgDragDropFlags)`, `set_drag_drop_payload(type,
data, size)`, `end_drag_drop_source`, `begin_drag_drop_target`,
`accept_drag_drop_payload(type, flags)`, `end_drag_drop_target`,
`get_drag_drop_payload`, `is_drag_drop_active`. `VgPayload::is_data_type`,
`is_preview`, `is_delivery`. Flags include `SourceExtern`,
`PayloadAutoExpire`, `AcceptNoPreviewTooltip`, `AcceptDrawAsHovered`.

---

## 10. Debug tools and logging

`vangui.h`

`show_demo_window`, `show_metrics_window`, `show_about_window`,
`show_style_editor`, `show_user_guide`, `show_debug_log_window`,
`show_id_stack_tool_window`, `debug_log`, `debug_start_item_picker`,
`debug_flash_style_color`, `debug_check_version_and_data_layout`,
`get_version`. Logging: `log_to_tty`, `log_to_file`, `log_to_clipboard`,
`log_to_buffer`, `log_text`, `log_textf`, `log_buttons`, `log_finish`,
`get_log_buffer`.

---

## 11. Draw lists

`draw/vg_draw.h`

`VgDrawList` methods: `add_line`, `add_rect`, `add_rect_filled`,
`add_rect_filled_multicolor`, `add_quad(_filled)`, `add_triangle(_filled)`,
`add_triangle_filled_multicolor`, `add_circle(_filled)`, `add_ngon(_filled)`,
`add_ellipse(_filled)`, `add_text`, `add_polyline`,
`add_convex_poly_filled`, `add_concave_poly_filled`, `add_bezier_cubic`,
`add_bezier_quadratic`, `add_image`, `add_image_quad`, `add_image_rounded`,
`add_callback`, path API (`path_line_to`, `path_arc_to`, `path_bezier_*`,
`path_rect`, `path_fill_convex`, `path_stroke`), `push_clip_rect` /
`pop_clip_rect`, `push_texture` / `pop_texture`, channels
(`VgDrawListSplitter`), `add_sampler_filter`. `VgDrawFlags` for rounded
corners and closed paths; `VgDrawListFlags` for anti-aliasing.
`VgDrawData` holds the lists for a frame (`draw_lists`, `total_vtx_count`,
`display_pos`, `display_size`, `framebuffer_scale`). Indices are 32-bit.

---

## 12. The one-liner layer

`vg_oneliners.h` (included by `vangui.h`), `vg_shorthand.h`

Header-only, no overhead. Scopes take a lambda and always close themselves.

```cpp
vg::window("Stats", [&] { vg::text_fmt("{} fps", fps); });
vg::button("Save", [&] { save(); });                  // runs the lambda when clicked
if (vg::on_button("Save")) save();                    // same, as a bool
vg::slider("Volume", volume, 0.0f, 1.0f);             // any arithmetic type
vg::drag("Speed", speed, 0.1f);
vg::input("Name", name);                              // std::string or numbers
vg::combo("Mode", mode, std::array{"Fast", "Safe"});  // any range of strings
vg::tooltip("Saves the file");
vg::tree("Advanced", [&] { /* ... */ });
vg::table_of("Files", files, columns);                // a table from a range
if (vg::shortcut(vg::VgModFlags::Ctrl, vg::VgKey::S)) save();
```

**Scopes:** `window`, `child`, `tree`, `section`, `menu`, `popup`, `tab_bar`,
`tab`, `group`, `disabled`, `indented`, `with_id`, `with_style({ ... })`,
`item_flag`. RAII guard types are also available (`VgScopedWindow`,
`VgScopedID`, `VgScopedColor`, `VgScopedStyleVar`, `VgScopedTable`, …).

**Widgets:** `button(label, fn)`, `on_button`, `checkbox(label, bool&)`,
`slider`, `drag`, `input`, `combo`, `color(label, VgColor&)`, `tooltip`,
`help_marker`, `text_fmt`, `text_colored_fmt`, `bullet_fmt`, `kv(key,
value)`, `prop(label, fn)` (a labelled property row).

**Ranges:** `table_of(label, range, columns)` with `VgColumnDef`,
`select_list(selection, range, ...)`.

**Controller and input:** `pad(button)`, `on_pad`, `pad_axis`, `pad_stick`,
`pad_trigger`, `pad_rumble`; actions `fire(action)`, `fire_down(action)`,
`move_axis(negative, positive)`.

**Media:** `load_wav`, `play_audio`, `open_video`, `video_frame`.

**Headless:** `frame(ui_fn, events)` runs one complete frame and returns the
draw data, for tests and tools.

**Shorthand (`vg_shorthand.h`):** `kbd`, `centered_text`, `spacer`,
`hspacer`, `text_badge`, `toggle_button`, `property`, `bind`,
`toast_progress`, `toast_dismiss`, `confirm`, `prompt`, `alert`,
`ask_confirm`, `ask_yes_no`, `ask_prompt`, `debounced`, `throttled`,
`notification_center`, `VgAsyncTask` (`is_running`, `just_finished`).

---

## 13. The `van::` facade

`van.h` (header-only)

RAII scopes, fluent widget results and designated-initializer option
structs, kept from 1.x.

```cpp
#include <vangui/van.h>
using namespace van;

if (auto w = window("Settings", { .size = {420, 300}, .p_open = &open })) {
    heading("Display");
    row([&] {
        button("Save", { .primary = true }).on_click(save).tooltip("Write to disk");
        button("Cancel").on_click([&] { open = false; });
    });
    checkbox("V-Sync", cfg.vsync);
    slider("Volume", cfg.volume, 0.0f, 100.0f, "%.0f%%");
}
```

**Scopes** (`if (auto s = van::xxx(...))`): `window(title, WindowOpts)`,
`child`, `group`, `disabled`, `popup`, `modal`, `menu`, `menu_bar`,
`main_menu_bar`, `tab_bar`, `tab`, `tooltip`, `combo`, `list_box`,
`table(id, cols, TableOpts)`, `tree`, `style_color`, `style_var`, `id`,
`item_width`, `indent`.

**Widgets** return a `Response` with `clicked()`, `changed()`, `hovered()`,
`active()` and the chainable `on_click(fn)`, `on_change(fn)`, `on_hover(fn)`,
`tooltip(text)`: `button(label, ButtonOpts)`, `small_button`, `checkbox`,
`radio`, `selectable`, `menu_item`, `slider`, `drag`, `input`, `input_text`,
`color_edit`, `combo`.

**Layout and text:** `row`, `column`, `grid(columns, count, fn)`,
`separator`, `spacing`, `same_line`, `new_line`, `dummy`, `text`,
`text_colored`, `text_disabled`, `heading`, `bullet`.

**Modules through the facade:** `toast_info/success/warning/error`,
`confirm`, `spinner*`, `progress_*`, `skeleton*`, `toggle`, `segmented`,
`chip`, `badge`, `breadcrumb`, `stepper`, `rating`, `search`, `sparkline`,
`bars`, `gauge`, `icon*`, `gallery`, `copy_button`, `kbd`, `avatar`,
`empty_state`, `password_input`, `text_ellipsis`, `key_value`,
`divider_text`, `badge_dot`, `rolling_number`, `virtual_list`,
`range_slider`, `tag_input`, `stat_card`, `highlight_match`,
`pull_to_refresh`, `swipe_row`, `long_pressed`, `gizmo`, `gizmo_2d`,
`view_cube`, `gizmo_toolbar`, `form_row`, `field_error`, `field_hint`,
`splitter`, `list_view`, `tree_view`, `load_theme`, `show_theme_editor`,
`node_*`, `init_threads`, `async`, `post`, `inspect`, `property`,
`curve_editor`, `gradient_editor`, `calendar`, `date_picker`,
`time_picker`, `markdown`, `rich_text`, `plot_values`, `plot_xy`,
`timeline_track`, `data_grid`, `banner`, `snackbar`, `perf_hud`,
`reorder_item`, `tr`.

**Motion and power:** `reduce_motion`, `follow_system_motion`,
`system_prefers_reduced_motion`, `wants_redraw`, `wait_for_input`,
`idle_timeout`, `low_power`, `low_power_auto`, `is_low_power`, `quality`,
`refresh_when_idle`, `scroll_y_smooth`, `scroll_here_smooth`,
`scroll_to_item_smooth`.

**Formatting:** `format_bytes`, `format_duration`, `relative_time`,
`relative_time_since` (return `std::string`).

Not in the facade (they need the PNG codec): `capture_window`,
`capture_screen` and `image(path)` are in `backends/software/vg_image_tools.h`.

---

## 14. Animation and motion

`anim/vg_anim.h` (namespace `vg::anim`), `anim/vg_keyframes.h`

```cpp
f32    anim_float(VgID id, f32 target, const AnimParams& = {});
VgVec2 anim_vec2(VgID id, VgVec2 target, const AnimParams& = {});
VgVec4 anim_vec4(VgID id, VgVec4 target, const AnimParams& = {});
VgColor anim_color(VgID id, VgColor target, const AnimParams& = {});
f32    anim_bool(VgID id, bool open, const AnimParams& = {});
f32    spring_float(VgID id, f32 target, const SpringParams& = {});
f32    ease(Easing fn, f32 t) noexcept;     // plus ease_bezier, ease_steps
bool   is_animating();
```

Also `anim_presence`, `spring_vec2`, `spring_impulse`, `spring_velocity`,
`anim_keyframes` / `eval_keyframes`, `phase`, `loop`, `mix_color` (in sRGB,
linear or OKLab), `state_color`, `state_float`.

**Scoped transitions:** `begin_appear` / `end_appear`, `begin_transition(id,
key)` / `end_transition`, `begin_glide` / `end_glide` (layout animation).

**Motion settings:** `get_motion_config()` (`MotionConfig`: reduce motion,
follow the OS setting, press scale, touch scrolling, smooth scroll, tab
content slide), `is_motion_reduced`, `system_prefers_reduced_motion`,
`set_system_reduced_motion`.

**Idle and power:** `wait_for_events(wants_redraw)`, `idle_wait_timeout`,
`get_perf_config()` (power mode, low-power FPS, automatic quality),
`is_low_power`, `system_on_battery`, `set_system_on_battery`, `get_quality`,
`report_frame_time`.

**Classic tweens (`vangui.h`):** `anim_tween`, `anim_value`, `anim_lerp`,
`anim_color`, `anim_cancel`, `anim_hover`, `anim_active`,
`anim_set_time_scale`, `ease_value`.

**Keyframe clips (`anim/vg_keyframes.h`):** `VgAnimClip` with
`anim_clip_add_key`, `anim_clip_update`, `anim_clip_set_time`,
`anim_clip_value`, `anim_clip_finished`, `anim_clip_draw` and the editor
`anim_clip_editor`.

---

## 15. Notifications, banners, dialogs

`app/vg_notify.h`, `app/vg_banners.h`, `app/vg_app_objects.h`, `widgets/vg_forms.h`

**Toasts:** `notify_info / notify_success / notify_warning / notify_error(fmt,
...)` (and `_for` with a duration, `_v`), `insert_notification_titled`,
`set_notification_progress`, `dismiss_notification`,
`is_notification_active`, `set_notifications_pos(VgNotifyPos)`,
`set_notifications_max_count`, `clear_notifications`,
`get_notification_count`. Short forms: `toast_info / success / warning /
error(msg, duration)`, `toast(type, msg)`. Toasts are drawn at the end of
the frame.

**Banners and snackbars:** `banner(type, title, text, ...)` in the flow of a
window; `banner_show` / `banner_clear` / `banner_draw` for a queue;
`snackbar(text, action_label, duration)`, `dismiss_snackbar`,
`render_snackbars()` (returns the clicked snackbar), `snackbar_count`.

**Dialogs:**

```cpp
vg::expected<std::string, VgDialogResult> get_open_file_name(std::string_view filter = {});  // "*.txt"
vg::expected<std::string, VgDialogResult> get_save_file_name(std::string_view default_name = {}, ...);
VgDialogResult message_box(id, title, text, buttons);
```

The file dialogs are called every frame while open: the error is
`VgDialogResult::None` while the dialog is still up and `Cancel` when the user
backs out. Also `message_box_is_open`, and the shorthand `confirm`, `prompt`,
`alert`.

---

## 16. Theming

`style/vg_theme.h`, `style/vg_theme_editor.h`, `van_kit.h`

**Presets:** `load_theme(VgThemeID)` (Dark, Light, Classic, Dracula, Nord,
Monokai, Gruvbox, …), `get_theme_name`, `theme_id_from_name`,
`theme_preset_colors`, `theme_apply_named`, `theme_register`, `theme_has`,
`theme_names`, `theme_current`.

**Generated themes:** `theme_generate(accent, dark, rounding)` returns a full
`VgStyle` from one colour; `generate_theme` (`van_kit.h`) is the 1.x name.

**Theme engine:** 12 semantic tokens (`VgThemeToken`, `VgThemeTokenSet`):
`theme_tokens`, `theme_token`, `theme_apply_tokens`, `theme_extract_tokens`,
`theme_generate_tokens`, `theme_style_from_tokens`, `theme_builtin_tokens`,
`get_builtin_token_set`. Animated changes: `transition_to_theme(id,
duration_ms)`, `theme_transition_to`, `theme_transition_to_tokens`,
`theme_transition_to_style`, `theme_is_transitioning`. Scoped overrides:
`push_theme_token` / `pop_theme_token`, `push_theme_token_set` /
`pop_theme_token_set`.

**Files:** `save_theme_to_file` / `load_theme_from_file`,
`save_theme_to_memory` / `load_theme_from_memory`, `theme_save_file` /
`theme_load_file`, `theme_to_vss` / `theme_from_vss`, `watch_theme_file`,
`poll_theme_file_changes`.

**Style sheets (`.vss`):**

```cpp
vg::expected<void, std::string> load_style_sheet(const char* path, f32 transition_ms = 0.0f);
vg::expected<void, std::string> load_style_sheet_from_memory(std::string_view text, ...);
void watch_style_sheet(std::string_view path);   // reloaded by new_frame_extras()
void push_style_sheet_scope(std::string_view selector);   // ".class" rules apply inside
void pop_style_sheet_scope();
```

Errors name the line. `VgStyleSheetScope` is the RAII form.

**Editor:** `theme_editor(&open)`, `theme_preset_save`, `theme_preset_load`.

---

## 17. Signals, undo, settings, threads, utilities

`util/vg_objects.h`, `util/vg_signals.h`, `util/vg_settings.h`, `util/vg_thread.h`, `app/vg_app_objects.h`

**Signals:** `VgSignal<Args...>` with `connect(slot)` (returns a move-only
`VgConnection` that disconnects when destroyed), `connect_queued(slot)`
(runs on the UI thread), `emit(args...)` or `operator()`, `slot_count`.
Named signals: `signal_connect`, `signal_emit`, `signal_disconnect`,
`signal_disconnect_all`, `signal_handler_count`.

**Undo:** `VgUndoStack<T>` (snapshots), `VgCommandStack` (`perform(redo,
undo)`, `undo`, `redo`, `can_undo`, `can_redo`), and the context-wide
`undo_push`, `undo_step`, `redo_step`, `undo_available`, `redo_available`,
`undo_clear`, `undo_depth`, `redo_depth`, `undo_next_name`.

**Settings:** `VgSettings` (typed INI store with `bind`, `pull`, `push`,
`save`), and the context store `settings_set`, `settings_get`,
`settings_set_float/int/bool`, `settings_get_float/int/bool`, `settings_has`,
`settings_erase`, `settings_clear`, `settings_to_string`,
`settings_from_string`.

**Reflection:** `VgReflector` and `inspect(title, object)` build an editing UI
from a struct's fields.

**Threads:** `VgThreadPool` (`async(work)`, `async(work, on_complete)`,
`async_future`, `shutdown`) and `VgFuture<T>` (`ready`, `then`). The 1.x
functions: `thread_pool_init(threads)`, `thread_pool_shutdown`,
`thread_async`, `thread_async_future`, `post_to_main_thread`,
`drain_main_thread_queue`, `thread_pool_running`, `thread_pool_size`,
`thread_pool_pending`. The context queue: `thread_queue`, `thread_post`,
`thread_drain`, `thread_pending`. Completions run inside `new_frame()`.

**Strings and numbers:** `string_trim`, `string_split`, `string_join`,
`string_starts_with`, `string_ends_with`, `string_to_lower`,
`string_to_upper`, `string_to_int`, `string_to_float`, `format_bytes`,
`format_duration`, `format_relative_time`, `format_relative_time_since`.

**Maths (`core/vg_math.h`):** `lerp`, `clamp01`, `remap`, `snap`, `length`,
`normalize`, `hsv_to_rgb`, `bezier_quadratic`, `bezier_cubic`.

---

## 18. Actions, shortcuts, command palette, key bindings

`app/vg_app_objects.h`, `app/vg_shortcuts.h`, `app/vg_command_palette.h`, `keyinput/vg_keyinput.h`

**Actions registry (`vg::actions`):** `VgAction { id, label, category, icon,
shortcut, run, enabled }`; `register_action`, `invoke`, `find`,
`set_enabled`, `process_shortcuts`, `count`, `at`, `clear`.

**Shortcut registry:** `register_shortcut`, `dispatch_shortcuts`,
`clear_shortcuts`, `parse_shortcut("Ctrl+Shift+P")`, `get_shortcut_label`;
and the named form `shortcut_register`, `shortcut_unregister`,
`shortcut_rebind`, `shortcut_triggered`, `shortcut_display`,
`shortcut_conflict`, `shortcut_count`.

**Command palette:** `register_command(VgCommand)`, `clear_commands`,
`open_command_palette`, `close_command_palette`, `is_command_palette_open`,
`render_command_palette`; or `command_palette_register(id, label, ...)`,
`command_palette_toggle`, `command_palette_set_hotkey`,
`command_palette_draw`. Fuzzy matching; Ctrl+K by default.

**Key bindings (keyboard and controller, rebindable):**

```cpp
vg::keyinput_bind("file.save", vg::VgKey::S, vg::VgModFlags::Ctrl);
vg::keyinput_bind_gamepad("jump", vg::VgGamepadButton::A);
if (vg::keyinput_pressed("file.save")) save();
```

Also `keyinput_bind_chord`, `keyinput_unbind`, `keyinput_set_repeat`,
`keyinput_released`, `keyinput_down`, `keyinput_axis`,
`keyinput_gamepad_axis`, `keyinput_gamepad_trigger`, contexts
(`keyinput_push_context`, `keyinput_pop_context`), rebinding
(`keyinput_capture_next`, `keyinput_capturing`, `keyinput_cancel_capture`),
`keyinput_conflict`, `keyinput_chord_to_string` / `from_string`,
`keyinput_save_to_string` / `keyinput_load_from_string`.

---

## 19. Controller, audio, video

`vangui.h`, `audio/vg_audio.h`, `video/vg_video.h`

**Gamepad:** `gamepad_connected`, `gamepad_down`, `gamepad_pressed`,
`gamepad_released`, `gamepad_axis`, `gamepad_stick`, `gamepad_trigger`,
`gamepad_set_deadzone`, `gamepad_rumble(low, high, seconds)`,
`gamepad_state`, `gamepad_button_name`, `gamepad_button_from_string`. The
platform backends feed them (XInput on Win32, SDL3 gamepads).

**Audio:** `audio_load_wav`, `audio_load_wav_file`, `audio_make_clip`,
`audio_encode_wav`, `audio_play(clip, gain, pan, loop)` (returns a voice),
`audio_stop`, `audio_stop_all`, `audio_pause`, `audio_seek`,
`audio_is_playing`, `audio_set_voice_gain`, `audio_set_voice_pan`,
`audio_voice_position`, `audio_set_master_gain`, `audio_set_muted`,
`audio_info`, `audio_waveform`. `audio_mixer()` is the thread-safe handle a
device backend pulls from (`VgAudioDeviceWin32`, SDL3 audio).

**Video:** `VgVideoPlayer` (`open`, `play`, `pause`, `seek`, `update`,
`frame`, `frame_changed`, `info`, `duration`, `looping`, `speed`,
`audio_clip`), `VgVideoTexture` (uploads frames through your renderer), and
`video_image` to draw it. Uncompressed AVI with PCM audio.

---

## 20. Layout boxes, views, forms, property rows, wizards

`widgets/vg_layout_views.h`, `widgets/vg_forms.h`, `widgets/vg_panels.h`

**Boxes:** `begin_hbox`, `begin_vbox`, `begin_grid(columns)`, `next_cell`,
`stretch(weight)`, `end_box`. `VgBoxScope` is the RAII form.

**Model views:** `VgListModel` / `VgTreeModel`, `begin_list_view` /
`end_list_view`, `begin_tree_view` / `end_tree_view`. Only visible rows are
drawn.

**Forms:** `begin_form` / `end_form`, `form_row`, `field_error`,
`field_hint`, `push_invalid` / `pop_invalid` (`VgInvalidScope`),
`valid_not_empty`, `valid_in_range`; the 2.0 rows `form_begin`,
`form_input_text`, `form_input_int`, `form_input_float`, `form_checkbox`,
`form_combo`, `form_end`.

**Property rows:** `begin_property_grid` / `end_property_grid`,
`begin_property_category` / `end_property_category`, `property_float`,
`property_int`, `property_bool`, `property_color`, `property_text`,
`property_combo`, `property_label`.

**Wizards:** `VgWizardDialog` (`is_open`, `current_step`, `step_count`,
step validation); inline `wizard_begin` / `wizard_end`.

**Date and time:** `calendar_widget`, `date_combo`, `time_stepper`,
`date_picker`, `time_picker`, `datetime_picker`, `days_in_month`,
`day_of_week`.

**Small widgets:** `breadcrumb`, `stepper`, `search_box`,
`accordion_section` / `accordion_end`, `reorder_item`, `reorder_item_live`.

**Panels:** `panel_begin` / `panel_end`, `view_tabs`, `gallery`.

---

## 21. Tooling widgets

| Area | Header | Entry points |
|---|---|---|
| Console | `app/vg_console.h`, `app/vg_app_objects.h` | `console_log(level, fmt, ...)`, `console_log_text`, `console_add_command`, `console_execute`, `console_show(&open)`, `console_clear`, `console_set_max_lines`; object form `VgConsole` (`add_log`, `draw`, filter, auto-scroll) |
| REPL | `app/vg_app_objects.h` | `VgRepl` (`add_output`, `set_completions`, `draw`), history and Tab completion |
| Property grid | `widgets/vg_property_grid.h` | `property_grid(id, VgProperty*, count)` with `VgPropType`; the 1.x rows are in §20 |
| Data grid | `widgets/vg_data_grid.h`, `app/vg_app_objects.h` | `data_grid_begin(id, columns, ...)`, `data_grid_begin_row`, `data_grid_cell_text / input / checkbox / selectable`, `data_grid_end_row`, `data_grid_end`, `data_grid_sort`; the 1.x `data_grid(id, columns, VgDataGridModel)` with filter, sort and selection |
| Node graph | `widgets/vg_node_graph.h` | `create_node_graph_context`, `begin_node_graph(id, graph)`, `begin_node`, `node_title`, `node_pin`, `end_node`, `node_link`, `end_node_graph`, `is_link_created`, `is_link_deleted`, `is_node_selected`, `node_graph_zoom`, `node_graph_set_view`; retained `node_graph()` |
| Curves and gradients | `widgets/vg_plot.h`, `widgets/vg_curve_editor.h` | `curve_editor`, `curve_value`, `gradient_editor`, `gradient_bar`, `gradient_sample`; `VgCurve` editor with `curve_evaluate` |
| Timeline | `widgets/vg_plot.h`, `widgets/vg_curve_editor.h` | `begin_timeline(id, size, t_min, t_max, &time)`, `timeline_track`, `end_timeline`; `VgTimeline` object |
| Plot | `widgets/vg_plot.h` | `begin_plot(id, size, x_min, x_max, y_min, y_max)`, `plot_xy`, `plot_values`, `plot_hline`, `end_plot`, `sparkline`, `gauge`, `heat_strip` |
| Charts | `widgets/vg_charts.h` | `bar_chart`, `line_chart`, `pie_chart`, `scatter_chart` |
| Hex editor | `widgets/vg_hex_editor.h`, `app/vg_app_objects.h` | `hex_editor(id, data, size, VgHexEditorOptions, VgHexEditorState*)`; object form `VgHexEditor` with address column and highlight |
| Markdown, rich text | `text/vg_markdown.h`, `app/vg_app_objects.h` | `markdown(text, wrap_width)` (with clickable links), `markdown_to_plain`, `rich_text(spans, count)`, `rich_text_tagged("<b>..</b> <c=RRGGBB>..</c>")`, `calc_rich_text_size` |
| Perf HUD | `app/vg_perf_hud.h` | `perf_hud(&open)`, `perf_hud_contents`, `perf_stats`, `perf_hud_reset` |
| Inspector | `app/vg_inspector.h` | `inspector(&open)` |
| Gallery | `app/vg_gallery.h` | `show_enhance_gallery(&open)`, `show_gallery_section(section)` |
| Enhance metrics | `app/vg_app_objects.h` | `show_enhance_metrics(&open)`, `enhance_wants_redraw()` |

---

## 22. Loading, feedback and everyday widgets

`widgets/vg_loading.h`, `widgets/vg_feedback.h`, `widgets/vg_extras.h`, `widgets/vg_widgets_pack.h`

**Loading:** `spinner(id, radius, thickness, color, speed)`,
`spinner_classic`, `spinner_comet`, `spinner_dots`, `spinner_bars`,
`spinner_pulse`, `spinner_orbit`, `spinner_dual_ring`, `spinner_ring`,
`spinner_status`, `typing_dots`, `bounce_dots`, `pulse_dots`,
`indeterminate_bar`, `progress_ring(id, fraction)`, `progress_bar_smooth`,
`progress_bar_buffered`, `progress_segments`, `countdown_ring`,
`circular_progress`, `loading_bar`, `busy_button`, `skeleton`,
`skeleton_text`, `skeleton_circle`, `skeleton_rect`,
`begin_loading_overlay` / `end_loading_overlay` (or `loading_overlay`),
`splash_screen`. `get_loading_style()` sets the defaults.

**Feedback:** `animated_value`, `ripple_button`, `elevated_button`,
`reorderable_list`.

**Extras:**

| Function | What it does |
|---|---|
| `copy_button(id, text)` | copies `text`; the icon turns into a check for a second |
| `keycap("Ctrl+Shift+P")` | key caps |
| `avatar_named(name, size)` | round avatar with initials on a colour picked from the name |
| `empty_state(icon, title, hint, action)` | the centred "nothing here yet" block |
| `password_input(label, text)` | password field with an eye toggle |
| `text_ellipsis(text, width)` | one line cut with "…", full text in a tooltip |
| `key_value(key, value)` / `key_value_f` | dimmed key and value |
| `divider_text("OR")` | separator with a centred label |
| `badge_dot(count)` | dot or count pill on the last item |
| `rolling_number(id, value, decimals, prefix, suffix)` | odometer digits |
| `begin_cached(id, dirty)` / `end_cached()` | replays last frame's drawing while nothing changed |
| `begin_lazy(id, height)` / `end_lazy()` | skips an off-screen section |
| `begin_auto_height(id)` / `end_auto_height()` | a region whose height eases |
| `begin_loading_swap(id, ready, lines)` / `end_loading_swap()` | skeleton until ready, then a fade |
| `prebake_glyphs(text)` / `prebake_glyph_range(a, b)` | bake glyphs ahead of time |
| `slider_range` / `slider_range_int` | two-handle slider |
| `tag_input(id, VgTags&)` | chips plus an input |
| `stat_card(label, value, delta)` | a number with a change arrow |
| `text_highlight(text, query)` | search matches marked |

**Widget pack:** `segmented_control`, `rating`, `chip`, `stat_card`,
`key_value`, `empty_state`, `timeline_item`.

---

## 23. Touch

`widgets/vg_touch.h`, `text/vg_i18n.h`

`pull_to_refresh(id, &refreshing)`, `begin_swipe_row(id, leading, trailing)`
/ `end_swipe_row`, `is_item_long_pressed(seconds)`,
`begin_popup_context_item_touch`, `begin_canvas(id, &view, size, min_zoom,
max_zoom, grid)` / `end_canvas` with `VgCanvasView` (`to_screen`,
`to_canvas`), `add_pinch_event(scale, centre)`, `touch_poll`. Touch
scrolling, flick and bounce are in the core (see `MotionConfig`).

---

## 24. Drop zones and reordering

`widgets/vg_dropzone.h`, `app/vg_app_objects.h`, `widgets/vg_layout_views.h`

`drop_zone(id, size, payload_type, ...)` returns a `VgDropEvent`;
`reorder_list`. OS file drops: the backend calls
`notify_files_dropped(paths)`; read them with `has_pending_drop` and
`drop_zone_files`. Drag-to-reorder: `reorder_item(type, index, &from, &to)`,
`reorder_item_live`, `reorder_apply`.

---

## 25. Drawing modules

**Vector (`draw/vg_vector.h`):** `stroke_path(dl, points, VgStroke, closed)`,
`stroke_line`, `stroke_rect`, `stroke_circle`, `stroke_ellipse`,
`stroke_arc`, `stroke_bezier_cubic`, `stroke_bezier_quadratic`,
`stroke_fillet`, `fillet_points`, `stroke_dashed`, `fill_path`,
`fill_contours` (holes), `path_length`, `point_at_length`, `glow_path`,
`breathe`, `hue_cycle`. `VgPath` with `path_parse_svg`, `path_draw`,
`path_bounds`. SVG documents: `svg_parse` → `VgSvgDocument` (paths,
gradients, transforms, text, CSS selectors, cached geometry), `svg_draw`.

**SVG (1.x names, `draw/vg_svg.h`):** `parse_svg(text, VgSvg&)`,
`parse_svg_path`, `append_svg_path`, `draw_svg(dl, svg, pos, size)`,
`svg_image`.

**Effects (`draw/vg_effects.h`):** shadows (`draw_shadow_rect`,
`draw_shadow_circle`, `draw_drop_shadow`, `draw_inner_shadow_rect`,
`draw_glow_rect`), gradients (`fill_rect_gradient`, `fill_circle_gradient`,
`fill_convex_gradient`, `gradient_color_at`, `VgGradient::linear / radial /
conic`), group opacity (`push_opacity` / `pop_opacity`, `VgOpacityScope`),
transforms (`push_transform`, `push_rotation`, `push_scale`,
`pop_transform`, `VgTransformScope`), clip shapes
(`push_clip_rounded_rect`, `push_clip_circle`, `push_clip_convex`,
`pop_clip_shape`), `draw_shimmer_rect`, `draw_glass_panel`,
`draw_backdrop_blur`, `trigger_ripple` / `draw_ripple`, `draw_badge`,
`draw_underline`, `draw_rect_dashed`. The backdrop blur runs on the GPU in
the software, OpenGL 3, Direct3D 9/10/11/12 and Vulkan renderers
(`set_blur_handler`; helpers in `draw/vg_blur.h`); without a handler it is
drawn as a tint.

**Icons (`draw/vg_icons.h`):** 256 drawn line icons (`VgIcon`,
`find_icon("save")`, `get_icon_name`), Outline / Duotone / Filled styles:
`draw_icon(dl, icon, centre, size, color, thickness)`, `draw_icon_ex`,
`draw_icon_morph`, `draw_icon_transition`, `icon`, `icon_button`,
`icon_label_button`, `icon_text`, `icon_toggle_button`, `animated_icon`,
`register_icon`, `register_icon_svg`, `add_icon_font` with the
`VGICON_*` UTF-8 literals (`draw/vg_icons_utf8.h`), and the mesh cache
(`set_icon_cache_enabled`, `clear_icon_cache`). Custom icon fonts:
`icon_font_add`, `icon_font_lookup`, `icon_glyph` (`draw/vg_icon_font.h`).

---

## 26. Transform gizmo

`widgets/vg_gizmo.h`

```cpp
bool gizmo(std::string_view id, const f32* view, const f32* projection, f32* matrix,
           VgGizmoOp op, const VgGizmoOptions& options = {});
bool gizmo_2d(std::string_view id, VgGizmoTransform2D* t, VgGizmoOp op, ...);
bool view_cube(std::string_view id, f32* view, const f32* projection,
               f32 pivot_distance, VgVec2 pos, ...);
```

Matrices are 16 floats with the translation in elements 12–14 (the layout of
`glm::mat4` and `XMFLOAT4X4`). Right- or left-handed, OpenGL or Direct3D
depth, perspective or orthographic: read from the projection.
`VgGizmoOp`: `Translate*`, `Rotate*`, `Scale*`, `Bounds`, `Universal`.
State: `is_gizmo_over`, `is_gizmo_using`, `get_gizmo_part`,
`is_gizmo_drag_started`, `is_gizmo_drag_ended`, `is_gizmo_cancelled`
(Escape restores the matrix), `get_gizmo_drag_matrices`, `get_gizmo_delta`,
`gizmo_push_undo`. Tools: `gizmo_toolbar`, `gizmo_shortcuts` (W E R T, X),
`get_gizmo_style`. Matrix helpers: `gizmo_identity`, `gizmo_multiply`,
`gizmo_inverse`, `gizmo_compose`, `gizmo_decompose`, `gizmo_look_at`,
`gizmo_perspective`, `gizmo_orthographic`, `gizmo_world_to_screen`.

---

## 27. Declarative UI (`.vui`) and localisation

`vui/vg_vui.h`, `text/vg_i18n.h`, `util/vg_objects.h`

**1.x document form:** `load_vui(path, VgVuiDoc&, &error)`,
`load_vui_from_memory`, `render_vui(doc, VgVuiContext&)` (bindings by name:
`find_bool`, `find_float`, `find_int`, `find`, `clicked`), `watch_vui`,
`poll_vui_changes` (hot reload).

**2.0 line form:** `vui_load(source)`, `vui_draw`, `vui_error`,
`vui_register`, `vui_define`, `vui_bind_bool / float / int / string`,
`vui_get_bool / float / int / string`, `vui_open`, `vui_close`,
`vui_clear`.

**Localisation:** `i18n_set_locale`, `i18n_locale`, `i18n_add(locale, key,
text)`, `i18n_has`, `i18n_clear`, `i18n_language_count`, `tr(key)`;
`VgStringCatalog` (`set`, `tr`, `has`, `load_from_memory`) for the 1.x form.

---

## 28. Per-frame drivers

`app/vg_app_objects.h`

```cpp
vg::new_frame();            // animations, theme transitions, thread results
vg::new_frame_extras();     // reload watched theme files and style sheets
// ... your UI ...
vg::render_extras();        // the command palette
vg::render();               // toasts are drawn here

bool vg::enhance_wants_redraw();        // true while something animates or work is pending
void vg::show_enhance_metrics(&open);   // tween pool, icon cache, thread pool
```

---

## 29. Backends

`backends/<name>/`, `platform/vg_platform.h`, `platform/vg_renderer.h`

Each backend is one source file defined like a header. `#include` it in your
program and add its folder to the include path. A platform backend has
`init`, `shutdown`, `new_frame`, `poll_events`, `get_display_size`,
`get_framebuffer_scale`, `get_time_seconds`, `set_cursor`,
`set_clipboard_text`, `get_clipboard_text` (`VgPlatformConcept`). A renderer
has `init`, `shutdown`, `new_frame`, `create_texture`, `destroy_texture`,
`render_draw_data` (`VgRendererConcept`).

| Backend | File | Class |
|---|---|---|
| Win32 (+ XInput, waveOut) | `win32/vg_platform_win32.vg`, `win32/vg_audio_win32.h` | `VgPlatformWin32`, `VgAudioDeviceWin32` |
| GLFW | `glfw/vg_platform_glfw.vg` | `VgPlatformGLFW` |
| SDL2 / SDL3 | `sdl2/vg_platform_sdl2.vg`, `sdl3/vg_platform_sdl3.vg` | `VgPlatformSDL2`, `VgPlatformSDL3` |
| GLUT | `glut/vg_platform_glut.vg` | `VgPlatformGLUT` |
| macOS | `osx/` | `VgPlatformOSX` |
| Android | `android/vg_platform_android.vg` | `VgPlatformAndroid` |
| Direct3D 9 / 10 / 11 / 12 | `dx9/`, `dx10/`, `dx11/`, `dx12/` | `VgRendererDX9` … `VgRendererDX12` |
| OpenGL 2 / OpenGL 3 and ES 3 | `opengl2/`, `opengl3/` | `VgRendererOpenGL2`, `VgRendererOpenGL3` (`use_es3`) |
| Vulkan / Metal / WebGPU | `vulkan/`, `metal/`, `webgpu/` | `VgRendererVulkan`, `VgRendererMetal`, `VgRendererWebGPU` |
| SDL renderers | `sdlrenderer2/`, `sdlrenderer3/`, `sdlgpu3/` | `VgRendererSDLRenderer2/3`, `VgRendererSDLGPU3` |
| Allegro 5 | `allegro5/vg_backend_allegro5.vg` | platform and renderer |
| Software (CPU) | `software/vg_renderer_software.h`, `software/vg_image_tools.h` | `VgRendererSoftware`; PNG encode / decode, `capture_frame`, `capture_screen`, `VgImageCache` |
| Null | `null/` | headless servers and tests |

The class names above follow the backend files; check the file for the exact
name and its setup members (for example `set_hwnd`, `get_proc_address`,
`use_es3`).
