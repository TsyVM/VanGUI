// =============================================================================
// VanGUI 2.0 — van.h, the fluent facade (1.x include/vangui/van.h)
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// One include, one short namespace, RAII lifetime for every scope, option
// structs with designated initializers and chaining on widget results:
//
//   #include "vangui/van.h"
//   using namespace van;
//
//   if (auto w = window("Settings", { .size = {420, 300} })) {
//       row([&] {
//           button("Save", { .primary = true }).on_click(save);
//           button("Cancel").on_click([&] { open = false; });
//       });
//       checkbox("V-Sync", cfg.vsync);
//       slider("Volume", cfg.volume, 0.0f, 100.0f).tooltip("Master volume");
//   }
//
// It is a header-only layer over the vg:: API and adds one piece of state: the
// row / column cursor, which is thread-local (1.x kept it in a global).
//
// Changes from 1.x:
//   * Text goes in and out as std::string / std::string_view, not char buffers.
//   * format_bytes() and friends return std::string.
//   * capture_window / capture_screen and image(path) live in the software
//     backend (backends/software/vg_image_tools.h), which the core does not
//     link: call vg::capture_screen() / vg::VgImageCache from there.
//   * The vg:: one-liners in vg_oneliners.h are the 2.0-native equivalent;
//     both can be used in the same program.
// =============================================================================
#pragma once

#include "vangui/vangui.h"

#include <ctime>
#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace van {

using Vec2  = vg::VgVec2;
using Vec4  = vg::VgVec4;
using Color = vg::VgColor;
using Id    = vg::VgID;

namespace detail {

struct LayFrame { bool row; bool first; };
struct LayStack { LayFrame frames[32]; int count = 0; };
inline LayStack& lay() noexcept {
    thread_local LayStack stack;
    return stack;
}
inline void lay_push(bool row) noexcept {
    LayStack& s = lay();
    if (s.count < 32) s.frames[s.count] = {row, true};
    ++s.count;                                             // deeper levels are counted so pops stay balanced
}
inline void lay_pop() noexcept {
    LayStack& s = lay();
    if (s.count > 0) --s.count;
}
/// Call before each item: inside row() it puts the item on the same line.
inline void lay_item() {
    LayStack& s = lay();
    if (s.count == 0 || s.count > 32) return;
    LayFrame& f = s.frames[s.count - 1];
    if (f.row && !f.first) vg::same_line();
    f.first = false;
}
inline Color to_color(Vec4 c) noexcept {
    const auto unit = [](float v) { return v >= 0.0f ? (v <= 1.0f ? v : 1.0f) : 0.0f; };   // NaN becomes 0
    return Color::from_float(unit(c.x), unit(c.y), unit(c.z), unit(c.w));
}

} // namespace detail

// ---------------------------------------------------------------------------
// Scope: what a begin_*() returns. Converts to bool (is it open?) and calls the
// matching end_*() when it goes out of scope, exactly when that end is due.
// ---------------------------------------------------------------------------
class Scope {
public:
    Scope() = default;
    Scope(bool open, void (*end)(), bool always_end) noexcept : end_(end), open_(open), always_(always_end), active_(true) {}
    Scope(Scope&& o) noexcept { steal(o); }
    Scope& operator=(Scope&& o) noexcept { if (this != &o) { close(); steal(o); } return *this; }
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;
    ~Scope() { close(); }

    explicit operator bool() const noexcept { return open_; }
    [[nodiscard]] bool open() const noexcept { return open_; }
    template <class F> Scope& then(F&& f) { if (open_) f(); return *this; }
    void close() noexcept {
        if (active_ && end_ && (open_ || always_)) end_();
        active_ = false;
    }

private:
    void steal(Scope& o) noexcept { end_ = o.end_; open_ = o.open_; always_ = o.always_; active_ = o.active_; o.active_ = false; }
    void (*end_)() = nullptr;
    bool open_ = false, always_ = false, active_ = false;
};

struct WindowOpts {
    Vec2  size{0, 0};
    Vec2  pos{0, 0};
    bool  has_pos = false;
    bool* p_open = nullptr;
    vg::VgWindowFlags flags = vg::VgWindowFlags::None;
    vg::VgCond cond = vg::VgCond::FirstUseEver;
};
[[nodiscard]] inline Scope window(std::string_view title, const WindowOpts& o = {}) {
    detail::lay_item();
    if (o.size.x != 0.0f || o.size.y != 0.0f) vg::set_next_window_size(o.size, o.cond);
    if (o.has_pos) vg::set_next_window_pos(o.pos, o.cond);
    const bool open = vg::begin(title, o.p_open, o.flags);
    return Scope(open, +[] { vg::end(); }, true);
}

struct ChildOpts { Vec2 size{0, 0}; bool border = true; vg::VgWindowFlags window_flags = vg::VgWindowFlags::None; };
[[nodiscard]] inline Scope child(const char* id, const ChildOpts& o = {}) {
    detail::lay_item();
    const bool open = vg::begin_child(id ? id : "##child", o.size, o.border, o.window_flags);
    return Scope(open, +[] { vg::end_child(); }, true);
}

[[nodiscard]] inline Scope group() { detail::lay_item(); vg::begin_group(); return Scope(true, +[] { vg::end_group(); }, true); }
[[nodiscard]] inline Scope disabled(bool on = true) { vg::begin_disabled(on); return Scope(true, +[] { vg::end_disabled(); }, true); }
[[nodiscard]] inline Scope popup(std::string_view id, vg::VgWindowFlags f = vg::VgWindowFlags::None)
{ const bool open = vg::begin_popup(id, f); return Scope(open, +[] { vg::end_popup(); }, false); }
[[nodiscard]] inline Scope modal(std::string_view title, bool* p_open = nullptr, vg::VgWindowFlags f = vg::VgWindowFlags::None)
{ const bool open = vg::begin_popup_modal(title, p_open, f); return Scope(open, +[] { vg::end_popup(); }, false); }
[[nodiscard]] inline Scope menu(std::string_view label, bool enabled = true)
{ const bool open = vg::begin_menu(label, enabled); return Scope(open, +[] { vg::end_menu(); }, false); }
[[nodiscard]] inline Scope menu_bar() { const bool o = vg::begin_menu_bar(); return Scope(o, +[] { vg::end_menu_bar(); }, false); }
[[nodiscard]] inline Scope main_menu_bar() { const bool o = vg::begin_main_menu_bar(); return Scope(o, +[] { vg::end_main_menu_bar(); }, false); }
[[nodiscard]] inline Scope tab_bar(std::string_view id, vg::VgTabBarFlags f = vg::VgTabBarFlags::None)
{ const bool o = vg::begin_tab_bar(id, f); return Scope(o, +[] { vg::end_tab_bar(); }, false); }
[[nodiscard]] inline Scope tab(std::string_view label, bool* p_open = nullptr, vg::VgTabItemFlags f = vg::VgTabItemFlags::None)
{ const bool o = vg::begin_tab_item(label, p_open, f); return Scope(o, +[] { vg::end_tab_item(); }, false); }
[[nodiscard]] inline Scope tooltip() { const bool o = vg::begin_tooltip(); return Scope(o, +[] { vg::end_tooltip(); }, false); }
[[nodiscard]] inline Scope combo(std::string_view label, std::string_view preview, vg::VgComboFlags f = vg::VgComboFlags::None)
{ const bool o = vg::begin_combo(label, preview, f); return Scope(o, +[] { vg::end_combo(); }, false); }
[[nodiscard]] inline Scope list_box(std::string_view label, Vec2 size = {0, 0})
{ const bool o = vg::begin_list_box(label, size); return Scope(o, +[] { vg::end_list_box(); }, false); }

