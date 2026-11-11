// =============================================================================
// VanGUI 2.0 — Console / REPL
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

enum class VgConsoleLevel : u8 { Debug, Info, Warning, Error, Command };

using VgConsoleFn = std::function<void(std::string_view args)>;

/// Register a console command; `help` is shown by the `help` command.
VG_API void console_add_command(std::string_view name, std::string_view help, VgConsoleFn fn);
/// printf-style log line (prefer console_log_text for untrusted strings).
VG_API void console_log(VgConsoleLevel level, const char* fmt, ...);
VG_API void console_log_text(VgConsoleLevel level, std::string_view text);
VG_API void console_clear();
VG_API void console_set_max_lines(i32 max_lines);
/// Draw the console window. Pass a bool* to get a close button.
VG_API void console_show(bool* p_open = nullptr);
VG_API VG_NODISCARD bool console_is_open() noexcept;
/// Run a command line exactly as if typed (returns false for unknown commands).
VG_API VG_NODISCARD bool console_execute(std::string_view line);
VG_API VG_NODISCARD i32  console_command_count() noexcept;

} // namespace vg
