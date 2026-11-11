// =============================================================================
// VanGUI 2.0 — vg::expected (std::expected, with a fallback for toolchains
// whose standard library does not expose <expected> yet, e.g. Clang 18 with
// libstdc++ 13). Only the subset VanGUI uses is provided by the fallback.
// =============================================================================
#pragma once

#include <version>

#if defined(__cpp_lib_expected) && __cpp_lib_expected >= 202202L
#include <expected>
namespace vg {
template <typename T, typename E> using expected = std::expected<T, E>;
template <typename E> using unexpected = std::unexpected<E>;
} // namespace vg
#else
#include <new>
#include <type_traits>
#include <utility>
namespace vg {

template <typename E>
class unexpected {
public:
    constexpr explicit unexpected(E e) noexcept(std::is_nothrow_move_constructible_v<E>) : err_(std::move(e)) {}
    constexpr const E& error() const& noexcept { return err_; }
private:
    E err_;
};
template <typename E> unexpected(E) -> unexpected<E>;

template <typename T, typename E>
class expected {
public:
    using value_type = T;
    using error_type = E;
    constexpr expected() requires std::is_default_constructible_v<T> : has_(true) { ::new (&val_) T(); }
    constexpr expected(const T& v) : has_(true) { ::new (&val_) T(v); }
    constexpr expected(T&& v) : has_(true) { ::new (&val_) T(std::move(v)); }
    template <typename G> constexpr expected(const unexpected<G>& u) : has_(false) { ::new (&err_) E(u.error()); }
    expected(const expected& o) : has_(o.has_) { if (has_) ::new (&val_) T(o.val_); else ::new (&err_) E(o.err_); }
    expected(expected&& o) noexcept : has_(o.has_) { if (has_) ::new (&val_) T(std::move(o.val_)); else ::new (&err_) E(std::move(o.err_)); }
    expected& operator=(expected o) noexcept { this->~expected(); ::new (this) expected(std::move(o)); return *this; }
    ~expected() { if (has_) val_.~T(); else err_.~E(); }
    constexpr bool has_value() const noexcept { return has_; }
    constexpr explicit operator bool() const noexcept { return has_; }
    constexpr T& value() & { return val_; }
    constexpr const T& value() const& { return val_; }
    constexpr T& operator*() & noexcept { return val_; }
    constexpr const T& operator*() const& noexcept { return val_; }
    constexpr T* operator->() noexcept { return &val_; }
    constexpr const T* operator->() const noexcept { return &val_; }
    constexpr const E& error() const& noexcept { return err_; }
    template <typename U> constexpr T value_or(U&& d) const& { return has_ ? val_ : static_cast<T>(std::forward<U>(d)); }
private:
    bool has_;
    union { T val_; E err_; };
};

template <typename E>
class expected<void, E> {
public:
    constexpr expected() noexcept : has_(true), err_() {}
    template <typename G> constexpr expected(const unexpected<G>& u) : has_(false), err_(u.error()) {}
    constexpr bool has_value() const noexcept { return has_; }
    constexpr explicit operator bool() const noexcept { return has_; }
    constexpr const E& error() const& noexcept { return err_; }
private:
    bool has_;
    E err_;
};

} // namespace vg
#endif
