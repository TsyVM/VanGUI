<p align="center">
<a href="https://teamvanilla.dev/libraries/vangui.html"><img src="banner.png" alt="VanGUI: immediate-mode GUI for C++23" width="100%"></a>
</p>

<p align="center">
<a href="https://teamvanilla.dev/libraries/vangui.html"><img src="https://img.shields.io/badge/Product_page-12382B?style=for-the-badge&amp;logo=data%3Aimage%2Fsvg%2Bxml%3Bbase64%2CPHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCAyNCAyNCIgZmlsbD0iIzNERTM5QSIgZmlsbC1ydWxlPSJldmVub2RkIj48cGF0aCBkPSJNMy41IDMuNWgxN0ExLjUgMS41IDAgMCAxIDIyIDV2MTRhMS41IDEuNSAwIDAgMS0xLjUgMS41aC0xN0ExLjUgMS41IDAgMCAxIDIgMTlWNWExLjUgMS41IDAgMCAxIDEuNS0xLjV6TTQuNSA5djloMTVWOXpNNSA1LjN2MS42aDEuNlY1LjN6bTMgMHYxLjZoMS42VjUuM3oiLz48L3N2Zz4%3D" alt="Product page"></a>
<a href="VanGUI_Functions_Guide.md"><img src="https://img.shields.io/badge/Functions_guide-12382B?style=for-the-badge&amp;logo=data%3Aimage%2Fsvg%2Bxml%3Bbase64%2CPHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCAyNCAyNCIgZmlsbD0iIzNERTM5QSIgZmlsbC1ydWxlPSJldmVub2RkIj48cGF0aCBkPSJNNiAxLjhoOC4yTDIwIDcuNnYxMy4xYTEuNSAxLjUgMCAwIDEtMS41IDEuNUg2YTEuNSAxLjUgMCAwIDEtMS41LTEuNVYzLjNBMS41IDEuNSAwIDAgMSA2IDEuOHpNMTMuMiAzLjZ2NWg1ek03LjggMTEuNXYxLjhoOC44di0xLjh6bTAgNHYxLjhoOC44di0xLjh6Ii8%2BPC9zdmc%2B" alt="Functions guide"></a>
<a href="https://github.com/TsyVM/VanGUI-RS"><img src="https://img.shields.io/badge/Rust_edition-12382B?style=for-the-badge&amp;logo=rust&amp;logoColor=3DE39A" alt="Rust edition"></a>
<a href="https://discord.gg/SjUA2rJz4c"><img src="https://img.shields.io/badge/Discord-12382B?style=for-the-badge&amp;logo=discord&amp;logoColor=3DE39A" alt="Discord"></a>
</p>

# VanGUI

VanGUI is an immediate-mode GUI library for C++23 with the application layer built in. You describe the
interface every frame next to the data it shows, and VanGUI hands back a vertex stream for the renderer
you already have. Animation, themes, dialogs, a command palette, data grids and a node graph are in the
same static library as the widgets.

This is version 2.0, a line-by-line rewrite of VanGUI 1.x. It ships as prebuilt static libraries, public
headers and 22 platform and renderer backends in source form.

<p align="center"><img src="docs/screenshots/scene_01_studio.png" width="820" alt="A docked application with a menu bar, a sortable table, a form, an inspector and a log, drawn by VanGUI"></p>

## Quick start

A complete Windows program on Win32 and Direct3D 11. `examples/example_basic_dx11.vg` is the longer
version, with audio and controller input.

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

    auto ctx = vg::create_context();                 // owns all UI state, freed at scope exit
    auto& atlas = vg::get_font_atlas();
    if (!atlas.build()) return 1;                    // the embedded font; add yours before build()
    atlas.set_tex_id(renderer.create_texture(atlas.tex_width(), atlas.tex_height(),
                                             atlas.pixel_data().data()));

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

The same UI can be written three ways, and they mix in one program:

