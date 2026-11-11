// =============================================================================
// VanGUI 2.0 — Hex editor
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

struct VgHexEditorOptions {
    i32  bytes_per_row = 16;
    bool show_ascii    = true;
    bool read_only     = false;
    bool show_address  = true;                         // the offset column
    usize base_address = 0;                            // added to the offsets shown (display only)
    usize highlight_min = static_cast<usize>(-1);      // bytes in [min, max) are tinted when max > min
    usize highlight_max = static_cast<usize>(-1);
};

struct VgHexEditorState {
    usize selection_start = 0;
    usize selection_end   = 0;
    usize cursor          = 0;
    bool  has_selection   = false;
};

/// Edit a byte buffer in place. Click selects, shift-click extends, arrows move,
/// hex digits edit a nibble, Backspace/Delete zero the byte. Returns true when
/// the buffer changed.
VG_API bool hex_editor(std::string_view id, u8* data, usize size,
                       VgVec2 view_size = {0, 0}, VgHexEditorState* state = nullptr,
                       VgHexEditorOptions options = {});

} // namespace vg
