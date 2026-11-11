// =============================================================================
// VanGUI 2.0 — Theme engine / generator / .vss style sheets
// Copyright (c) 2026 TeamVanilla. All rights reserved.
// =============================================================================
#pragma once

#include "vangui/vangui.h"

#include <array>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace vg {

/// Builds a complete style from an accent colour (every style colour).
VG_API VG_NODISCARD VgStyle theme_generate(VgColor accent, bool dark, f32 rounding = 4.0f);
VG_API void theme_apply(const VgStyle& style);
VG_API bool theme_apply_named(std::string_view name);   // registered, or a builtin (theme_builtin_names())
VG_API void theme_register(std::string_view name, const VgStyle& style);
VG_API VG_NODISCARD bool theme_has(std::string_view name) noexcept;
VG_API VG_NODISCARD std::vector<std::string> theme_names();
VG_API VG_NODISCARD std::string theme_current();

/// `.vss` text: `style <Name> = #RRGGBBAA` for every colour, `var <Name> = x`
/// or `x, y` for every size, and (read only) `color <index> = #RRGGBB`,
/// `rounding = <float>`.
VG_API VG_NODISCARD std::string theme_to_vss();
VG_API bool theme_from_vss(std::string_view text);

// ---------------------------------------------------------------------------
// Semantic theme tokens (1.x vangui_theme_engine): twelve colours from which
// every style colour is derived. Error / Warning / Success / Info / Overlay
// are also there for your own widgets (theme_token()).
// ---------------------------------------------------------------------------
enum class VgThemeToken : u8 {
    Background, Surface, Border, Primary, Secondary, TextPrimary, TextDim,
    Error, Warning, Success, Info, Overlay, COUNT
};

struct VgThemeTokenSet {
    static constexpr usize k_count = static_cast<usize>(VgThemeToken::COUNT);
    std::array<VgColor, k_count> colors{};
    VG_NODISCARD VgColor& operator[](VgThemeToken t) noexcept { return colors[static_cast<usize>(t) % k_count]; }
    VG_NODISCARD const VgColor& operator[](VgThemeToken t) const noexcept { return colors[static_cast<usize>(t) % k_count]; }
    bool operator==(const VgThemeTokenSet&) const = default;
};

/// Builtin token sets: dark, light, classic, dracula, nord, monokai, gruvbox_dark.
VG_API VG_NODISCARD bool theme_builtin_tokens(std::string_view name, VgThemeTokenSet* out);
VG_API VG_NODISCARD std::vector<std::string> theme_builtin_names();
/// A coherent token set from one accent colour (1.x GenerateTheme).
VG_API VG_NODISCARD VgThemeTokenSet theme_generate_tokens(VgColor accent, bool dark = true);
/// `base` with every colour derived from `tokens` (sizes are kept).
VG_API VG_NODISCARD VgStyle theme_style_from_tokens(const VgThemeTokenSet& tokens, const VgStyle& base);
VG_API void theme_apply_tokens(const VgThemeTokenSet& tokens);
/// Best-fit tokens read back from the live style (1.x ExtractTokenSet).
VG_API VG_NODISCARD VgThemeTokenSet theme_extract_tokens();
/// The token set last applied (Error/Success/Info included); pushes are honoured.
VG_API VG_NODISCARD VgThemeTokenSet theme_tokens();
VG_API VG_NODISCARD VgColor theme_token(VgThemeToken token);

/// Animated theme changes: colours blend in OKLab, roundings / borders /
/// paddings morph too. Advanced automatically by new_frame(); duration <= 0
/// applies at once.
VG_API bool theme_transition_to(std::string_view name, f32 duration_ms = 300.0f);
VG_API void theme_transition_to_tokens(const VgThemeTokenSet& tokens, f32 duration_ms = 300.0f);
VG_API void theme_transition_to_style(const VgStyle& target, f32 duration_ms = 300.0f);
VG_API VG_NODISCARD bool theme_is_transitioning() noexcept;
/// Advances the transition (1.x RenderThemeTransition). new_frame() calls it;
/// calling it again in the same frame does nothing.
VG_API void theme_update_transition();

/// Scoped token overrides: push the style colours a token drives (1.x
/// PushThemeToken / PushThemeTokenSet). Unwound with the style stacks at the
/// end of the frame like push_style_color.
VG_API void push_theme_token(VgThemeToken token, VgColor color);
VG_API void pop_theme_token(i32 count = 1);
VG_API void push_theme_token_set(const VgThemeTokenSet& tokens);
VG_API void pop_theme_token_set();