struct TableOpts { vg::VgTableFlags flags = vg::VgTableFlags::Borders | vg::VgTableFlags::RowBg; Vec2 outer_size{0, 0}; };
[[nodiscard]] inline Scope table(std::string_view id, int columns, const TableOpts& o = {}) {
    detail::lay_item();
    const bool open = columns > 0 && vg::begin_table(id, columns, o.flags, o.outer_size);
    return Scope(open, +[] { vg::end_table(); }, false);
}
inline void table_setup(std::string_view label, vg::VgTableColumnFlags f = vg::VgTableColumnFlags::None) { vg::table_setup_column(label, f); }
inline void table_headers() { vg::table_headers_row(); }
inline void table_row(float min_height = 0.0f) { vg::table_next_row(min_height); }
inline bool table_col() { return vg::table_next_column(); }
inline bool table_col(int index) { return vg::table_set_column_index(index); }

[[nodiscard]] inline Scope tree(std::string_view label)
{ detail::lay_item(); const bool o = vg::tree_node(label); return Scope(o, +[] { vg::tree_pop(); }, false); }

[[nodiscard]] inline Scope style_color(vg::VgStyleColor idx, Color col) { vg::push_style_color(idx, col); return Scope(true, +[] { vg::pop_style_color(1); }, true); }
[[nodiscard]] inline Scope style_color(vg::VgStyleColor idx, Vec4 col) { return style_color(idx, detail::to_color(col)); }
[[nodiscard]] inline Scope style_var(vg::VgStyleVar idx, float v) { vg::push_style_var(idx, v); return Scope(true, +[] { vg::pop_style_var(1); }, true); }
[[nodiscard]] inline Scope style_var(vg::VgStyleVar idx, Vec2 v) { vg::push_style_var(idx, v); return Scope(true, +[] { vg::pop_style_var(1); }, true); }
[[nodiscard]] inline Scope id(std::string_view s) { vg::push_id(s); return Scope(true, +[] { vg::pop_id(); }, true); }
[[nodiscard]] inline Scope id(const char* s) { vg::push_id(std::string_view(s ? s : "")); return Scope(true, +[] { vg::pop_id(); }, true); }
[[nodiscard]] inline Scope id(int i) { vg::push_id(i); return Scope(true, +[] { vg::pop_id(); }, true); }
[[nodiscard]] inline Scope id(const void* p) { vg::push_id(p); return Scope(true, +[] { vg::pop_id(); }, true); }
[[nodiscard]] inline Scope item_width(float w) { vg::push_item_width(w); return Scope(true, +[] { vg::pop_item_width(); }, true); }
[[nodiscard]] inline Scope indent() { vg::indent(); return Scope(true, +[] { vg::unindent(); }, true); }

// ---------------------------------------------------------------------------
// Response: what a widget returns. Converts to bool (did it fire?) and chains.
// The hover / tooltip helpers describe the last item, so use them right away.
// ---------------------------------------------------------------------------
class Response {
public:
    explicit Response(bool fired) noexcept : fired_(fired) {}
    [[nodiscard]] bool clicked() const noexcept { return fired_; }
    [[nodiscard]] bool changed() const noexcept { return fired_; }
    [[nodiscard]] bool hovered() const { return vg::is_item_hovered(); }
    [[nodiscard]] bool active() const { return vg::is_item_active(); }
    explicit operator bool() const noexcept { return fired_; }
    template <class F> const Response& on_click(F&& f) const { if (fired_) f(); return *this; }
    template <class F> const Response& on_change(F&& f) const { if (fired_) f(); return *this; }
    template <class F> const Response& on_hover(F&& f) const { if (hovered()) f(); return *this; }
    const Response& tooltip(const char* tip) const {
        if (tip && *tip && vg::is_item_hovered()) vg::set_tooltip("%s", tip);
        return *this;
    }

private:
    bool fired_;
};

struct ButtonOpts { Vec2 size{0, 0}; bool primary = false; bool disabled = false; const char* tooltip = nullptr; };
inline Response button(std::string_view label, const ButtonOpts& o = {}) {
    detail::lay_item();
    if (o.disabled) vg::begin_disabled();
    if (o.primary) {
        const Color accent = vg::get_style().colors[vg::VgStyleColor::ButtonActive];
        vg::push_style_color(vg::VgStyleColor::Button, accent);
        vg::push_style_color(vg::VgStyleColor::ButtonHovered, accent);
        vg::push_style_color(vg::VgStyleColor::Text, Color(255, 255, 255, 255));
    }
    const bool c = vg::button(label, o.size);
    if (o.primary) vg::pop_style_color(3);
    if (o.disabled) vg::end_disabled();
    const Response r(c);
    r.tooltip(o.tooltip);
    return r;
}
inline Response small_button(std::string_view label) { detail::lay_item(); return Response(vg::small_button(label)); }
inline Response checkbox(std::string_view label, bool& v) { detail::lay_item(); return Response(vg::checkbox(label, &v)); }
inline Response radio(std::string_view label, int& v, int btn)
{ detail::lay_item(); const bool c = vg::radio_button(label, v == btn); if (c) v = btn; return Response(c); }
inline Response selectable(std::string_view label)
{ detail::lay_item(); return Response(vg::selectable(label, false)); }
/// Selected state by value (a literal or an expression); a bool variable picks the overload below, which toggles it.
inline Response selectable(std::string_view label, bool&& selected, Vec2 size = {0, 0})
{ detail::lay_item(); return Response(vg::selectable(label, static_cast<bool>(selected), vg::VgSelectableFlags::None, size)); }
inline Response selectable(std::string_view label, bool& selected)
{ detail::lay_item(); return Response(vg::selectable(label, &selected)); }

