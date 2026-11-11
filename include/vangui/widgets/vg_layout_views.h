// =============================================================================
// VanGUI 2.0 — box layout, model views, validated forms, property rows, misc
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// The 1.x vangui_layout, vangui_views, vangui_forms, vangui_property_grid,
// vangui_reorder, vangui_wizard, and the vangui_widgets_ext / vangui_panels /
// vangui_datetime entry points that had no 2.0 equivalent, with the same
// behaviour and defaults. Scope state is per context.
//
//     vg::begin_hbox("row");
//         vg::button("Open"); vg::next_cell(); vg::button("Save");
//         vg::stretch();                          // pushes what follows to the right
//         vg::button("Close");
//     vg::end_box();
// =============================================================================
#pragma once

#include "vangui/vangui.h"
#include "vangui/widgets/vg_forms.h"

#include <cstdarg>
#include <initializer_list>
#include <string>
#include <vector>

namespace vg {

// ---- Box layout (1.x vangui_layout) ----------------------------------------
/// spacing < 0 uses the style's item spacing. Boxes nest up to 32 deep.
VG_API void begin_hbox(std::string_view id, f32 spacing = -1.0f);
VG_API void begin_vbox(std::string_view id, f32 spacing = -1.0f);
VG_API void begin_grid(std::string_view id, i32 columns, f32 spacing = -1.0f);
VG_API void end_box();
/// Next grid cell (wraps every `columns` cells); in an hbox, stays on the line.
VG_API void next_cell();
/// Flexible spacer along the box axis: takes `weight` of the remaining space.
VG_API void stretch(f32 weight = 1.0f);

struct VgBoxScope {
    VgBoxScope() = default;
    ~VgBoxScope() { end_box(); }
    VgBoxScope(const VgBoxScope&) = delete;
    VgBoxScope& operator=(const VgBoxScope&) = delete;
};

// ---- Model views (1.x vangui_views) ----------------------------------------
/// List model: plain function pointers, no base class.
struct VgListModel {
    i32  (*row_count)(void* user) = nullptr;
    void (*draw_row)(void* user, i32 row, bool selected) = nullptr;
    void* user_data = nullptr;
};
/// Tree model: nodes are opaque handles, -1 is the virtual root.
struct VgTreeModel {
    i32  (*child_count)(void* user, i32 node) = nullptr;
    i32  (*child_at)(void* user, i32 node, i32 index) = nullptr;
    void (*draw_node)(void* user, i32 node, bool selected) = nullptr;
    bool (*is_leaf)(void* user, i32 node) = nullptr;
    void* user_data = nullptr;
};
/// Virtualised list: only visible rows are drawn, so a million rows cost the
/// same as twenty. `*selected` is the selected row (-1 none). Returns true when
/// the selection changed. Always pair with end_list_view().
VG_API bool begin_list_view(std::string_view id, const VgListModel& model, i32* selected, VgVec2 size = {0, 0});
VG_API void end_list_view();
/// Tree over the model (depth-limited against cyclic models). Always pair with
/// end_tree_view().
VG_API bool begin_tree_view(std::string_view id, const VgTreeModel& model, i32* selected, VgVec2 size = {0, 0});
VG_API void end_tree_view();

// ---- Forms with validation (1.x vangui_forms) ------------------------------
/// label_width <= 0 picks 35% of the available width.
VG_API void begin_form(std::string_view id, f32 label_width = 0.0f);
/// Draws the label; the next item fills the rest of the row.
VG_API void form_row(std::string_view label);
VG_API void end_form();
/// Message under the current field, indented to the field column.
VG_API void field_error(std::string_view message);
VG_API void field_hint(std::string_view message);
/// Tints the following fields as invalid (red frame and border).
VG_API void push_invalid();
VG_API void pop_invalid();
struct VgInvalidScope {
    bool on;
    explicit VgInvalidScope(bool invalid) : on(invalid) { if (on) push_invalid(); }
    ~VgInvalidScope() { if (on) pop_invalid(); }
    VgInvalidScope(const VgInvalidScope&) = delete;
    VgInvalidScope& operator=(const VgInvalidScope&) = delete;
};
VG_NODISCARD inline bool valid_not_empty(std::string_view s) noexcept { return !s.empty(); }
VG_NODISCARD inline bool valid_in_range(f32 v, f32 lo, f32 hi) noexcept { return v >= lo && v <= hi; }
VG_NODISCARD inline bool valid_in_range(i32 v, i32 lo, i32 hi) noexcept { return v >= lo && v <= hi; }

// ---- Property rows (1.x vangui_property_grid) ------------------------------
/// Two-column label/editor grid. Emit rows only when it returns true, and call
/// end_property_grid() only then.
VG_API bool begin_property_grid(std::string_view id, f32 label_width = 0.0f);
VG_API void end_property_grid();
/// Collapsible group header spanning both columns; emit rows when it returns true.
VG_API bool begin_property_category(std::string_view label, bool default_open = true);
VG_API void end_property_category();
/// mn == mx: unbounded drag; otherwise a slider.
VG_API bool property_float(std::string_view label, f32* v, f32 mn = 0.0f, f32 mx = 0.0f, std::string_view fmt = "%.3f");
VG_API bool property_int(std::string_view label, i32* v, i32 mn = 0, i32 mx = 0);
VG_API bool property_bool(std::string_view label, bool* v);
VG_API bool property_color(std::string_view label, f32 col[4]);
VG_API bool property_text(std::string_view label, std::string& value);
VG_API bool property_combo(std::string_view label, i32* current, const char* const items[], i32 count);
VG_API void property_label(std::string_view label, const char* value_fmt, ...) VG_FMTARGS(2);

// ---- Drag-to-reorder for your own item loop (1.x vangui_reorder) -----------
/// Call right after submitting item `index`. Returns true when a drop happens,
/// with the source and target indices.
VG_API bool reorder_item(const char* payload_type, i32 index, i32* out_from, i32* out_to);
/// As reorder_item, but reports the move while dragging, so the list makes room.
/// Give rows stable ids (not their index) and apply each move at once.
VG_API bool reorder_item_live(const char* payload_type, i32 index, i32* out_from, i32* out_to);
/// Applies a move to a contiguous array.
template <class T>
void reorder_apply(T* arr, i32 count, i32 from, i32 to) {
    if (!arr || from < 0 || to < 0 || from >= count || to >= count || from == to) return;
    T tmp = std::move(arr[from]);
    if (from < to) for (i32 i = from; i < to; ++i) arr[i] = std::move(arr[i + 1]);
    else           for (i32 i = from; i > to; --i) arr[i] = std::move(arr[i - 1]);
    arr[to] = std::move(tmp);
}

// ---- Wizard dialog (1.x vgu::Wizard) ---------------------------------------
enum class VgWizardResult : u8 { None = 0, Cancelled = 1, Finished = 2 };

/// Modal multi-step dialog that owns its step state (the 2.0 wizard_begin /
/// wizard_end pair in vg_forms.h is the inline, caller-owned variant).
class VG_API VgWizardDialog {
public:
    VgWizardDialog(std::string id, std::initializer_list<const char*> titles);
    void open();
    VG_NODISCARD bool is_open() const noexcept { return open_; }
    VG_NODISCARD i32 current_step() const noexcept { return step_; }
    VG_NODISCARD i32 step_count() const noexcept { return static_cast<i32>(titles_.size()); }
    /// Call every frame. True while the modal is visible: draw the current
    /// step, then call end().
    bool begin();
    /// Enables or disables Next / Finish for the current step.
    void set_step_valid(bool valid) noexcept { valid_ = valid; }
    /// Draws Cancel / Back / Next / Finish; returns the outcome on the frame it happens.
    VgWizardResult end();
private:
    std::string id_;
    std::vector<std::string> titles_;
    i32  step_ = 0;
    bool open_ = false, valid_ = true, open_next_frame_ = false, visible_ = false;
};

// ---- Widgets from 1.x widgets_ext / panels / datetime ----------------------
/// "Home / Folder / File": returns the index clicked, else -1.
VG_API i32 breadcrumb(const char* const items[], i32 count);
/// [-] value [+]; the result saturates at the limits. Returns true on change.
VG_API bool stepper(std::string_view label, i32* v, i32 step = 1, i32 v_min = -2147483647, i32 v_max = 2147483647);
/// Search field with hint text and a clear button. Returns true when the text changed.
VG_API bool search_box(std::string_view id, std::string& text, std::string_view hint = "Search", f32 width = 0.0f);
/// Collapsible section with an indented body. Draw the body when it returns
/// true, and ALWAYS call accordion_end() afterwards, whatever it returned.
VG_API bool accordion_section(std::string_view label, bool* open);
VG_API void accordion_end();
/// Inline month grid (1.x CalendarWidget). Returns true when the date changes.
VG_API bool calendar_widget(std::string_view id, VgDate* date);
/// Button showing the date that opens the calendar in a popup (1.x DatePicker).
VG_API bool date_combo(std::string_view label, VgDate* date);
/// Hour / minute (/ second) steppers that wrap around (1.x TimePicker).
VG_API bool time_stepper(std::string_view label, VgTime* time, bool with_seconds = true);
VG_API VG_NODISCARD i32 days_in_month(i32 year, i32 month) noexcept;          // month 1-12
VG_API VG_NODISCARD i32 day_of_week(i32 year, i32 month, i32 day) noexcept;   // 0 = Sunday .. 6 = Saturday

} // namespace vg