```cpp
// Classic calls
if (vg::begin("Tools")) { if (vg::button("Save")) save(); }
vg::end();

// One-liners with scopes that close themselves
vg::window("Tools", [&] { vg::button("Save", save); });

// The fluent van:: facade, from <vangui/van.h>
van::button("Save", { .primary = true }).on_click(save).tooltip("Write to disk");
```

<p align="center"><img src="docs/screenshots/scene_06_demo_window.png" width="405" alt="The demo window"> <img src="docs/screenshots/scene_08_light_theme.png" width="405" alt="The same application in the light theme"></p>

## What is in the library

Everything below is in `vangui.lib`, and every module keeps its state in the context, so there is no
global state. `<vangui/vangui.h>` brings in all of it; each module also has its own header.

| Area | Contents |
| --- | --- |
| Core widgets | Windows, child windows, menus, popups and modals, trees, tabs, tables (sorting, resizing, reordering, frozen columns, angled headers), multi-select with box-select, docking, drag and drop, colour pickers, sliders, drags, text input with word wrap, list clipping |
| Application | Toasts, banners and snackbars, file and message dialogs, forms with validation, wizards, date and time pickers, undo stacks, signals and slots, typed settings, an actions registry, rebindable keyboard and controller bindings, a command palette, a thread pool that delivers results on the UI thread |
| Animation | Tweens, springs, easing, keyframe clips and their editor, transitions, reduced-motion support, idle sleep and a low-power mode |
| Theming | Dark, Light, Classic, Dracula, Nord, Monokai and Gruvbox presets, semantic tokens, themes generated from one accent colour, cross-fading theme changes, `.vss` style sheets with live reload, an in-app theme editor |
| Tooling widgets | Log console and REPL, property grid, data grid, node graph, curve, gradient and keyframe editors, timeline, hex editor, real-time plot and charts, markdown and rich text, perf HUD, inspector, transform gizmo and view cube |
| Drawing | Draw lists, vector strokes and fills, SVG documents, shadows, gradients, clip shapes and blur, an icon font |
| Media | Gamepad input and rumble, a thread-safe audio mixer with WAV input and output, an uncompressed AVI player |
| Text | The Inter font at 14 px is embedded, so no font files are needed. TrueType loading, merging, glyph ranges and optional FreeType |

`vg::set_fixed_delta_time()` makes frames reproducible, so UI behaviour can be unit-tested with scripted
input. Window positions, table columns and the dock layout are saved to an `.ini` file.

## Backends

Pick one platform backend and one renderer backend from `backends/`. Each is a single file that you
`#include` in one source file of your program; add its folder to your include path.

| Kind | Backends |
| --- | --- |
| Platform | `win32` (with XInput and waveOut audio), `glfw`, `sdl2`, `sdl3`, `glut`, `osx`, `android`, `allegro5`, `null` |
| Renderer | `dx9`, `dx10`, `dx11`, `dx12`, `opengl2`, `opengl3` (also OpenGL ES 3), `vulkan`, `metal`, `webgpu`, `sdlrenderer2`, `sdlrenderer3`, `sdlgpu3`, `allegro5`, `software` (CPU, PNG screenshots), `null` |

Backends satisfy `VgPlatformConcept` and `VgRendererConcept`, so a custom backend that is missing a call
fails at compile time with a readable message.

## Install

The include root is `include/`, so the `vangui/` prefix is part of every path. No configuration macros:
the headers are the same for every build.

| Target | Library |
| --- | --- |
| Windows x64 | `lib/win-x64/Release/vangui.lib` |
| Windows x86 | `lib/win-x86/Release/vangui.lib` |
| Android arm64-v8a | `lib/android-arm64-v8a/libvangui.a` |
| Android x86_64 | `lib/android-x86_64/libvangui.a` |

It needs a C++23 compiler: MSVC 19.38 (Visual Studio 2022 17.8), GCC 13 or Clang 18, or later.

With CMake 3.28 or later:

```cmake
list(APPEND CMAKE_PREFIX_PATH "path/to/VanGUI/cmake")
find_package(VanGUI REQUIRED)
target_link_libraries(my_app PRIVATE VanGUI::vangui)
```

