// =============================================================================
// VanGUI 2.0 — value-type helpers ported from 1.x (header only)
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
//   VgUndoStack<T>, VgCommandStack     1.x vangui_undo
//   VgConnection, VgSignal<Args...>    1.x vangui_signals (typed signals)
//   VgExitTracker<T, N>, stagger_delay 1.x vangui_anim
//   VgStringCatalog                    1.x vangui_i18n
//   VgReflector, inspect(), VG_REFLECT 1.x vangui_reflect
//   format_relative_time_since         1.x vangui_format
//   VgSettings                         1.x vangui_settings (VanSettings)
//   VgOnceUponAFrame, VgTextBuffer     1.x core helpers
//
// These objects are owned by the application, so they hold no context state.
// The named signals / context undo stack in vg_signals.h are the per-context
// counterparts and stay as they are.
// =============================================================================
#pragma once

#include "vangui/vangui.h"
#include "vangui/anim/vg_anim.h"
#include "vangui/util/vg_signals.h"

#include <algorithm>
#include <array>
#include <cstdarg>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace vg {

// ---------------------------------------------------------------------------
// Undo / redo
// ---------------------------------------------------------------------------

/// Snapshot undo: record() the value before each edit, undo()/redo() swap it
/// with the current one. Bounded: the oldest snapshot is dropped at capacity.
template <class T>
class VgUndoStack {
public:
    explicit VgUndoStack(usize capacity = 128) : cap_(capacity ? capacity : 1) {}

    void record(const T& current) {
        past_.push_back(current);
        if (past_.size() > cap_) past_.erase(past_.begin());
        future_.clear();
    }
    bool undo(T& current) {
        if (past_.empty()) return false;
        future_.push_back(current);
        if (future_.size() > cap_) future_.erase(future_.begin());
        current = std::move(past_.back());
        past_.pop_back();
        return true;
    }
    bool redo(T& current) {
        if (future_.empty()) return false;
        past_.push_back(current);
        if (past_.size() > cap_) past_.erase(past_.begin());
        current = std::move(future_.back());
        future_.pop_back();
        return true;
    }
    VG_NODISCARD bool can_undo() const noexcept { return !past_.empty(); }
    VG_NODISCARD bool can_redo() const noexcept { return !future_.empty(); }
    VG_NODISCARD usize undo_count() const noexcept { return past_.size(); }
    VG_NODISCARD usize redo_count() const noexcept { return future_.size(); }
    VG_NODISCARD usize capacity() const noexcept { return cap_; }
    void clear() { past_.clear(); future_.clear(); }

private:
    std::vector<T> past_, future_;
    usize          cap_;
};

/// Command undo: perform(do, undo) runs `do` now and remembers both halves.
/// A command that calls back into the same stack while it runs is ignored
/// (it would otherwise invalidate the entry being executed).
class VgCommandStack {
public:
    explicit VgCommandStack(usize capacity = 256) : cap_(capacity ? capacity : 1) {}

    void perform(std::function<void()> do_fn, std::function<void()> undo_fn) {
        if (busy_) return;
        {
            const Busy guard(busy_);
            if (do_fn) do_fn();
        }
        past_.push_back(Cmd{std::move(undo_fn), std::move(do_fn)});
        if (past_.size() > cap_) past_.erase(past_.begin());
        future_.clear();
    }
    bool undo() {
        if (busy_ || past_.empty()) return false;
        Cmd c = std::move(past_.back());
        past_.pop_back();
        {
            const Busy guard(busy_);
            if (c.undo) c.undo();
        }
        future_.push_back(std::move(c));
        return true;
    }
    bool redo() {
        if (busy_ || future_.empty()) return false;
        Cmd c = std::move(future_.back());
        future_.pop_back();
        {
            const Busy guard(busy_);
            if (c.redo) c.redo();
        }
        past_.push_back(std::move(c));
        return true;
    }
    VG_NODISCARD bool can_undo() const noexcept { return !past_.empty(); }
    VG_NODISCARD bool can_redo() const noexcept { return !future_.empty(); }
    VG_NODISCARD usize undo_count() const noexcept { return past_.size(); }
    VG_NODISCARD usize redo_count() const noexcept { return future_.size(); }
    void clear() { if (!busy_) { past_.clear(); future_.clear(); } }

private:
    struct Cmd { std::function<void()> undo, redo; };
    struct Busy {
        explicit Busy(bool& flag) : flag_(flag) { flag_ = true; }
        ~Busy() { flag_ = false; }
        Busy(const Busy&) = delete;
        Busy& operator=(const Busy&) = delete;
        bool& flag_;
    };
    std::vector<Cmd> past_, future_;
    usize            cap_;
    bool             busy_ = false;
};

