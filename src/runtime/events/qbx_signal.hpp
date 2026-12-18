#pragma once

#include "diagnostics/qbx_error.hpp"

#include <cstdint>

namespace QBX {
    typedef int64_t (*SignalHandlerPtr)();

    namespace Signal {

        enum class State : uint8_t { Off = 0, On = 1, Stop = 2 };

        // Standard signal numbers (PDS 7.1 / Modern OS mapped):
        // 1 = SIGINT / Ctrl+C
        // 2 = SIGPIPE / Broken pipe
        // 3 = SIGTERM / Termination / Window Close
        // 4 = SIGBREAK / Ctrl+Break / SIGQUIT
        // 5 = Process Flag A / SIGUSR1
        // 6 = Process Flag B / SIGUSR2
        // 7 = Process Flag C / SIGHUP / Logoff
        constexpr int64_t SigIntr = 1;
        constexpr int64_t SigBrokenPipe = 2;
        constexpr int64_t SigKillProcess = 3;
        constexpr int64_t SigBreak = 4;
        constexpr int64_t SigFlagA = 5;
        constexpr int64_t SigFlagB = 6;
        constexpr int64_t SigFlagC = 7;

        struct Invocation {
            SignalHandlerPtr handler = nullptr;
            int64_t sig = 0;
        };

        void Initialize();
        void SetHandlerAddress(int64_t sig, SignalHandlerPtr handler);
        void On(int64_t sig = 0);
        void Off(int64_t sig = 0);
        void Stop(int64_t sig = 0);
        void Trigger(int64_t sig);
        void Raise(int64_t sig, int64_t pid = 0);
        Invocation TryFire();
        void EndHandler(int64_t sig);
        bool IsTrapping(int64_t sig);

    } // namespace Signal
} // namespace QBX