struct MenuItemOpts { const char* shortcut = nullptr; bool enabled = true; bool selected = false; };
inline Response menu_item(std::string_view label, const MenuItemOpts& o = {})
{ return Response(vg::menu_item(label, o.shortcut ? std::string_view(o.shortcut) : std::string_view(), o.selected, o.enabled)); }
inline Response menu_item(std::string_view label, bool& checked, const char* shortcut = nullptr)
{ return Response(vg::menu_item(label, shortcut ? std::string_view(shortcut) : std::string_view(), &checked)); }

inline Response slider(std::string_view label, float& v, float mn, float mx, std::string_view fmt = "%.3f")
{ detail::lay_item(); return Response(vg::slider_float(label, &v, mn, mx, fmt)); }
inline Response slider(std::string_view label, int& v, int mn, int mx)
{ detail::lay_item(); return Response(vg::slider_int(label, &v, mn, mx)); }
inline Response drag(std::string_view label, float& v, float speed = 1.0f, float mn = 0.0f, float mx = 0.0f)
{ detail::lay_item(); return Response(vg::drag_float(label, &v, speed, mn, mx)); }
inline Response drag(std::string_view label, int& v, float speed = 1.0f, int mn = 0, int mx = 0)
{ detail::lay_item(); return Response(vg::drag_int(label, &v, speed, mn, mx)); }
inline Response input(std::string_view label, float& v) { detail::lay_item(); return Response(vg::input_float(label, &v)); }
inline Response input(std::string_view label, int& v) { detail::lay_item(); return Response(vg::input_int(label, &v)); }
inline Response input_text(std::string_view label, std::string& s, vg::VgInputTextFlags f = vg::VgInputTextFlags::None)
{ detail::lay_item(); return Response(vg::input_text(label, s, f)); }
inline Response color_edit(std::string_view label, Vec4& c, vg::VgColorEditFlags f = vg::VgColorEditFlags::None) {
    detail::lay_item();
    float v[4] = {c.x, c.y, c.z, c.w};
    const bool changed = vg::color_edit4(label, v, f);
    if (changed) c = Vec4{v[0], v[1], v[2], v[3]};
    return Response(changed);
}
inline Response color_edit(std::string_view label, Color& c, vg::VgColorEditFlags f = vg::VgColorEditFlags::None) {
    detail::lay_item();
    float v[4] = {c.r() / 255.0f, c.g() / 255.0f, c.b() / 255.0f, c.a() / 255.0f};
    const bool changed = vg::color_edit4(label, v, f);
    if (changed) c = Color::from_float(v[0], v[1], v[2], v[3]);
    return Response(changed);
}
inline Response combo(std::string_view label, int& current, const char* const items[], int count)
{ detail::lay_item(); return Response(items && count > 0 && vg::combo(label, &current, items, count)); }
/// Items separated by '\0', ended by an empty item: "One\0Two\0Three\0".
inline Response combo(std::string_view label, int& current, const char* zero_separated) {
    detail::lay_item();
    std::vector<std::string_view> items;
    for (const char* p = zero_separated; p && *p && items.size() < 4096;) {
        const std::string_view item(p);
        items.push_back(item);
        p += item.size() + 1;
    }
    return Response(vg::combo(label, &current, std::span<const std::string_view>(items)));
}

// ---- Text -----------------------------------------------------------------
inline void text(std::string_view s) { detail::lay_item(); vg::text_unformatted(s); }
inline void text_colored(Color col, std::string_view s)
{ detail::lay_item(); vg::push_style_color(vg::VgStyleColor::Text, col); vg::text_unformatted(s); vg::pop_style_color(); }
inline void text_colored(Vec4 col, std::string_view s) { text_colored(detail::to_color(col), s); }
inline void text_disabled(std::string_view s)
{ detail::lay_item(); vg::push_style_color(vg::VgStyleColor::Text, vg::get_style().colors[vg::VgStyleColor::TextDisabled]); vg::text_unformatted(s); vg::pop_style_color(); }
inline void heading(const char* s) { detail::lay_item(); vg::separator_text(s ? s : ""); }
inline void bullet(std::string_view s) { detail::lay_item(); vg::bullet(); vg::same_line(); vg::text_unformatted(s); }

// ---- Layout ---------------------------------------------------------------
inline void separator() { vg::separator(); }
inline void spacing() { vg::spacing(); }
inline void same_line(float off = 0.0f, float gap = -1.0f) { vg::same_line(off, gap); }
inline void new_line() { vg::new_line(); }
inline void dummy(Vec2 size) { detail::lay_item(); vg::dummy(size); }

namespace detail {
/// Pops the layout frame and ends the group even when the body throws.
struct LayGroup {
    explicit LayGroup(bool row) { lay_item(); vg::begin_group(); lay_push(row); }
    ~LayGroup() { lay_pop(); vg::end_group(); }
    LayGroup(const LayGroup&) = delete;
    LayGroup& operator=(const LayGroup&) = delete;
};
} // namespace detail
/// Everything submitted by `f` goes on one line.
template <class F> void row(F&& f) { const detail::LayGroup g(true); f(); }
/// Everything submitted by `f` is stacked (use inside row() for columns).
template <class F> void column(F&& f) { const detail::LayGroup g(false); f(); }
/// f(i) for i in [0, count), `columns` to a line.
template <class F> void grid(int columns, int count, F&& f) {
    if (columns < 1) columns = 1;
    for (int i = 0; i < count; ++i) { if (i % columns != 0) vg::same_line(); f(i); }
}

// ---- vg::expected helpers ---------------------------------------------------
template <class T, class E, class F>
const vg::expected<T, E>& on_value(const vg::expected<T, E>& r, F&& f) { if (r) f(*r); return r; }
template <class T, class E, class F>
const vg::expected<T, E>& on_error(const vg::expected<T, E>& r, F&& f) { if (!r) f(r.error()); return r; }
template <class T, class E>
T value_or(const vg::expected<T, E>& r, T fallback) { return r ? *r : std::move(fallback); }

