// =============================================================================
// VanGUI 2.0 — Declarative UI (vui)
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

using VgVuiAction = std::function<void()>;

/// Binds an action id used by `button "Label" -> id` and friends.
VG_API void vui_register(std::string_view id, VgVuiAction action);
/// Binds a value id to application state. The pointer must outlive the tree;
/// pass nullptr to remove the binding. Without a binding the value is stored
/// in the vui state and is still readable through vui_get_*().
VG_API void vui_bind_bool(std::string_view id, bool* value);
VG_API void vui_bind_float(std::string_view id, f32* value);
VG_API void vui_bind_int(std::string_view id, i32* value);
VG_API void vui_bind_string(std::string_view id, std::string* value);
/// Named source used by `include "name"`; evaluated recursively with a depth
/// and cycle check. Sources are kept until vui_clear().
VG_API void vui_define(std::string_view name, std::string_view source);
/// Opens the modal whose `-> id` is given.
VG_API void vui_open(std::string_view id);
/// Closes the modal with that id, or every popup when `id` is empty.
VG_API void vui_close(std::string_view id = {});
/// Reads the current value, whether bound or vui-owned.
VG_API VG_NODISCARD bool vui_get_bool(std::string_view id, bool fallback = false);
VG_API VG_NODISCARD f32 vui_get_float(std::string_view id, f32 fallback = 0.0f);
VG_API VG_NODISCARD i32 vui_get_int(std::string_view id, i32 fallback = 0);
VG_API VG_NODISCARD std::string vui_get_string(std::string_view id, std::string fallback = {});
VG_API void vui_clear();
/// Loads the small vui language; false leaves the previous tree untouched.
VG_API bool vui_load(std::string_view source);
VG_API VG_NODISCARD std::string vui_error();
/// Draws the loaded window(s); call once per frame.
VG_API void vui_draw(std::string_view id = {});

// ---------------------------------------------------------------------------
// .vui documents (1.x LoadVui / RenderVui / WatchVui)
//
// A brace-structured file describing windows and widgets:
//
//   Window "Settings" {
//     Heading "Display"
//     Row { Button#save "Save"  Button "Cancel" }
//     Checkbox "V-Sync" bind=vsync
//     Slider "Volume" bind=volume min=0 max=100
//   }
//
// Node types: Window, Child (height=), Row, Column, Group, Heading, Text,
// Separator, Spacing, Button, Checkbox (bind=), Slider (bind= min= max=).
// An unknown type acts as a plain container.
//
//     vg::VgVuiDoc doc;
//     vg::VgVuiContext ui;
//     ui.bind("vsync", &vsync);
//     ui.bind("volume", &volume);
//     vg::load_vui("settings.vui", doc);
//     ...each frame:
//     vg::render_vui(doc, ui);
//     if (ui.clicked("save")) save();
// ---------------------------------------------------------------------------
class VG_API VgVuiDoc {
public:
    VgVuiDoc();
    ~VgVuiDoc();
    VgVuiDoc(VgVuiDoc&&) noexcept;
    VgVuiDoc& operator=(VgVuiDoc&&) noexcept;
    VgVuiDoc(const VgVuiDoc&) = delete;
    VgVuiDoc& operator=(const VgVuiDoc&) = delete;

    VG_NODISCARD bool loaded() const noexcept;
    /// "line N: message" of the last failed load, or empty.
    VG_NODISCARD std::string_view error() const noexcept;

    struct Impl;
private:
    friend VG_API bool load_vui_from_memory(std::string_view, VgVuiDoc&, std::string*);
    friend VG_API bool load_vui(const char*, VgVuiDoc&, std::string*);
    friend VG_API void render_vui(VgVuiDoc&, class VgVuiContext&);
    friend VG_API void watch_vui(const char*, VgVuiDoc&);
    friend VG_API bool poll_vui_changes();
    std::shared_ptr<Impl> impl_;      // shared so a watched document can be reloaded safely
};

/// The application values a document's bind= attributes refer to, and the
/// buttons clicked in the last render_vui(). The bound pointers must stay
/// valid for as long as the context is rendered.
class VG_API VgVuiContext {
public:
    static constexpr usize k_max_bindings = 4096;

    void bind(std::string_view name, bool* value);
    void bind(std::string_view name, f32* value);
    void bind(std::string_view name, i32* value);
    void clear_bindings() noexcept;
    /// True when the button with this #id was clicked in the last render_vui().
    VG_NODISCARD bool clicked(std::string_view id) const noexcept;

    VG_NODISCARD bool* find_bool(std::string_view name) const noexcept { return static_cast<bool*>(find(name, Kind::Bool)); }
    VG_NODISCARD f32*  find_float(std::string_view name) const noexcept { return static_cast<f32*>(find(name, Kind::Float)); }
    VG_NODISCARD i32*  find_int(std::string_view name) const noexcept { return static_cast<i32*>(find(name, Kind::Int)); }

private:
    friend VG_API void render_vui(VgVuiDoc&, VgVuiContext&);
    enum class Kind : u8 { Bool, Float, Int };
    struct Binding { std::string name; Kind kind; void* ptr; };
    void add(std::string_view name, Kind kind, void* ptr);
    VG_NODISCARD void* find(std::string_view name, Kind kind) const noexcept;
    std::vector<Binding> bindings_;
    std::vector<std::string> clicked_;
};

/// Parses a document. On failure the document renders nothing and `error`
/// (when given) says why. Input over 1 MiB, 64 nesting levels or 65536 nodes
/// is refused.
VG_API bool load_vui_from_memory(std::string_view source, VgVuiDoc& out, std::string* error = nullptr);
VG_API bool load_vui(const char* path, VgVuiDoc& out, std::string* error = nullptr);
/// Draws the document. Top-level Window nodes open their own windows; other
/// top-level nodes need a current window.
VG_API void render_vui(VgVuiDoc& doc, VgVuiContext& bindings);
/// Hot reload: poll_vui_changes() once a frame reloads `doc` when the file's
/// modification time changes (a file that no longer parses keeps the old
/// tree). A null or empty path stops watching. One watch per context.
VG_API void watch_vui(const char* path, VgVuiDoc& doc);
VG_API bool poll_vui_changes();

} // namespace vg
