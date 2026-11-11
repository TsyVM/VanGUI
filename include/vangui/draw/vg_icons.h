// =============================================================================
// VanGUI 2.0 — the drawn icon set (1.x vangui_icons)
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// Line-art icons drawn straight into a draw list: one stroke weight, round
// caps and joins, filleted corners, on a 24 x 24 grid. They scale to any size,
// take any colour and can be animated per frame.
//
//   Drawing      draw_icon / draw_icon_ex (colour, weight, style, draw-on
//                trim, rotation, scale, offset, alpha).
//   Styles       Outline, Duotone (closed shapes washed with a second colour),
//                Filled (closed shapes solid, details knocked out).
//   Widgets      icon (inline), icon_button, icon_label_button, icon_text.
//   In text      add_icon_font() puts the set into a font as private-use
//                glyphs, so any label can carry one: button(VG_ICON_SAVE " Save").
//   Motion       draw_icon_morph (menu<->close, play<->pause, ...),
//                draw_icon_transition (any icon to any icon), animated_icon.
//   Registry     register_icon (draw with VgIconPen), register_icon_svg.
//   Cache        Static icons are tessellated once per size and copied after.
//
// The registry, overrides and the cache belong to the context. The simple
// procedural icons 2.0 started with (icon_close(), icon_gear(), ...) are in
// vangui.h and are unchanged.
// =============================================================================
#pragma once

#include "vangui/vangui.h"
#include "vangui/draw/vg_vector.h"
#include "vangui/text/vg_font.h"

#include <initializer_list>
#include <string_view>

namespace vg {

struct VgIconPen;


// The built-in set. Values are stable (they are also the glyph codepoints'
// offsets); new icons are appended.
enum class VgIcon : i32 {
    // ── Shell: headers and the screens they reach ──
    People = 0, Friends, Backpack, Cart, Shield, HousePlus,
    DoorIn, Crosshair, Person, Trophy, Gear, DoorOut,
    Newspaper, Envelope, Power, Question, PersonPlus, Calendar,
    // ── Combat ──
    Skull, Headshot, KnifeKill, GrenadeKill, Explosion, Fire,
    Wallbang, LongShot, NoScope, Backstab, Assist, Revenge,
    FirstBlood, DoubleKill, Streak, Damage, HitMarker, Armour,
    Health, Ammo,
    // ── Weapons ──
    Rifle, Smg, Sniper, Shotgun, MachineGun, Pistol,
    Knife, GrenadeItem, C4, Rocket,
    // ── Kit ──
    Helmet, Vest, Boots, Gloves, Mask, Magazine, Scope,
    Suppressor, Laser, Grip,
    // ── Numbers ──
    Kills, Deaths, Ratio, Accuracy, Score, Medal, Star,
    StarOutline, Crown, Chevron, Level, Graph, TrendUp, TrendDown,
    // ── Money and the shop ──
    Coin, Cash, Gem, PriceTag, Lock, Unlock, Crate,
    Gift, Key, Percent, Restock, Timer, Trash, Bundle,
    // ── People ──
    Chat, TeamChat, Mic, MicMute, Speaker, SpeakerMute,
    AddFriend, RemoveFriend, Block, Report, Online, Offline,
    // ── Matches ──
    Map, ModeTdm, ModeFfa, ModeBomb, Flag, Players, Private,
    Host, Ready, Spectate, Bomb, Defuse, Round, Clock,
    // ── Interface ──
    Check, Cross, Plus, Minus, ChevronLeft, ChevronRight,
    ChevronUp, ChevronDown, ArrowLeft, ArrowRight, Close, Menu,
    More, Info, Warning, Refresh, Search, Filter, Sort, Eye,
    // ── System ──
    EyeOff, Volume, Brightness, Fullscreen, Keyboard, Mouse,
    Monitor, Ping, Save, Folder, Edit, Copy,
    // ── Media ──
    Play, Pause, Stop, SkipBack, SkipForward, Record,
    Repeat, Shuffle,
    // ── Editing and tools ──
    Undo, Redo, Cut, Clipboard, Paste, Link, Unlink,
    ZoomIn, ZoomOut, Move, Rotate, Crop, Scale, Pointer,
    Ruler, Magnet,
    // ── Files and data ──
    File, FileText, FilePlus, FolderOpen, Image, Download,
    Upload, Archive, Code, Terminal, Database, Server, Package,
    Recent, Table, Tag, Hash, Tree, Chart,
    // ── Navigation, layout and view ──
    Home, ArrowUp, ArrowDown, ExternalLink, Sidebar, Panel,
    Columns, Grid, List, Layers, Maximize, Restore, Minimize,
    MoreVertical, DragHandle, History, Frame, FrameAll, Focus,
    // ── Status ──
    Bell, BellOff, CheckCircle, XCircle, AlertCircle, Help,
    Loader, Pin, Bookmark, Heart, Share, Send, Inbox, Sparkle,
    // ── World and map editing ──
    Globe, Cube, Wire, Road, Street, Route, Zone,
    Marker, Boundary, Chunk, Stream, Texture, Traffic, Gauge,
    Sun, Moon, Cloud, MapPin, Compass,
    // ── Things ──
    Palette, Brush, Camera, Bulb, Bug, Wrench, Wifi,
    Battery, Cpu, Plug, Music, Video, Headphones, Gamepad,
    Book, Sliders, Flask,

