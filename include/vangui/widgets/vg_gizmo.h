// =============================================================================
// VanGUI 2.0 — Gizmos: the 3D transform manipulator, its 2D version, the view
// cube, a toolbar and matrix helpers (1.x vangui_gizmo), plus the simple
// screen-space 2D gizmo 2.0 started with.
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

enum class VgGizmoMode : u8 { Translate, Rotate, Scale };
enum class VgGizmoAxis : u8 { None, X, Y, Both };

struct VgGizmoResult {
    bool        hovered = false;
    bool        active  = false;
    bool        changed = false;
    VgGizmoAxis axis    = VgGizmoAxis::None;
};

/// Draws a screen-space gizmo at *position. X is red, Y is green.
VG_API VgGizmoResult gizmo(std::string_view id, VgGizmoMode mode, VgVec2* position,
                           f32* rotation, VgVec2* scale, f32 size = 84.0f,
                           bool snap = false);

// =============================================================================
// Transform gizmo (1.x vangui_gizmo)
//
//     if (vg::gizmo("move", view, proj, object, VgGizmoOp::Translate))
//         apply_to_selection(object);
//
// Drawn into a draw list, so it runs on every renderer. You hand over the
// camera's view and projection matrices and the object's matrix; the gizmo
// edits the object's matrix.
//
//   Translate   an arrow per axis, a square per plane, a centre dot that moves
//               in the screen plane
//   Rotate      a ring per axis, a view-facing ring and a free-rotate sphere
//   Scale       a box per axis and a uniform handle at the centre
//   Bounds      the bounding box with corner and edge handles; the opposite
//               corner or edge stays where it is
//
// World or local space. Snapping lands the RESULT on the grid; hold Ctrl to
// flip snapping for one drag. Escape during a drag puts the matrix back.
//
// Matrices are 16 floats with the translation in elements 12, 13, 14 (the
// layout of glm::mat4 and XMFLOAT4X4). Right- or left-handed, -1..1 or 0..1
// depth: the gizmo reads which from the projection.
//
// A handle under the pointer takes the mouse from whatever the window drew
// there first. Your click-to-select should still skip the gizmo:
//     if (vg::is_item_clicked() && !vg::is_gizmo_over()) pick_object();
// =============================================================================

/// Which handles to show. Combine freely.
enum class VgGizmoOp : u32 {
    None            = 0,
    TranslateX      = 1u << 0,
    TranslateY      = 1u << 1,
    TranslateZ      = 1u << 2,
    TranslateYZ     = 1u << 3,    // the plane squares, named by the two axes they move along
    TranslateZX     = 1u << 4,
    TranslateXY     = 1u << 5,
    TranslateScreen = 1u << 6,    // centre dot: moves in the plane facing the camera
    RotateX         = 1u << 7,
    RotateY         = 1u << 8,
    RotateZ         = 1u << 9,
    RotateScreen    = 1u << 10,   // outer ring: turns about the view direction
    RotateFree      = 1u << 11,   // inside the rings: a trackball
    ScaleX          = 1u << 12,
    ScaleY          = 1u << 13,
    ScaleZ          = 1u << 14,
    ScaleUniform    = 1u << 15,
    Bounds          = 1u << 16,   // box handles; set VgGizmoOptions::bounds

    TranslateAxes   = TranslateX | TranslateY | TranslateZ,
    TranslatePlanes = TranslateYZ | TranslateZX | TranslateXY,
    Translate       = TranslateAxes | TranslatePlanes | TranslateScreen,
    RotateAxes      = RotateX | RotateY | RotateZ,
    Rotate          = RotateAxes | RotateScreen | RotateFree,
    ScaleAxes       = ScaleX | ScaleY | ScaleZ,
    Scale           = ScaleAxes | ScaleUniform,
    Universal       = Translate | Rotate | Scale,
};
constexpr VgGizmoOp operator|(VgGizmoOp a, VgGizmoOp b) noexcept { return static_cast<VgGizmoOp>(static_cast<u32>(a) | static_cast<u32>(b)); }
constexpr VgGizmoOp operator&(VgGizmoOp a, VgGizmoOp b) noexcept { return static_cast<VgGizmoOp>(static_cast<u32>(a) & static_cast<u32>(b)); }
constexpr VgGizmoOp operator~(VgGizmoOp a) noexcept { return static_cast<VgGizmoOp>(~static_cast<u32>(a)); }
constexpr VgGizmoOp& operator|=(VgGizmoOp& a, VgGizmoOp b) noexcept { return a = a | b; }
constexpr VgGizmoOp& operator&=(VgGizmoOp& a, VgGizmoOp b) noexcept { return a = a & b; }
constexpr bool has_flag(VgGizmoOp f, VgGizmoOp t) noexcept { return (static_cast<u32>(f) & static_cast<u32>(t)) != 0; }