// ---------------------------------------------------------------------------
// Typed signals
// ---------------------------------------------------------------------------

/// RAII handle of one slot: disconnects when destroyed. Move-only.
class VgConnection {
public:
    VgConnection() = default;
    explicit VgConnection(std::function<void()> disconnector)
        : disc_(std::move(disconnector)), connected_(true) {}
    VgConnection(VgConnection&& o) noexcept { steal(std::move(o)); }
    VgConnection& operator=(VgConnection&& o) noexcept {
        if (this != &o) { disconnect(); steal(std::move(o)); }
        return *this;
    }
    VgConnection(const VgConnection&) = delete;
    VgConnection& operator=(const VgConnection&) = delete;
    ~VgConnection() { disconnect(); }

    void disconnect() noexcept {
        if (connected_ && disc_) disc_();
        connected_ = false;
        disc_ = nullptr;
    }
    /// Keep the slot connected for the signal's lifetime (drop the handle).
    void release() noexcept { connected_ = false; disc_ = nullptr; }
    VG_NODISCARD bool connected() const noexcept { return connected_; }

private:
    void steal(VgConnection&& o) noexcept {
        disc_ = std::move(o.disc_);
        connected_ = o.connected_;
        o.connected_ = false;
        o.disc_ = nullptr;
    }
    std::function<void()> disc_;
    bool                  connected_ = false;
};

namespace detail {
/// How deep signal handlers are nested on this thread (a slot that emits the
/// signal it is connected to would otherwise recurse until the stack ends).
inline i32& signal_emit_depth() noexcept {
    thread_local i32 depth = 0;
    return depth;
}
inline constexpr i32 k_signal_max_depth = 32;
} // namespace detail

/// A thread-safe typed signal. Slots run on the emitting thread; use
/// connect_queued() to have a slot run on the UI thread at the next new_frame().
template <class... Args>
class VgSignal {
public:
    using SlotFn = std::function<void(Args...)>;
    static constexpr usize k_max_slots = 4096;

    VgSignal() : impl_(std::make_shared<Impl>()) {}
    VgSignal(const VgSignal&) = delete;
    VgSignal& operator=(const VgSignal&) = delete;
    VgSignal(VgSignal&&) noexcept = default;
    VgSignal& operator=(VgSignal&&) noexcept = default;

    /// An empty slot, a moved-from signal or a full signal gives a
    /// disconnected handle.
    VG_NODISCARD VgConnection connect(SlotFn slot) {
        if (!impl_ || !slot) return VgConnection();
        u64 id = 0;
        {
            const std::scoped_lock lock(impl_->mutex);
            if (impl_->slots.size() >= k_max_slots) return VgConnection();
            id = impl_->next++;
            impl_->slots.push_back(Slot{id, std::move(slot), true});
        }
        std::weak_ptr<Impl> weak = impl_;
        return VgConnection([weak, id]() noexcept {
            if (const std::shared_ptr<Impl> s = weak.lock()) {
                const std::scoped_lock lock(s->mutex);
                for (Slot& sl : s->slots)
                    if (sl.id == id) { sl.live = false; break; }
            }
        });
    }

    /// The slot runs on the UI thread of the context that is current now
    /// (through its task queue), whichever thread emits.
    VG_NODISCARD VgConnection connect_queued(SlotFn slot) {
        if (!slot) return VgConnection();
        VgTaskQueue queue = thread_queue();
        return connect([fn = std::move(slot), queue = std::move(queue)](Args... args) {
            thread_post(queue, [fn, args...]() mutable { fn(args...); });
        });
    }

    void emit(Args... args) const {
        if (!impl_) return;
        i32& depth = detail::signal_emit_depth();
        if (depth >= detail::k_signal_max_depth) return;
        std::vector<SlotFn> live;
        {
            const std::scoped_lock lock(impl_->mutex);
            live.reserve(impl_->slots.size());
            for (const Slot& sl : impl_->slots)
                if (sl.live) live.push_back(sl.fn);
            std::erase_if(impl_->slots, [](const Slot& s) { return !s.live; });
        }
        struct Depth {
            explicit Depth(i32& d) : d_(d) { ++d_; }
            ~Depth() { --d_; }
            Depth(const Depth&) = delete;
            Depth& operator=(const Depth&) = delete;
            i32& d_;
        };
        const Depth guard(depth);
        for (SlotFn& fn : live) fn(args...);
    }
    void operator()(Args... args) const { emit(args...); }

