// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_signal.hpp"
#include "qbx_timer.hpp"

#include <array>
#include <atomic>
#include <csignal>
#include <mutex>

#ifdef _WIN32
#    define WIN32_LEAN_AND_MEAN
#    ifndef NOMINMAX
#        define NOMINMAX
#    endif
#    include <windows.h>
#else
#    include <signal.h>
#    include <sys/types.h>
#    include <unistd.h>
#endif

namespace QBX {
    namespace Signal {

        namespace {

            struct SignalSlot {
                SignalHandlerPtr handler = nullptr;
                State state = State::Off;
                int64_t pendingCount = 0;
                bool inHandler = false;
            };

            constexpr size_t MaxSignals = 64;

            struct SignalManager {
                std::mutex mtx;
                std::array<SignalSlot, MaxSignals> slots{};
                bool initialized = false;
            };

            SignalManager g_mgr;

#ifndef _WIN32
            volatile std::sig_atomic_t g_posixPending[MaxSignals] = {};
            std::atomic<int> g_anyPosixPending{0};

            void PosixSignalHandler(int signo) {
                int64_t sig = 0;
                switch (signo) {
                case SIGINT:
                    sig = SigIntr;
                    break;
                case SIGPIPE:
                    sig = SigBrokenPipe;
                    break;
                case SIGTERM:
                    sig = SigKillProcess;
                    break;
                case SIGQUIT:
                    sig = SigBreak;
                    break;
#    ifdef SIGUSR1
                case SIGUSR1:
                    sig = SigFlagA;
                    break;
#    endif
#    ifdef SIGUSR2
                case SIGUSR2:
                    sig = SigFlagB;
                    break;
#    endif
#    ifdef SIGHUP
                case SIGHUP:
                    sig = SigFlagC;
                    break;
#    endif
                default:
                    sig = (signo > 0 && signo < static_cast<int>(MaxSignals)) ? signo : 0;
                    break;
                }
                if (sig > 0 && sig < static_cast<int64_t>(MaxSignals)) {
                    g_posixPending[sig] = 1;
                    g_anyPosixPending.store(1, std::memory_order_release);
                }
            }
#else
            BOOL WINAPI Win32ConsoleCtrlHandler(DWORD ctrlType) {
                int64_t sig = 0;
                switch (ctrlType) {
                case CTRL_C_EVENT:
                    sig = SigIntr;
                    break;
                case CTRL_CLOSE_EVENT:
                case CTRL_SHUTDOWN_EVENT:
                    sig = SigKillProcess;
                    break;
                case CTRL_BREAK_EVENT:
                    sig = SigBreak;
                    break;
                case CTRL_LOGOFF_EVENT:
                    sig = SigFlagC;
                    break;
                default:
                    break;
                }
                if (sig != 0 && IsTrapping(sig)) {
                    Trigger(sig);
                    return TRUE;
                }
                return FALSE;
            }
#endif

            void InstallHooks() {
#ifdef _WIN32
                SetConsoleCtrlHandler(Win32ConsoleCtrlHandler, TRUE);
#else
                struct sigaction sa{};
                sa.sa_handler = PosixSignalHandler;
                sigemptyset(&sa.sa_mask);
                sa.sa_flags = SA_RESTART;

                sigaction(SIGINT, &sa, nullptr);
                sigaction(SIGPIPE, &sa, nullptr);
                sigaction(SIGTERM, &sa, nullptr);
                sigaction(SIGQUIT, &sa, nullptr);
#    ifdef SIGUSR1
                sigaction(SIGUSR1, &sa, nullptr);
#    endif
#    ifdef SIGUSR2
                sigaction(SIGUSR2, &sa, nullptr);
#    endif
#    ifdef SIGHUP
                sigaction(SIGHUP, &sa, nullptr);
#    endif
#endif
            }

            void SyncRawSignals() {
#ifndef _WIN32
                if (g_anyPosixPending.load(std::memory_order_acquire)) {
                    g_anyPosixPending.store(0, std::memory_order_release);
                    for (size_t s = 1; s < MaxSignals; ++s) {
                        if (g_posixPending[s]) {
                            g_posixPending[s] = 0;
                            Trigger(static_cast<int64_t>(s));
                        }
                    }
                }
#endif
            }

        } // namespace

        void Initialize() {
            std::lock_guard<std::mutex> lock(g_mgr.mtx);
            if (!g_mgr.initialized) {
                g_mgr.initialized = true;
                InstallHooks();
            }
        }

        void SetHandlerAddress(int64_t sig, SignalHandlerPtr handler) {
            Initialize();
            if (sig < 1 || sig >= static_cast<int64_t>(MaxSignals)) {
                return;
            }
            std::lock_guard<std::mutex> lock(g_mgr.mtx);
            g_mgr.slots[sig].handler = handler;
            if (!handler) {
                g_mgr.slots[sig].state = State::Off;
                g_mgr.slots[sig].pendingCount = 0;
                g_mgr.slots[sig].inHandler = false;
            }
        }