`VanGUI::vangui` picks the library for your architecture and adds the include path and C++23.

In a Visual Studio project, set the language standard to ISO C++23 (`/std:c++latest`) and add `/utf-8`,
add `include\` and the backend folders you use to the include directories, link `vangui.lib` from
`lib\win-x64\Release\`, and use the `/MD` runtime.

## Errors and misuse

- Calls that can fail for outside reasons return `vg::expected`, which is `std::expected`. A cancelled
  file dialog is a value, not an exception. Nothing is thrown across the library boundary except
  `std::bad_alloc`.
- A missing `end()`, `pop_id()`, `pop_style_color()` or `end_table()` is repaired at the end of the frame
  and written to the debug log. Debug builds assert; release builds keep running.
- The font, WAV, AVI, SVG, settings, dock-layout and key-binding parsers are bounds-checked and were
  mutation-fuzzed. Numeric widgets saturate.
- State for windows, tables and IDs that stop being submitted is collected. In a 26,000-frame test with
  IDs that change every frame, memory levels off at about 17 MB. Creating and destroying 40 contexts leaks
  0 bytes, and the test suite runs clean under AddressSanitizer.

## Good to know

| Item | State |
| --- | --- |
| Debug libraries | Not in this repository. They are 474.83 MB (x64) and 391.21 MB (x86), over GitHub's 100 MB file limit, and `cmake/VanGUIConfig.cmake` still points Debug builds at them. Use Release or RelWithDebInfo, which links the Release library |
| Runtime | The Windows libraries use the dynamic CRT (`/MD`). A `/MT` target fails with `LNK2038` |
| Prebuilt platforms | Windows and Android only. Linux and macOS need a source build, which is not in this package |
| Backends run so far | Win32, Direct3D 9, 10 and 11, OpenGL 2 and 3, Vulkan, GLFW, SDL2, GLUT and Allegro. Direct3D 12, SDL3 and Android are compiled and linked but not yet run. Metal, macOS and WebGPU have not been built on their platforms |
| Modules | The C++20 `import vangui;` target is a source-build option and is not in these binaries |
| Media | Only PCM WAV and uncompressed AVI are decoded. Decode other formats with a platform API and pass samples or RGBA frames in |

## Coming from 1.x

| 1.x | 2.0 |
| --- | --- |
| `VanGui::Button("Save")` | `vg::button("Save")`: snake_case, namespace `vg` |
| `VanGui::CreateContext()` | `auto ctx = vg::create_context();` freed at scope exit |
| `GetIO().DisplaySize = ...` | `vg::set_display_size(...)`, `vg::feed_events(...)`, `vg::get_config()` |
| `VanGuiWindowFlags_NoTitleBar` | `vg::VgWindowFlags::NoTitleBar` (scoped enums) |
| `vangui.lib`, `vangui_suite.lib` and 38 `VANGUI_ENABLE_*` macros | `vangui.lib` alone, no macros |
| `NewFrameExtras()`, `RenderExtras()` | `vg::new_frame_extras()`, `vg::render_extras()` |
| `#include <vangui/van.h>` | Unchanged: the `van::` facade is kept |

## Layout

```
include/vangui/      vangui.h, van.h, and the core, draw, text, anim, app, style,
                     widgets, util, vui, audio, video, keyinput and platform modules
backends/            22 platform and renderer backends, as source
examples/            Win32 with Direct3D 9, 10 and 11, Android, and a headless demo
lib/                 the prebuilt static libraries
cmake/               VanGUIConfig.cmake, the VanGUI::vangui imported target
```

## Documentation

- [VanGUI_Functions_Guide.md](VanGUI_Functions_Guide.md): the public API area by area, with the header
  for each and the 2.0 name for every 1.x call.
- [BUILD-INFO.md](BUILD-INFO.md): the toolchain and library sizes for this package.
- [NOTICE](NOTICE): third-party notices.

## Licence

MIT, copyright 2026 TeamVanilla. See [LICENSE](LICENSE). The embedded font is Inter by Rasmus Andersson,
under the SIL Open Font License 1.1.