/// One handle: what is under the pointer, or what is being dragged.
enum class VgGizmoPart : i32 {
    None = 0,
    TranslateX, TranslateY, TranslateZ,
    TranslateYZ, TranslateZX, TranslateXY,
    TranslateScreen,
    RotateX, RotateY, RotateZ,
    RotateScreen, RotateFree,
    ScaleX, ScaleY, ScaleZ, ScaleUniform,
    BoundsCorner,   // a corner of the box: scales along both of the face's axes
    BoundsEdge,     // the middle of an edge: scales along one axis
    Count
};

enum class VgGizmoSpace : u8 {
    World = 0,      // handles line up with the world axes
    Local,          // handles line up with the object's own axes (scaling always does)
};

enum class VgGizmoFlags : u32 {
    None         = 0,
    NoAxisFlip   = 1u << 0,   // arrows keep pointing along +axis even when it faces away
    NoReadout    = 1u << 1,   // no value label beside the pointer while dragging
    SnapRelative = 1u << 2,   // snap the change (distance, factor) instead of the result
    NoSnapToggle = 1u << 3,   // holding Ctrl doesn't flip snapping
    HideBack     = 1u << 4,   // hide the back halves of the rings rather than dim them
    Background   = 1u << 5,   // the scene is drawn behind every window: draw into the background
                              // list and take the mouse only where no window is
};
constexpr VgGizmoFlags operator|(VgGizmoFlags a, VgGizmoFlags b) noexcept { return static_cast<VgGizmoFlags>(static_cast<u32>(a) | static_cast<u32>(b)); }
constexpr VgGizmoFlags& operator|=(VgGizmoFlags& a, VgGizmoFlags b) noexcept { return a = a | b; }
constexpr bool has_flag(VgGizmoFlags f, VgGizmoFlags t) noexcept { return (static_cast<u32>(f) & static_cast<u32>(t)) != 0; }

/// Per-call settings. Defaults: world space, no snapping, the current
/// window's rectangle as the view.
struct VgGizmoOptions {
    VgGizmoSpace space = VgGizmoSpace::World;
    VgGizmoFlags flags = VgGizmoFlags::None;
    bool         snap = false;                           // Ctrl held flips this for the drag
    f32          snap_translate[3] = {1.0f, 1.0f, 1.0f}; // grid step per axis
    f32          snap_rotate = 15.0f;                    // degrees
    f32          snap_scale = 0.1f;                      // axis length (the matrix row's length) steps
    f32          snap_bounds[3] = {1.0f, 1.0f, 1.0f};    // box size steps, in world units
    f32          bounds[6] = {-0.5f, -0.5f, -0.5f, 0.5f, 0.5f, 0.5f};   // local box for VgGizmoOp::Bounds: min xyz, max xyz
    VgVec2       viewport_min{0.0f, 0.0f};               // where the scene is on screen; min == max = the
    VgVec2       viewport_max{0.0f, 0.0f};               //   current window (or the display with Background)
    f32          size = 0.0f;                            // handle length in pixels (0 = style)
    VgDrawList*  draw_list = nullptr;                    // nullptr = the window's (background list with Background)

    void set_viewport(VgVec2 min, VgVec2 max) noexcept { viewport_min = min; viewport_max = max; }
    void set_bounds(const f32 min[3], const f32 max[3]) noexcept { for (i32 i = 0; i < 3; ++i) { bounds[i] = min[i]; bounds[3 + i] = max[i]; } }
};

