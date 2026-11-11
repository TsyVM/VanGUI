# VanGUI 2.0 — build record

Public headers and prebuilt libraries. Nothing here is generated when you use
it: copy the folder next to your project and link.

## Toolchain

| | |
|---|---|
| MSVC | Visual Studio 2022 (cl not on PATH when packaged) |
| CMake | 4.2.2 |
| Android | NDK 29 (API 26), Clang |
| C++ | C++23 |
| Windows CRT | dynamic (`/MD`, `/MDd`); `tools\build_sdk.bat CRT=MT` for static |
| Debug info | embedded in the Debug libraries (`/Z7`): no PDB files needed |
| Date | 2026-11-11 |

## Library matrix

| Path | Size |
|---|---|
| `lib/win-x64/Release/vangui.lib` | 98.93 MB |
| `lib/win-x64/Debug/vangui.lib` | 474.83 MB |
| `lib/win-x86/Release/vangui.lib` | 60.98 MB |
| `lib/win-x86/Debug/vangui.lib` | 391.21 MB |
| `lib/android-arm64-v8a/libvangui.a` | 6.02 MB |
| `lib/android-x86_64/libvangui.a` | 6.59 MB |
