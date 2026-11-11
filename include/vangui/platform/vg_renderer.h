// =============================================================================
// VanGUI 2.0 — Renderer Backend Concept
// Copyright (c) 2026 TeamVanilla. All rights reserved.
// =============================================================================
#pragma once

#include "vangui/core/vg_types.h"
#include "vangui/draw/vg_draw.h"
#include <concepts>

namespace vg {

// ---------------------------------------------------------------------------
// VgRendererConcept — compile-time polymorphic renderer interface.
// No virtual dispatch in the hot path. Each backend is a concrete type
// that satisfies this concept.
// ---------------------------------------------------------------------------
template <typename T>
concept VgRendererConcept = requires(T renderer, const VgDrawData& draw_data,
                                     u32 w, u32 h,
                                     const u8* pixels, VgTextureID tex_id) {
    { renderer.init() }                          -> std::same_as<bool>;
    { renderer.shutdown() }                      -> std::same_as<void>;
    { renderer.new_frame() }                     -> std::same_as<void>;
    { renderer.render_draw_data(draw_data) }     -> std::same_as<void>;
    { renderer.create_texture(w, h, pixels) }    -> std::same_as<VgTextureID>;
    { renderer.destroy_texture(tex_id) }         -> std::same_as<void>;
};

} // namespace vg