// ---- Toasts and message boxes ----------------------------------------------
inline void toast_info(const char* msg) { if (msg) (void)vg::notify_info("%s", msg); }
inline void toast_success(const char* msg) { if (msg) (void)vg::notify_success("%s", msg); }
inline void toast_warning(const char* msg) { if (msg) (void)vg::notify_warning("%s", msg); }
inline void toast_error(const char* msg) { if (msg) (void)vg::notify_error("%s", msg); }
template <class T, class E>
const vg::expected<T, E>& toast_on_error(const vg::expected<T, E>& r, const char* msg = "Operation failed")
{ if (!r) toast_error(msg); return r; }
inline void confirm(std::string_view title) { vg::open_message_box(title); }

// ---- Small widgets ----------------------------------------------------------
inline Response toggle(const char* label, bool& v) { detail::lay_item(); return Response(vg::toggle(label ? label : "", &v)); }
inline Response segmented(std::string_view id, int& current, const char* const labels[], int count)
{ detail::lay_item(); return Response(labels && count > 0 && vg::segmented_control(id, &current, labels, count)); }
/// A removable chip: fires (and clears *p_open) when its close mark is clicked.
inline Response chip(const char* label, bool* p_open = nullptr) {
    detail::lay_item();
    bool removed = false;
    vg::chip(label ? label : "", vg::k_color_auto, p_open ? &removed : nullptr);
    if (removed && p_open) *p_open = false;
    return Response(removed);
}
inline void badge(const char* label, Color col = vg::k_color_auto) { detail::lay_item(); vg::badge(label ? label : "", col); }
inline int breadcrumb(const char* const items[], int count) { detail::lay_item(); return (items && count > 0) ? vg::breadcrumb(items, count) : -1; }
inline Response stepper(std::string_view label, int& v, int step = 1) { detail::lay_item(); return Response(vg::stepper(label, &v, step)); }
inline Response rating(const char* id, int& stars, int max_stars = 5) { detail::lay_item(); return Response(vg::rating(id ? id : "##rating", &stars, max_stars)); }
inline Response search(std::string_view id, std::string& query, std::string_view hint = "Search", float width = 0.0f)
{ detail::lay_item(); return Response(vg::search_box(id, query, hint, width)); }

inline void counter(std::string_view id, float value, const char* fmt = "%.0f") { detail::lay_item(); vg::animated_value(id, value, fmt); }
inline Response ripple_button(std::string_view label, Vec2 size = {0, 0}) { detail::lay_item(); return Response(vg::ripple_button(label, size)); }
inline Response elevated_button(std::string_view label, Vec2 size = {0, 0}) { detail::lay_item(); return Response(vg::elevated_button(label, size)); }

inline void sparkline(std::string_view id, const float* v, int n, Vec2 size, Color c = vg::k_color_auto) { detail::lay_item(); if (v && n > 0) vg::sparkline(id, v, n, size, c); }
inline void bars(std::string_view id, const float* v, int n, Vec2 size, Color c = vg::k_color_auto) { detail::lay_item(); if (v && n > 0) vg::bar_chart(id, v, n, size, c); }
inline void gauge(std::string_view id, float frac, float radius, const char* label = nullptr) { detail::lay_item(); vg::gauge(id, frac, radius, label); }

// ---- Loading indicators -----------------------------------------------------
inline void spinner(std::string_view id, float radius = 0.0f, float thickness = 0.0f, Color col = vg::k_color_auto, float speed = 1.0f)
{ detail::lay_item(); vg::spinner(id, radius, thickness, col, speed); }
inline void spinner_dots(std::string_view id, float radius = 0.0f, int count = 8, Color col = vg::k_color_auto) { detail::lay_item(); vg::spinner_dots(id, radius, count, col); }
inline void spinner_bars(std::string_view id, Vec2 size = {0, 0}, Color col = vg::k_color_auto) { detail::lay_item(); vg::spinner_bars(id, size, col); }
inline void indeterminate_bar(std::string_view id, Vec2 size = {0, 0}, Color col = vg::k_color_auto) { detail::lay_item(); vg::indeterminate_bar(id, size, col); }
inline void progress_ring(std::string_view id, float fraction, float radius = 0.0f, float thickness = 0.0f, Color col = vg::k_color_auto)
{ detail::lay_item(); vg::progress_ring(id, fraction, radius, thickness, col); }
inline void skeleton(Vec2 size, float rounding = 4.0f) { detail::lay_item(); vg::skeleton(size, rounding); }
inline void skeleton_text(int lines, float line_height = 0.0f) { detail::lay_item(); vg::skeleton_text(lines, line_height); }
inline void spinner_comet(std::string_view id, float radius = 0.0f, float thickness = 0.0f, Color col = vg::k_color_auto, float speed = 1.0f)
{ detail::lay_item(); vg::spinner_comet(id, radius, thickness, col, speed); }
inline void spinner_pulse(std::string_view id, float radius = 0.0f, Color col = vg::k_color_auto) { detail::lay_item(); vg::spinner_pulse(id, radius, col); }
inline void typing_dots(std::string_view id, Vec2 size = {0, 0}, Color col = vg::k_color_auto) { detail::lay_item(); vg::typing_dots(id, size, col); }
inline void spinner_orbit(std::string_view id, float radius = 0.0f, Color col = vg::k_color_auto, Color col2 = vg::k_color_auto)
{ detail::lay_item(); vg::spinner_orbit(id, radius, col, col2); }
inline void spinner_dual_ring(std::string_view id, float radius = 0.0f, float thickness = 0.0f, Color col = vg::k_color_auto, Color col2 = vg::k_color_auto)
{ detail::lay_item(); vg::spinner_dual_ring(id, radius, thickness, col, col2); }
inline void progress_bar(std::string_view id, float fraction, Vec2 size = {0, 0}, const char* overlay = nullptr)
{ detail::lay_item(); vg::progress_bar_smooth(id, fraction, size, overlay); }
inline void progress_buffered(std::string_view id, float value, float buffer, Vec2 size = {0, 0}, Color col = vg::k_color_auto)
{ detail::lay_item(); vg::progress_bar_buffered(id, value, buffer, size, col); }
inline void progress_segments(std::string_view id, float value, int segments, Vec2 size = {0, 0}, Color col = vg::k_color_auto)
{ detail::lay_item(); vg::progress_segments(id, value, segments, size, col); }
inline void countdown_ring(std::string_view id, float remaining, float total, float radius = 0.0f, float thickness = 0.0f, Color col = vg::k_color_auto)
{ detail::lay_item(); vg::countdown_ring(id, remaining, total, radius, thickness, col); }
using BusyState = vg::VgBusyState;
inline void spinner_status(std::string_view id, BusyState state, float radius = 0.0f, Color col = vg::k_color_auto)
{ detail::lay_item(); vg::spinner_status(id, state, radius, col); }
inline bool busy_button(std::string_view label, BusyState state, Vec2 size = {0, 0}) { detail::lay_item(); return vg::busy_button(label, state, size); }
[[nodiscard]] inline Scope loading_overlay(std::string_view id, bool busy)
{ const bool vis = vg::begin_loading_overlay(id, busy); return Scope(vis, +[] { vg::end_loading_overlay(); }, true); }