    void disconnect_all() noexcept {
        if (!impl_) return;
        const std::scoped_lock lock(impl_->mutex);
        impl_->slots.clear();
    }
    VG_NODISCARD usize slot_count() const noexcept {
        if (!impl_) return 0;
        const std::scoped_lock lock(impl_->mutex);
        usize n = 0;
        for (const Slot& s : impl_->slots) n += s.live ? 1u : 0u;
        return n;
    }

private:
    struct Slot { u64 id; SlotFn fn; bool live; };
    struct Impl {
        std::vector<Slot>  slots;
        u64                next = 1;
        mutable std::mutex mutex;
    };
    std::shared_ptr<Impl> impl_;
};

// ---------------------------------------------------------------------------
// Animation helpers
// ---------------------------------------------------------------------------
namespace anim {

// Declared here as well: vg_anim.h includes vangui.h, which reaches this
// header before vg_anim.h has declared them.
VG_API VG_NODISCARD f32 get_anim_delta_time();
VG_API VG_NODISCARD f32 scaled_fade_duration(f32 seconds, bool unscaled);
VG_API void keep_animating();

/// Delay of the `index`-th item of a staggered entrance: index * step, capped
/// so a long list never waits longer than `max_total` for its last row.
VG_NODISCARD inline f32 stagger_delay(i32 index, f32 step = 0.03f, f32 max_total = 0.35f) noexcept {
    if (index <= 0 || !(step > 0.0f) || !(max_total > 0.0f)) return 0.0f;
    const f32 d = static_cast<f32>(index) * step;
    return d < max_total ? d : max_total;
}

/// Keeps drawing items after the caller stops submitting them, so a deleted
/// list row can fade out:
///
///     static vg::anim::VgExitTracker<Row, 32> exits;
///     exits.begin();
///     for (Row& r : rows) { exits.present(vg::get_id(r.name), r); draw_row(r, 1.0f); }
///     exits.for_each_exiting([](const Row& r, f32 fade) { draw_row(r, fade); });
///
/// Fixed capacity, no heap. When full, the oldest exiting item is dropped; if
/// every slot is still present the new item is simply not tracked.
template <typename T, i32 Capacity = 32>
class VgExitTracker {
    static_assert(Capacity > 0, "VgExitTracker needs room for at least one item");
public:
    f32 duration = 0.18f;

    void begin() noexcept { ++frame_; }

    void present(VgID key, const T& value) {
        Slot* s = find(key);
        if (!s) s = alloc(key);
        if (!s) return;
        s->value = value;
        s->seen = frame_;
        s->fade = 1.0f;
    }

    template <typename Fn>
    void for_each_exiting(Fn&& fn) {
        const f32 dt = get_anim_delta_time();
        const f32 dur = scaled_fade_duration(duration, false);
        for (i32 i = 0; i < count_;) {
            Slot& s = slots_[static_cast<usize>(i)];
            if (s.seen != frame_) {
                s.fade = (dur > 0.0f && dt >= 0.0f) ? s.fade - dt / dur : 0.0f;
                if (!(s.fade > 0.0f)) {                    // also catches NaN
                    slots_[static_cast<usize>(i)] = std::move(slots_[static_cast<usize>(--count_)]);
                    continue;
                }
                keep_animating();
                fn(static_cast<const T&>(s.value), s.fade);
            }
            ++i;
        }
    }