    Count,             // built-in icons
    UserFirst = 1024,  // register_icon() hands out ids from here
    None = -1,
};

enum class VgIconStyle : u8 {
    Outline = 0,   // strokes only (the designed look)
    Duotone,       // closed shapes washed with the secondary colour
    Filled,        // closed shapes solid; details inside them knocked out in the secondary colour
};

struct VgIconParams {
    VgColor       color     = k_color_auto;      // auto = text colour
    VgColor       secondary = k_color_auto;      // duotone wash / filled knock-out; auto = Color at 28% / the window background
    f32        thickness = 0.0f;   // stroke width in pixels; 0 = size / 12 (the designed weight)
    VgIconStyle style     = VgIconStyle::Outline;
    f32        trim      = 1.0f;   // draw-on: 0..1 of the icon's total stroke length
    f32        rotation  = 0.0f;   // radians, about the centre
    f32        scale     = 1.0f;   // about the centre
    VgVec2      offset    = VgVec2(0, 0);
    f32        alpha     = 1.0f;
};

// Two-state morphs between related icons (t = 0 the first, t = 1 the second).
enum class VgIconMorph : u8 {
    MenuClose = 0,      // three bars fold into a cross
    PlayPause,          // the triangle splits into two bars
    PlusMinus,          // the vertical bar closes
    PlusClose,          // the plus turns 45 degrees into a cross
    ChevronRightDown,   // disclosure arrow turns
    ArrowLeftRight,     // arrow swings round
    CheckCross,         // tick redraws as a cross
    EyeEyeOff,          // the slash draws across
    LockUnlock,         // the shackle lifts and swings
    MicMute,            // the slash draws across
    Count
};

// Motion presets for animated_icon().
enum class VgIconMotion : u8 {
    None = 0,
    Spin,      // continuous rotation (refresh, loader, gear)
    Pulse,     // gentle scale breathing
    Shake,     // bell ring: a damped wobble every couple of seconds
    Pop,       // springs up when `active` turns on
    Bounce,    // hops
    DrawOn,    // draws itself when it appears (and again when `active` turns on)
    Wiggle,    // small continuous rock
    Blink,     // fades in and out (recording, live)
};

// The grid pen: the same coordinates, weights and helpers the built-in set is drawn
// with, for writing your own icons (register_icon). Grid units: 24 across, origin top
// left; angles in radians, clockwise from +X (y down). Closed shapes (rect, circle,
// ellipse, closed paths) are what the Duotone and Filled styles fill.
struct VgIconPen {
    VgDrawList* dl = nullptr;
    VgVec2      origin;          // where grid (0, 0) lands
    f32        u = 1.0f;        // one grid unit in pixels
    VgStroke    s;               // colour and weight

    static constexpr f32 grid = 24.0f, stroke = 2.0f, radius = 2.0f, fine = 1.0f;

