// =============================================================================
// VanGUI 2.0 — VgVector<T>: int-indexed, bounds-checked dynamic array
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// The 2.0 counterpart of 1.x VanVector: signed sizes and indices (the natural
// type for geometry loops), backed by std::vector so memory is managed, and
// asserting on every out-of-range access in debug builds (1.x did not check).
// =============================================================================
#pragma once

#include "vangui/core/vg_config.h"
#include "vangui/core/vg_types.h"

#include <algorithm>
#include <initializer_list>
#include <utility>
#include <vector>

namespace vg {

template <typename T>
class VgVector {
public:
    using value_type = T;
    using iterator = typename std::vector<T>::iterator;
    using const_iterator = typename std::vector<T>::const_iterator;

    VgVector() = default;
    VgVector(std::initializer_list<T> init) : v_(init) {}
    explicit VgVector(std::vector<T> v) : v_(std::move(v)) {}

    VG_NODISCARD i32 size() const noexcept { return static_cast<i32>(v_.size()); }
    VG_NODISCARD bool empty() const noexcept { return v_.empty(); }
    VG_NODISCARD i32 capacity() const noexcept { return static_cast<i32>(v_.capacity()); }

    T& operator[](i32 i) noexcept {
        VG_ASSERT(i >= 0 && i < size());
        return v_[static_cast<usize>(i)];
    }
    const T& operator[](i32 i) const noexcept {
        VG_ASSERT(i >= 0 && i < size());
        return v_[static_cast<usize>(i)];
    }
    T& back() noexcept { VG_ASSERT(!v_.empty()); return v_.back(); }
    const T& back() const noexcept { VG_ASSERT(!v_.empty()); return v_.back(); }
    T& front() noexcept { VG_ASSERT(!v_.empty()); return v_.front(); }
    const T& front() const noexcept { VG_ASSERT(!v_.empty()); return v_.front(); }

    T* data() noexcept { return v_.data(); }
    const T* data() const noexcept { return v_.data(); }

    void push_back(const T& v) { v_.push_back(v); }
    void push_back(T&& v) { v_.push_back(std::move(v)); }
    template <typename... A> T& emplace_back(A&&... a) { return v_.emplace_back(std::forward<A>(a)...); }
    void pop_back() noexcept { if (!v_.empty()) v_.pop_back(); }
    void resize(i32 n) { v_.resize(n > 0 ? static_cast<usize>(n) : 0u); }
    void resize(i32 n, const T& fill) { v_.resize(n > 0 ? static_cast<usize>(n) : 0u, fill); }
    void reserve(i32 n) { if (n > 0) v_.reserve(static_cast<usize>(n)); }
    void clear() noexcept { v_.clear(); }
    void swap(VgVector& o) noexcept { v_.swap(o.v_); }
    void erase_at(i32 i) { VG_ASSERT(i >= 0 && i < size()); v_.erase(v_.begin() + i); }
    void insert_at(i32 i, const T& v) { VG_ASSERT(i >= 0 && i <= size()); v_.insert(v_.begin() + i, v); }
    VG_NODISCARD bool contains(const T& v) const { return std::find(v_.begin(), v_.end(), v) != v_.end(); }
    VG_NODISCARD i32 index_of(const T& v) const {
        const auto it = std::find(v_.begin(), v_.end(), v);
        return it == v_.end() ? -1 : static_cast<i32>(it - v_.begin());
    }

    iterator begin() noexcept { return v_.begin(); }
    iterator end() noexcept { return v_.end(); }
    const_iterator begin() const noexcept { return v_.begin(); }
    const_iterator end() const noexcept { return v_.end(); }

    VG_NODISCARD std::vector<T>& std() noexcept { return v_; }
    VG_NODISCARD const std::vector<T>& std() const noexcept { return v_; }

    bool operator==(const VgVector&) const = default;

private:
    std::vector<T> v_;
};

} // namespace vg
