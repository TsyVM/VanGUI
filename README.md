<div align="center">

<img src="vangui-logo.png" width="600" alt="VanGUI"/>

<p><em>VanGUI 2.0: an immediate-mode GUI for C++23, with an application layer built in</em></p>

<a href="#">
<img src="https://readme-typing-svg.demolab.com/?lines=Immediate-mode+core.+Application+layer+built+in.;No+global+state.+Every+context+stands+alone.;One-liners%3A+one+line+where+others+need+ten.;Misuse+is+repaired%2C+not+undefined.;Leak-free+under+AddressSanitizer.;Windows%2C+Linux+and+Android.;Rebuild+every+frame.+No+widget+tree.&font=Fira%20Code&center=true&width=700&height=45&color=E4C694&vCenter=true&size=20&pause=1800"/>
</a>

<br/>

[![License: MIT](https://img.shields.io/badge/License-MIT-E4C694?style=for-the-badge&labelColor=3F2B16)](LICENSE)
[![C++23](https://img.shields.io/badge/C%2B%2B-23-E4C694?style=for-the-badge&labelColor=3F2B16&logo=cplusplus&logoColor=E4C694)](https://en.cppreference.com/w/cpp/23)
[![Windows](https://img.shields.io/badge/Windows-x86%20%7C%20x64-E4C694?style=for-the-badge&labelColor=3F2B16&logo=windows&logoColor=E4C694)](lib/)
[![Android](https://img.shields.io/badge/Android-arm64%20%7C%20x86__64-E4C694?style=for-the-badge&labelColor=3F2B16&logo=android&logoColor=E4C694)](lib/)
[![TeamVanilla](https://img.shields.io/badge/Team-TeamVanilla-E4C694?style=for-the-badge&labelColor=3F2B16)](https://www.teamvanilla.org/)

<br/>

[![Immediate mode](https://img.shields.io/badge/Paradigm-immediate%20mode-E4C694?style=flat-square&labelColor=3F2B16)](#-features-at-a-glance)
[![Modules](https://img.shields.io/badge/Suite-30%20module%20groups-E4C694?style=flat-square&labelColor=3F2B16)](#-the-suite)
[![Backends](https://img.shields.io/badge/Backends-22%20%C2%B7%20shipped%20as%20source-E4C694?style=flat-square&labelColor=3F2B16)](#-backends)
[![No globals](https://img.shields.io/badge/State-per%20context-E4C694?style=flat-square&labelColor=3F2B16)](#-safety)
[![Exception-free](https://img.shields.io/badge/Errors-vg%3A%3Aexpected-E4C694?style=flat-square&labelColor=3F2B16)](#-error-handling)

</div>

<img width="100%" src="https://capsule-render.vercel.app/api?type=rect&color=0:3F2B16,50:E4C694,100:3F2B16&height=3"/>

VanGUI 2.0 is a C++23 immediate-mode GUI library. The interface is rebuilt every frame, so there is no retained widget tree to keep in sync with your data. It produces a vertex stream and draws inside whatever pipeline you already have.

2.0 is a rewrite of VanGUI 1.x, written line by line by TeamVanilla. Every 1.x widget, flag, parameter and configuration option has a 2.0 counterpart. The application layer (animation, themes and style sheets, dialogs, signals, the command palette, data and property grids, the node graph, the gizmo and the rest) is part of the library rather than an add-on.

What changed from 1.x:

- **No global state.** Everything hangs off a `VgContext`. Contexts are independent, so several UIs, tests or threads can each own one.
- **One-liners.** `vg::window("Stats", [&]{ ... })`, `vg::slider("Volume", v, 0.0f, 1.0f)`, `vg::table_of("Files", files, columns)`: one line where 1.x needed five to ten. The 1.x fluent `van::` facade is still here too.
- **Self-protecting.** Unbalanced push/pop, begin/end and ID misuse are repaired at the end of the frame and reported, rather than corrupting state. Every parser is bounded.
- **Leak-free and bounded.** Windows, tables and per-ID state that stop being used are collected, so IDs built from changing data cannot grow the heap.
- **One library.** The core and the application layer are one static library, `vangui.lib`. There is no separate suite library and no macro set to match.

VanGUI is distributed as **precompiled static libraries with public API headers**. Backends ship as source, so they compile against *your* SDK version.

<div align="center">

### 📑 Contents

[Features](#-features-at-a-glance) · [Requirements](#️-requirements) · [Installation](#-installation) · [Quick Start](#-quick-start) · [The Suite](#-the-suite)

[Per-Frame Drivers](#-per-frame-drivers) · [Backends](#-backends) · [Error Handling](#-error-handling) · [Safety](#-safety)

[Package Layout](#-package-layout) · [Known Limitations](#️-known-limitations) · [Coming From 1.x](#-coming-from-1x) · [Documentation](#-documentation)

</div>

<img width="100%" src="https://capsule-render.vercel.app/api?type=rect&color=0:3F2B16,50:E4C694,100:3F2B16&height=3"/>

## ✨ Features at a Glance

**The core**
- **Immediate mode.** The UI is rebuilt every frame, with no widget tree and no synchronisation step.
- **Renderer agnostic.** VanGUI produces a `VgDrawData` vertex stream and never owns the device, the window or the event loop.
- **Every 1.x widget:** windows, child windows, menus, popups and modals, trees, tabs, tables (sorting, resizing, reordering, frozen columns, angled headers), multi-select with box-select, docking, drag and drop, colour pickers, sliders, drags, text input with word wrap, list clipping, and the demo, metrics, style editor and debug tools.
- **Settings file.** Window positions, table column settings and the dock layout are saved to the `.ini` file.
- **Embedded font.** Inter 14 px is built in, so no font files are needed. TrueType fonts, merging, glyph ranges and optional FreeType are supported.
- **Deterministic.** `set_fixed_delta_time()` makes frames reproducible, so UI behaviour can be unit-tested with injected input.

**Three ways to write UI, mixable in one program**
- **Classic:** `if (vg::begin("Tools")) { if (vg::button("Save")) save(); } vg::end();`
- **One-liners:** `vg::window("Tools", [&]{ vg::button("Save", save); });`
- **The `van::` facade:** `van::button("Save", { .primary = true }).on_click(save).tooltip("Write to disk");`

**Application layer**
- **Animation:** tweens, springs, easing, keyframe clips, appear, transition and glide scopes, reduced-motion support, idle sleep and a low-power mode.
- **Signals and slots:** RAII connections, no code generator. Undo stacks, typed settings, reflection-driven inspectors.
- **Actions and key bindings:** an actions registry, shortcut routing, rebindable keyboard and controller bindings, and a **command palette** for your own app.
- **Thread pool:** results are delivered back on the UI thread.
- **Controller, audio and video:** gamepad input and rumble, a thread-safe audio mixer with WAV I/O, and an uncompressed AVI player.

**Theming**
- **`.vss` style sheets** with selectors, scopes and live reload.
- **Theme engine:** semantic tokens, themes that cross-fade instead of snapping, and a theme generated from one accent colour.
- **Theme editor** inside the running application, plus the Dark, Light, Classic, Dracula, Nord, Monokai and Gruvbox presets.

**Tooling widgets**
- Log console · REPL · property grid · data grid · node graph · curve, gradient and keyframe editors · timeline · hex editor · real-time plot · charts · markdown and rich text · date-time picker · perf HUD · inspector · transform gizmo and view cube

**Application chrome**
- Standard dialogs returning `vg::expected` · toasts, banners and snackbars · spinners, progress rings and skeleton placeholders · forms with validation · wizards · toolbars, status bars, splitters and panels · drop zones · touch gestures (pull-to-refresh, swipe rows, pinch-zoom canvas)

**Drawing**
- Vector strokes with real caps and joins, SVG with gradients, transforms, text and CSS · 256 drawn icons with morphs and an icon font · shadows, gradients, group opacity, transforms, clip shapes, shimmer and backdrop blur

<img width="100%" src="https://capsule-render.vercel.app/api?type=rect&color=0:3F2B16,50:E4C694,100:3F2B16&height=3"/>

## 🛠️ Requirements

| | |
|---|---|
| **C++ standard** | C++23 |
| **MSVC** | 19.38+ (Visual Studio 2022 17.8+) |
| **GCC / Clang** | GCC 13+, Clang 18+ (source builds, Android NDK 29) |
| **CMake** | 3.28+, optional: drop-in use needs no build system |
| **Windows target** | Windows 10 1903+ |
| **Android target** | API 26+ (Android 8.0) |
| **Runtime dependencies** | None |

<img width="100%" src="https://capsule-render.vercel.app/api?type=rect&color=0:3F2B16,50:E4C694,100:3F2B16&height=3"/>

## 📦 Installation

One static library, `vangui`, holds the core and the whole application layer.

| Target | Configuration | Path |
|---|---|---|
| Windows x64 | Release / Debug | `lib/win-x64/Release/vangui.lib`, `lib/win-x64/Debug/vangui.lib` |
| Windows x86 | Release / Debug | `lib/win-x86/Release/vangui.lib`, `lib/win-x86/Debug/vangui.lib` |
| Android arm64-v8a | Release | `lib/android-arm64-v8a/libvangui.a` |
| Android x86_64 | Release | `lib/android-x86_64/libvangui.a` |

### Option A: CMake (recommended)

```cmake
list(APPEND CMAKE_PREFIX_PATH "path/to/VanGUI/cmake")
find_package(VanGUI REQUIRED)

target_link_libraries(my_app PRIVATE VanGUI::vangui)
```

`VanGUI::vangui` picks the library for your architecture and configuration, and adds the include path and C++23.

### Option B: MSVC project (manual)

1. **C/C++ → Language → C++ Language Standard** → ISO C++23 (`/std:c++latest`), and add `/utf-8` under **Command Line** (the headers are UTF-8)
2. **Additional Include Directories** → `include\`, plus the backend folders you use (for example `backends\win32` and `backends\dx11`)
3. **Additional Library Directories** → `lib\win-x64\Release\` (adjust the architecture and configuration)
4. **Additional Dependencies** → `vangui.lib`
5. **Runtime Library** → match the libraries: **`/MD`** for Release, **`/MDd`** for Debug

### Single include

```cpp
#include <vangui/vangui.h>     // the core, the one-liners and every module
#include <vangui/van.h>        // optional: the fluent van:: facade
```

The include root is `include/`, so the `vangui/` prefix is part of the path. No configuration macros are needed: the headers are the same for every build.

<img width="100%" src="https://capsule-render.vercel.app/api?type=rect&color=0:3F2B16,50:E4C694,100:3F2B16&height=3"/>

## ⚡ Quick Start

A complete Windows program (Win32 + Direct3D 11):

```cpp
#include <vangui/vangui.h>
#include "vg_platform_win32.vg"     // backends/win32
#include "vg_renderer_dx11.vg"      // backends/dx11

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    vg::VgPlatformWin32 platform;
    vg::VgRendererDX11  renderer;
    if (!platform.init()) return 1;
    renderer.set_hwnd(platform.get_hwnd());
    if (!renderer.init()) return 1;

    auto ctx = vg::create_context();                       // owns all UI state; freed on scope exit
    auto& atlas = vg::get_font_atlas();
    if (!atlas.build()) return 1;                          // the embedded font; add your own before build()
    atlas.set_tex_id(renderer.create_texture(atlas.tex_width(), atlas.tex_height(), atlas.pixel_data().data()));

    float volume = 0.5f;
    bool vsync = true;
    while (!platform.should_close()) {
        platform.new_frame();
        renderer.new_frame();
        vg::set_display_size(platform.get_display_size());
        vg::feed_events(platform.poll_events());
        vg::new_frame();

        vg::window("Settings", [&] {
            vg::checkbox("V-Sync", vsync);
            vg::slider("Volume", volume, 0.0f, 1.0f);
            vg::button("Reset", [&] { volume = 0.5f; });
        });

        vg::render();
        renderer.render_draw_data(*vg::get_draw_data());
    }
    renderer.shutdown();
    platform.shutdown();
    return 0;
}
```

The same window with the fluent facade:

```cpp
#include <vangui/van.h>
using namespace van;

if (auto w = window("Settings", { .size = {420, 300} })) {
    heading("Display");
    row([&] {
        button("Save", { .primary = true }).on_click(save).tooltip("Write to disk");
        button("Cancel").on_click([&] { open = false; });
    });
    checkbox("V-Sync", cfg.vsync);
    slider("Volume", cfg.volume, 0.0f, 100.0f, "%.0f%%");
}
```

Or the classic immediate-mode calls:

```cpp
if (vg::begin("Hello")) {
    vg::text("world");
    if (vg::button("Save")) save();
}
vg::end();
```

<img width="100%" src="https://capsule-render.vercel.app/api?type=rect&color=0:3F2B16,50:E4C694,100:3F2B16&height=3"/>

## 🧩 The Suite

Every module is part of `vangui.lib`, and all module state lives in the context. Include `<vangui/vangui.h>` for everything, or a single module header for faster compiles.

**Application building blocks**

| Module | Header |
|---|---|
| Animation: tweens, springs, easing, transitions, idle sleep, low power | `anim/vg_anim.h` |
| Keyframe clips and the clip editor | `anim/vg_keyframes.h` |
| Loading: spinners, progress rings, skeletons, overlays, splash | `widgets/vg_loading.h` |
| Toast notifications | `app/vg_notify.h` |
| Banners and snackbars | `app/vg_banners.h` |
| Dialogs (`get_open_file_name`, `get_save_file_name`, message boxes) | `app/vg_app_objects.h`, `widgets/vg_forms.h` |
| Layout boxes, list and tree views, forms, property rows, wizards | `widgets/vg_layout_views.h` |
| Forms, date and time pickers | `widgets/vg_forms.h` |
| Panels, view tabs | `widgets/vg_panels.h` |
| Signals, undo, thread queue, string helpers | `util/vg_signals.h`, `util/vg_objects.h` |
| Actions, shortcuts, command palette | `app/vg_app_objects.h`, `app/vg_shortcuts.h`, `app/vg_command_palette.h` |
| Key bindings for keyboard and controller | `keyinput/vg_keyinput.h` |
| Drop zones and drag-to-reorder | `widgets/vg_dropzone.h` |
| Declarative UI (`.vui`) | `vui/vg_vui.h` |
| Thread pool | `util/vg_thread.h` |
| Settings store | `util/vg_settings.h` |
| Audio, video | `audio/vg_audio.h`, `video/vg_video.h` |
| Localisation | `text/vg_i18n.h` |

**Theming**

| Module | Header |
|---|---|
| Presets, theme engine, tokens, transitions, `.vss` style sheets | `style/vg_theme.h` |
| Theme editor | `style/vg_theme_editor.h` |

**Tooling widgets**

| Module | Header |
|---|---|
| Extended widgets (toggle, segmented control, chips, rating, stat card) | `widgets/vg_widgets_pack.h` |
| Everyday extras (copy button, keycaps, avatar, cached and lazy regions, tag input) | `widgets/vg_extras.h` |
| Charts | `widgets/vg_charts.h` |
| Real-time plot, sparkline, gauge, curve and gradient editors, timeline | `widgets/vg_plot.h`, `widgets/vg_curve_editor.h` |
| Node graph | `widgets/vg_node_graph.h` |
| Console and REPL | `app/vg_console.h`, `app/vg_app_objects.h` |
| Property grid | `widgets/vg_property_grid.h` |
| Data grid | `widgets/vg_data_grid.h` |
| Hex editor | `widgets/vg_hex_editor.h` |
| Markdown and rich text | `text/vg_markdown.h` |
| Perf HUD | `app/vg_perf_hud.h` |
| Inspector | `app/vg_inspector.h` |
| Transform gizmo, 2D gizmo, view cube | `widgets/vg_gizmo.h` |
| Touch gestures | `widgets/vg_touch.h` |
| Feedback widgets | `widgets/vg_feedback.h` |
| Gallery of every module | `app/vg_gallery.h` |

**Drawing**

| Module | Header |
|---|---|
| Draw lists | `draw/vg_draw.h` |
| Vector strokes and fills, SVG documents | `draw/vg_vector.h`, `draw/vg_svg.h` |
| Effects: shadows, gradients, opacity, transforms, clip shapes, blur | `draw/vg_effects.h`, `draw/vg_blur.h` |
| Icons and the icon font | `draw/vg_icons.h`, `draw/vg_icons_utf8.h`, `draw/vg_icon_font.h` |

<img width="100%" src="https://capsule-render.vercel.app/api?type=rect&color=0:3F2B16,50:E4C694,100:3F2B16&height=3"/>

## 🔁 Per-Frame Drivers

You never tick modules one by one. `vg::new_frame()` itself advances animations and theme transitions and runs results posted by worker threads, and toasts are drawn at the end of the frame. Two optional calls cover the rest:

```cpp
vg::new_frame();
vg::new_frame_extras();     // reload watched theme files and style sheets
// ... your UI ...
vg::render_extras();        // draw the command palette
vg::render_snackbars();     // only if you use snackbars
vg::render();

if (!vg::enhance_wants_redraw()) {
    // nothing is animating: sleep until the next input event
}
```

`van::wait_for_input()` does the sleeping for you on Windows.

<img width="100%" src="https://capsule-render.vercel.app/api?type=rect&color=0:3F2B16,50:E4C694,100:3F2B16&height=3"/>

## 🎛️ Backends

Pick one platform backend and one renderer backend from `backends/`. They are single files, defined in the class like headers: `#include` them in **one** source file of your program (or several; they do not duplicate symbols) and add their folder to your include path.

| | |
|---|---|
| **Platform** | `win32` (+ XInput, waveOut audio) · `glfw` · `sdl2` · `sdl3` (+ gamepad, audio) · `glut` · `osx` · `android` · `allegro5` · `null` |
| **Renderer** | `dx9` · `dx10` · `dx11` · `dx12` · `opengl2` · `opengl3` (also OpenGL ES 3) · `vulkan` · `metal` · `webgpu` · `sdlrenderer2` · `sdlrenderer3` · `sdlgpu3` · `allegro5` · `software` (CPU, PNG screenshots) · `null` |

```
vg_platform_win32.vg   + vg_renderer_dx11.vg      // a Windows tool or game overlay
vg_platform_android.vg + vg_renderer_opengl3.vg   // an Android app (use_es3 = true)
vg_platform_glfw.vg    + vg_renderer_vulkan.vg    // a portable desktop app
```

Backends satisfy `VgPlatformConcept` / `VgRendererConcept`, which `static_assert` checks, so a broken custom backend fails at compile time with a readable message. Full examples are in `examples/`.

<img width="100%" src="https://capsule-render.vercel.app/api?type=rect&color=0:3F2B16,50:E4C694,100:3F2B16&height=3"/>

## ❌ Error Handling

The core reports problems through return values and repairs misuse instead of failing (see [Safety](#-safety)). Operations that can fail for outside reasons return `vg::expected` (which is `std::expected`), so a dialog the user cancelled is not an exception:

```cpp
// Call every frame while the dialog is up.
auto path = vg::get_open_file_name("*.png");
if (!path) {
    // path.error(): VgDialogResult::None while still open, Cancel if the user backed out
    return;
}
load_image(*path);

if (auto ok = vg::load_style_sheet("app.vss"); !ok)
    vg::toast_error(ok.error().c_str());        // the error names the line
```

No exceptions are thrown across the library boundary, apart from `std::bad_alloc` when memory runs out.

<img width="100%" src="https://capsule-render.vercel.app/api?type=rect&color=0:3F2B16,50:E4C694,100:3F2B16&height=3"/>

## 🛡️ Safety

- **Misuse is repaired.** A missing `end()`, `pop_id()`, `pop_style_color()` or `end_table()` is fixed at the end of the frame and reported in the debug log. Debug builds assert, so you find the bug. Release builds keep running.
- **No undefined behaviour from callers.** Bounds-checked font, WAV, AVI, SVG, settings, dock-layout and key-binding parsers, mutation-fuzzed. Numeric widgets saturate. Format strings never come from data.
- **Bounded memory.** State for windows, tables, tab bars and IDs that are no longer submitted is collected. A window's position and a table's column settings are remembered. A 26,000-frame test with IDs that change every frame levels off at about 17 MB.
- **Leak-free.** 40 contexts created and destroyed leak 0 bytes. The test suite runs clean under AddressSanitizer.
- **Thread-safe where it matters.** The audio mixer and the task queue can be reached from other threads. Everything else stays on the UI thread.

<img width="100%" src="https://capsule-render.vercel.app/api?type=rect&color=0:3F2B16,50:E4C694,100:3F2B16&height=3"/>

## 📁 Package Layout

```
VanGUI/
├── include/vangui/
│   ├── vangui.h              ← the core, the one-liners and every module
│   ├── vg_oneliners.h        ← one-liners and RAII scopes (included by vangui.h)
│   ├── van.h                 ← fluent facade, namespace van::
│   ├── core/ draw/ text/     ← types, draw lists, fonts
│   ├── anim/ app/ style/     ← animation, application objects, themes
│   ├── widgets/ util/ vui/   ← widget modules, utilities, declarative UI
│   └── audio/ video/ keyinput/ platform/
├── backends/                 ← platform and renderer backends, as SOURCE
├── examples/                 ← Win32 + DX11 and Android examples
├── lib/
│   ├── win-x64/{Release,Debug}/vangui.lib
│   ├── win-x86/{Release,Debug}/vangui.lib
│   ├── android-arm64-v8a/libvangui.a
│   └── android-x86_64/libvangui.a
├── cmake/
│   └── VanGUIConfig.cmake    ← the VanGUI::vangui imported target
├── VanGUI_Functions_Guide.md
├── BUILD-INFO.md
├── LICENSE
└── NOTICE
```

<img width="100%" src="https://capsule-render.vercel.app/api?type=rect&color=0:3F2B16,50:E4C694,100:3F2B16&height=3"/>

## ⚠️ Known Limitations

| Item | Status |
|---|---|
| **Dynamic CRT** | The Windows libraries are `/MD` and `/MDd`. Mixing with a `/MT` target is an `LNK2038`. |
| **Prebuilt for Windows and Android only** | Linux and macOS are supported by source builds; they are not in this package. |
| **Backends must be compiled** | They ship as source on purpose, so they bind to *your* SDK version. |
| **Backends not yet run on their platforms** | Win32, Direct3D 9/10/11, OpenGL 2/3, Vulkan, GLFW, SDL2, GLUT and Allegro have been run. Direct3D 12, SDL3 and Android are compiled and linked but not yet run; Metal, macOS and WebGPU still need a first build on their platforms. |
| **No module target** | The C++20 `import vangui;` target is a source-build option and is not part of these binaries. |
| **Compressed media** | Only PCM WAV audio and uncompressed AVI video are decoded. Decode other formats with a platform API and pass the samples or RGBA frames in. |

<img width="100%" src="https://capsule-render.vercel.app/api?type=rect&color=0:3F2B16,50:E4C694,100:3F2B16&height=3"/>

## 🔄 Coming From 1.x

| 1.x | 2.0 |
|---|---|
| `VanGui::Button("Save")` | `vg::button("Save")` (snake_case, namespace `vg`) |
| `VanGui::CreateContext()` | `auto ctx = vg::create_context();` (owns the context; freed on scope exit) |
| `VanGuiIO& io = GetIO(); io.DisplaySize = ...` | `vg::set_display_size(...)`, `vg::feed_events(...)`, `vg::get_config()` |
| `VanVec2`, `VanVec4`, `VanGuiWindowFlags_NoTitleBar` | `vg::VgVec2`, `vg::VgVec4`, `vg::VgWindowFlags::NoTitleBar` (scoped enums) |
| `vangui.lib` + `vangui_suite.lib` + 38 `VANGUI_ENABLE_*` macros | `vangui.lib`, no macros |
| `NewFrameExtras()` / `RenderExtras()` | `vg::new_frame_extras()` / `vg::render_extras()` |
| `#include <vangui/van.h>` | unchanged: the `van::` facade is kept |

The [Functions Guide](VanGUI_Functions_Guide.md) lists the 2.0 name for every area of the 1.x API.

<img width="100%" src="https://capsule-render.vercel.app/api?type=rect&color=0:3F2B16,50:E4C694,100:3F2B16&height=3"/>

## 📖 Documentation

The complete public surface, area by area with the header for each: **[VanGUI Functions Guide](VanGUI_Functions_Guide.md)**.

The toolchain and library matrix used for this package are in [`BUILD-INFO.md`](BUILD-INFO.md). Third-party notices are in [`NOTICE`](NOTICE).

<div align="center">

<sub>Built and maintained by <a href="https://github.com/TsyVM">TsyVM</a> · <a href="https://www.teamvanilla.org/">TeamVanilla</a></sub>

<img width="100%" src="https://capsule-render.vercel.app/api?type=waving&color=0:E4C694,100:3F2B16&height=80&section=footer"/>

</div>
