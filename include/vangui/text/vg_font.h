// =============================================================================
// VanGUI 2.0 — Font Types
// Copyright (c) 2026 TeamVanilla. All rights reserved.
// =============================================================================
#pragma once

#include "vangui/core/vg_types.h"
#include <limits>
#include <memory>
#include <string>
#include <string_view>
#include <vector>
#include <span>
#include "vangui/core/vg_expected.h"

namespace vg {

// ---------------------------------------------------------------------------
// Glyph — information about one rendered character
// ---------------------------------------------------------------------------
struct VgGlyph {
    u32     codepoint = 0;
    f32     advance_x = 0.0f;
    VgVec2  offset{};       // top-left offset from baseline
    VgVec2  size{};         // glyph bitmap size
    VgVec2  uv_min{};       // texture atlas UV
    VgVec2  uv_max{};
};

// ---------------------------------------------------------------------------
// Font configuration — passed when adding a font
// ---------------------------------------------------------------------------
/// Atlas build options (VgFontAtlas::flags).
enum class VgFontAtlasFlags : u32 {
    None               = 0,
    NoPowerOfTwoHeight = 1 << 0,   // texture exactly as tall as its content (rounded up to 4)
    NoMouseCursors     = 1 << 1,   // accepted: 2.0 never bakes cursor shapes (the software cursor is drawn with primitives)
    NoBakedLines       = 1 << 2,   // accepted: 2.0 never bakes line textures
};
constexpr bool has_flag(VgFontAtlasFlags f, VgFontAtlasFlags t) noexcept { return (static_cast<u32>(f) & static_cast<u32>(t)) != 0; }
constexpr VgFontAtlasFlags operator|(VgFontAtlasFlags a, VgFontAtlasFlags b) noexcept { return static_cast<VgFontAtlasFlags>(static_cast<u32>(a) | static_cast<u32>(b)); }
/// Per-source font options (VgFontConfig::flags).
enum class VgFontFlags : u32 {
    None            = 0,
    NoLoadError     = 1 << 0,   // accepted: add_font*() never asserts in 2.0, it returns an error to check
    NoLoadGlyphs    = 1 << 1,   // metrics only: no glyph of this source is rasterized (e.g. a font used only as a merge target)
    LockBakedSizes  = 1 << 2,   // text in this font is never scaled away from its baked size
    ImplicitRefSize = 1 << 3,   // accepted: a 2.0 font is baked at one size and scaled from it already
};
constexpr bool has_flag(VgFontFlags f, VgFontFlags t) noexcept { return (static_cast<u32>(f) & static_cast<u32>(t)) != 0; }
constexpr VgFontFlags operator|(VgFontFlags a, VgFontFlags b) noexcept { return static_cast<VgFontFlags>(static_cast<u32>(a) | static_cast<u32>(b)); }
/// Pixel formats the atlas can hand to a renderer (pixel_data_as()).
enum class VgTextureFormat : u32 { RGBA32, Alpha8 };
/// What the renderer should do with the atlas texture (tex_status()).
enum class VgTextureStatus : u32 {
    OK,            // uploaded and current
    Destroyed,     // nothing to show: not built, or the texture was released
    WantCreate,    // built but never uploaded: create it from pixel_data()
    WantUpdates,   // rebuilt since the last upload: upload pixel_data() again
    WantDestroy,   // request_texture_destroy() was called: release it, then set_tex_id(None)
};

struct VgFontConfig {
    std::span<const u8> ttf_data;           // Raw .ttf/.otf bytes (copied by add_font — need not outlive it)
    VgFontFlags         flags = VgFontFlags::None;
    f32                 size_pixels = 16.0f;
    bool                pixel_snap  = true; // Snap glyph positions to integer pixels
    f32                 oversample_h = 2.0f; // Accepted for 1.x parity; the rasterizer always supersamples 4x4
    f32                 oversample_v = 1.0f;
    // Glyph ranges (pairs of [first, last] codepoints, terminated by 0)
    // nullptr = default Latin + common punctuation. See VgFontAtlas::glyph_ranges_*().
    const u32*          glyph_ranges = nullptr;
    // Ranges NOT to load from this source (same format). Useful when merging
    // two fonts that both cover a block.
    const u32*          glyph_exclude_ranges = nullptr;
    // Merge this source into the most recently added font instead of creating
    // a new one (icon fonts, CJK fallback, ...). add_font then returns the
    // index of the font it merged into. Existing glyphs are never overwritten.
    bool                merge_mode = false;
    VgVec2              glyph_offset{};                 // offset every glyph of this source (pixels)
    f32                 glyph_min_advance_x = 0.0f;     // e.g. make icon fonts monospaced
    f32                 glyph_max_advance_x = std::numeric_limits<f32>::max();
    f32                 glyph_extra_advance_x = 0.0f;   // extra letter spacing
    f32                 rasterizer_multiply = 1.0f;     // brighten (>1) / darken (<1) glyph coverage
    u32                 freetype_flags = 0;             // VgFreeTypeFlags, used by the FreeType rasterizer
    std::string_view    name;                           // optional display name (copied)
};

/// Hinting / style flags for the optional FreeType rasterizer
/// (VG_ENABLE_FREETYPE). Ignored by the built-in rasterizer.
enum VgFreeTypeFlags : u32 {
    VgFreeTypeFlags_None          = 0,
    VgFreeTypeFlags_NoHinting     = 1u << 0,
    VgFreeTypeFlags_NoAutoHint    = 1u << 1,
    VgFreeTypeFlags_ForceAutoHint = 1u << 2,
    VgFreeTypeFlags_LightHinting  = 1u << 3,
    VgFreeTypeFlags_MonoHinting   = 1u << 4,
    VgFreeTypeFlags_Bold          = 1u << 5,
    VgFreeTypeFlags_Oblique       = 1u << 6,
    VgFreeTypeFlags_Monochrome    = 1u << 7,
};

enum class VgFontRasterizer : u8 {
    Builtin,    // VanGUI's own TrueType (glyf) parser + 4x4 supersampled scanline rasterizer
    FreeType,   // FreeType 2 (CFF/OTF, hinting) — only when built with VG_ENABLE_FREETYPE
};

/// Custom rectangle packed into the font atlas (icons, cursors, images...).
using VgFontAtlasRectId = i32;
inline constexpr VgFontAtlasRectId k_font_atlas_rect_invalid = -1;

struct VgFontAtlasRect {
    u32    x = 0, y = 0;        // position in the atlas texture (pixels)
    u32    w = 0, h = 0;
    VgVec2 uv0{}, uv1{};        // texture coordinates for the current atlas
};

/// Collects codepoints and turns them into a glyph-range list. Feed it text
/// you know you will display, then pass build_ranges().data() as
/// VgFontConfig::glyph_ranges.
class VG_API VgGlyphRangesBuilder {
public:
    void clear() { used_.clear(); }
    VG_NODISCARD bool get_bit(u32 c) const noexcept;
    void set_bit(u32 c);
    void add_char(u32 c) { set_bit(c); }
    void add_text(std::string_view utf8);
    void add_ranges(const u32* ranges);
    /// Ranges terminated by 0 (pairs of inclusive [first, last]).
    VG_NODISCARD std::vector<u32> build_ranges() const;
private:
    std::vector<u64> used_;
};

// ---------------------------------------------------------------------------
// Font error codes
// ---------------------------------------------------------------------------
enum class VgFontError {
    InvalidData,
    FileNotFound,
    NoGlyphsFound,
    AtlasFull,
    RasterizationFailed,
};

// ---------------------------------------------------------------------------
// Font atlas — manages all loaded fonts and the shared glyph texture
// ---------------------------------------------------------------------------
class VG_API VgFontAtlas {
public:
    VgFontAtlas();
    ~VgFontAtlas();

