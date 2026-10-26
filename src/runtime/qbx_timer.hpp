#pragma once

#include "qbx_clock.hpp"
#include "qbx_error.hpp"
#include "qbx_signal.hpp"
#include "qbx_uevent.hpp"

#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <thread>
#include <unordered_map>

namespace QBX {
    typedef int64_t (*TimerHandlerPtr)();

    namespace Timer {

        struct State {
            double interval = 0.0;
            TimerHandlerPtr handler = nullptr;
            bool enabled = false;
            bool stopped = false;
            double startTime = 0.0;
        };

        inline uint32_t EventTick = 0;

        struct TimerManager {
            std::mutex mtx;
            std::condition_variable cv;
            std::unordered_map<int64_t, State> timers;
            int64_t nextFreeTimerId = 1;
        };

        inline TimerManager &Manager() {
            static TimerManager m;
            return m;
        }

        inline int64_t AllocateTimer() {
            std::lock_guard<std::mutex> lock(Manager().mtx);
            int64_t id = Manager().nextFreeTimerId++;
            Manager().timers[id] = State{};
            return id;
        }

        inline void FreeTimer(int64_t id) {
            if (id == 0)
                return; // base timer cannot be freed
            std::lock_guard<std::mutex> lock(Manager().mtx);
            Manager().timers.erase(id);
        }

        inline void SetInterval(int64_t id, double seconds) {
            std::lock_guard<std::mutex> lock(Manager().mtx);
            Manager().timers[id].interval = seconds;
            Manager().cv.notify_all();
        }

        inline void SetHandlerAddress(int64_t id, TimerHandlerPtr addr) {
            std::lock_guard<std::mutex> lock(Manager().mtx);
            Manager().timers[id].handler = addr;
        }

        inline void On(int64_t id) {
            std::lock_guard<std::mutex> lock(Manager().mtx);
            auto &s = Manager().timers[id];
            if (!s.enabled) {
                if (!s.stopped) {
                    s.startTime = QBX::Clock::Timer();
                }
                s.enabled = true;
                s.stopped = false;
                Manager().cv.notify_all();
            }
            EventTick = 2000;
        }

        inline void Off(int64_t id) {
            std::lock_guard<std::mutex> lock(Manager().mtx);
            auto &s = Manager().timers[id];
            s.enabled = false;
            s.stopped = false;
            s.startTime = 0.0;
            Manager().cv.notify_all();
        }

        inline void Stop(int64_t id) {
            std::lock_guard<std::mutex> lock(Manager().mtx);
            auto &s = Manager().timers[id];
            s.enabled = false;
            s.stopped = true;
            Manager().cv.notify_all();
        }

        // TryFire must check ALL enabled timers. It returns the handler of the FIRST one that fired.
        inline TimerHandlerPtr TryFire() {
            std::lock_guard<std::mutex> lock(Manager().mtx);
            const double now = QBX::Clock::Timer();
            for (auto &[id, s] : Manager().timers) {
                if (s.enabled && s.interval > 0.0) {
                    if (now - s.startTime >= s.interval) {
                        s.startTime = now;
                        return s.handler;
                    }
                }
            }
            return nullptr;
        }