/// Colours and sizes, shared by every gizmo of a context. get_gizmo_style() to change them.
struct VgGizmoStyle {
    VgColor axis_color[3]   = {VgColor(232, 64, 84, 255), VgColor(128, 204, 48, 255), VgColor(52, 132, 244, 255)};
    VgColor screen_color    = k_color_auto;                 // centre dot, view ring, trackball (auto = the text colour)
    VgColor active_color    = VgColor(255, 204, 48, 255);   // the handle being dragged (hover eases toward it)
    VgColor bounds_color    = k_color_auto;                 // the bounds box (auto = the text colour)
    VgColor readout_text    = VgColor(255, 255, 255, 255);
    VgColor readout_bg      = VgColor(16, 18, 24, 216);
    f32     size            = 0.0f;    // handle length in pixels; 0 = 6 font heights
    f32     thickness       = 2.5f;    // lines and rings
    f32     hover_thickness = 1.5f;    // added to the hovered handle
    f32     arrow_size      = 11.0f;   // arrow head length in pixels (width 0.8 of it)
    f32     box_size        = 9.0f;    // scale handle box
    f32     dot_radius      = 6.5f;    // centre dot
    f32     hit_radius      = 7.0f;    // how far from a line or ring still grabs it
    f32     touch_scale     = 1.3f;    // handles grow by this for touch input ...
    f32     touch_hit_scale = 2.2f;    // ... and their hit areas by this
    f32     plane_alpha     = 0.35f;   // plane squares' fill
    f32     hidden_alpha    = 0.28f;   // back halves of rings
    i32     ring_segments   = 72;
};

/// A matrix as a value, for capturing in lambdas and storing in undo steps.
struct VgGizmoMatrix {
    f32 m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
};

/// A 2D transform for sprites, UV islands and shapes on a canvas.
struct VgGizmoTransform2D {
    VgVec2 position{0.0f, 0.0f};
    f32    rotation = 0.0f;               // radians, clockwise from +X (y down), like the draw list's arcs
    VgVec2 scale{1.0f, 1.0f};
};

enum class VgViewCubeFlags : u32 {
    None   = 0,
    Axes   = 1u << 0,   // an axis compass (a ball per axis end) instead of a cube
    ZUp    = 1u << 1,   // Z is up (Y is up otherwise): which faces read TOP and FRONT
    NoDrag = 1u << 2,   // dragging the cube doesn't orbit
};
constexpr VgViewCubeFlags operator|(VgViewCubeFlags a, VgViewCubeFlags b) noexcept { return static_cast<VgViewCubeFlags>(static_cast<u32>(a) | static_cast<u32>(b)); }
constexpr bool has_flag(VgViewCubeFlags f, VgViewCubeFlags t) noexcept { return (static_cast<u32>(f) & static_cast<u32>(t)) != 0; }

struct VgCanvasView;   // widgets/vg_touch.h: the pan/zoom canvas gizmo_2d can draw on

/// Draws the handles for `ops` at `matrix` (the object's) and edits it while
/// one is dragged. Returns true on every frame the matrix changed, including
/// the frame Escape put it back.
VG_API bool gizmo(std::string_view id, const f32* view, const f32* projection, f32* matrix,
                  VgGizmoOp ops = VgGizmoOp::Translate, const VgGizmoOptions& options = {});
/// The same handles for a flat transform on a canvas (nullptr = canvas units
/// are screen pixels). Uses the X, Y and XY translate handles, the Z (or
/// screen) ring, the X / Y / uniform scale handles and the bounds box.
VG_API bool gizmo_2d(std::string_view id, VgGizmoTransform2D* transform, VgGizmoOp ops = VgGizmoOp::Translate,
                     const VgCanvasView* canvas = nullptr, const VgGizmoOptions& options = {});

