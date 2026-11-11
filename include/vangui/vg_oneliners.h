// =============================================================================
// VanGUI 2.0 — C++23 one-liners, RAII scopes and generic widgets
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// Included by vangui.h. Everything here is header-only, zero-overhead sugar
// over the core API:
//
//   vg::window("Stats", [&] { vg::text_fmt("{} fps", fps); });     // scoped window
//   if (vg::on_button("Save")) save();                             // same as button()
//   vg::slider("Volume", volume, 0.0f, 1.0f);                       // any arithmetic type
//   vg::input("Name", name);                                        // std::string or numbers
//   vg::tooltip("Saves the file");                                  // tooltip for the last item
//   vg::tree("Advanced", [&] { ... });                              // auto tree_pop()
//   if (vg::shortcut(VgModFlags::Ctrl, VgKey::S)) save();
// =============================================================================
#pragma once

#include <concepts>
#include <format>
#include <functional>
#include <limits>
#include <span>
#include <string>
#include <type_traits>

namespace vg {

// ===========================================================================
// RAII scopes & range helpers — what makes VanGUI better than other immediate-mode toolkits and Qt
// ===========================================================================
//
// These use C++23 features (concepts, deducing this, if constexpr with
// consteval, std::ranges) to provide ergonomic, type-safe, zero-overhead
// convenience wrappers. Users write one line where 1.x needed 5-10.
//


// ---------------------------------------------------------------------------
// Scoped RAII guards — no more forgetting end() calls
// ---------------------------------------------------------------------------

/// RAII window scope: 
struct VgScopedWindow {
    bool visible;
    explicit VgScopedWindow(std::string_view name, bool* p_open = nullptr,
                            VgWindowFlags flags = VgWindowFlags::None)
        : visible{begin(name, p_open, flags)} {}
    ~VgScopedWindow() { end(); }
    explicit operator bool() const noexcept { return visible; }

