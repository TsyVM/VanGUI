// =============================================================================
// VanGUI 2.0 — Allocator Concept & Default Allocator
// Copyright (c) 2026 TeamVanilla. All rights reserved.
// =============================================================================
#pragma once

#include "vg_config.h"
#include "vg_types.h"

#include <concepts>
#include <cstdlib>
#include <memory>
#include <new>
#include <utility>

namespace vg {

// ---------------------------------------------------------------------------
// Allocator concept — any type satisfying this can replace the default.
// No macros. No raw malloc/free in user code. Type-safe, RAII-friendly.
// ---------------------------------------------------------------------------
template <typename T>
concept VgAllocatorConcept = requires(T alloc, usize n, void* p, std::align_val_t align) {
    { alloc.allocate(n) }               -> std::same_as<void*>;
    { alloc.deallocate(p, n) }          -> std::same_as<void>;
    { alloc.allocate_aligned(n, align) } -> std::same_as<void*>;
};

// ---------------------------------------------------------------------------
// Default allocator — aligned, checked, production-safe.
// Uses aligned_alloc / _aligned_malloc with null-checking.
// ---------------------------------------------------------------------------
class VgDefaultAllocator {
public:
    VG_NODISCARD void* allocate(usize bytes) {
        if (bytes == 0) return nullptr;
        void* ptr = std::malloc(bytes);
        if (!ptr) throw std::bad_alloc{};
        return ptr;
    }

    void deallocate(void* ptr, VG_UNUSED usize bytes) noexcept {
        std::free(ptr);
    }

    VG_NODISCARD void* allocate_aligned(usize bytes, std::align_val_t alignment) {
        if (bytes == 0) return nullptr;
        auto align = static_cast<usize>(alignment);
        // Ensure bytes is a multiple of alignment (required by some platforms)
        usize aligned_bytes = (bytes + align - 1) & ~(align - 1);
#if VG_PLATFORM_WIN
        void* ptr = _aligned_malloc(aligned_bytes, align);
#else
        // posix_memalign rather than aligned_alloc: Android only has
        // aligned_alloc from API 28 and macOS from 10.15. It needs a
        // power-of-two alignment of at least sizeof(void*).
        if (align < sizeof(void*)) align = sizeof(void*);
        void* ptr = nullptr;
        if (posix_memalign(&ptr, align, aligned_bytes) != 0) ptr = nullptr;
#endif
        if (!ptr) throw std::bad_alloc{};
        return ptr;
    }

    void deallocate_aligned(void* ptr, VG_UNUSED usize bytes) noexcept {
#if VG_PLATFORM_WIN
        _aligned_free(ptr);
#else
        std::free(ptr);
#endif
    }
};

static_assert(VgAllocatorConcept<VgDefaultAllocator>,
              "VgDefaultAllocator must satisfy VgAllocatorConcept");

// ---------------------------------------------------------------------------
// Typed allocator wrapper — makes unique_ptr/shared_ptr with a VgAllocator.
// ---------------------------------------------------------------------------
template <typename T, VgAllocatorConcept Alloc = VgDefaultAllocator>
class VgTypedAllocator {
public:
    explicit VgTypedAllocator(Alloc& alloc) noexcept : alloc_(&alloc) {}

    template <typename... Args>
    VG_NODISCARD std::unique_ptr<T, void(*)(T*)> make_unique(Args&&... args) {
        void* raw = alloc_->allocate(sizeof(T));
        T* obj = new (raw) T(std::forward<Args>(args)...);
        auto* a = alloc_;
        return std::unique_ptr<T, void(*)(T*)>(obj, [a](T* p) {
            if (p) {
                p->~T();
                a->deallocate(p, sizeof(T));
            }
        });
    }

private:
    Alloc* alloc_;
};

} // namespace vg