    // Non-copyable
    VgFontAtlas(const VgFontAtlas&) = delete;
    VgFontAtlas& operator=(const VgFontAtlas&) = delete;
    VgFontAtlas(VgFontAtlas&&) noexcept;
    VgFontAtlas& operator=(VgFontAtlas&&) noexcept;

    // Add a font from TrueType (glyf) data. The bytes are copied, so the
    // caller's buffer may be freed immediately. Returns the font index.
    vg::expected<usize, VgFontError> add_font(const VgFontConfig& config);

    // Load a .ttf file from disk (convenience one-liner).
    vg::expected<usize, VgFontError> add_font_from_file(const char* path, f32 size_pixels = 16.0f,
                                                        const VgFontConfig* config = nullptr);

    // Add a font compressed with tools/binary_to_compressed (stb_compress
    // format). The data is validated and decompressed; it need not outlive the call.
    vg::expected<usize, VgFontError> add_font_from_memory_compressed(std::span<const u8> compressed, f32 size_pixels = 16.0f,
                                                                     const VgFontConfig* config = nullptr);
    // Same, from the base85 text form (binary_to_compressed -base85).
    vg::expected<usize, VgFontError> add_font_from_memory_compressed_base85(std::string_view base85, f32 size_pixels = 16.0f,
                                                                            const VgFontConfig* config = nullptr);

