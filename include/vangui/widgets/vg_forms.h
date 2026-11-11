// =============================================================================
// VanGUI 2.0 — Dialogs / forms / wizard / date-time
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

enum class VgDialogButtons : u8 { Ok, OkCancel, YesNo, YesNoCancel };
enum class VgDialogResult  : u8 { None, Ok, Cancel, Yes, No };

/// Modal message box. Call once per frame from inside a window; the return
/// value is None until the user answers. Escape counts as Cancel (or No).
VG_API VgDialogResult message_box(std::string_view id, std::string_view title,
                                  std::string_view message,
                                  VgDialogButtons buttons = VgDialogButtons::Ok);
VG_API VG_NODISCARD bool message_box_is_open(std::string_view id) noexcept;

// Two-column forms: label on the left, editor at a fixed offset.
VG_API void form_begin(std::string_view id, f32 label_width = 120.0f);
VG_API void form_end();
VG_API bool form_input_text(std::string_view label, std::string& value);
VG_API bool form_input_int(std::string_view label, i32* value, i32 step = 1);
VG_API bool form_input_float(std::string_view label, f32* value, f32 step = 0.1f);
VG_API bool form_checkbox(std::string_view label, bool* value);
VG_API bool form_combo(std::string_view label, i32* current,
                       const char* const* items, i32 count);

struct VgWizard {
    i32  step       = 0;
    i32  step_count = 1;
    bool finished   = false;
    bool cancelled  = false;
};

/// Draws the step header; caller draws the page between begin and end.
VG_API bool wizard_begin(std::string_view id, VgWizard& wizard);
/// Draws Back/Next/Finish/Cancel; returns true when the wizard closed.
VG_API bool wizard_end(VgWizard& wizard);

struct VgDate { i32 year = 2026; i32 month = 1; i32 day = 1; };
struct VgTime { i32 hour = 0; i32 minute = 0; i32 second = 0; };

/// Month calendar with < / > navigation (Monday first).
VG_API bool date_picker(std::string_view id, VgDate* date);
/// Hour / minute / second drag fields, wrapped into range.
VG_API bool time_picker(std::string_view id, VgTime* time);
VG_API bool datetime_picker(std::string_view id, VgDate* date, VgTime* time);

} // namespace vg
