// =============================================================================
// VanGUI 2.0 — Signals, undo/redo, deferred tasks, string helpers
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

using VgSignalId      = u64;
using VgSignalHandler = std::function<void(std::string_view payload)>;

/// Connect to a named signal. Emitting copies the handler list first, so a
/// handler may disconnect itself or connect others safely.
VG_API VgSignalId signal_connect(std::string_view name, VgSignalHandler handler);
VG_API void signal_disconnect(std::string_view name, VgSignalId id);
VG_API void signal_disconnect_all(std::string_view name = {});
VG_API void signal_emit(std::string_view name, std::string_view payload = {});
VG_API VG_NODISCARD i32 signal_handler_count(std::string_view name) noexcept;

/// Push a reversible command. Undo/redo callbacks must not push new commands.
VG_API void undo_push(std::string_view name, std::function<void()> undo,
                      std::function<void()> redo);
VG_API bool undo_step();
VG_API bool redo_step();
VG_API VG_NODISCARD bool undo_available() noexcept;
VG_API VG_NODISCARD bool redo_available() noexcept;
VG_API void undo_clear();
VG_API VG_NODISCARD i32 undo_depth() noexcept;
VG_API VG_NODISCARD i32 redo_depth() noexcept;
/// Name of the command that undo_step() would revert ("" when empty).
VG_API VG_NODISCARD std::string undo_next_name();

/// Queue work for the main thread. Worker threads have no current context, so
/// they post through a queue handle taken on the UI thread:
///
///     auto queue = vg::thread_queue();             // UI thread
///     std::thread([queue] { vg::thread_post(queue, [] { ... }); }).detach();
///
/// The handle is reference-counted and locked, so posting stays safe even
/// after the context is destroyed (the task is then simply never run).
using VgTaskFn = std::function<void()>;
struct VgTaskState;
using VgTaskQueue = std::shared_ptr<VgTaskState>;
VG_API VG_NODISCARD VgTaskQueue thread_queue();
VG_API void thread_post(const VgTaskQueue& queue, VgTaskFn task);
/// Posts to the current context's queue (UI thread, or a thread that has
/// made the context current).
VG_API void thread_post(VgTaskFn task);
/// Pending tasks are capped; beyond this, thread_post() drops the task.
inline constexpr usize k_thread_max_pending = 65536;
/// Run queued tasks on the calling thread. max_tasks < 0 means all.
VG_API VG_NODISCARD i32 thread_drain(i32 max_tasks = -1);
VG_API VG_NODISCARD i32 thread_pending() noexcept;

VG_API VG_NODISCARD std::string string_trim(std::string_view s);

/// Human-readable sizes and times (1.x misc/vangui_format.h).
/// format_bytes(1536) == "1.5 kB"; binary uses KiB/MiB. Non-finite input gives "?".
VG_API VG_NODISCARD std::string format_bytes(f64 bytes, bool binary = false, i32 decimals = 1);
/// format_duration(3725) == "1h 2m" (at most `parts` units); under a second in ms.
VG_API VG_NODISCARD std::string format_duration(f64 seconds, i32 parts = 2);
/// "just now", "5 min ago", "yesterday", "in 3 days"; positive = past.
VG_API VG_NODISCARD std::string format_relative_time(f64 seconds_ago);
/// Splits on `sep`; empty segments are kept ("a,,b" -> 3 parts).
VG_API VG_NODISCARD std::vector<std::string> string_split(std::string_view s, char sep);
VG_API VG_NODISCARD std::string string_join(const std::vector<std::string>& parts,
                                            std::string_view sep);
VG_API VG_NODISCARD bool string_starts_with(std::string_view s, std::string_view prefix) noexcept;
VG_API VG_NODISCARD bool string_ends_with(std::string_view s, std::string_view suffix) noexcept;
VG_API VG_NODISCARD std::string string_to_lower(std::string_view s);
VG_API VG_NODISCARD std::string string_to_upper(std::string_view s);
/// Strict parses: trailing garbage returns the fallback.
VG_API VG_NODISCARD i32 string_to_int(std::string_view s, i32 fallback = 0) noexcept;
VG_API VG_NODISCARD f32 string_to_float(std::string_view s, f32 fallback = 0.0f) noexcept;

} // namespace vg