    // Add the built-in default font (Inter 14px, embedded — no files needed).
    // Other sizes are scaled from the 14px bitmap.
    usize add_default_font(f32 size_pixels = 14.0f);

    /// Removes one font. Later fonts shift down by one index. Returns false for a bad index.
    bool remove_font(usize font_index);
    /// Removes every font but keeps custom rectangles and the rasterizer choice.
    void clear_fonts();

    // Build the atlas texture. Must be called before rendering.
    VG_NODISCARD vg::expected<void, VgFontError> build();

    // Choose the glyph rasterizer. Returns false if FreeType was requested but
    // VanGUI was built without VG_ENABLE_FREETYPE.
    bool set_rasterizer(VgFontRasterizer r) noexcept;
    VG_NODISCARD VgFontRasterizer rasterizer() const noexcept;
    VG_NODISCARD static bool freetype_available() noexcept;

    VgFontAtlasFlags flags = VgFontAtlasFlags::None;   // read by build()

    // Atlas texture data (RGBA, 4 bytes per pixel)
    VG_NODISCARD std::span<const u8> pixel_data()  const noexcept;
    /// The texture in another format (Alpha8: one byte per pixel, a quarter of the memory).
    void                             pixel_data_as(VgTextureFormat format, std::vector<u8>& out) const;
    /// Texture life cycle for renderers: create, re-upload, release.
    VG_NODISCARD VgTextureStatus     tex_status() const noexcept;
    /// Ask the renderer to release the texture (tex_status() -> WantDestroy).
    void                             request_texture_destroy() noexcept;
    /// Writable pixels (e.g. to draw into a custom rect after build()).
    /// Upload the texture again afterwards.
    VG_NODISCARD std::span<u8>       pixel_data_mut() noexcept;
    VG_NODISCARD u32                 tex_width()   const noexcept;
    VG_NODISCARD u32                 tex_height()  const noexcept;
    VG_NODISCARD VgTextureID         tex_id()      const noexcept;
    void                             set_tex_id(VgTextureID id) noexcept;
    /// Incremented by every successful build(); re-upload when it changes.
    VG_NODISCARD u32                 version()     const noexcept;

    // Custom rectangles — packed by build(). Optional RGBA pixels (w*h*4)
    // are blitted into the rect on every build.
    VgFontAtlasRectId add_custom_rect(u32 width, u32 height, std::span<const u8> rgba = {});
    void              remove_custom_rect(VgFontAtlasRectId id);
    bool              get_custom_rect(VgFontAtlasRectId id, VgFontAtlasRect* out) const;
    bool              set_custom_rect_pixels(VgFontAtlasRectId id, std::span<const u8> rgba);
    /// A custom rect that is also a glyph of `font_index` (e.g. an icon at U+E000).
    VgFontAtlasRectId add_custom_glyph(usize font_index, u32 codepoint, u32 width, u32 height, f32 advance_x,
                                       VgVec2 offset = {}, std::span<const u8> rgba = {});
    /// Centres a custom glyph on its font's line box instead of hanging it from
    /// the baseline: offset.y then nudges it from the centred position. The
    /// font's metrics are not known until build(), which is when this is applied.
    bool              set_custom_glyph_line_centered(VgFontAtlasRectId id, bool centered = true);

