// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "input/qbx_input_state.hpp"
#include "qbx_system.hpp"
#include "window/qbx_window.hpp"

#include <atomic>
#include <cstdint>

namespace QBX {
    namespace System {

        namespace {

            std::atomic<int32_t> g_exitBits{0};
            bool g_exitEnabled = false;

        } // namespace

        int64_t Exit() {
            g_exitEnabled = true;
            int32_t bits = g_exitBits.exchange(0);
            return static_cast<int64_t>(bits);
        }

        bool CheckExit() {
            int bit = 0;
            if (Window::IsCloseRequested()) {
                bit |= 1;
            }
            if (bit != 0) {
                if (g_exitEnabled) {
                    g_exitBits.fetch_or(bit);
                    return false;
                }
                return true;
            }
            return false;
        }

    } // namespace System
} // namespace QBX