// ---- Icons ------------------------------------------------------------------
using IconID     = vg::VgIcon;
using IconStyle  = vg::VgIconStyle;
using IconMorph  = vg::VgIconMorph;
using IconMotion = vg::VgIconMotion;
using IconParams = vg::VgIconParams;
inline void icon(IconID icon_id, float size = 0.0f, Color col = vg::k_color_auto) { detail::lay_item(); vg::icon(icon_id, size, col); }
inline bool icon_button(std::string_view id, IconID icon_id, float size = 0.0f, const char* tooltip = nullptr)
{ detail::lay_item(); return vg::icon_button(id, icon_id, size, tooltip); }
inline bool icon_label_button(IconID icon_id, const char* label, Vec2 size = {0, 0})
{ detail::lay_item(); return vg::icon_label_button(icon_id, label ? label : "", size); }
inline bool icon_toggle(std::string_view id, IconMorph morph, bool& state, float size = 0.0f)
{ detail::lay_item(); return vg::icon_toggle_button(id, morph, &state, size); }
inline void animated_icon(std::string_view id, IconID icon_id, IconMotion motion, float size = 0.0f, Color col = vg::k_color_auto, bool active = true)
{ detail::lay_item(); vg::animated_icon(id, icon_id, motion, size, col, active); }
inline IconID find_icon(const char* name) { return vg::find_icon(name ? name : ""); }

inline void gallery(bool* open = nullptr) { vg::show_enhance_gallery(open); }

// ---- Motion -----------------------------------------------------------------
using TransitionParams = vg::anim::TransitionParams;
[[nodiscard]] inline Scope appear(std::string_view id, const TransitionParams& p = {})
{ vg::anim::begin_appear(vg::get_id(id), p); return Scope(true, +[] { vg::anim::end_appear(); }, true); }
[[nodiscard]] inline Scope transition(std::string_view id, int key, const TransitionParams& p = {})
{ vg::anim::begin_transition(vg::get_id(id), key, p); return Scope(true, +[] { vg::anim::end_transition(); }, true); }
[[nodiscard]] inline Scope glide(std::string_view id, float duration = 0.22f)
{ vg::anim::begin_glide(vg::get_id(id), duration); return Scope(true, +[] { vg::anim::end_glide(); }, true); }
[[nodiscard]] inline Scope glide(int id, float duration = 0.22f) {
    vg::push_id(id);
    const Id hashed = vg::get_id(std::string_view("##glide"));
    vg::pop_id();
    vg::anim::begin_glide(hashed, duration);
    return Scope(true, +[] { vg::anim::end_glide(); }, true);
}
inline void reduce_motion(bool on = true) { vg::anim::get_motion_config().reduce_motion = on; }
inline void follow_system_motion(bool on = true) { vg::anim::get_motion_config().follow_system = on; }
inline bool system_prefers_reduced_motion() { return vg::anim::system_prefers_reduced_motion(); }
/// True while something animates or a completion waits: draw another frame.
inline bool wants_redraw() { return vg::enhance_wants_redraw(); }
inline bool wait_for_input() { return vg::anim::wait_for_events(wants_redraw()); }
inline float idle_timeout() { return vg::anim::idle_wait_timeout(wants_redraw()); }
inline void low_power(bool on) { vg::anim::get_perf_config().power = on ? vg::anim::PowerMode::Low : vg::anim::PowerMode::Normal; }
inline void low_power_auto() { vg::anim::get_perf_config().power = vg::anim::PowerMode::Auto; }
inline bool is_low_power() { return vg::anim::is_low_power(); }
using Quality = vg::anim::Quality;
inline Quality quality() { return vg::anim::get_quality(); }

inline void refresh_when_idle() { vg::set_next_window_refresh_when_idle(); }
inline void scroll_y_smooth(float y) { vg::set_scroll_y_smooth(y); }
inline void scroll_here_smooth(float ratio = 0.5f) { vg::set_scroll_here_y_smooth(ratio); }
inline void scroll_to_item_smooth() { vg::scroll_to_item_smooth(); }