    VG_NODISCARD i32 exiting_count() const noexcept {
        i32 n = 0;
        for (i32 i = 0; i < count_; ++i) n += slots_[static_cast<usize>(i)].seen != frame_ ? 1 : 0;
        return n;
    }
    VG_NODISCARD i32 size() const noexcept { return count_; }
    void clear() noexcept { count_ = 0; }

private:
    struct Slot {
        VgID key = VgID::None;
        T    value{};
        u64  seen = 0;
        f32  fade = 1.0f;
    };
    Slot* find(VgID key) noexcept {
        for (i32 i = 0; i < count_; ++i)
            if (slots_[static_cast<usize>(i)].key == key) return &slots_[static_cast<usize>(i)];
        return nullptr;
    }
    Slot* alloc(VgID key) {
        if (count_ < Capacity) {
            Slot& s = slots_[static_cast<usize>(count_++)];
            s = Slot{};
            s.key = key;
            return &s;
        }
        // Full: recycle the exiting item that has faded the most.
        Slot* victim = nullptr;
        for (i32 i = 0; i < count_; ++i) {
            Slot& s = slots_[static_cast<usize>(i)];
            if (s.seen != frame_ && (!victim || s.fade < victim->fade)) victim = &s;
        }
        if (victim) { *victim = Slot{}; victim->key = key; }
        return victim;
    }
    std::array<Slot, static_cast<usize>(Capacity)> slots_{};
    i32 count_ = 0;
    u64 frame_ = 0;
};

} // namespace anim

// ---------------------------------------------------------------------------
// String catalog (1.x VanStringCatalog): an app-owned key -> text table.
// The per-context, per-locale catalogs are i18n_add() / tr() in vg_i18n.h.
// ---------------------------------------------------------------------------
class VgStringCatalog {
public:
    static constexpr usize k_max_entries = 1u << 20;

    void set(std::string_view key, std::string_view value) {
        for (auto& kv : kv_)
            if (kv.first == key) { kv.second.assign(value); return; }
        if (kv_.size() < k_max_entries) kv_.emplace_back(std::string(key), std::string(value));
    }
    /// The translation, or the key itself when there is none.
    VG_NODISCARD std::string_view tr(std::string_view key) const noexcept {
        for (const auto& kv : kv_)
            if (kv.first == key) return kv.second;
        return key;
    }
    VG_NODISCARD bool has(std::string_view key) const noexcept {
        for (const auto& kv : kv_)
            if (kv.first == key) return true;
        return false;
    }
    VG_NODISCARD usize size() const noexcept { return kv_.size(); }
    void clear() noexcept { kv_.clear(); }

    /// "key = value" lines; blank lines and lines starting with ';' or '#'
    /// are skipped. Returns how many entries were set.
    i32 load_from_memory(std::string_view text) {
        i32 added = 0;
        usize pos = 0;
        while (pos <= text.size()) {
            usize eol = text.find('\n', pos);
            if (eol == std::string_view::npos) eol = text.size();
            const std::string_view line = trim(text.substr(pos, eol - pos));
            pos = eol + 1;
            if (line.empty() || line.front() == ';' || line.front() == '#') continue;
            const usize eq = line.find('=');
            if (eq == std::string_view::npos) continue;
            const std::string_view key = trim(line.substr(0, eq));
            if (key.empty()) continue;
            set(key, trim(line.substr(eq + 1)));
            ++added;
        }
        return added;
    }

private:
    static std::string_view trim(std::string_view s) noexcept {
        const usize a = s.find_first_not_of(" \t\r\n");
        if (a == std::string_view::npos) return {};
        const usize b = s.find_last_not_of(" \t\r\n");
        return s.substr(a, b - a + 1);
    }
    std::vector<std::pair<std::string, std::string>> kv_;
};

// ---------------------------------------------------------------------------
// Reflection editor (1.x van::Reflector)
//
//     struct Light { float intensity; int samples; bool on; vg::VgVec4 color; };
//     void vg_describe(Light& o, vg::VgReflector& r) {
//         r.field("Intensity", o.intensity).range(0, 10).tooltip("lumens");
//         r.field("Samples", o.samples).range(1, 64);
//         r.field("On", o.on);
//         r.field("Color", o.color);
//     }
//     if (vg::inspect("Light", light)) mark_dirty();
//
// Each field() returns a builder; the widget is drawn when the builder goes
// out of scope (the end of the statement).
// ---------------------------------------------------------------------------
class VgReflector;

namespace detail {
struct VgFieldBase {
    VgReflector* r = nullptr;
    const char*  label = "";
    const char*  tip = nullptr;
    bool         readonly = false;
    bool         drawn = false;

    VgFieldBase(VgReflector* rr, const char* l) noexcept : r(rr), label(l ? l : "") {}
    VgFieldBase(VgFieldBase&& o) noexcept
        : r(o.r), label(o.label), tip(o.tip), readonly(o.readonly), drawn(o.drawn) { o.drawn = true; }
    VgFieldBase(const VgFieldBase&) = delete;
    VgFieldBase& operator=(const VgFieldBase&) = delete;
    VgFieldBase& operator=(VgFieldBase&&) = delete;

protected:
    ~VgFieldBase() = default;
    void begin_field() const { if (readonly) begin_disabled(); }
    inline void end_field(bool changed) const;
};
} // namespace detail

