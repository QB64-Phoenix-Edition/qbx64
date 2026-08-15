#pragma once

#include "qbx_clock.hpp"

#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <thread>

namespace QBX {
    namespace Timer {

        struct State {
            double interval = 0.0;
            void* handler = nullptr;
            bool enabled = false;
            bool stopped = false;
            double startTime = 0.0;
            std::mutex mtx;
            std::condition_variable cv;
        };

        inline State &S() {
            static State s;
            return s;
        }

        inline void SetInterval(double seconds) {
            std::lock_guard<std::mutex> lock(S().mtx);
            S().interval = seconds;
            S().cv.notify_all();
        }

        inline void SetHandlerAddress(void* addr) {
            std::lock_guard<std::mutex> lock(S().mtx);
            S().handler = addr;
        }

        inline void On() {
            std::lock_guard<std::mutex> lock(S().mtx);
            if (!S().enabled) {
                if (!S().stopped) {
                    S().startTime = QBX::Clock::Timer();
                }
                S().enabled = true;
                S().stopped = false;
                S().cv.notify_all();
            }
        }

        inline void Off() {
            std::lock_guard<std::mutex> lock(S().mtx);
            S().enabled = false;
            S().stopped = false;
            S().startTime = 0.0;
            S().cv.notify_all();
        }

        inline void Stop() {
            std::lock_guard<std::mutex> lock(S().mtx);
            S().enabled = false;
            S().stopped = true;
            S().cv.notify_all();
        }

        // Returns the handler address if the timer is enabled and its interval
        // has elapsed, resetting the start time for the next interval.  Returns
        // nullptr otherwise.
        inline void* TryFire() {
            std::lock_guard<std::mutex> lock(S().mtx);
            if (!S().enabled || S().interval <= 0.0) {
                return nullptr;
            }
            const double now = QBX::Clock::Timer();
            if (now - S().startTime >= S().interval) {
                S().startTime = now;
                return S().handler;
            }
            return nullptr;
        }

        // Blocks until either the timer fires or timeoutSeconds elapses.
        // Returns the handler address when the timer fires, or nullptr on timeout.
        inline void* WaitForTimer(double timeoutSeconds) {
            if (timeoutSeconds <= 0.0) {
                return nullptr;
            }

            State &s = S();
            std::unique_lock<std::mutex> lock(s.mtx);
            const double deadline = QBX::Clock::Timer() + timeoutSeconds;

            while (true) {
                const double now = QBX::Clock::Timer();
                if (now >= deadline) {
                    return nullptr;
                }

                if (s.enabled && s.interval > 0.0) {
                    const double elapsed = now - s.startTime;
                    if (elapsed >= s.interval) {
                        s.startTime = now;
                        return s.handler;
                    }
                    const double waitSeconds = std::min(s.interval - elapsed, deadline - now);
                    if (waitSeconds <= 0.0) {
                        return nullptr;
                    }
                    s.cv.wait_for(lock, std::chrono::duration<double>(waitSeconds));
                } else {
                    const double waitSeconds = deadline - now;
                    if (waitSeconds <= 0.0) {
                        return nullptr;
                    }
                    s.cv.wait_for(lock, std::chrono::duration<double>(waitSeconds));
                }
            }
        }

    } // namespace Timer
} // namespace QBX
