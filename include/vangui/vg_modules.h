// =============================================================================
// VanGUI 2.0 — Enhancement Suite umbrella header
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// Included by vangui.h after the core API. Every module has its own header;
// include just the one you need, or this to get all of them.
//
//   app/      command palette, console, banners, notifications, dialogs,
//             shortcuts, perf HUD, inspector
//   widgets/  property/data grids, node graph, curve editor, timeline, gizmo,
//             hex editor, drop zones, forms, panels, charts, extras
//   draw/     vector paths / SVG, the icon set, effects
//   text/     markdown / rich text, i18n
//   style/    themes, theme engine, style sheets, theme editor
//   anim/     keyframe clips          util/   settings, signals, undo, threads
//   vui/      declarative UI
//
// All module state is per-context (VgContext), never global.
// =============================================================================
#pragma once

#include "vangui/anim/vg_anim.h"
#include "vangui/widgets/vg_loading.h"
#include "vangui/app/vg_notify.h"
#include "vangui/widgets/vg_feedback.h"
#include "vangui/app/vg_command_palette.h"
#include "vangui/app/vg_console.h"
#include "vangui/widgets/vg_property_grid.h"
#include "vangui/util/vg_settings.h"
#include "vangui/widgets/vg_data_grid.h"
#include "vangui/widgets/vg_node_graph.h"
#include "vangui/widgets/vg_curve_editor.h"
#include "vangui/widgets/vg_gizmo.h"
#include "vangui/widgets/vg_hex_editor.h"
#include "vangui/app/vg_banners.h"
#include "vangui/util/vg_signals.h"
#include "vangui/widgets/vg_dropzone.h"
#include "vangui/widgets/vg_forms.h"
#include "vangui/text/vg_markdown.h"
#include "vangui/draw/vg_vector.h"
#include "vangui/draw/vg_effects.h"
#include "vangui/style/vg_theme.h"
#include "vangui/widgets/vg_panels.h"
#include "vangui/text/vg_i18n.h"
#include "vangui/vui/vg_vui.h"
#include "vangui/anim/vg_keyframes.h"
#include "vangui/widgets/vg_charts.h"
#include "vangui/app/vg_shortcuts.h"
#include "vangui/app/vg_perf_hud.h"
#include "vangui/draw/vg_icon_font.h"
#include "vangui/draw/vg_svg.h"
#include "vangui/draw/vg_icons.h"
#include "vangui/style/vg_theme_editor.h"
#include "vangui/widgets/vg_widgets_pack.h"
#include "vangui/widgets/vg_plot.h"
#include "vangui/vg_shorthand.h"
#include "vangui/widgets/vg_touch.h"
#include "vangui/widgets/vg_extras.h"
#include "vangui/util/vg_thread.h"
#include "vangui/widgets/vg_layout_views.h"
#include "vangui/app/vg_inspector.h"
#include "vangui/util/vg_objects.h"
#include "vangui/app/vg_app_objects.h"
#include "vangui/app/vg_gallery.h"