        // Blocks until either the timer fires or timeoutSeconds elapses.
        // Returns the handler address when the timer fires, or nullptr on timeout.
        inline TimerHandlerPtr WaitForTimer(double timeoutSeconds) {
            if (timeoutSeconds <= 0.0) {
                return nullptr;
            }

            TimerManager &m = Manager();
            std::unique_lock<std::mutex> lock(m.mtx);
            const double deadline = QBX::Clock::Timer() + timeoutSeconds;

            while (true) {
                const double now = QBX::Clock::Timer();
                if (now >= deadline) {
                    return nullptr;
                }

                double minWaitSeconds = deadline - now;
                TimerHandlerPtr firedHandler = nullptr;

                for (auto &[id, s] : m.timers) {
                    if (s.enabled && s.interval > 0.0) {
                        const double elapsed = now - s.startTime;
                        if (elapsed >= s.interval) {
                            s.startTime = now;
                            firedHandler = s.handler;
                            break;
                        }
                        const double waitForThis = s.interval - elapsed;
                        if (waitForThis < minWaitSeconds) {
                            minWaitSeconds = waitForThis;
                        }
                    }
                }

                if (firedHandler) {
                    return firedHandler;
                }

                if (auto sigInv = QBX::Signal::TryFire(); sigInv.handler) {
                    int64_t action = 0;
                    {
                        struct SigGuard {
                            int64_t s;

                            ~SigGuard() {
                                QBX::Signal::EndHandler(s);
                            }
                        } guard{sigInv.sig};

                        action = sigInv.handler();
                    }
                    if (action < 0) {
                        throw QBX::ResumeException(-action);
                    }
                    return nullptr;
                }

                if (auto uevInv = QBX::UEvent::TryFire(); uevInv.handler) {
                    int64_t action = 0;
                    {
                        struct UevGuard {
                            int64_t c;

                            ~UevGuard() {
                                QBX::UEvent::EndHandler(c);
                            }
                        } guard{uevInv.channel};

                        action = uevInv.handler();
                    }
                    if (action < 0) {
                        throw QBX::ResumeException(-action);
                    }
                    return nullptr;
                }

                if (minWaitSeconds <= 0.0) {
                    return nullptr;
                }
                m.cv.wait_for(lock, std::chrono::duration<double>(minWaitSeconds));
            }
        }

        inline void Delay(double seconds) {
            if (seconds <= 0.0) {
                return;
            }
            const double deadline = QBX::Clock::Timer() + seconds;
            while (true) {
                if (auto sigInv = QBX::Signal::TryFire(); sigInv.handler) {
                    int64_t action = 0;
                    {
                        struct SigGuard {
                            int64_t s;

                            ~SigGuard() {
                                QBX::Signal::EndHandler(s);
                            }
                        } guard{sigInv.sig};

                        action = sigInv.handler();
                    }
                    if (action < 0) {
                        throw QBX::ResumeException(-action);
                    }
                }
                if (auto uevInv = QBX::UEvent::TryFire(); uevInv.handler) {
                    int64_t action = 0;
                    {
                        struct UevGuard {
                            int64_t c;

                            ~UevGuard() {
                                QBX::UEvent::EndHandler(c);
                            }
                        } guard{uevInv.channel};

                        action = uevInv.handler();
                    }
                    if (action < 0) {
                        throw QBX::ResumeException(-action);
                    }
                }
                const double remaining = deadline - QBX::Clock::Timer();
                if (remaining <= 0.0) {
                    break;
                }
                TimerHandlerPtr handler = WaitForTimer(remaining);
                if (handler) {
                    int64_t action = handler();
                    if (action < 0) {
                        throw QBX::ResumeException(-action);
                    }
                }
            }
        }

        inline void Sleep(double seconds = 0.0) {
            if (auto sigInv = QBX::Signal::TryFire(); sigInv.handler) {
                int64_t action = 0;
                {
                    struct SigGuard {
                        int64_t s;

                        ~SigGuard() {
                            QBX::Signal::EndHandler(s);
                        }
                    } guard{sigInv.sig};

                    action = sigInv.handler();
                }
                if (action < 0) {
                    throw QBX::ResumeException(-action);
                }
            }
            if (auto uevInv = QBX::UEvent::TryFire(); uevInv.handler) {
                int64_t action = 0;
                {
                    struct UevGuard {
                        int64_t c;

                        ~UevGuard() {
                            QBX::UEvent::EndHandler(c);
                        }
                    } guard{uevInv.channel};

                    action = uevInv.handler();
                }
                if (action < 0) {
                    throw QBX::ResumeException(-action);
                }
            }
            TimerHandlerPtr handler = WaitForTimer(seconds);
            if (handler) {
                int64_t action = handler();
                if (action < 0) {
                    throw QBX::ResumeException(-action);
                }
            }
        }

    } // namespace Timer
} // namespace QBX
