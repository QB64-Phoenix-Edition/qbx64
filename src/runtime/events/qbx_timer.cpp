// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_timer.hpp"
#include "console/qbx_console.hpp"
#include "graphics/qbx_graphics.hpp"
#include "input/qbx_input_state.hpp"
#include "system/qbx_mainloop.hpp"
#include "window/qbx_window.hpp"

#include <algorithm>

namespace QBX {
    namespace Timer {

        namespace {

            bool PollForSleepWakeup() {
                if (Console::IsActive()) {
                    Console::Poll();
                    if (Console::InputWaiting()) {
                        return true;
                    }
                }
                if (Graphics::IsActive() && Window::IsInitialized()) {
                    if (MainLoop::IsMainThread()) {
                        Window::PollEvents();
                        InputState::Poll();
                    } else {
                        MainLoop::RunOnMainThread([]() {
                            Window::PollEvents();
                            InputState::Poll();
                        });
                    }
                    if (Window::IsCloseRequested() || InputState::HasPendingKey()) {
                        return true;
                    }
                } else if (InputState::HasPendingKey()) {
                    return true;
                }
                return false;
            }

        } // namespace

        void Sleep(double seconds) {
            const bool indefinite = (seconds <= 0.0);
            const double deadline = indefinite ? 0.0 : (QBX::Clock::Timer() + seconds);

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
                    return;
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
                    return;
                }

                if (PollForSleepWakeup()) {
                    return;
                }

                double step = 0.015;
                if (!indefinite) {
                    const double remaining = deadline - QBX::Clock::Timer();
                    if (remaining <= 0.0) {
                        return;
                    }
                    step = std::min(step, remaining);
                }

                TimerHandlerPtr handler = WaitForTimer(step);
                if (handler) {
                    int64_t action = handler();
                    if (action < 0) {
                        throw QBX::ResumeException(-action);
                    }
                    return;
                }

                if (PollForSleepWakeup()) {
                    return;
                }
                if (!indefinite && QBX::Clock::Timer() >= deadline) {
                    return;
                }
            }
        }

    } // namespace Timer
} // namespace QBX
