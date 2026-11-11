// =============================================================================
// VanGUI 2.0 — Null platform + renderer backends
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// Port of 1.x backends/vangui_impl_null. A "blind" VanGUI: no window, no input,
// no output. Useful for servers, unit tests, measuring layout cost, or running
// UI logic on a thread with no graphics. The renderer still validates every
// draw command (index ranges, texture ids) and counts what it would draw, so
// it doubles as a cheap sanity checker for draw data.
//
//   vg::VgPlatformNull platform;  vg::VgRendererNull renderer;
//   platform.init(); renderer.init();
//   ... vg::set_display_size(platform.get_display_size()); vg::new_frame(); ...
//   vg::render(); renderer.render_draw_data(*vg::get_draw_data());
//
// Header-only. Satisfies VgPlatformConcept and VgRendererConcept.
// =============================================================================
#pragma once

#include "vangui/vangui.h"
#include "vangui/platform/vg_platform.h"
#include "vangui/platform/vg_renderer.h"

#include <span>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace vg {

class VgPlatformNull {
public:
    VgVec2 display_size{1920.0f, 1080.0f};   // 1.x default
    f64    time_step = 1.0 / 60.0;           // simulated time per new_frame()

    bool init() { time_ = 0.0; return true; }
    void shutdown() { events_.clear(); }
    void new_frame() { events_.clear(); time_ += time_step; }
    std::span<const VgEvent> poll_events() { return events_; }
    VgVec2 get_display_size() { return display_size; }
    VgVec2 get_framebuffer_scale() { return {1.0f, 1.0f}; }
    f64 get_time_seconds() { return time_; }
    void set_cursor(VgMouseCursor cursor) { cursor_ = cursor; }
    void set_clipboard_text(std::string_view text) { clipboard_.assign(text.substr(0, 1u << 24)); }
    std::string_view get_clipboard_text() { return clipboard_; }

    /// Scripted input: queued events are returned by the next poll_events().
    void push_event(const VgEvent& e) { if (events_.size() < 4096) events_.push_back(e); }
    VG_NODISCARD VgMouseCursor cursor() const noexcept { return cursor_; }

private:
    std::vector<VgEvent> events_;
    std::string          clipboard_;
    VgMouseCursor        cursor_ = VgMouseCursor::Arrow;
    f64                  time_ = 0.0;
};

class VgRendererNull {
public:
    bool init() { return true; }
    void shutdown() { textures_.clear(); }
    void new_frame() { triangles_ = commands_ = invalid_ = 0; }

    void render_draw_data(const VgDrawData& dd) {
        for (const VgDrawList* list : dd.draw_lists) {
            if (!list) { ++invalid_; continue; }
            const usize nv = list->vertices().size(), ni = list->indices().size();
            for (const VgDrawCmd& cmd : list->commands()) {
                if (cmd.callback) {
                    if (VgDrawList::is_blur_command(cmd)) (void)run_blur_handler(*list, cmd);
                    else cmd.callback(cmd, cmd.user_data);
                    continue;
                }
                ++commands_;
                if (static_cast<usize>(cmd.idx_offset) + cmd.elem_count > ni) { ++invalid_; continue; }
                const auto idx = list->indices();
                for (usize i = cmd.idx_offset; i < static_cast<usize>(cmd.idx_offset) + cmd.elem_count; ++i)
                    if (static_cast<usize>(idx[i]) + cmd.vtx_offset >= nv) { ++invalid_; break; }
                if (cmd.texture_id != VgTextureID::None && !textures_.contains(static_cast<u64>(cmd.texture_id))) ++invalid_;
                triangles_ += cmd.elem_count / 3;
            }
        }
    }

    VgTextureID create_texture(u32 w, u32 h, const u8* pixels) {
        if (!pixels || w == 0 || h == 0 || w > 16384 || h > 16384) return VgTextureID::None;
        const u64 id = next_++;
        textures_.insert(id);
        return static_cast<VgTextureID>(id);
    }
    void destroy_texture(VgTextureID id) { textures_.erase(static_cast<u64>(id)); }

    VG_NODISCARD u64 triangles() const noexcept { return triangles_; }
    VG_NODISCARD u64 commands() const noexcept { return commands_; }
    /// Draw commands that referenced bad indices / vertices / textures.
    VG_NODISCARD u64 invalid_commands() const noexcept { return invalid_; }
    VG_NODISCARD usize texture_count() const noexcept { return textures_.size(); }

private:
    std::unordered_set<u64> textures_;
    u64 next_ = 1, triangles_ = 0, commands_ = 0, invalid_ = 0;
};

static_assert(VgPlatformConcept<VgPlatformNull>, "VgPlatformNull must satisfy VgPlatformConcept");
static_assert(VgRendererConcept<VgRendererNull>, "VgRendererNull must satisfy VgRendererConcept");

} // namespace vg
