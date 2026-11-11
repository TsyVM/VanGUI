// =============================================================================
// VanGUI 2.0 — macOS (Cocoa) Platform Backend
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// Port of 1.x backends/vangui_impl_osx.mm. Satisfies VgPlatformConcept.
// This header is plain C++ (no Objective-C), so any C++ file can use it; the
// implementation lives in vg_platform_osx.mm (compile with -fobjc-arc, link
// Cocoa, Carbon and GameController). Pair with VgRendererMetal or OpenGL.
//
//   vg::VgPlatformOSX platform;
//   platform.view = (__bridge void*)my_nsview;     // the NSView VanGUI draws in
//   platform.init();
//   // each frame:
//   platform.new_frame();
//   vg::set_display_size(platform.get_display_size());
//   vg::set_framebuffer_scale(platform.get_framebuffer_scale());
//   vg::feed_events(platform.poll_events());
//   vg::new_frame(); ... vg::render();
//   platform.set_cursor(vg::get_mouse_cursor());
//   platform.update_text_input(vg::want_text_input(), ime_x, ime_y);
//
// Input: a local NSEvent monitor captures mouse/keyboard/scroll events for the
// view's window; text (including IME composition results) arrives through an
// NSTextInputClient responder; game controllers through GameController.
// =============================================================================
#pragma once

#include "vangui/vangui.h"
#include "vangui/platform/vg_platform.h"

#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace vg {

class VgPlatformOSX {
public:
    /// NSView* (bridged). Must be set before init().
    void* view = nullptr;

    VgPlatformOSX();
    ~VgPlatformOSX();
    VgPlatformOSX(const VgPlatformOSX&) = delete;
    VgPlatformOSX& operator=(const VgPlatformOSX&) = delete;

    bool init();
    void shutdown();
    void new_frame();
    std::span<const VgEvent> poll_events();
    VgVec2 get_display_size();
    VgVec2 get_framebuffer_scale();
    f64 get_time_seconds();
    void set_cursor(VgMouseCursor cursor);
    void set_clipboard_text(std::string_view text);
    std::string_view get_clipboard_text();

    /// Where the IME candidate window should appear (text cursor, view coordinates).
    void update_text_input(bool want_text, f32 ime_x = 0.0f, f32 ime_y = 0.0f);

    struct Impl;
private:
    std::unique_ptr<Impl> impl_;
};

static_assert(VgPlatformConcept<VgPlatformOSX>, "VgPlatformOSX must satisfy VgPlatformConcept");

} // namespace vg