class VgReflector {
public:
    bool changed = false;

    struct FieldF : detail::VgFieldBase {
        f32* v; f32 mn = 0, mx = 0, spd = 1.0f; char fmt[24] = "%.3f";
        FieldF(VgReflector* r, const char* l, f32* p) noexcept : VgFieldBase(r, l), v(p) {}
        FieldF(FieldF&&) noexcept = default;
        FieldF&& range(f32 a, f32 b) && noexcept { mn = a; mx = b; return std::move(*this); }
        FieldF&& speed(f32 s) && noexcept { spd = s; return std::move(*this); }
        /// Shown after the number, e.g. suffix(" ms"). '%' is not allowed in it.
        FieldF&& suffix(const char* s) && noexcept {
            const std::string_view sv = s ? s : "";
            if (sv.find('%') == std::string_view::npos) std::snprintf(fmt, sizeof fmt, "%%.2f%.*s", 16, s ? s : "");
            return std::move(*this);
        }
        FieldF&& tooltip(const char* t) && noexcept { tip = t; return std::move(*this); }
        FieldF&& read_only() && noexcept { readonly = true; return std::move(*this); }
        ~FieldF() {
            if (drawn || !v) return;
            drawn = true;
            begin_field();
            const bool ch = (mx > mn) ? slider_float(label, v, mn, mx, fmt) : drag_float(label, v, spd, 0.0f, 0.0f, fmt);
            end_field(ch);
        }
    };
    struct FieldI : detail::VgFieldBase {
        i32* v; i32 mn = 0, mx = 0; f32 spd = 1.0f;
        FieldI(VgReflector* r, const char* l, i32* p) noexcept : VgFieldBase(r, l), v(p) {}
        FieldI(FieldI&&) noexcept = default;
        FieldI&& range(i32 a, i32 b) && noexcept { mn = a; mx = b; return std::move(*this); }
        FieldI&& speed(f32 s) && noexcept { spd = s; return std::move(*this); }
        FieldI&& tooltip(const char* t) && noexcept { tip = t; return std::move(*this); }
        FieldI&& read_only() && noexcept { readonly = true; return std::move(*this); }
        ~FieldI() {
            if (drawn || !v) return;
            drawn = true;
            begin_field();
            const bool ch = (mx > mn) ? slider_int(label, v, mn, mx) : drag_int(label, v, spd);
            end_field(ch);
        }
    };
    struct FieldB : detail::VgFieldBase {
        bool* v;
        FieldB(VgReflector* r, const char* l, bool* p) noexcept : VgFieldBase(r, l), v(p) {}
        FieldB(FieldB&&) noexcept = default;
        FieldB&& tooltip(const char* t) && noexcept { tip = t; return std::move(*this); }
        FieldB&& read_only() && noexcept { readonly = true; return std::move(*this); }
        ~FieldB() {
            if (drawn || !v) return;
            drawn = true;
            begin_field();
            const bool ch = checkbox(label, v);
            end_field(ch);
        }
    };
    struct FieldC : detail::VgFieldBase {
        VgVec4* v;
        FieldC(VgReflector* r, const char* l, VgVec4* p) noexcept : VgFieldBase(r, l), v(p) {}
        FieldC(FieldC&&) noexcept = default;
        FieldC&& tooltip(const char* t) && noexcept { tip = t; return std::move(*this); }
        FieldC&& read_only() && noexcept { readonly = true; return std::move(*this); }
        ~FieldC() {
            if (drawn || !v) return;
            drawn = true;
            begin_field();
            f32 c[4] = {v->x, v->y, v->z, v->w};
            const bool ch = color_edit4(label, c);
            if (ch) *v = VgVec4{c[0], c[1], c[2], c[3]};
            end_field(ch);
        }
    };
    struct FieldS : detail::VgFieldBase {
        std::string* v;
        FieldS(VgReflector* r, const char* l, std::string* p) noexcept : VgFieldBase(r, l), v(p) {}
        FieldS(FieldS&&) noexcept = default;
        FieldS&& tooltip(const char* t) && noexcept { tip = t; return std::move(*this); }
        FieldS&& read_only() && noexcept { readonly = true; return std::move(*this); }
        ~FieldS() {
            if (drawn || !v) return;
            drawn = true;
            begin_field();
            const bool ch = input_text(label, *v);
            end_field(ch);
        }
    };

