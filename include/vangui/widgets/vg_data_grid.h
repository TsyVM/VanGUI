// =============================================================================
// VanGUI 2.0 — Data grid (sortable, resizable, editable cells on top of the table system)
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

enum class VgDataGridFlags : u32 {
    None      = 0,
    Resizable = 1 << 0,
    Striped   = 1 << 1,
    Sortable  = 1 << 2,
    Borders   = 1 << 3,
    HideHeader = 1 << 4,
};

constexpr VgDataGridFlags operator|(VgDataGridFlags a, VgDataGridFlags b) noexcept {
    return static_cast<VgDataGridFlags>(static_cast<u32>(a) | static_cast<u32>(b));
}
constexpr bool has_flag(VgDataGridFlags f, VgDataGridFlags t) noexcept {
    return (static_cast<u32>(f) & static_cast<u32>(t)) != 0;
}

struct VgDataGridColumn {
    std::string label;
    f32         width = 0.0f;      // 0 = stretch to available width
    bool        sortable = true;
};

struct VgDataGridSort {
    i32  column = -1;
    bool ascending = true;
    bool changed = false;          // true on the frame the user changed it
};

VG_API bool data_grid_begin(std::string_view id, const VgDataGridColumn* columns,
                            i32 column_count, VgVec2 size = {0, 0},
                            VgDataGridFlags flags = VgDataGridFlags::Resizable | VgDataGridFlags::Sortable);
VG_API bool data_grid_begin_row(f32 row_height = 0.0f);
VG_API void data_grid_cell_text(std::string_view text, VgColor color = k_color_auto);
VG_API bool data_grid_cell_input(std::string& text);
VG_API bool data_grid_cell_checkbox(bool* value);
VG_API bool data_grid_cell_selectable(std::string_view text, bool selected);
VG_API void data_grid_end_row();
VG_API void data_grid_end();
VG_API VG_NODISCARD VgDataGridSort data_grid_sort(std::string_view id);

} // namespace vg
