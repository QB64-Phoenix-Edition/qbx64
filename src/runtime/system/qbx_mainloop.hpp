#pragma once

#include <atomic>
#include <condition_variable>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <queue>
#include <thread>
#include <type_traits>

namespace QBX {

    class MainLoop {
      public:
        // Capture the calling thread as the main thread. Must be called before
        // any graphics/window functions are used.
        static void Initialize();

        // True when called from the thread that owns the windowing/graphics context.
        static bool IsMainThread();

        // Run the main event loop. Blocks until the BASIC program finishes and the
        // window is closed. Must be called on the main thread.
        static void Run();

        // Called by the BASIC program thread when qbx_main() returns.
        static void NotifyProgramFinished();

        // Queue a task to execute on the main thread. Returns immediately.
        static void Post(std::function<void()> task);

        // Queue a task on the main thread and block until it completes.
        // If called from the main thread, executes synchronously.
        template <typename F> static auto RunOnMainThread(F &&f) -> decltype(f()) {
            if (IsMainThread()) {
                return f();
            }

            using Ret = decltype(f());
            auto promise = std::make_shared<std::promise<Ret>>();
            auto future = promise->get_future();

            Post([promise, f = std::forward<F>(f)]() mutable {
                try {
                    if constexpr (std::is_void_v<Ret>) {
                        f();
                        promise->set_value();
                    } else {
                        promise->set_value(f());
                    }
                } catch (...) {
                    promise->set_exception(std::current_exception());
                }
            });

            return future.get();
        }

      private:
        static std::thread::id s_mainThreadId;
        static std::mutex s_mutex;
        static std::condition_variable s_cv;
        static std::queue<std::function<void()>> s_queue;
        static std::atomic<bool> s_programFinished;
    };

} // namespace QBX