    FieldF field(const char* label, f32& v) noexcept { return FieldF(this, label, &v); }
    FieldI field(const char* label, i32& v) noexcept { return FieldI(this, label, &v); }
    FieldB field(const char* label, bool& v) noexcept { return FieldB(this, label, &v); }
    FieldC field(const char* label, VgVec4& v) noexcept { return FieldC(this, label, &v); }
    FieldS field(const char* label, std::string& v) noexcept { return FieldS(this, label, &v); }

    void separator(const char* heading = nullptr) {
        if (heading && *heading) separator_text(heading);
        else vg::separator();
    }
};

inline void detail::VgFieldBase::end_field(bool was_changed) const {
    if (tip && *tip && is_item_hovered()) set_tooltip("%s", tip);
    if (readonly) end_disabled();
    if (was_changed && r) r->changed = true;
}

/// Builds an editor for `obj`. True when a field changed this frame. Needs a
/// `void vg_describe(T&, vg::VgReflector&)` reachable by ADL.
template <class T>
bool inspect(const char* title, T& obj) {
    VgReflector r;
    if (title && *title) separator_text(title);
    vg_describe(obj, r);
    return r.changed;
}

// ---------------------------------------------------------------------------
// Settings object (1.x VanSettings): an app-owned key/value store with typed
// accessors, INI text and optional two-way binding to variables.
//
//     vg::VgSettings cfg;
//     cfg.bind("audio.volume", &volume);
//     cfg.bind("video.vsync", &vsync);
//     if (cfg.load("settings.ini")) cfg.pull();     // file -> variables
//     ...
//     cfg.push();                                   // variables -> store
//     (void)cfg.save("settings.ini");
//
// "[section]" headers prefix the keys that follow with "section.". Parsing is
// bounded (1 MiB, 65536 keys) and numbers that do not parse fall back to the
// default. The per-context store is settings_set() / settings_get().
// ---------------------------------------------------------------------------
class VgSettings {
public:
    static constexpr usize k_max_bytes = 1u << 20;
    static constexpr usize k_max_entries = 65536;
    static constexpr usize k_max_bindings = 4096;

    void set(std::string_view key, std::string_view value) {
        if (key.empty()) return;
        for (auto& kv : kv_)
            if (kv.first == key) { kv.second.assign(value); return; }
        if (kv_.size() < k_max_entries) kv_.emplace_back(std::string(key), std::string(value));
    }
    VG_NODISCARD std::string_view get(std::string_view key, std::string_view fallback = {}) const noexcept {
        for (const auto& kv : kv_)
            if (kv.first == key) return kv.second;
        return fallback;
    }
    VG_NODISCARD bool has(std::string_view key) const noexcept {
        for (const auto& kv : kv_)
            if (kv.first == key) return true;
        return false;
    }
    VG_NODISCARD usize size() const noexcept { return kv_.size(); }
    void clear() noexcept { kv_.clear(); }

    void set_int(std::string_view key, i32 v) { set(key, std::to_string(v)); }
    void set_float(std::string_view key, f32 v) {
        char b[48];
        const int n = std::snprintf(b, sizeof b, "%g", static_cast<f64>(v));
        if (n > 0) set(key, std::string_view(b, std::min(static_cast<usize>(n), sizeof b - 1)));
    }
    void set_bool(std::string_view key, bool v) { set(key, v ? "true" : "false"); }
    void set_color(std::string_view key, VgVec4 c) {
        char b[160];
        const int n = std::snprintf(b, sizeof b, "%g,%g,%g,%g", static_cast<f64>(c.x), static_cast<f64>(c.y),
                                    static_cast<f64>(c.z), static_cast<f64>(c.w));
        if (n > 0) set(key, std::string_view(b, std::min(static_cast<usize>(n), sizeof b - 1)));
    }
    VG_NODISCARD i32 get_int(std::string_view key, i32 fallback = 0) const noexcept {
        return has(key) ? string_to_int(get(key), fallback) : fallback;
    }
    VG_NODISCARD f32 get_float(std::string_view key, f32 fallback = 0.0f) const noexcept {
        if (!has(key)) return fallback;
        const f32 v = string_to_float(get(key), fallback);
        return v == v ? v : fallback;                      // NaN in the file: keep the default
    }
    VG_NODISCARD bool get_bool(std::string_view key, bool fallback = false) const noexcept {
        if (!has(key)) return fallback;
        const std::string_view v = get(key);
        return !v.empty() && (v[0] == '1' || v[0] == 't' || v[0] == 'T' || v[0] == 'y' || v[0] == 'Y');
    }
    VG_NODISCARD VgVec4 get_color(std::string_view key, VgVec4 fallback = VgVec4{0, 0, 0, 1}) const {
        if (!has(key)) return fallback;
        f32* const out[4] = {&fallback.x, &fallback.y, &fallback.z, &fallback.w};
        std::string_view rest = get(key);
        for (usize i = 0; i < 4 && !rest.empty(); ++i) {
            const usize comma = rest.find(',');
            const f32 v = string_to_float(trim(rest.substr(0, comma)), *out[i]);
            if (v == v) *out[i] = v;
            if (comma == std::string_view::npos) break;
            rest.remove_prefix(comma + 1);
        }
        return fallback;
    }