// ---- Everyday extras --------------------------------------------------------
inline Response copy_button(std::string_view id, std::string_view what, float size = 0.0f) { detail::lay_item(); return Response(vg::copy_button(id, what, size)); }
inline void kbd(std::string_view keys) { detail::lay_item(); vg::keycap(keys); }
inline void avatar(std::string_view name, float size = 0.0f, vg::VgTextureID image = vg::VgTextureID::None, Color ring = Color(0, 0, 0, 0))
{ detail::lay_item(); vg::avatar_named(name, size, image, ring); }
inline Response empty_state(std::string_view title, std::string_view hint = {}, std::string_view action = {})
{ detail::lay_item(); return Response(vg::empty_state(title, hint, action)); }
/// 1.x took an icon first; 2.0's empty state has no icon slot, so it is drawn above the text.
inline Response empty_state(IconID icon_id, std::string_view title, std::string_view hint = {}, std::string_view action = {})
{ detail::lay_item(); vg::icon(icon_id, vg::get_font_size() * 2.0f); return Response(vg::empty_state(title, hint, action)); }
inline Response password_input(std::string_view label, std::string& secret, vg::VgInputTextFlags f = vg::VgInputTextFlags::None)
{ detail::lay_item(); return Response(vg::password_input(label, secret, f)); }
inline void text_ellipsis(std::string_view s, float width = 0.0f) { detail::lay_item(); vg::text_ellipsis(s, width); }
inline void key_value(std::string_view key, std::string_view value, float key_width = 0.0f) { detail::lay_item(); vg::key_value(key, value, key_width); }
inline void divider_text(std::string_view s) { detail::lay_item(); vg::divider_text(s); }
inline void badge_dot(int count = 0, Color col = vg::k_color_auto) { vg::badge_dot(count, col); }
inline void rolling_number(std::string_view id, double value, int decimals = 0, const char* prefix = nullptr, const char* suffix = nullptr)
{ detail::lay_item(); vg::rolling_number(id, value, decimals, prefix, suffix); }
[[nodiscard]] inline Scope cached(std::string_view id, bool dirty = false)
{ detail::lay_item(); const bool live = vg::begin_cached(id, dirty); return Scope(live, +[] { vg::end_cached(); }, false); }
template <class F> void virtual_list(int count, float row_height, F&& draw_row)
{ detail::lay_item(); vg::virtual_list(count, row_height, std::forward<F>(draw_row)); }
[[nodiscard]] inline Scope lazy(std::string_view id, float estimated_height = 0.0f)
{ detail::lay_item(); const bool live = vg::begin_lazy(id, estimated_height); return Scope(live, +[] { vg::end_lazy(); }, false); }
[[nodiscard]] inline Scope auto_height(std::string_view id, float duration = 0.18f)
{ detail::lay_item(); vg::begin_auto_height(id, duration); return Scope(true, +[] { vg::end_auto_height(); }, true); }
[[nodiscard]] inline Scope loading_swap(std::string_view id, bool ready, int skeleton_lines = 3)
{ detail::lay_item(); const bool show = vg::begin_loading_swap(id, ready, skeleton_lines); return Scope(show, +[] { vg::end_loading_swap(); }, false); }
inline int prebake_glyphs(std::string_view what) { return vg::prebake_glyphs(what); }
inline Response range_slider(std::string_view label, float& lo, float& hi, float mn, float mx, const char* fmt = "%.2f")
{ detail::lay_item(); return Response(vg::slider_range(label, &lo, &hi, mn, mx, fmt ? fmt : "%.2f")); }
inline Response range_slider(std::string_view label, int& lo, int& hi, int mn, int mx)
{ detail::lay_item(); return Response(vg::slider_range_int(label, &lo, &hi, mn, mx)); }
using Tags = vg::VgTags;
inline Response tag_input(std::string_view id, Tags& tags, std::string_view hint = "Add a tag")
{ detail::lay_item(); return Response(vg::tag_input(id, &tags, hint)); }
/// `delta` is the change shown under the value; leave it out for no delta line.
inline void stat_card(std::string_view label, std::string_view value, float delta, std::string_view suffix = "%", bool up_is_good = true, float width = 0.0f)
{ detail::lay_item(); vg::stat_card(label, value, delta, suffix, up_is_good, width); }
inline bool highlight_match(std::string_view what, std::string_view query) { detail::lay_item(); return vg::text_highlight(what, query); }

// ---- Touch ------------------------------------------------------------------
using SwipeAction = vg::VgSwipeAction;
using Swipe       = vg::VgSwipe;
using CanvasView  = vg::VgCanvasView;
inline bool pull_to_refresh(std::string_view id, bool& refreshing, float threshold = 0.0f) { return vg::pull_to_refresh(id, &refreshing, threshold); }
template <class F> Swipe swipe_row(std::string_view id, const SwipeAction& leading, const SwipeAction& trailing, F&& f) {
    detail::lay_item();
    struct Row {                                           // ends the row even when f throws
        Swipe result = Swipe::None;
        bool done = false;
        ~Row() { if (!done) (void)vg::end_swipe_row(); }
    } swipe;
    vg::begin_swipe_row(id, leading, trailing);
    f();
    swipe.result = vg::end_swipe_row();
    swipe.done = true;
    return swipe.result;
}
inline bool long_pressed(float seconds = 0.5f) { return vg::is_item_long_pressed(seconds); }
[[nodiscard]] inline Scope context_menu(const char* id = nullptr)
{ const bool o = vg::begin_popup_context_item_touch(id); return Scope(o, +[] { vg::end_popup(); }, false); }
[[nodiscard]] inline Scope canvas(std::string_view id, CanvasView& view, Vec2 size = {0, 0})
{ detail::lay_item(); const bool v = vg::begin_canvas(id, &view, size); return Scope(v, +[] { vg::end_canvas(); }, true); }

// ---- Gizmos -----------------------------------------------------------------
using GizmoOptions = vg::VgGizmoOptions;
using GizmoSpace   = vg::VgGizmoSpace;
using GizmoPart    = vg::VgGizmoPart;
using GizmoOp      = vg::VgGizmoOp;
using Transform2D  = vg::VgGizmoTransform2D;
namespace Gizmo {
inline constexpr GizmoOp Translate = GizmoOp::Translate;
inline constexpr GizmoOp Rotate    = GizmoOp::Rotate;
inline constexpr GizmoOp Scale     = GizmoOp::Scale;
inline constexpr GizmoOp Universal = GizmoOp::Universal;
inline constexpr GizmoOp Bounds    = GizmoOp::Bounds;
} // namespace Gizmo
inline bool gizmo(std::string_view id, const float* view, const float* proj, float* matrix, GizmoOp ops = GizmoOp::Translate, const GizmoOptions& o = {})
{ return vg::gizmo(id, view, proj, matrix, ops, o); }
inline bool gizmo_2d(std::string_view id, Transform2D& t, GizmoOp ops = GizmoOp::Translate, const CanvasView* view = nullptr, const GizmoOptions& o = {})
{ return vg::gizmo_2d(id, &t, ops, view, o); }
inline bool view_cube(std::string_view id, float* view, const float* proj, float pivot_distance, Vec2 pos, float size = 0.0f,
                      vg::VgViewCubeFlags flags = vg::VgViewCubeFlags::None)
{ return vg::view_cube(id, view, proj, pivot_distance, pos, size, flags); }
inline bool gizmo_toolbar(std::string_view id, GizmoOp& ops, GizmoSpace* space = nullptr, bool* snap = nullptr, bool vertical = false)
{ detail::lay_item(); return vg::gizmo_toolbar(id, &ops, space, snap, vertical); }
inline bool gizmo_over() { return vg::is_gizmo_over(); }
inline bool gizmo_using() { return vg::is_gizmo_using(); }

// ---- Formatting -------------------------------------------------------------
inline std::string format_bytes(double bytes, bool binary = false, int decimals = 1) { return vg::format_bytes(bytes, binary, decimals); }
inline std::string format_duration(double seconds, int parts = 2) { return vg::format_duration(seconds, parts); }
inline std::string relative_time(double seconds_ago) { return vg::format_relative_time(seconds_ago); }
inline std::string relative_time_since(std::time_t when) { return vg::format_relative_time_since(when); }