    // Non-copyable, non-movable
    VgScopedWindow(const VgScopedWindow&)            = delete;
    VgScopedWindow& operator=(const VgScopedWindow&) = delete;
};

/// RAII child region: 
struct VgScopedChild {
    bool visible;
    explicit VgScopedChild(const char* id, VgVec2 size = {}, bool border = false,
                           VgWindowFlags flags = VgWindowFlags::None)
        : visible{begin_child(id, size, border, flags)} {}
    ~VgScopedChild() { end_child(); }
    explicit operator bool() const noexcept { return visible; }
    VgScopedChild(const VgScopedChild&)            = delete;
    VgScopedChild& operator=(const VgScopedChild&) = delete;
};

/// RAII style color push: 
struct VgScopedColor {
    explicit VgScopedColor(VgStyleColor idx, VgColor col) { push_style_color(idx, col); }
    ~VgScopedColor() { pop_style_color(); }
    VgScopedColor(const VgScopedColor&)            = delete;
    VgScopedColor& operator=(const VgScopedColor&) = delete;
};

/// RAII style var push
struct VgScopedStyleVar {
    explicit VgScopedStyleVar(VgStyleVar var, f32 val) { push_style_var(var, val); }
    explicit VgScopedStyleVar(VgStyleVar var, VgVec2 val) { push_style_var(var, val); }
    ~VgScopedStyleVar() { pop_style_var(); }
    VgScopedStyleVar(const VgScopedStyleVar&)            = delete;
    VgScopedStyleVar& operator=(const VgScopedStyleVar&) = delete;
};

/// RAII ID push: 
struct VgScopedID {
    explicit VgScopedID(std::string_view str) { push_id(str); }
    explicit VgScopedID(i32 int_id)           { push_id(int_id); }
    explicit VgScopedID(const void* ptr_id)   { push_id(ptr_id); }
    ~VgScopedID() { pop_id(); }
    VgScopedID(const VgScopedID&)            = delete;
    VgScopedID& operator=(const VgScopedID&) = delete;
};

/// RAII disabled scope
struct VgScopedDisabled {
    explicit VgScopedDisabled(bool disabled = true) { if (disabled) begin_disabled(); }
    ~VgScopedDisabled() { end_disabled(); }
    VgScopedDisabled(const VgScopedDisabled&)            = delete;
    VgScopedDisabled& operator=(const VgScopedDisabled&) = delete;
};

/// RAII group scope
struct VgScopedGroup {
    VgScopedGroup()  { begin_group(); }
    ~VgScopedGroup() { end_group(); }
    VgScopedGroup(const VgScopedGroup&)            = delete;
    VgScopedGroup& operator=(const VgScopedGroup&) = delete;
};

/// RAII tab bar scope
struct VgScopedTabBar {
    bool visible;
    explicit VgScopedTabBar(std::string_view id, VgTabBarFlags flags = VgTabBarFlags::None)
        : visible{begin_tab_bar(id, flags)} {}
    ~VgScopedTabBar() { if (visible) end_tab_bar(); }
    explicit operator bool() const noexcept { return visible; }
    VgScopedTabBar(const VgScopedTabBar&)            = delete;
    VgScopedTabBar& operator=(const VgScopedTabBar&) = delete;
};

/// RAII popup scope
struct VgScopedPopup {
    bool visible;
    explicit VgScopedPopup(std::string_view id, VgWindowFlags flags = VgWindowFlags::None)
        : visible{begin_popup(id, flags)} {}
    ~VgScopedPopup() { if (visible) end_popup(); }
    explicit operator bool() const noexcept { return visible; }
    VgScopedPopup(const VgScopedPopup&)            = delete;
    VgScopedPopup& operator=(const VgScopedPopup&) = delete;
};

// ---------------------------------------------------------------------------
// Enum combo — one-liner for enum class dropdowns (C++23 concepts)
// ---------------------------------------------------------------------------
// Usage: vg::enum_combo("Direction", my_dir, {"North", "South", "East", "West"});

template<typename E>
    requires std::is_enum_v<E>
bool enum_combo(std::string_view label, E& value, std::span<const char* const> names) {
    const auto current = static_cast<i32>(value);
    const auto count = static_cast<i32>(names.size());
    bool changed = false;
    if (begin_combo(label, (current >= 0 && current < count) ? names[static_cast<usize>(current)] : "???")) {
        for (i32 i = 0; i < count; ++i) {
            const bool selected = (i == current);
            if (selectable(names[static_cast<usize>(i)], selected)) {
                value = static_cast<E>(i);
                changed = true;
            }
        }
        end_combo();
    }
    return changed;
}

// ---------------------------------------------------------------------------
// table_of — one-liner to render a table from a range of structs
// ---------------------------------------------------------------------------
// Usage:
//   vg::table_of("Users", users, {
//       {"Name",  [](auto& u){ vg::text(u.name); }},
//       {"Score", [](auto& u){ vg::text(std::to_string(u.score)); }},
//   });

template<typename T>
struct VgColumnDef {
    const char*           header;
    std::function<void(T&)> render;
    VgTableColumnFlags    flags = VgTableColumnFlags::None;
};

template<std::ranges::input_range R>
bool table_of(std::string_view label, R&& range,
              std::span<const VgColumnDef<std::ranges::range_value_t<R>>> columns,
              VgTableFlags flags = VgTableFlags::None) {
    using T = std::ranges::range_value_t<R>;
    const auto col_count = static_cast<i32>(columns.size());

    if (!begin_table(label, col_count, flags)) return false;

    for (auto& col : columns) {
        table_setup_column(col.header, col.flags);
    }
    table_headers_row();

    for (auto& item : range) {
        table_next_row();
        for (auto& col : columns) {
            (void)table_next_column();
            col.render(const_cast<T&>(item));
        }
    }
    end_table();
    return true;
}

// ---------------------------------------------------------------------------
// list_of — one-liner to render a selectable list from a range
// ---------------------------------------------------------------------------
// Usage:
//   vg::list_of("Items", items, selected_idx, [](auto& item){ return item.name; });

template<std::ranges::input_range R, typename F>
    requires std::invocable<F, std::ranges::range_value_t<R>&>
bool list_of(std::string_view label, R&& range, i32& selected,
             F&& label_fn, VgVec2 size = {0, 0}) {
    bool changed = false;
    if (begin_list_box(label, size)) {
        i32 idx = 0;
        for (auto& item : range) {
            bool is_sel = (idx == selected);
            auto item_label = label_fn(item);
            if (selectable(item_label, is_sel)) {
                selected = idx;
                changed = true;
            }
            ++idx;
        }
        end_list_box();
    }
    return changed;
}

// ---------------------------------------------------------------------------
// run_app — zero-boilerplate app launcher (concept-constrained)
// ---------------------------------------------------------------------------
// Usage:
//   vg::run_app("My App", [](){ /* your UI code */ });
//
// The concept VgBackend ensures the template works with any backend pair.

template<typename T>
concept VgPlatformBackend = requires(T t) {
    { t.init() }            -> std::same_as<bool>;
    { t.shutdown() }        -> std::same_as<void>;
    { t.new_frame() }       -> std::same_as<void>;
    { t.should_close() }    -> std::same_as<bool>;
    { t.poll_events() };
    { t.get_display_size() } -> std::same_as<VgVec2>;
};

template<typename T>
concept VgRendererBackend = requires(T t, const VgDrawData& dd) {
    { t.init() }              -> std::same_as<bool>;
    { t.shutdown() }          -> std::same_as<void>;
    { t.new_frame() }         -> std::same_as<void>;
    { t.render_draw_data(dd) } -> std::same_as<void>;
};

// ---------------------------------------------------------------------------
// Property editor helpers — labeled widget rows in one line
// ---------------------------------------------------------------------------

/// Labeled property: 
template<std::invocable F>
auto prop(std::string_view label, F&& widget_fn) -> decltype(widget_fn()) {
    text("%.*s", static_cast<int>(label.size()), label.data());
    same_line(140.0f);
    push_item_width(-1.0f);
    auto result = widget_fn();
    pop_item_width();
    return result;
}

// ---------------------------------------------------------------------------
// with_style — apply style overrides for a block via RAII
// ---------------------------------------------------------------------------
// Usage:
//   vg::with_style({VgCol::Button, {200,50,50,255}}, []{
//       if (vg::button("Delete")) { ... }
//   });

struct VgStyleOverride {
    VgStyleColor idx;
    VgColor      col;
};

template<std::invocable F>
void with_style(std::initializer_list<VgStyleOverride> overrides, F&& fn) {
    for (auto& o : overrides) push_style_color(o.idx, o.col);
    fn();
    for ([[maybe_unused]] auto& _ : overrides) pop_style_color();
}


// ---------------------------------------------------------------------------
// VgStyleBuilder — fluent style configuration (returns *this for chaining)
// ---------------------------------------------------------------------------
// Usage:
//   VgStyleBuilder{}
//       .window_padding({12, 12})
//       .frame_rounding(6.0f)
//       .color(VgStyleColor::WindowBg, {30, 30, 30, 240})
//       .apply();

struct VgStyleBuilder {
    VgStyle style{get_style()};