    /// Replaces the store with the INI text. False (store unchanged) when the
    /// text is larger than k_max_bytes.
    bool parse(std::string_view text) {
        if (text.size() > k_max_bytes) return false;
        kv_.clear();
        std::string section;
        usize pos = 0;
        while (pos <= text.size()) {
            usize eol = text.find('\n', pos);
            if (eol == std::string_view::npos) eol = text.size();
            const std::string_view line = trim(text.substr(pos, eol - pos));
            pos = eol + 1;
            if (line.empty() || line.front() == ';' || line.front() == '#') continue;
            if (line.front() == '[' && line.back() == ']') { section.assign(line.substr(1, line.size() - 2)); continue; }
            const usize eq = line.find('=');
            if (eq == std::string_view::npos) continue;
            const std::string_view key = trim(line.substr(0, eq));
            if (key.empty()) continue;
            if (section.empty()) set(key, trim(line.substr(eq + 1)));
            else set(section + "." + std::string(key), trim(line.substr(eq + 1)));
        }
        return true;
    }
    VG_NODISCARD std::string dump() const {
        std::string out;
        for (const auto& kv : kv_) { out += kv.first; out += " = "; out += kv.second; out += "\n"; }
        return out;
    }
    bool load(const char* path) {
        if (!path || !*path) return false;
        std::ifstream in(path, std::ios::binary | std::ios::ate);
        if (!in) return false;
        const std::streamoff size = in.tellg();
        if (size < 0 || static_cast<u64>(size) > k_max_bytes) return false;
        std::string buf(static_cast<usize>(size), '\0');
        in.seekg(0);
        in.read(buf.data(), static_cast<std::streamsize>(buf.size()));
        buf.resize(static_cast<usize>(std::max<std::streamsize>(in.gcount(), 0)));
        return parse(buf);
    }
    VG_NODISCARD bool save(const char* path) const {
        if (!path || !*path) return false;
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        if (!out) return false;
        const std::string text = dump();
        out.write(text.data(), static_cast<std::streamsize>(text.size()));
        out.flush();
        return out.good();
    }

    /// The bound variables must outlive the settings object (or be dropped
    /// with clear_bindings() first).
    void bind(std::string_view key, i32* p) { add(key, Kind::Int, p); }
    void bind(std::string_view key, f32* p) { add(key, Kind::Float, p); }
    void bind(std::string_view key, bool* p) { add(key, Kind::Bool, p); }
    void bind(std::string_view key, VgVec4* p) { add(key, Kind::Color, p); }
    void clear_bindings() noexcept { binds_.clear(); }
    /// Store -> variables (a key that is missing leaves its variable alone).
    void pull() {
        for (const Bind& b : binds_) {
            switch (b.kind) {
                case Kind::Int:   *static_cast<i32*>(b.ptr) = get_int(b.key, *static_cast<i32*>(b.ptr)); break;
                case Kind::Float: *static_cast<f32*>(b.ptr) = get_float(b.key, *static_cast<f32*>(b.ptr)); break;
                case Kind::Bool:  *static_cast<bool*>(b.ptr) = get_bool(b.key, *static_cast<bool*>(b.ptr)); break;
                case Kind::Color: *static_cast<VgVec4*>(b.ptr) = get_color(b.key, *static_cast<VgVec4*>(b.ptr)); break;
            }
        }
    }
    /// Variables -> store.
    void push() {
        for (const Bind& b : binds_) {
            switch (b.kind) {
                case Kind::Int:   set_int(b.key, *static_cast<const i32*>(b.ptr)); break;
                case Kind::Float: set_float(b.key, *static_cast<const f32*>(b.ptr)); break;
                case Kind::Bool:  set_bool(b.key, *static_cast<const bool*>(b.ptr)); break;
                case Kind::Color: set_color(b.key, *static_cast<const VgVec4*>(b.ptr)); break;
            }
        }
    }

private:
    enum class Kind : u8 { Int, Float, Bool, Color };
    struct Bind { std::string key; Kind kind; void* ptr; };
    void add(std::string_view key, Kind kind, void* ptr) {
        if (key.empty() || !ptr || binds_.size() >= k_max_bindings) return;
        binds_.push_back({std::string(key), kind, ptr});
    }
    static std::string_view trim(std::string_view s) noexcept {
        const usize a = s.find_first_not_of(" \t\r\n");
        if (a == std::string_view::npos) return {};
        const usize b = s.find_last_not_of(" \t\r\n");
        return s.substr(a, b - a + 1);
    }
    std::vector<std::pair<std::string, std::string>> kv_;
    std::vector<Bind> binds_;
};

