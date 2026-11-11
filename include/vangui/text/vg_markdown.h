// =============================================================================
// VanGUI 2.0 — Markdown / rich text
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

struct VgTextSpan {
    std::string text;
    VgColor     color = k_color_auto;
    bool        bold = false;
    bool        italic = false;
    bool        underline = false;
    bool        code = false;
};

/// Word-wrapped run of styled spans. The atlas has one weight, so bold is
/// rendered with a lighter colour and italic is left upright.
VG_API void rich_text(const VgTextSpan* spans, i32 count, f32 wrap_width = 0.0f);

/// GitHub-flavoured subset: headings, paragraphs, lists, quotes, fenced code,
/// rules and inline **bold**, *italic*, `code`, [links](url).
VG_API void markdown(std::string_view text, f32 wrap_width = 0.0f);
/// As above, with clickable links (1.x Markdown(text, on_link)): `on_link`
/// gets the link's target when it is clicked. The target is passed on as
/// written, at most 2048 bytes of it; nothing is opened by the library.
using VgMarkdownLinkFn = std::function<void(std::string_view url)>;
VG_API void markdown(std::string_view text, const VgMarkdownLinkFn& on_link, f32 wrap_width = 0.0f);
/// Strips block and inline markers (useful for search and accessibility).
VG_API VG_NODISCARD std::string markdown_to_plain(std::string_view text);

} // namespace vg