    VgVec2 at(f32 x, f32 y) const { return VgVec2(origin.x + x * u, origin.y + y * u); }

    void line(f32 x0, f32 y0, f32 x1, f32 y1) const;
    // Open or closed run of (x, y) pairs, corners rounded by `fillet` grid units.
    void path(const f32* xy, i32 pairs, bool closed = false, f32 fillet = radius) const;
    void path(std::initializer_list<f32> xy, bool closed = false, f32 fillet = radius) const { path(xy.begin(), static_cast<i32>(xy.size() / 2), closed, fillet); }
    void rect(f32 x0, f32 y0, f32 x1, f32 y1, f32 r = radius) const;
    void circle(f32 cx, f32 cy, f32 r) const;
    void ellipse(f32 cx, f32 cy, f32 rx, f32 ry) const;
    void arc(f32 cx, f32 cy, f32 r, f32 a0, f32 a1) const;
    void ellipse_arc(f32 cx, f32 cy, f32 rx, f32 ry, f32 a0, f32 a1) const;
    void curve(f32 x0, f32 y0, f32 x1, f32 y1, f32 x2, f32 y2, f32 x3, f32 y3) const;
    void dashed(f32 x0, f32 y0, f32 x1, f32 y1, f32 dash, f32 gap) const;
    void dashed_ring(f32 cx, f32 cy, f32 r, f32 dash, f32 gap) const;
    // Solid marks. A dot is sized in stroke widths so it carries the lines' weight;
    // fill_rect covers exactly what rect() with the same arguments would outline.
    void dot(f32 cx, f32 cy, f32 weights = 1.0f) const;
    void disc(f32 cx, f32 cy, f32 r) const;
    void fill(const f32* xy, i32 pairs) const;
    void fill(std::initializer_list<f32> xy) const { fill(xy.begin(), static_cast<i32>(xy.size() / 2)); }
    void fill_rect(f32 x0, f32 y0, f32 x1, f32 y1, f32 r = radius) const;

    // Composite path: begin(), then to()/arc_to()/curve_to(), then end(). One stroke, so
    // joins stay clean when the icon is drawn translucent.
    void begin() const;
    void to(f32 x, f32 y) const;
    void arc_to(f32 cx, f32 cy, f32 r, f32 a0, f32 a1) const;
    void curve_to(f32 c1x, f32 c1y, f32 c2x, f32 c2y, f32 x, f32 y) const;
    void end(bool closed = false, f32 fillet = 0.0f) const;

    // Shapes several icons share. figure() is a head over shoulders at scale k;
    // chevron() points along (dx, dy); arrow_head() puts a head of barb length
    // `head` on (x, y) pointing along `angle`.
    void figure(f32 cx, f32 cy, f32 k) const;
    void figure_half(f32 cx, f32 cy, f32 k, bool keep_right) const;
    void chevron(f32 cx, f32 cy, f32 reach, f32 span, f32 dx, f32 dy) const;
    void arrow(f32 x0, f32 y0, f32 x1, f32 y1, f32 head) const;
    void arrow_head(f32 x, f32 y, f32 angle, f32 head) const;
    void check(f32 cx, f32 cy, f32 k) const;
    void ex(f32 cx, f32 cy, f32 r) const;
    void plus(f32 cx, f32 cy, f32 r) const;
    void star(f32 cx, f32 cy, f32 r, bool filled) const;
    // The same pen on a grid shrunk about the icon's centre; the stroke keeps its weight.
    VgIconPen scaled(f32 k) const;