// "Over" and "using" cover every gizmo: check them before your view acts on a
// click or a key. The rest describe the last gizmo() / gizmo_2d() call.
VG_API VG_NODISCARD bool        is_gizmo_over();            // the pointer is on a handle (this frame or the last)
VG_API VG_NODISCARD bool        is_gizmo_using();           // a handle is being dragged
VG_API VG_NODISCARD VgGizmoPart get_gizmo_part();           // hovered or dragged part of the last call
VG_API VG_NODISCARD bool        is_gizmo_drag_started();    // this frame a drag began (take an undo snapshot here)
VG_API VG_NODISCARD bool        is_gizmo_drag_ended();      // this frame a drag was let go: the change is final
VG_API VG_NODISCARD bool        is_gizmo_cancelled();       // this frame Escape ended a drag and the matrix went back
VG_API void get_gizmo_drag_matrices(f32 before[16], f32 after[16]);   // start and end of the current or last drag
VG_API void get_gizmo_delta(f32 delta[16]);                 // this frame's change: new = old * delta
/// The context's gizmo colours and sizes.
VG_API VgGizmoStyle& get_gizmo_style();

/// A cube (or axis compass) turned like the camera. Click a face, edge or
/// corner to swing the camera round to look from that side; drag it to orbit.
/// The camera turns about the point `pivot_distance` in front of it. `pos` is
/// the top-left corner, `size` the box (0 = 7 font heights). Returns true on
/// every frame it changed `view`.
VG_API bool view_cube(std::string_view id, f32* view, const f32* projection, f32 pivot_distance, VgVec2 pos,
                      f32 size = 0.0f, VgViewCubeFlags flags = VgViewCubeFlags::None);

/// Mode buttons (move / rotate / scale / universal / bounds), world / local
/// and snap toggles. Pass nullptr to leave a group out. True when anything changed.
VG_API bool gizmo_toolbar(std::string_view id, VgGizmoOp* ops, VgGizmoSpace* space = nullptr, bool* snap = nullptr,
                          bool vertical = false);
/// W move, E rotate, R scale, T bounds, X world/local; ignored while typing or
/// with Ctrl / Alt / Super held. True when anything changed.
VG_API bool gizmo_shortcuts(VgGizmoOp* ops, VgGizmoSpace* space = nullptr);

// Matrix helpers. Same layout as above. Angles in degrees; Euler order X, then Y, then Z.
VG_API void gizmo_identity(f32 out[16]);
VG_API void gizmo_multiply(const f32 a[16], const f32 b[16], f32 out[16]);   // a first, then b
VG_API bool gizmo_inverse(const f32 m[16], f32 out[16]);
VG_API void gizmo_compose(const f32 translation[3], const f32 rotation_deg[3], const f32 scale[3], f32 out[16]);
VG_API void gizmo_decompose(const f32 m[16], f32 translation[3], f32 rotation_deg[3], f32 scale[3]);
VG_API void gizmo_look_at(const f32 eye[3], const f32 target[3], const f32 up[3], f32 out[16], bool right_handed = true);
VG_API void gizmo_perspective(f32 fov_y_deg, f32 aspect, f32 z_near, f32 z_far, f32 out[16], bool right_handed = true,
                              bool zero_to_one_depth = false);
VG_API void gizmo_orthographic(f32 left, f32 right, f32 bottom, f32 top, f32 z_near, f32 z_far, f32 out[16],
                               bool right_handed = true, bool zero_to_one_depth = false);
/// Where a world point lands in a view rectangle; false when it is behind the camera.
VG_API bool gizmo_world_to_screen(const f32 view[16], const f32 projection[16], const f32 world[3], VgVec2 viewport_min,
                                  VgVec2 viewport_max, VgVec2* out);

/// One undo step per drag: when a drag ends, calls stack.perform(redo, undo)
/// with closures that hand `apply` the matrix after and before the drag.
///     vg::gizmo_push_undo(history, [id](const f32* m) { set_object_matrix(id, m); });
template <class Stack, class Apply>
inline bool gizmo_push_undo(Stack& stack, Apply apply) {
    if (!is_gizmo_drag_ended()) return false;
    VgGizmoMatrix before, after;
    get_gizmo_drag_matrices(before.m, after.m);
    stack.perform([apply, after]() { apply(after.m); }, [apply, before]() { apply(before.m); });
    return true;
}

} // namespace vg