/// Whole-theme files (the theme_to_vss() format: every colour and size).
/// theme_load_file() also accepts a 1.x theme INI file.
VG_API bool theme_save_file(const char* path);
VG_API bool theme_load_file(const char* path, f32 transition_ms = 0.0f);

// --- 1.x theme presets and theme files (vangui_themes) ------------------------
enum class VgThemeID : i32 { Dark = 0, Light, Classic, Dracula, Nord, Monokai, GruvboxDark, Count };

/// Applies a preset: the 1.x colours of dark / light / classic (style_colors_*)
/// or the exact 1.x Dracula, Nord, Monokai and Gruvbox Dark tables. Sizes are
/// left alone. An out-of-range id loads dark.
VG_API void load_theme(VgThemeID theme);
/// By preset name ("dark", "light", "classic", "dracula", "nord", "monokai",
/// "gruvbox_dark"). An unknown name loads dark and returns false.
VG_API bool load_theme(std::string_view name);
VG_API VG_NODISCARD const char* get_theme_name(VgThemeID theme) noexcept;
VG_API VG_NODISCARD bool theme_id_from_name(std::string_view name, VgThemeID* out) noexcept;
/// Writes a preset's colours into `style`; false for dark / light / classic
/// (those are style_colors_dark() and friends) and for an invalid id.
VG_API bool theme_preset_colors(VgThemeID theme, VgStyle& style) noexcept;
VG_API VG_NODISCARD VgThemeTokenSet get_builtin_token_set(VgThemeID theme);
VG_API void transition_to_theme(VgThemeID theme, f32 duration_ms = 300.0f);

/// The 1.x theme text ("[VanGuiStyle]" sizes, "[VanGuiColors]" colours).
/// Loading ignores unknown keys, clamps every value and refuses input larger
/// than 1 MiB; it returns false when the text has neither section.
VG_API VG_NODISCARD std::string save_theme_to_memory();
VG_API bool load_theme_from_memory(std::string_view data);
VG_API bool save_theme_to_file(const char* filename);
VG_API bool load_theme_from_file(const char* filename);
/// Hot reload: poll once a frame; reloads (with a transition) when the file's
/// modification time changes. An empty path stops watching. Returns true on reload.
VG_API void watch_theme_file(std::string_view path);
VG_API bool poll_theme_file_changes(f32 transition_ms = 150.0f);

// ---------------------------------------------------------------------------
// CSS-like style sheets (1.x vangui_style_sheet, extended):
//
//   :root   { --accent: #5E81AC; primary: var(--accent); rounding: 6px; }
//   Window  { background: #2E3440; padding: 10px 8px; border-radius: 8px; }
//   Button:hover, Header:hover { background: lighten($accent, 10%); }
//   .danger Button { background: #BF616A; color: #FFFFFF; }
//
// Values: #RGB/#RGBA/#RRGGBB/#RRGGBBAA, rgb()/rgba(), $name or var(--name),
// lighten()/darken()/alpha()/mix(), numbers with px or %, and two numbers for
// paddings / spacings. `:root` declares variables and tokens; unscoped widget
// rules apply on load; `.class` rules apply inside push_style_sheet_scope(".class").
// Widgets: Window Child Popup Frame Button Header Tab Title Slider Checkbox
// Scrollbar Separator Text Table MenuBar Plot Modal Item; states :hover
// :active (and Title:collapsed, Text:disabled). Unknown selectors and
// properties are ignored so sheets stay forward compatible.
// ---------------------------------------------------------------------------
/// Error text names the line ("line 3: invalid hex colour").
VG_API vg::expected<void, std::string> load_style_sheet(const char* path, f32 transition_ms = 0.0f);
VG_API vg::expected<void, std::string> load_style_sheet_from_memory(std::string_view text, f32 transition_ms = 0.0f);
/// Pushes the rules of `.class` (or of a widget selector, as in 1.x) from the
/// last loaded sheet. Pair with pop_style_sheet_scope().
VG_API void push_style_sheet_scope(std::string_view selector);
VG_API void pop_style_sheet_scope();
VG_API void watch_style_sheet(std::string_view path);
VG_API bool poll_style_sheet_changes(f32 transition_ms = 150.0f);

struct VgStyleSheetScope {
    explicit VgStyleSheetScope(std::string_view selector) { push_style_sheet_scope(selector); }
    ~VgStyleSheetScope() { pop_style_sheet_scope(); }
    VgStyleSheetScope(const VgStyleSheetScope&) = delete;
    VgStyleSheetScope& operator=(const VgStyleSheetScope&) = delete;
};

} // namespace vg
