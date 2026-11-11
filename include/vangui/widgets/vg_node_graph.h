// =============================================================================
// VanGUI 2.0 — Node graph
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

struct VgNodeInfo {
    i32                      id = 0;
    std::string              title;
    VgVec2                   pos{};
    std::vector<std::string> inputs;
    std::vector<std::string> outputs;
    bool                     selected = false;
};

struct VgNodeLinkInfo {
    i32 from_node = 0;
    i32 from_output = 0;
    i32 to_node = 0;
    i32 to_input = 0;
};

/// The caller owns the graph; the editor mutates node positions, links and the
/// pan/zoom. Node `pos` values are in graph space.
struct VgNodeGraphIO {
    std::vector<VgNodeInfo>     nodes;
    std::vector<VgNodeLinkInfo> links;
    VgVec2 pan{};
    f32    zoom = 1.0f;
    i32    selected_node = 0;
    i32    hovered_node  = 0;
    bool   changed = false;
};

enum class VgNodeGraphFlags : u32 {
    None           = 0,
    PanWithLeftDrag = 1 << 0,
    NoZoom         = 1 << 1,
    ReadOnly       = 1 << 2,
};

constexpr VgNodeGraphFlags operator|(VgNodeGraphFlags a, VgNodeGraphFlags b) noexcept {
    return static_cast<VgNodeGraphFlags>(static_cast<u32>(a) | static_cast<u32>(b));
}
constexpr bool has_flag(VgNodeGraphFlags f, VgNodeGraphFlags t) noexcept {
    return (static_cast<u32>(f) & static_cast<u32>(t)) != 0;
}

/// Draw and edit a node graph. Drag nodes, pan (middle drag / empty space),
/// zoom with the wheel, drag an output port onto an input to link, Delete to
/// remove the selected node. Returns io.changed (also stored in io.changed).
VG_API bool node_graph(std::string_view id, VgNodeGraphIO& io, VgVec2 size = {0, 0},
                       VgNodeGraphFlags flags = VgNodeGraphFlags::None);

// ---------------------------------------------------------------------------
// Immediate-mode node graph (1.x BeginNodeGraph / BeginNode / NodePin / NodeLink)
//
// The caller keeps nodes and links and submits them every frame; the graph
// context only holds the view (pan, zoom) and the interaction state.
//
//     static vg::VgNodeGraphContext* graph = vg::create_node_graph_context();
//     if (vg::begin_node_graph("##graph", graph)) {
//         for (auto& l : links) vg::node_link(l.from_node, l.from_pin, l.to_node, l.to_pin);
//         for (auto& n : nodes) {
//             vg::begin_node(n.id, &n.pos);
//             vg::node_title(n.name);
//             (void)vg::node_pin(0, false, "In");
//             (void)vg::node_pin(1, true, "Out");
//             vg::end_node();
//         }
//         vg::end_node_graph();
//     }
//     int fn, fp, tn, tp;
//     if (vg::is_link_created(&fn, &fp, &tn, &tp)) links.push_back({fn, fp, tn, tp});
//
// Pan: middle drag, or Alt + left drag. Zoom: wheel. Delete removes the link
// under the pointer (reported by is_link_deleted). Limits: 128 nodes, 16 pins
// per side of a node, 512 links; what is over a limit is ignored.
// ---------------------------------------------------------------------------
struct VgNodeGraphContext;

/// One per canvas. It belongs to the current VgContext and is freed with it
/// (or earlier by destroy_node_graph_context). Null when 256 already exist.
VG_API VG_NODISCARD VgNodeGraphContext* create_node_graph_context();
/// Null, an unknown pointer or a second call are ignored.
VG_API void destroy_node_graph_context(VgNodeGraphContext* graph);

/// True when the canvas is visible: submit links and nodes, then call
/// end_node_graph(). When it returns false, do not call end_node_graph().
/// size {0, 0} fills the remaining content region.
VG_API VG_NODISCARD bool begin_node_graph(const char* str_id, VgNodeGraphContext* graph, VgVec2 size = {0, 0});
VG_API void end_node_graph();

/// `inout_pos` is the node's position in graph space; it is updated while the
/// node is dragged by its title bar. Node ids must be unique within a graph.
VG_API void begin_node(i32 id, VgVec2* inout_pos);
VG_API void end_node();
/// Title bar text. Call once after begin_node, before the pins.
VG_API void node_title(std::string_view title);
/// A pin on the left (input) or right (output) edge. True on the frame a link
/// is completed on this pin; the pair is then available from is_link_created().
VG_API bool node_pin(i32 pin_id, bool is_output, std::string_view label, VgColor color = VgColor(255, 255, 255, 255));
/// A link from an output pin to an input pin, by node id and pin id. Call
/// between begin_node_graph and end_node_graph, outside begin_node / end_node.
VG_API void node_link(i32 from_node_id, i32 from_pin_id, i32 to_node_id, i32 to_pin_id,
                      VgColor color = VgColor(255, 255, 255, 255));

/// Results of the graph that ended last; valid until the next begin_node_graph().
VG_API bool is_link_created(i32* from_node_id, i32* from_pin_id, i32* to_node_id, i32* to_pin_id);
VG_API bool is_link_deleted(i32* from_node_id, i32* from_pin_id, i32* to_node_id, i32* to_pin_id);
VG_API VG_NODISCARD bool is_node_selected(i32 node_id);

/// The view: scrolling is in graph units, zoom is clamped to 0.1 .. 4.
VG_API VG_NODISCARD VgVec2 node_graph_scrolling(const VgNodeGraphContext* graph);
VG_API VG_NODISCARD f32 node_graph_zoom(const VgNodeGraphContext* graph);
VG_API void node_graph_set_view(VgNodeGraphContext* graph, VgVec2 scrolling, f32 zoom);

} // namespace vg
