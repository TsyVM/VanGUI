// =============================================================================
// VanGUI 2.0 — worker pool with results delivered on the UI thread
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// The 1.x vangui_thread module (InitThreadPool, Async, AsyncFuture,
// PostToMainThread) as an object instead of process-wide state: a pool belongs
// to whoever creates it and joins its workers when it is destroyed.
//
//     vg::VgThreadPool pool;                               // UI thread, after create_context()
//     pool.async<Image>([path] { return decode(path); },   // worker thread: no vg:: calls here
//                       [&](Image img) { show(img); });    // UI thread, at the next new_frame()
//
//     auto job = pool.async_future<int>([] { return heavy(); });
//     if (job.ready()) vg::text("%d", job.get());           // poll each frame, never blocks
//
// Completion callbacks go through the context's task queue (thread_queue()),
// which new_frame() drains, so they may call any vg:: function. The queue
// handle outlives the context: a job that finishes after the context is gone
// is dropped, not run against freed memory. Work that throws never takes the
// process down: async() swallows the exception, async_future() stores it and
// rethrows from get().
// =============================================================================
#pragma once

#include "vangui/vangui.h"
#include "vangui/util/vg_signals.h"

#include <chrono>
#include <exception>
#include <functional>
#include <future>
#include <memory>
#include <utility>

namespace vg {

class VgThreadPool;

/// Non-blocking future: poll ready() from the UI thread, then get().
template <class T>
class VgFuture {
public:
    using value_type = T;
    VgFuture() = default;
    VgFuture(std::shared_future<T> future, VgThreadPool* pool) : future_(std::move(future)), pool_(pool) {}
    /// True when the worker has produced a result or thrown. Never blocks.
    VG_NODISCARD bool ready() const noexcept {
        return future_.valid() && future_.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
    }
    VG_NODISCARD bool valid() const noexcept { return future_.valid(); }
    /// The result (rethrows what the work threw). Blocks if called before ready().
    decltype(auto) get() const { return future_.get(); }
    /// Runs `on_complete` on the UI thread once the work has finished. Not
    /// called when the work threw.
    template <class F> void then(F on_complete);
private:
    std::shared_future<T> future_;
    VgThreadPool* pool_ = nullptr;
};

class VG_API VgThreadPool {
public:
    /// threads == 0: one per hardware thread (at least 2, at most 64). The
    /// completion queue is the current context's; pass one to use another.
    explicit VgThreadPool(u32 threads = 0, VgTaskQueue main_queue = nullptr);
    /// Finishes the work already queued, then joins the workers.
    ~VgThreadPool();
    VgThreadPool(const VgThreadPool&) = delete;
    VgThreadPool& operator=(const VgThreadPool&) = delete;

    /// Fire-and-forget work on a worker thread. The work must not call vg::
    /// functions. Returns false (and runs nothing) when the pool is shut down,
    /// the work is empty or k_max_pending jobs are already waiting.
    bool async(std::function<void()> work);
    /// Work, then a notification on the UI thread.
    bool async(std::function<void()> work, std::function<void()> on_complete);
    /// Work producing a T, delivered to `on_complete` on the UI thread. When
    /// the work throws, on_complete is not called.
    template <class T>
    bool async(std::function<T()> work, std::function<void(T)> on_complete) {
        if (!work) return false;
        return async([w = std::move(work), c = std::move(on_complete), q = main_queue_]() mutable {
            T result = w();
            if (c) thread_post(q, [c = std::move(c), r = std::make_shared<T>(std::move(result))]() mutable { c(std::move(*r)); });
        });
    }
    /// Work whose result is polled through a VgFuture.
    template <class T>
    VG_NODISCARD VgFuture<T> async_future(std::function<T()> work) {
        auto promise = std::make_shared<std::promise<T>>();
        std::shared_future<T> shared = promise->get_future().share();
        const bool queued = work && async_raw([p = promise, w = std::move(work)]() mutable {
            try {
                if constexpr (std::is_void_v<T>) { w(); p->set_value(); }
                else p->set_value(w());
            } catch (...) { p->set_exception(std::current_exception()); }
        });
        if (!queued) promise->set_exception(std::make_exception_ptr(std::runtime_error("VgThreadPool: job was not accepted")));
        return VgFuture<T>(std::move(shared), this);
    }

    /// Post to the UI thread through this pool's completion queue (any thread).
    void post_to_main(std::function<void()> fn) const { thread_post(main_queue_, std::move(fn)); }
    /// Stops accepting work, finishes what is queued and joins. Idempotent.
    void shutdown();

    VG_NODISCARD bool running() const noexcept;
    VG_NODISCARD i32 size() const noexcept;           // worker threads
    VG_NODISCARD i32 pending() const noexcept;        // jobs waiting or running
    static constexpr usize k_max_pending = 65536;

private:
    template <class> friend class VgFuture;
    bool async_raw(std::function<void()> job);        // runs the job as is (it must not throw)
    struct Impl;
    std::shared_ptr<Impl> impl_;
    VgTaskQueue main_queue_;
};

template <class T>
template <class F>
void VgFuture<T>::then(F on_complete) {
    if (!pool_ || !future_.valid()) return;
    VgThreadPool* pool = pool_;
    (void)pool->async_raw([f = future_, c = std::move(on_complete), q = pool->main_queue_]() mutable {
        f.wait();                                     // on a worker: waiting here is fine
        try {
            if constexpr (std::is_void_v<T>) {
                f.get();
                thread_post(q, [c = std::move(c)]() mutable { c(); });
            } else {
                auto value = std::make_shared<T>(f.get());
                thread_post(q, [c = std::move(c), value]() mutable { c(std::move(*value)); });
            }
        } catch (...) {}                              // the work threw: no completion
    });
}

} // namespace vg