// ---------------------------------------------------------------------------
// Small 1.x helpers
// ---------------------------------------------------------------------------

/// True the first time it is tested in a frame, false for the rest of it
/// (1.x VanGuiOnceUponAFrame):
///     static vg::VgOnceUponAFrame once;
///     if (once) vg::text("shown once per frame, however often this runs");
struct VgOnceUponAFrame {
    explicit operator bool() const noexcept {
        if (!get_current_context()) return false;
        const u64 frame = get_frame_count();
        if (seen_ && frame_ == frame) return false;
        seen_ = true;
        frame_ = frame;
        return true;
    }
private:
    mutable u64  frame_ = 0;
    mutable bool seen_ = false;
};

/// A growable text buffer with printf-style appends (1.x VanGuiTextBuffer).
/// Appends stop at k_max_bytes, so a log that is never cleared stays bounded.
class VgTextBuffer {
public:
    static constexpr usize k_max_bytes = 64u << 20;

    VG_NODISCARD const char* c_str() const noexcept { return buf_.c_str(); }
    VG_NODISCARD std::string_view view() const noexcept { return buf_; }
    VG_NODISCARD usize size() const noexcept { return buf_.size(); }
    VG_NODISCARD bool empty() const noexcept { return buf_.empty(); }
    void clear() noexcept { buf_.clear(); }
    void reserve(usize capacity) { buf_.reserve(std::min(capacity, k_max_bytes)); }
    void append(std::string_view text) {
        if (buf_.size() >= k_max_bytes) return;
        buf_.append(text.substr(0, k_max_bytes - buf_.size()));
    }
    void appendf(const char* fmt, ...) VG_FMTARGS(2) {
        va_list args;
        va_start(args, fmt);
        appendfv(fmt, args);
        va_end(args);
    }
    void appendfv(const char* fmt, va_list args) {
        if (!fmt) return;
        va_list probe;
        va_copy(probe, args);
        const int needed = std::vsnprintf(nullptr, 0, fmt, probe);
        va_end(probe);
        if (needed <= 0) return;
        std::string piece(static_cast<usize>(needed) + 1, '\0');
        va_list again;
        va_copy(again, args);
        (void)std::vsnprintf(piece.data(), piece.size(), fmt, again);
        va_end(again);
        piece.resize(static_cast<usize>(needed));
        append(piece);
    }

private:
    std::string buf_;
};

// ---------------------------------------------------------------------------
// Formatting
// ---------------------------------------------------------------------------

/// format_relative_time() of a wall-clock time against `now` (default: the
/// current time): "5 min ago", "yesterday", "in 3 days".
VG_NODISCARD inline std::string format_relative_time_since(std::time_t when, std::time_t now = std::time(nullptr)) {
    return format_relative_time(std::difftime(now, when));
}

} // namespace vg

// One r.field() per listed member (no ranges or tooltips; write vg_describe by
// hand for those).
#define VG_REFLECT_BEGIN(T) inline void vg_describe(T& o, ::vg::VgReflector& r) {
#define VG_FIELD(member, label) r.field(label, o.member);
#define VG_GROUP(label) r.separator(label);
#define VG_REFLECT_END() }
