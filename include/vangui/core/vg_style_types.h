// =============================================================================
// VanGUI 2.0 — Style Types
// Copyright (c) 2026 TeamVanilla. All rights reserved.
// =============================================================================
#pragma once

#include "vg_types.h"

#include <array>
#include <concepts>

namespace vg {

// ---------------------------------------------------------------------------
// Style color indices
// ---------------------------------------------------------------------------
enum class VgStyleColor : u8 {
    Text,
    TextDisabled,
    WindowBg,
    ChildBg,
    PopupBg,
    Border,
    BorderShadow,
    FrameBg,
    FrameBgHovered,
    FrameBgActive,
    TitleBg,
    TitleBgActive,
    TitleBgCollapsed,
    MenuBarBg,
    ScrollbarBg,
    ScrollbarGrab,
    ScrollbarGrabHovered,
    ScrollbarGrabActive,
    CheckMark,
    SliderGrab,
    SliderGrabActive,
    Button,
    ButtonHovered,
    ButtonActive,
    Header,
    HeaderHovered,
    HeaderActive,
    Separator,
    SeparatorHovered,
    SeparatorActive,
    ResizeGrip,
    ResizeGripHovered,
    ResizeGripActive,
    Tab,
    TabHovered,
    TabActive,
    TabUnfocused,
    TabUnfocusedActive,
    DockingPreview,
    DockingEmptyBg,
    PlotLines,
    PlotLinesHovered,
    PlotHistogram,
    PlotHistogramHovered,
    TableHeaderBg,
    TableBorderStrong,
    TableBorderLight,
    TableRowBg,
    TableRowBgAlt,
    TextSelectedBg,
    DragDropTarget,
    ModalWindowDimBg,
    // Added after the first 52 so existing indices never move.
    CheckboxSelectedBg,          // checkbox / radio frame while checked
    InputTextCursor,             // caret in text fields
    TabSelectedOverline,         // line above the selected tab of a focused tab bar
    TabDimmedSelectedOverline,   // ...of an unfocused tab bar
    TextLink,                    // text_link() labels
    TreeLines,                   // tree hierarchy lines (VgTreeNodeFlags::DrawLines*)
    DragDropTargetBg,            // fill behind a drag & drop target
    UnsavedMarker,               // dot shown for unsaved documents (windows and tabs)
    NavCursor,                   // keyboard / gamepad focus ring
    NavWindowingHighlight,       // window highlighted by Ctrl+Tab
    NavWindowingDimBg,           // dimming behind the Ctrl+Tab window list
    COUNT,
    // Other spellings of the tab colours.
    TabSelected        = TabActive,
    TabDimmed          = TabUnfocused,
    TabDimmedSelected  = TabUnfocusedActive,
};

/// Cardinal direction (arrow buttons, title-bar button side, colour-button side).
enum class VgDir : u8 {
    None  = 0,
    Left  = 1,
    Right = 2,
    Up    = 3,
    Down  = 4,
};

// Shorthand alias — widgets use VgCol::Text instead of VgStyleColor::Text
using VgCol = VgStyleColor;

// ---------------------------------------------------------------------------
// Style variable indices — used by push_style_var / pop_style_var
// ---------------------------------------------------------------------------
enum class VgStyleVar : u8 {
    Alpha,
    WindowRounding,
    WindowBorderSize,
    ChildRounding,
    ChildBorderSize,
    PopupRounding,
    PopupBorderSize,
    FrameRounding,
    FrameBorderSize,
    IndentSpacing,
    ScrollbarSize,
    ScrollbarRounding,
    GrabMinSize,
    GrabRounding,
    TabRounding,
    TabBorderSize,
    FontSize,
    DisabledAlpha,
    ScrollbarPadding,
    ImageRounding,
    ImageBorderSize,
    TabMinWidthBase,
    TabMinWidthShrink,
    TabBarBorderSize,
    TabBarOverlineSize,
    TableAngledHeadersAngle,
    TreeLinesSize,
    TreeLinesRounding,
    DragDropTargetRounding,
    SeparatorSize,
    SeparatorTextBorderSize,
    InputTextCursorSize,
    // Vec2 vars
    WindowPadding,
    WindowMinSize,
    WindowTitleAlign,
    FramePadding,
    ItemSpacing,
    ItemInnerSpacing,
    CellPadding,
    ButtonTextAlign,
    SelectableTextAlign,
    TableAngledHeadersTextAlign,
    SeparatorTextAlign,
    SeparatorTextPadding,
    COUNT
};

// ---------------------------------------------------------------------------
// Color table — indexable by VgStyleColor or by integer, always bounds-safe
// (out-of-range indices assert in debug and clamp in release).
// ---------------------------------------------------------------------------
struct VgStyleColorTable {
    static constexpr usize k_count = static_cast<usize>(VgStyleColor::COUNT);
    std::array<VgColor, k_count> data{};