// ---- Forms ------------------------------------------------------------------
[[nodiscard]] inline Scope form(std::string_view id, float label_width = 0.0f)
{ detail::lay_item(); vg::begin_form(id, label_width); return Scope(true, +[] { vg::end_form(); }, true); }
inline void form_row(std::string_view label) { vg::form_row(label); }
inline void field_error(std::string_view msg) { vg::field_error(msg); }
inline void field_hint(std::string_view msg) { vg::field_hint(msg); }
[[nodiscard]] inline Scope invalid_if(bool invalid)
{ if (invalid) vg::push_invalid(); return Scope(invalid, +[] { vg::pop_invalid(); }, false); }
inline bool valid_not_empty(std::string_view s) { return vg::valid_not_empty(s); }
inline bool valid_in_range(float v, float lo, float hi) { return vg::valid_in_range(v, lo, hi); }
inline bool valid_in_range(int v, int lo, int hi) { return vg::valid_in_range(v, lo, hi); }

// ---- Panels -----------------------------------------------------------------
inline bool splitter(std::string_view id, bool vertical, float thickness, float& a, float& b, float min_a = 24.0f, float min_b = 24.0f) {
    detail::lay_item();
    vg::push_id(id);
    const bool moved = vg::splitter(vertical, thickness, &a, &b, min_a, min_b);
    vg::pop_id();
    return moved;
}
[[nodiscard]] inline Scope accordion(std::string_view label, bool& open)
{ detail::lay_item(); const bool show = vg::accordion_section(label, &open); return Scope(show, +[] { vg::accordion_end(); }, true); }
[[nodiscard]] inline Scope status_bar() { const bool o = vg::begin_status_bar(); return Scope(o, +[] { vg::end_status_bar(); }, true); }
[[nodiscard]] inline Scope toolbar(const char* id, float height = 0.0f)
{ const bool o = vg::begin_toolbar(id ? id : "##toolbar", height); return Scope(o, +[] { vg::end_toolbar(); }, true); }
inline void toolbar_separator() { vg::toolbar_separator(); }

// ---- Views ------------------------------------------------------------------
using ListModel = vg::VgListModel;
using TreeModel = vg::VgTreeModel;
inline bool list_view(std::string_view id, const ListModel& model, int& selected, Vec2 size = {0, 0})
{ detail::lay_item(); const bool changed = vg::begin_list_view(id, model, &selected, size); vg::end_list_view(); return changed; }
inline bool tree_view(std::string_view id, const TreeModel& model, int& selected, Vec2 size = {0, 0})
{ detail::lay_item(); const bool changed = vg::begin_tree_view(id, model, &selected, size); vg::end_tree_view(); return changed; }

// ---- Themes -----------------------------------------------------------------
using ThemeID = vg::VgThemeID;
inline void load_theme(ThemeID theme) { vg::load_theme(theme); }
inline bool load_theme(std::string_view name) { return vg::load_theme(name); }
inline const char* theme_name(ThemeID theme) { return vg::get_theme_name(theme); }
inline bool save_theme_to_file(const char* path) { return vg::save_theme_to_file(path); }
inline bool load_theme_from_file(const char* path) { return vg::load_theme_from_file(path); }
inline void show_theme_editor(bool* p_open = nullptr) { vg::theme_editor(p_open); }
inline void show_theme_editor_window(bool* p_open = nullptr) { vg::theme_editor(p_open); }

// ---- Node graph ---------------------------------------------------------------
using NodeGraphContext = vg::VgNodeGraphContext;
[[nodiscard]] inline NodeGraphContext* node_graph_context() { return vg::create_node_graph_context(); }
inline void destroy_node_graph_context(NodeGraphContext* graph) { vg::destroy_node_graph_context(graph); }
/// Open only when the canvas is visible; end_node_graph() runs when it closes.
[[nodiscard]] inline Scope node_graph(const char* id, NodeGraphContext* graph, Vec2 size = {0, 0})
{ detail::lay_item(); const bool open = vg::begin_node_graph(id, graph, size); return Scope(open, +[] { vg::end_node_graph(); }, false); }
inline void node_begin(int node_id, Vec2& pos) { vg::begin_node(node_id, &pos); }
inline void node_end() { vg::end_node(); }
inline void node_title(std::string_view title) { vg::node_title(title); }
inline bool node_pin(int pin_id, bool is_output, std::string_view label, Vec4 color = {1, 1, 1, 1})
{ return vg::node_pin(pin_id, is_output, label, detail::to_color(color)); }
inline void node_link(int from_node, int from_pin, int to_node, int to_pin, Vec4 color = {1, 1, 1, 1})
{ vg::node_link(from_node, from_pin, to_node, to_pin, detail::to_color(color)); }
inline bool is_link_created(int* fn, int* fp, int* tn, int* tp) { return vg::is_link_created(fn, fp, tn, tp); }
inline bool is_link_deleted(int* fn, int* fp, int* tn, int* tp) { return vg::is_link_deleted(fn, fp, tn, tp); }
inline bool is_node_selected(int node_id) { return vg::is_node_selected(node_id); }

// ---- Threads ------------------------------------------------------------------
inline void init_threads(unsigned int n = 0) { vg::thread_pool_init(n); }
inline void shutdown_threads() { vg::thread_pool_shutdown(); }
inline void post(std::function<void()> fn) { vg::thread_post(std::move(fn)); }
inline bool async(std::function<void()> work) { return vg::thread_async(std::move(work)); }
inline bool async(std::function<void()> work, std::function<void()> done) { return vg::thread_async(std::move(work), std::move(done)); }
template <class T>
bool async(std::function<T()> work, std::function<void(T)> done) { return vg::thread_async<T>(std::move(work), std::move(done)); }
template <class T>
[[nodiscard]] vg::VgFuture<T> async_future(std::function<T()> work) { return vg::thread_async_future<T>(std::move(work)); }

// ---- Objects ------------------------------------------------------------------
using Console   = vg::VgConsole;
using LogLevel  = vg::VgLogLevel;
using Repl      = vg::VgRepl;
using HexEditor = vg::VgHexEditor;
using Toolbar   = vg::VgToolbar;
using Reflector = vg::VgReflector;
using Settings  = vg::VgSettings;
using CommandStack = vg::VgCommandStack;
template <class T> using UndoStack = vg::VgUndoStack<T>;
template <class... A> using Signal = vg::VgSignal<A...>;
using Connection = vg::VgConnection;
template <class T> bool inspect(const char* title, T& obj) { return vg::inspect(title, obj); }