    VgStyleBuilder& window_padding(VgVec2 pad) { style.window_padding = pad; return *this; }
    VgStyleBuilder& frame_padding(VgVec2 pad)  { style.frame_padding = pad; return *this; }
    VgStyleBuilder& frame_rounding(f32 r)      { style.frame_rounding = r; return *this; }
    VgStyleBuilder& window_rounding(f32 r)     { style.window_rounding = r; return *this; }
    VgStyleBuilder& item_spacing(VgVec2 sp)    { style.item_spacing = sp; return *this; }
    VgStyleBuilder& indent_spacing(f32 sp)     { style.indent_spacing = sp; return *this; }
    VgStyleBuilder& font_size(f32 sz)          { style.font_size = sz; return *this; }

    VgStyleBuilder& color(VgStyleColor idx, VgColor col) {
        style.colors[static_cast<i32>(idx)] = col;
        return *this;
    }

    void apply() { get_style() = style; }
};

// ---------------------------------------------------------------------------
// Compile-time ID computation with if consteval (C++23)
// ---------------------------------------------------------------------------
// Usage: constexpr auto id = vg_static_id("MyWidget");

consteval VgID vg_static_id(const char* str) noexcept {
    u64 hash = 14695981039346656037ULL;
    while (*str) {
        hash ^= static_cast<u64>(*str++);
        hash *= 1099511628211ULL;
    }
    return VgID{hash};
}


// ===========================================================================
// More RAII scopes
// ===========================================================================
struct VgScopedTreeNode {
    bool open;
    explicit VgScopedTreeNode(std::string_view label, VgTreeNodeFlags f = VgTreeNodeFlags::None) : open{tree_node(label, f)} {}
    ~VgScopedTreeNode() { if (open) tree_pop(); }
    explicit operator bool() const noexcept { return open; }
    VgScopedTreeNode(const VgScopedTreeNode&) = delete;
    VgScopedTreeNode& operator=(const VgScopedTreeNode&) = delete;
};
struct VgScopedMenuBar {
    bool open;
    VgScopedMenuBar() : open{begin_menu_bar()} {}
    ~VgScopedMenuBar() { if (open) end_menu_bar(); }
    explicit operator bool() const noexcept { return open; }
    VgScopedMenuBar(const VgScopedMenuBar&) = delete;
    VgScopedMenuBar& operator=(const VgScopedMenuBar&) = delete;
};
struct VgScopedMenu {
    bool open;
    explicit VgScopedMenu(std::string_view label, bool enabled = true) : open{begin_menu(label, enabled)} {}
    ~VgScopedMenu() { if (open) end_menu(); }
    explicit operator bool() const noexcept { return open; }
    VgScopedMenu(const VgScopedMenu&) = delete;
    VgScopedMenu& operator=(const VgScopedMenu&) = delete;
};
struct VgScopedCombo {
    bool open;
    VgScopedCombo(std::string_view label, std::string_view preview, VgComboFlags f = VgComboFlags::None) : open{begin_combo(label, preview, f)} {}
    ~VgScopedCombo() { if (open) end_combo(); }
    explicit operator bool() const noexcept { return open; }
    VgScopedCombo(const VgScopedCombo&) = delete;
    VgScopedCombo& operator=(const VgScopedCombo&) = delete;
};
struct VgScopedTable {
    bool open;
    VgScopedTable(std::string_view id, i32 columns, VgTableFlags f = VgTableFlags::None, VgVec2 size = {})
        : open{begin_table(id, columns, f, size)} {}
    ~VgScopedTable() { if (open) end_table(); }
    explicit operator bool() const noexcept { return open; }
    VgScopedTable(const VgScopedTable&) = delete;
    VgScopedTable& operator=(const VgScopedTable&) = delete;
};
struct VgScopedTabItem {
    bool open;
    explicit VgScopedTabItem(std::string_view label, bool* p_open = nullptr, VgTabItemFlags f = VgTabItemFlags::None)
        : open{begin_tab_item(label, p_open, f)} {}
    ~VgScopedTabItem() { if (open) end_tab_item(); }
    explicit operator bool() const noexcept { return open; }
    VgScopedTabItem(const VgScopedTabItem&) = delete;
    VgScopedTabItem& operator=(const VgScopedTabItem&) = delete;
};
struct VgScopedTooltip {
    bool open;
    VgScopedTooltip() : open{begin_tooltip()} {}
    ~VgScopedTooltip() { if (open) end_tooltip(); }
    explicit operator bool() const noexcept { return open; }
    VgScopedTooltip(const VgScopedTooltip&) = delete;
    VgScopedTooltip& operator=(const VgScopedTooltip&) = delete;
};
struct VgScopedItemWidth {
    explicit VgScopedItemWidth(f32 w) { push_item_width(w); }
    ~VgScopedItemWidth() { pop_item_width(); }
    VgScopedItemWidth(const VgScopedItemWidth&) = delete;
    VgScopedItemWidth& operator=(const VgScopedItemWidth&) = delete;
};
struct VgScopedIndent {
    f32 w;
    explicit VgScopedIndent(f32 width = 0.0f) : w{width} { indent(w); }
    ~VgScopedIndent() { unindent(w); }
    VgScopedIndent(const VgScopedIndent&) = delete;
    VgScopedIndent& operator=(const VgScopedIndent&) = delete;
};
struct VgScopedFont {
    explicit VgScopedFont(usize font_index) { push_font(font_index); }
    ~VgScopedFont() { pop_font(); }
    VgScopedFont(const VgScopedFont&) = delete;
    VgScopedFont& operator=(const VgScopedFont&) = delete;
};

// ===========================================================================
// Type-safe formatted text (std::format) — no printf format-string pitfalls
// ===========================================================================
template <typename... Args>
void text_fmt(std::format_string<Args...> fmt, Args&&... args) {
    const std::string s = std::format(fmt, std::forward<Args>(args)...);
    text_unformatted(s);
}
template <typename... Args>
void text_colored_fmt(VgColor col, std::format_string<Args...> fmt, Args&&... args) {
    const std::string s = std::format(fmt, std::forward<Args>(args)...);
    push_style_color(VgStyleColor::Text, col);
    text_unformatted(s);
    pop_style_color();
}
template <typename... Args>
void bullet_fmt(std::format_string<Args...> fmt, Args&&... args) {
    const std::string s = std::format(fmt, std::forward<Args>(args)...);
    bullet_text("%s", s.c_str());
}

// ===========================================================================
// Lambda-scoped containers: the end call can never be forgotten
// ===========================================================================
template <std::invocable F>
bool window(std::string_view name, F&& body, bool* p_open = nullptr, VgWindowFlags flags = VgWindowFlags::None) {
    VgScopedWindow w{name, p_open, flags};
    if (w) std::invoke(std::forward<F>(body));
    return static_cast<bool>(w);
}
template <std::invocable F>
bool child(const char* id, VgVec2 size, F&& body, bool border = false) {
    VgScopedChild c{id, size, border};
    if (c) std::invoke(std::forward<F>(body));
    return static_cast<bool>(c);
}
template <std::invocable F>
bool tree(std::string_view label, F&& body, VgTreeNodeFlags flags = VgTreeNodeFlags::None) {
    VgScopedTreeNode t{label, flags};
    if (t) std::invoke(std::forward<F>(body));
    return static_cast<bool>(t);
}
template <std::invocable F>
bool section(std::string_view label, F&& body, VgTreeNodeFlags flags = VgTreeNodeFlags::None) {
    const bool open = collapsing_header(label, flags);
    if (open) std::invoke(std::forward<F>(body));
    return open;
}
template <std::invocable F>
bool menu(std::string_view label, F&& body, bool enabled = true) {
    VgScopedMenu m{label, enabled};
    if (m) std::invoke(std::forward<F>(body));
    return static_cast<bool>(m);
}
template <std::invocable F>
bool popup(std::string_view id, F&& body) {
    VgScopedPopup p{id};
    if (p) std::invoke(std::forward<F>(body));
    return static_cast<bool>(p);
}
template <std::invocable F>
bool tab(std::string_view label, F&& body, bool* p_open = nullptr) {
    VgScopedTabItem t{label, p_open};
    if (t) std::invoke(std::forward<F>(body));
    return static_cast<bool>(t);
}
template <std::invocable F>
void group(F&& body) { VgScopedGroup g; std::invoke(std::forward<F>(body)); }
template <std::invocable F>
void disabled(bool is_disabled, F&& body) { VgScopedDisabled d{is_disabled}; std::invoke(std::forward<F>(body)); }
template <std::invocable F>
void indented(F&& body, f32 width = 0.0f) { VgScopedIndent i{width}; std::invoke(std::forward<F>(body)); }
template <typename Id, std::invocable F>
void with_id(Id&& id, F&& body) { VgScopedID s{std::forward<Id>(id)}; std::invoke(std::forward<F>(body)); }

// ===========================================================================
// Widget one-liners
// ===========================================================================
/// Same as button(); reads naturally in `if (vg::on_button("Save")) save();`.
inline bool on_button(std::string_view label, VgVec2 size = {}) { return button(label, size); }
/// Button that runs `action` when clicked.
template <std::invocable F>
bool button(std::string_view label, F&& action, VgVec2 size = {}) {
    const bool clicked = button(label, size);
    if (clicked) std::invoke(std::forward<F>(action));
    return clicked;
}
/// Checkbox / toggle by reference.
inline bool checkbox(std::string_view label, bool& v) { return checkbox(label, &v); }
/// Tooltip text for the last item (shown after a short hover delay).
inline void tooltip(std::string_view s) {
    if (is_item_hovered(VgHoveredFlags::DelayShort)) {
        if (begin_tooltip()) { text_unformatted(s); end_tooltip(); }
    }
}
/// "(?)" marker that shows help text when hovered.
inline void help_marker(std::string_view s) {
    same_line();
    text_disabled("(?)");
    if (is_item_hovered()) { if (begin_tooltip()) { push_text_wrap_pos(get_font_size() * 30.0f); text_unformatted(s); pop_text_wrap_pos(); end_tooltip(); } }
}

namespace detail {
template <typename T> constexpr VgDataType data_type_of() {
    if constexpr (std::is_same_v<T, f32>) return VgDataType::Float;
    else if constexpr (std::is_same_v<T, f64>) return VgDataType::Double;
    else if constexpr (std::is_signed_v<T> && sizeof(T) == 1) return VgDataType::S8;
    else if constexpr (std::is_unsigned_v<T> && sizeof(T) == 1) return VgDataType::U8;
    else if constexpr (std::is_signed_v<T> && sizeof(T) == 2) return VgDataType::S16;
    else if constexpr (std::is_unsigned_v<T> && sizeof(T) == 2) return VgDataType::U16;
    else if constexpr (std::is_signed_v<T> && sizeof(T) == 4) return VgDataType::S32;
    else if constexpr (std::is_unsigned_v<T> && sizeof(T) == 4) return VgDataType::U32;
    else if constexpr (std::is_signed_v<T> && sizeof(T) == 8) return VgDataType::S64;
    else return VgDataType::U64;
}
template <typename T>
concept vg_number = std::is_arithmetic_v<T> && !std::is_same_v<T, bool>;
} // namespace detail

/// Slider for any arithmetic type: vg::slider("Level", level, 1, 99);
template <detail::vg_number T>
bool slider(std::string_view label, T& v, T v_min, T v_max) {
    if constexpr (std::is_same_v<T, f32>) return slider_float(label, &v, v_min, v_max);
    else if constexpr (std::is_same_v<T, i32>) return slider_int(label, &v, v_min, v_max);
    else return slider_scalar(label, detail::data_type_of<T>(), &v, &v_min, &v_max);
}
/// Drag for any arithmetic type: vg::drag("Speed", speed, 0.1f);
template <detail::vg_number T>
bool drag(std::string_view label, T& v, f32 speed = 1.0f, T v_min = T{}, T v_max = T{}) {
    if constexpr (std::is_same_v<T, f32>) return drag_float(label, &v, speed, v_min, v_max);
    else if constexpr (std::is_same_v<T, i32>) return drag_int(label, &v, speed, v_min, v_max);
    else return drag_scalar(label, detail::data_type_of<T>(), &v, speed, v_min < v_max ? &v_min : nullptr, v_min < v_max ? &v_max : nullptr);
}
/// Text or numeric input: vg::input("Name", name); vg::input("Count", n);
inline bool input(std::string_view label, std::string& s, VgInputTextFlags flags = VgInputTextFlags::None) { return input_text(label, s, flags); }
template <detail::vg_number T>
bool input(std::string_view label, T& v) {
    if constexpr (std::is_same_v<T, f32>) return input_float(label, &v);
    else if constexpr (std::is_same_v<T, f64>) return input_double(label, &v);
    else if constexpr (std::is_same_v<T, i32>) return input_int(label, &v);
    else return input_scalar(label, detail::data_type_of<T>(), &v);
}
/// Combo over any range of strings: vg::combo("Mode", idx, std::array{"A","B","C"});
template <std::ranges::random_access_range R>
    requires std::convertible_to<std::ranges::range_reference_t<R>, std::string_view>
bool combo(std::string_view label, i32& current, R&& items) {
    const auto n = static_cast<i32>(std::ranges::size(items));
    const std::string_view preview = (current >= 0 && current < n) ? std::string_view(items[static_cast<usize>(current)]) : std::string_view{};
    bool changed = false;
    if (begin_combo(label, preview)) {
        for (i32 i = 0; i < n; ++i) {
            push_id(i);
            if (selectable(std::string_view(items[static_cast<usize>(i)]), i == current)) { current = i; changed = true; }
            pop_id();
        }
        end_combo();
    }
    return changed;
}
/// Color editor for a VgColor: vg::color("Tint", tint);
inline bool color(std::string_view label, VgColor& c, VgColorEditFlags flags = VgColorEditFlags::None) {
    f32 v[4] = {static_cast<f32>(c.r()) / 255.0f, static_cast<f32>(c.g()) / 255.0f, static_cast<f32>(c.b()) / 255.0f, static_cast<f32>(c.a()) / 255.0f};
    if (!color_edit4(label, v, flags)) return false;
    c = VgColor::from_float(v[0], v[1], v[2], v[3]);
    return true;
}
/// Tab bar with the end call handled: vg::tab_bar("tabs", [&]{ vg::tab("A", [&]{...}); });
template <std::invocable F>
bool tab_bar(std::string_view id, F&& body, VgTabBarFlags flags = VgTabBarFlags::None) {
    VgScopedTabBar b{id, flags};
    if (b) std::invoke(std::forward<F>(body));
    return static_cast<bool>(b);
}
/// Items submitted in `body` get an item flag: vg::item_flag(VgItemFlags::NoNav, true, [&]{ ... });
template <std::invocable F>
void item_flag(VgItemFlags flag, bool enabled, F&& body) {
    push_item_flag(flag, enabled);
    std::invoke(std::forward<F>(body));
    pop_item_flag();
}
/// A whole multi-select list in one call (Ctrl/Shift-click, Ctrl+A, box-select, Escape):
///   vg::select_list(selection, names);   // VgSelectionStorage selection;
/// Returns true when the selection changed.
template <std::ranges::random_access_range R>
    requires std::convertible_to<std::ranges::range_reference_t<R>, std::string_view>
bool select_list(VgSelectionStorage& sel, R&& items,
                 VgMultiSelectFlags flags = VgMultiSelectFlags::BoxSelect1d | VgMultiSelectFlags::ClearOnEscape) {
    const auto n = static_cast<i32>(std::ranges::size(items));
    const i32 before = sel.size();
    bool changed = false;
    VgMultiSelectIO* io = begin_multi_select(flags, sel.size(), n);
    changed |= io && !io->requests.empty();
    sel.apply_requests(io, n);
    for (i32 i = 0; i < n; ++i) {
        push_id(i);
        set_next_item_selection_user_data(i);
        (void)selectable(std::string_view(items[static_cast<usize>(i)]), sel.contains(i));
        pop_id();
    }
    io = end_multi_select();
    changed |= io && !io->requests.empty();
    sel.apply_requests(io, n);
    return changed || sel.size() != before;
}
/// Labeled value row: vg::kv("FPS", fps);
template <typename T>
void kv(std::string_view key, const T& value) {
    text_disabled("%.*s", static_cast<int>(key.size()), key.data());
    same_line(get_font_size() * 9.0f);
    text_fmt("{}", value);
}

// ===========================================================================
// Headless / offscreen helper: run one frame of UI code with scripted input.
// ===========================================================================
template <std::invocable F>
const VgDrawData& frame(F&& ui, std::span<const VgEvent> events = {}) {
    if (!events.empty()) feed_events(events);
    new_frame();
    std::invoke(std::forward<F>(ui));
    render();
    return *get_draw_data();
}

// ===========================================================================
// Subsystem one-liners — controller, actions, audio, video
// ===========================================================================

// Controller
inline bool pad(VgGamepadButton button) { return gamepad_down(button); }
inline bool on_pad(VgGamepadButton button) { return gamepad_pressed(button); }
inline f32  pad_axis(VgGamepadAxis axis) { return gamepad_axis(axis); }
inline VgVec2 pad_stick(bool right = false) { return gamepad_stick(right); }
inline f32  pad_trigger(bool right = false) { return gamepad_trigger(right); }
inline bool pad_rumble(f32 low, f32 high, f32 seconds = 0.2f) {
    return gamepad_rumble(low, high, seconds);
}

// KeyInput actions
inline bool fire(std::string_view action) { return keyinput_pressed(action); }
inline bool fire_down(std::string_view action) { return keyinput_down(action); }
inline f32  move_axis(std::string_view negative, std::string_view positive,
                      VgGamepadAxis stick = VgGamepadAxis::LeftX) {
    return keyinput_axis(negative, positive, stick);
}

// Audio
inline bool load_wav(const char* path, VgAudioClip& clip) {
    return audio_load_wav_file(path, &clip);
}
inline bool play_audio(const VgAudioClip& clip, f32 gain = 1.0f, f32 pan = 0.0f,
                       bool loop = false) {
    return audio_play(clip, gain, pan, loop) != 0;
}

// Video
inline bool open_video(const char* path, VgVideoPlayer& player) {
    return player.open_avi_file(path);
}
inline const VgVideoFrame& video_frame(const VgVideoPlayer& player) { return player.frame(); }

} // namespace vg