        void On(int64_t sig) {
            Initialize();
            std::lock_guard<std::mutex> lock(g_mgr.mtx);
            if (sig == 0) {
                for (size_t s = 1; s < MaxSignals; ++s) {
                    if (g_mgr.slots[s].handler) {
                        g_mgr.slots[s].state = State::On;
                    }
                }
            } else if (sig > 0 && sig < static_cast<int64_t>(MaxSignals)) {
                g_mgr.slots[sig].state = State::On;
            }
            Timer::EventTick = 2000;
            Timer::Manager().cv.notify_all();
        }

        void Off(int64_t sig) {
            Initialize();
            std::lock_guard<std::mutex> lock(g_mgr.mtx);
            if (sig == 0) {
                for (size_t s = 1; s < MaxSignals; ++s) {
                    g_mgr.slots[s].state = State::Off;
                    g_mgr.slots[s].pendingCount = 0;
                }
            } else if (sig > 0 && sig < static_cast<int64_t>(MaxSignals)) {
                g_mgr.slots[sig].state = State::Off;
                g_mgr.slots[sig].pendingCount = 0;
            }
        }

        void Stop(int64_t sig) {
            Initialize();
            std::lock_guard<std::mutex> lock(g_mgr.mtx);
            if (sig == 0) {
                for (size_t s = 1; s < MaxSignals; ++s) {
                    if (g_mgr.slots[s].handler) {
                        g_mgr.slots[s].state = State::Stop;
                    }
                }
            } else if (sig > 0 && sig < static_cast<int64_t>(MaxSignals)) {
                g_mgr.slots[sig].state = State::Stop;
            }
        }

        void Trigger(int64_t sig) {
            if (sig < 1 || sig >= static_cast<int64_t>(MaxSignals)) {
                return;
            }
            {
                std::lock_guard<std::mutex> lock(g_mgr.mtx);
                auto &slot = g_mgr.slots[sig];
                // Events occurring while trapping is OFF are ignored.
                if (slot.state != State::Off) {
                    slot.pendingCount++;
                }
            }
            Timer::EventTick = 2000;
            Timer::Manager().cv.notify_all();
        }

        void Raise(int64_t sig, int64_t pid) {
            if (sig < 1 || sig >= static_cast<int64_t>(MaxSignals)) {
                return;
            }
            if (pid == 0) {
                Trigger(sig);
                return;
            }

#ifdef _WIN32
            if (sig == SigIntr || sig == SigBreak) {
                DWORD eventType = (sig == SigIntr) ? CTRL_C_EVENT : CTRL_BREAK_EVENT;
                GenerateConsoleCtrlEvent(eventType, static_cast<DWORD>(pid));
            } else {
                // In-process or fallback
                Trigger(sig);
            }
#else
            int os_sig = 0;
            switch (sig) {
            case SigIntr:
                os_sig = SIGINT;
                break;
            case SigBrokenPipe:
                os_sig = SIGPIPE;
                break;
            case SigKillProcess:
                os_sig = SIGTERM;
                break;
            case SigBreak:
                os_sig = SIGQUIT;
                break;
#    ifdef SIGUSR1
            case SigFlagA:
                os_sig = SIGUSR1;
                break;
#    endif
#    ifdef SIGUSR2
            case SigFlagB:
                os_sig = SIGUSR2;
                break;
#    endif
#    ifdef SIGHUP
            case SigFlagC:
                os_sig = SIGHUP;
                break;
#    endif
            default:
                os_sig = static_cast<int>(sig);
                break;
            }
            if (os_sig > 0) {
                kill(static_cast<pid_t>(pid), os_sig);
            }
#endif
        }

        Invocation TryFire() {
            SyncRawSignals();

            std::lock_guard<std::mutex> lock(g_mgr.mtx);
            for (size_t s = 1; s < MaxSignals; ++s) {
                auto &slot = g_mgr.slots[s];
                if (slot.pendingCount > 0 && slot.state == State::On && !slot.inHandler && slot.handler) {
                    slot.pendingCount--;
                    slot.inHandler = true;
                    return Invocation{slot.handler, static_cast<int64_t>(s)};
                }
            }
            return Invocation{nullptr, 0};
        }

        void EndHandler(int64_t sig) {
            if (sig < 1 || sig >= static_cast<int64_t>(MaxSignals)) {
                return;
            }
            std::lock_guard<std::mutex> lock(g_mgr.mtx);
            auto &slot = g_mgr.slots[sig];
            slot.inHandler = false;
            // The RETURN from the trapping routine automatically executes a
            // SIGNAL(n%) ON statement unless an explicit SIGNAL(n%) OFF was
            // performed inside the routine.
            if (slot.state != State::Off) {
                slot.state = State::On;
            }
        }

        bool IsTrapping(int64_t sig) {
            if (sig < 1 || sig >= static_cast<int64_t>(MaxSignals)) {
                return false;
            }
            std::lock_guard<std::mutex> lock(g_mgr.mtx);
            return g_mgr.slots[sig].handler != nullptr && g_mgr.slots[sig].state != State::Off;
        }

    } // namespace Signal
} // namespace QBX