    void* ctx = nullptr;   // [internal] per-draw state (trim budget, style pass)
};

using VgIconDrawFn = void (*)(const VgIconPen& pen, void* user_data);


// ── Drawing ──────────────────────────────────────────────────────────────────
// Drawn in a square of `size` centred on `centre`. `col` auto = the text colour; `thickness`
// 0 = the designed weight (size/12).
VG_API void draw_icon(VgDrawList* dl, VgIcon icon, VgVec2 centre, f32 size, VgColor col = k_color_auto, f32 thickness = 0.0f);
VG_API void draw_icon_ex(VgDrawList* dl, VgIcon icon, VgVec2 centre, f32 size, const VgIconParams& p);
VG_API void draw_icon_morph(VgDrawList* dl, VgIconMorph morph, f32 t, VgVec2 centre, f32 size, const VgIconParams& p = VgIconParams());
// Any icon to any other: the old one turns and shrinks away as the new one turns in.
VG_API void draw_icon_transition(VgDrawList* dl, VgIcon from, VgIcon to, f32 t, VgVec2 centre, f32 size, const VgIconParams& p = VgIconParams());

// ── Names and the registry ───────────────────────────────────────────────────
VG_API const char* get_icon_name(VgIcon icon);
VG_API VgIcon   find_icon(const char* name);               // VgIcon::None if unknown
VG_API i32         get_icon_count();                           // built-in + registered
VG_API VgIcon   get_icon_by_index(i32 index);                // for pickers and galleries
// Names match case-insensitively and ignore '_' and '-' ("house-plus" finds HousePlus).
// Registering a built-in's name redraws that built-in everywhere (widgets, font glyphs)
// and returns its id; a null `draw` gives it its own drawing back. Any other name gets a
// new id from VgIcon::UserFirst. Drawings are cached per size: call clear_icon_cache() if
// a callback's drawing changes.
VG_API VgIcon   register_icon(const char* name, VgIconDrawFn draw, void* user_data = nullptr);
// SVG document or bare path data ("M4 4 L20 20 ..." on a 24 grid, stroked 2 wide with round
// caps and joins like the built-in set). Drawn in the icon's colour, weight and style;
// each paint's own opacity is kept.
VG_API VgIcon   register_icon_svg(const char* name, const char* svg_or_path_data);

// ── Widgets ──────────────────────────────────────────────────────────────────
// size 0 = the current font size. col auto = text colour.
VG_API void icon(VgIcon id, f32 size = 0.0f, VgColor col = k_color_auto);
VG_API bool icon_button(std::string_view str_id, VgIcon id, f32 size = 0.0f, const char* tooltip = nullptr);
VG_API bool icon_label_button(VgIcon icon, const char* label, VgVec2 size = {0, 0});
VG_API void icon_text(VgIcon icon, const char* fmt, ...) VG_FMTARGS(2);
// A button whose icon morphs as *state flips (menu/close, play/pause ...). Returns true when clicked.
VG_API bool icon_toggle_button(std::string_view str_id, VgIconMorph morph, bool* state, f32 size = 0.0f);
// An inline icon with a motion preset. `active` drives Pop / DrawOn / Shake.
VG_API void animated_icon(std::string_view str_id, VgIcon id, VgIconMotion motion, f32 size = 0.0f, VgColor col = k_color_auto, bool active = true);

// ── Icons in text ────────────────────────────────────────────────────────────
// Adds the icon set to a font of the atlas as private-use glyphs at U+E000 +
// icon id (built-in and registered icons). Call after adding the font and
// before VgFontAtlas::build(). `font_index` k_icon_font_last = the font added
// last; `size_pixels` 0 = that font's size. The glyphs are rasterized from the
// same vectors at that size, white with coverage in alpha, so text colour
// tints them. Returns the number of glyphs added (0 on failure).
inline constexpr usize k_icon_font_last = static_cast<usize>(-1);
VG_API i32 add_icon_font(VgFontAtlas* atlas, f32 size_pixels = 0.0f, usize font_index = k_icon_font_last,
                         VgIconStyle style = VgIconStyle::Outline);
VG_API u32    get_icon_codepoint(VgIcon icon);
// UTF-8 of the icon's glyph, for building labels at runtime (static storage).
VG_API const char* get_icon_utf8(VgIcon icon);

// ── Cache ────────────────────────────────────────────────────────────────────
VG_API void set_icon_cache_enabled(bool enabled);
VG_API void clear_icon_cache();
VG_API i32  get_icon_cache_size();

} // namespace vg

// Compile-time glyph strings (VG_ICON_SAVE etc.) for labels.
#include "vangui/draw/vg_icons_utf8.h"
