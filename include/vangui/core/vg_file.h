// =============================================================================
// VanGUI 2.0 — opening files by UTF-8 path
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// std::fopen() takes the path in the ANSI code page on Windows (so a UTF-8
// path with non-ASCII characters opens the wrong file or none) and MSVC flags
// it as unsafe. file_open() takes UTF-8 everywhere and uses the checked CRT
// call where there is one.
// =============================================================================
#pragma once

#include "vangui/core/vg_config.h"

#include <cstdio>

#if defined(_WIN32)
#include <filesystem>
#include <string>
#endif

namespace vg {

/// fopen() for a UTF-8 path. Null on failure (also for a null or empty path
/// or mode). Close the result with std::fclose().
VG_NODISCARD inline std::FILE* file_open(const char* utf8_path, const char* mode) noexcept {
    if (!utf8_path || !*utf8_path || !mode || !*mode) return nullptr;
#if defined(_WIN32)
    try {
        const std::u8string u8(reinterpret_cast<const char8_t*>(utf8_path));
        const std::filesystem::path path(u8);
        wchar_t wide_mode[8] = {};
        for (int i = 0; i < 7 && mode[i]; ++i) wide_mode[i] = static_cast<wchar_t>(static_cast<unsigned char>(mode[i]));
        std::FILE* file = nullptr;
        if (_wfopen_s(&file, path.c_str(), wide_mode) != 0) return nullptr;
        return file;
    } catch (...) {
        return nullptr;                                    // out of memory, or a path that is not valid UTF-8
    }
#else
    return std::fopen(utf8_path, mode);
#endif
}

} // namespace vg