    // Glyph lookup. find_glyph() applies remaps and falls back to the font's
    // fallback character (U+FFFD, then '?'); find_glyph_no_fallback() does not fall back.
    VG_NODISCARD const VgGlyph* find_glyph(usize font_index, u32 codepoint) const noexcept;
    VG_NODISCARD const VgGlyph* find_glyph_no_fallback(usize font_index, u32 codepoint) const noexcept;
    /// True if the font's sources provide this codepoint (works before build()).
    VG_NODISCARD bool           is_glyph_in_font(usize font_index, u32 codepoint) const noexcept;
    VG_NODISCARD f32            get_char_advance(usize font_index, u32 codepoint) const noexcept;
    /// Scales every metric and glyph this atlas hands out (find_glyph, advances,
    /// line height, ascent...), so text is measured and drawn larger or smaller
    /// than it was baked. The core sets it from the font scale in effect
    /// (VgStyle::font_scale_main / _dpi, set_window_font_scale(), push_font()
    /// with a size); 1 = baked size. A glyph pointer returned while the scale is
    /// not 1 stays valid for the next 31 lookups.
    void                        set_render_scale(f32 scale) noexcept;
    VG_NODISCARD f32            render_scale() const noexcept;
    /// Display `from` using the glyph of `to` (e.g. remap U+00A0 to ' ').
    void                        add_remap_char(usize font_index, u32 from, u32 to);
    void                        set_fallback_char(usize font_index, u32 codepoint);
    VG_NODISCARD f32            get_font_size(usize font_index) const noexcept;
    VG_NODISCARD f32            get_line_height(usize font_index) const noexcept;
    VG_NODISCARD f32            get_ascent(usize font_index) const noexcept;
    VG_NODISCARD f32            get_descent(usize font_index) const noexcept;
    VG_NODISCARD std::string_view get_font_name(usize font_index) const noexcept;
    VG_NODISCARD usize          glyph_count(usize font_index) const noexcept;
    VG_NODISCARD usize          font_count() const noexcept;
    /// UV of a fully white texel — used by every solid primitive.
    VG_NODISCARD VgVec2         white_pixel_uv() const noexcept;

    // Query build state
    VG_NODISCARD bool is_built() const noexcept;

    // Clear everything (fonts, custom rects, texture data)
    void clear();

    // Glyph range presets (static storage, 0-terminated)
    VG_NODISCARD static const u32* glyph_ranges_default() noexcept;                   // Basic Latin + Latin-1
    VG_NODISCARD static const u32* glyph_ranges_greek() noexcept;
    VG_NODISCARD static const u32* glyph_ranges_korean() noexcept;
    VG_NODISCARD static const u32* glyph_ranges_japanese() noexcept;                  // kana + 2999 kanji
    VG_NODISCARD static const u32* glyph_ranges_chinese_full() noexcept;              // ~21000 ideographs
    VG_NODISCARD static const u32* glyph_ranges_chinese_simplified_common() noexcept; // 2500 ideographs
    VG_NODISCARD static const u32* glyph_ranges_cyrillic() noexcept;
    VG_NODISCARD static const u32* glyph_ranges_thai() noexcept;
    VG_NODISCARD static const u32* glyph_ranges_vietnamese() noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

// ---------------------------------------------------------------------------
// Font data compression — the stb_compress format used by 1.x's
// binary_to_compressed_c, so existing embedded fonts load unchanged.
// Decoding is fully bounds-checked and capped at 64 MB.
// ---------------------------------------------------------------------------
VG_API std::vector<u8> font_compress(std::span<const u8> data);
VG_API vg::expected<std::vector<u8>, VgFontError> font_decompress(std::span<const u8> compressed);
VG_API std::string base85_encode(std::span<const u8> data);
VG_API vg::expected<std::vector<u8>, VgFontError> base85_decode(std::string_view text);

} // namespace vg