// ---- Property grid ------------------------------------------------------------
[[nodiscard]] inline Scope property_grid(std::string_view id, float label_width = 0.0f)
{ detail::lay_item(); const bool o = vg::begin_property_grid(id, label_width); return Scope(o, +[] { vg::end_property_grid(); }, false); }
[[nodiscard]] inline Scope property_category(std::string_view label, bool default_open = true)
{ const bool o = vg::begin_property_category(label, default_open); return Scope(o, +[] { vg::end_property_category(); }, false); }
inline Response property(std::string_view label, float& v, float mn = 0.0f, float mx = 0.0f, std::string_view fmt = "%.3f")
{ return Response(vg::property_float(label, &v, mn, mx, fmt)); }
inline Response property(std::string_view label, int& v, int mn = 0, int mx = 0) { return Response(vg::property_int(label, &v, mn, mx)); }
inline Response property(std::string_view label, bool& v) { return Response(vg::property_bool(label, &v)); }
inline Response property(std::string_view label, Vec4& v) {
    float c[4] = {v.x, v.y, v.z, v.w};
    const bool changed = vg::property_color(label, c);
    if (changed) v = Vec4{c[0], c[1], c[2], c[3]};
    return Response(changed);
}
inline Response property(std::string_view label, std::string& v) { return Response(vg::property_text(label, v)); }
inline Response property_combo(std::string_view label, int& current, const char* const items[], int count)
{ return Response(items && count > 0 && vg::property_combo(label, &current, items, count)); }

// ---- Curves and gradients -----------------------------------------------------
using CurvePoint   = vg::VgCurvePoint;
using GradientStop = vg::VgGradientStop;
inline Response curve_editor(std::string_view id, Vec2 size, CurvePoint* pts, int& count, int max_pts, float x0 = 0.0f, float x1 = 1.0f,
                             float y0 = 0.0f, float y1 = 1.0f, Color col = vg::k_color_auto)
{ detail::lay_item(); return Response(pts && vg::curve_editor(id, size, pts, &count, max_pts, x0, x1, y0, y1, col)); }
inline float curve_value(const CurvePoint* pts, int count, float x) { return vg::curve_value(pts, count, x); }
inline Response gradient_editor(std::string_view id, Vec2 size, GradientStop* stops, int& count, int max_stops)
{ detail::lay_item(); return Response(stops && vg::gradient_editor(id, size, stops, &count, max_stops)); }
inline void gradient_bar(std::string_view id, Vec2 size, const GradientStop* stops, int count)
{ detail::lay_item(); vg::gradient_bar(id, size, stops, count); }
inline Vec4 gradient_sample(const GradientStop* stops, int count, float t) { return vg::gradient_sample(stops, count, t); }

// ---- Date and time ------------------------------------------------------------
using Date = vg::VgDate;
using Time = vg::VgTime;
inline Response calendar(std::string_view id, Date& d) { detail::lay_item(); return Response(vg::calendar_widget(id, &d)); }
inline Response date_picker(std::string_view label, Date& d) { detail::lay_item(); return Response(vg::date_combo(label, &d)); }
inline Response time_picker(std::string_view label, Time& t, bool with_seconds = true)
{ detail::lay_item(); return Response(vg::time_stepper(label, &t, with_seconds)); }

// ---- Text documents -----------------------------------------------------------
inline void markdown(std::string_view source) { detail::lay_item(); vg::markdown(source); }
inline void markdown(std::string_view source, const vg::VgMarkdownLinkFn& on_link) { detail::lay_item(); vg::markdown(source, on_link); }
inline void rich_text(std::string_view tagged) { detail::lay_item(); vg::rich_text_tagged(tagged); }
inline Vec2 calc_rich_text_size(std::string_view tagged) { return vg::calc_rich_text_size(tagged); }

// ---- Plots and timelines ------------------------------------------------------
[[nodiscard]] inline Scope plot(std::string_view id, Vec2 size, float x0, float x1, float y0, float y1)
{ detail::lay_item(); const bool o = vg::begin_plot(id, size, x0, x1, y0, y1); return Scope(o, +[] { vg::end_plot(); }, false); }
inline void plot_values(std::string_view label, const float* v, int n, Color col = vg::k_color_auto) { if (v && n > 0) vg::plot_values(label, v, n, col); }
inline void plot_xy(std::string_view label, const float* xs, const float* ys, int n, Color col = vg::k_color_auto) { if (xs && ys && n > 0) vg::plot_xy(label, xs, ys, n, col); }
inline void plot_hline(float y, Color col = vg::k_color_auto) { vg::plot_hline(y, col); }
/// Open when the timeline is visible; submit tracks only then.
[[nodiscard]] inline Scope timeline(std::string_view id, Vec2 size, float t0, float t1, float& current)
{ detail::lay_item(); const bool o = vg::begin_timeline(id, size, t0, t1, &current); return Scope(o, +[] { vg::end_timeline(); }, true); }
inline Response timeline_track(std::string_view name, float* keys, int& count, int max_keys)
{ return Response(keys && vg::timeline_track(name, keys, &count, max_keys)); }

// ---- Data grid ----------------------------------------------------------------
using DataGridColumn = vg::VgDataGridColumn;
using DataGridModel  = vg::VgDataGridModel;
inline int data_grid(std::string_view id, std::span<const DataGridColumn> cols, const DataGridModel& model, Vec2 size = {0, 0}, int* selected = nullptr)
{ detail::lay_item(); return vg::data_grid(id, cols, model, size, selected); }

// ---- Banners ------------------------------------------------------------------
using BannerType = vg::VgBannerType;
inline bool banner(std::string_view id, BannerType type, const char* message, const char* action = nullptr, bool* p_open = nullptr)
{ detail::lay_item(); return vg::banner(id, type, message ? message : "", action, p_open); }
inline void snackbar(const char* message, const char* action = nullptr, float duration = 4.0f) { if (message) (void)vg::snackbar(message, action, duration); }
inline int render_snackbars() { return vg::render_snackbars(); }

// ---- Tools --------------------------------------------------------------------
inline void perf_hud(bool* p_open = nullptr) { vg::perf_hud(p_open); }
inline void perf_hud_contents() { vg::perf_hud_contents(); }
inline bool reorder_item(const char* payload_type, int index, int* out_from, int* out_to) { return vg::reorder_item(payload_type, index, out_from, out_to); }
template <class T> void reorder_apply(T* arr, int count, int from, int to) { vg::reorder_apply(arr, count, from, to); }

// ---- Translation --------------------------------------------------------------
using StringCatalog = vg::VgStringCatalog;
/// The current context's catalog for the current locale (vg::i18n_add fills it).
inline std::string tr(std::string_view key) { return vg::tr(key); }

} // namespace van