    static constexpr usize clamp_index(usize i) noexcept {
        VG_ASSERT_MSG(i < k_count, "style color index out of range");
        return i < k_count ? i : k_count - 1;
    }
    constexpr VgColor&       operator[](VgStyleColor c) noexcept       { return data[clamp_index(static_cast<usize>(c))]; }
    constexpr const VgColor& operator[](VgStyleColor c) const noexcept { return data[clamp_index(static_cast<usize>(c))]; }
    template <std::integral I> constexpr VgColor&       operator[](I i) noexcept       { return data[clamp_index(static_cast<usize>(i))]; }
    template <std::integral I> constexpr const VgColor& operator[](I i) const noexcept { return data[clamp_index(static_cast<usize>(i))]; }
    static constexpr usize size() noexcept { return k_count; }
};

// ---------------------------------------------------------------------------
// Style variables
// ---------------------------------------------------------------------------
struct VgStyle {
    // Sizing
    f32    alpha                    = 1.0f;
    f32    disabled_alpha           = 0.6f;
    VgVec2 window_padding          = {8.0f, 8.0f};
    f32    window_rounding          = 6.0f;
    f32    window_border_size       = 1.0f;
    VgVec2 window_min_size         = {32.0f, 32.0f};
    VgVec2 window_title_align      = {0.0f, 0.5f};
    VgVec2 button_text_align       = {0.5f, 0.5f};
    VgVec2 selectable_text_align   = {0.0f, 0.0f};
    f32    child_rounding           = 0.0f;
    f32    child_border_size        = 1.0f;
    f32    popup_rounding           = 4.0f;
    f32    popup_border_size        = 1.0f;
    VgVec2 frame_padding           = {4.0f, 3.0f};
    f32    frame_rounding           = 4.0f;
    f32    frame_border_size        = 0.0f;
    VgVec2 item_spacing            = {8.0f, 4.0f};
    VgVec2 item_inner_spacing      = {4.0f, 4.0f};
    VgVec2 cell_padding            = {4.0f, 2.0f};
    f32    indent_spacing           = 21.0f;
    f32    scrollbar_size           = 14.0f;
    f32    scrollbar_rounding       = 9.0f;
    f32    grab_min_size            = 12.0f;
    f32    grab_rounding            = 4.0f;
    f32    tab_rounding             = 4.0f;
    f32    tab_border_size          = 0.0f;
    f32    window_border_hover_padding = 4.0f;  // how far from a window edge the resize border still reacts
    VgDir  window_menu_button_position = VgDir::Left;   // side of the collapse button (None hides it)
    VgVec2 touch_extra_padding     = {0.0f, 0.0f};      // grows every item's hit box (imprecise touch screens)
    f32    columns_min_spacing      = 6.0f;     // narrowest a columns() column can be dragged
    f32    scrollbar_padding        = 2.0f;     // gap between a scrollbar grab and its track
    f32    log_slider_deadzone      = 4.0f;     // pixels around zero on logarithmic sliders that cross zero
    f32    image_rounding           = 0.0f;     // corner radius of image()
    f32    image_border_size        = 0.0f;     // border around image() (Border colour)
    f32    tab_min_width_base       = 1.0f;     // narrowest a tab is laid out
    f32    tab_min_width_shrink     = 80.0f;    // narrowest a tab shrinks to (FittingPolicyMixed / Shrink)
    f32    tab_close_button_min_width_selected   = -1.0f;   // -1 always visible, 0 when hovered, >0 when hovered and at least this wide
    f32    tab_close_button_min_width_unselected = 0.0f;
    f32    tab_bar_border_size      = 1.0f;     // line under the tab row
    f32    tab_bar_overline_size    = 1.0f;     // line above the selected tab (DrawSelectedOverline)
    f32    table_angled_headers_angle = 0.6108652f;        // 35 degrees; clamped to +-50 degrees
    VgVec2 table_angled_headers_text_align = {0.5f, 0.0f};
    u32    tree_lines_flags         = 0;        // default VgTreeNodeFlags::DrawLines* bit for every tree node (0 = none)
    f32    tree_lines_size          = 1.0f;
    f32    tree_lines_rounding      = 0.0f;
    f32    drag_drop_target_rounding    = 0.0f; // < 0: frame_rounding
    f32    drag_drop_target_border_size = 2.0f;
    f32    drag_drop_target_padding     = 3.0f;
    f32    color_marker_size        = 3.0f;     // R/G/B/A markers of color_edit and VgSliderFlags::ColorMarkers
    VgDir  color_button_position    = VgDir::Right;        // side of the swatch in color_edit (Left / Right)
    f32    input_text_cursor_size   = 1.0f;     // caret thickness
    f32    separator_size           = 1.0f;     // separator() thickness
    f32    separator_text_border_size = 3.0f;
    VgVec2 separator_text_align    = {0.0f, 0.5f};
    VgVec2 separator_text_padding  = {20.0f, 3.0f};
    VgVec2 display_window_padding  = {19.0f, 19.0f};     // part of a window that must stay on screen when moved
    VgVec2 display_safe_area_padding = {3.0f, 3.0f};     // margin popups, menus and tooltips keep from the screen edge
    f32    mouse_cursor_scale       = 1.0f;     // size of the software cursor (VgConfig::mouse_draw_cursor)
    bool   anti_aliased_lines       = true;     // latched into every draw list at new_frame()
    bool   anti_aliased_lines_use_tex = true;   // accepted for compatibility: 2.0 lines never sample the atlas
    bool   anti_aliased_fill        = true;
    f32    curve_tessellation_tol   = 1.25f;    // Bezier flattening tolerance in pixels
    f32    circle_tessellation_max_error = 0.30f;   // allowed error for circles and rounded corners

    // Behaviour
    f32    hover_stationary_delay   = 0.15f;    // VgHoveredFlags::Stationary
    f32    hover_delay_short        = 0.15f;    // VgHoveredFlags::DelayShort
    f32    hover_delay_normal       = 0.40f;    // VgHoveredFlags::DelayNormal
    u32    hover_flags_for_tooltip_mouse = 0;   // VgHoveredFlags used by ForTooltip with the mouse (0 = Stationary | DelayShort | AllowWhenDisabled)
    u32    hover_flags_for_tooltip_nav   = 0;   // ...with keyboard / gamepad (0 = NoSharedDelay | DelayNormal | AllowWhenDisabled)

    // Font scaling: font size = font_size_base * font_scale_main * font_scale_dpi.
    f32    font_size_base           = 0.0f;     // 0 = the current font's own size
    f32    font_scale_main          = 1.0f;     // application / user scale
    f32    font_scale_dpi           = 1.0f;     // monitor scale (VgConfig::dpi_scale_fonts keeps it current)

    // Font & frame
    f32    font_size                = 14.0f;    // current font pixel size
    f32    frame_height             = 0.0f;     // computed: font_size + frame_padding.y * 2

    // Computed helper — call after changing font_size or frame_padding
    constexpr void update_derived() noexcept {
        frame_height = font_size + frame_padding.y * 2.0f;
    }

    // Colors — indexed by VgStyleColor / VgCol
    VgStyleColorTable colors{};

    // Apply a dark theme preset
    void set_dark_theme() noexcept;
    // Apply a light theme preset
    void set_light_theme() noexcept;
    // Scale every size (padding, rounding, spacing...) — e.g. for HiDPI.
    void scale_all_sizes(f32 factor) noexcept;
};

} // namespace vg
