#pragma once

#include "diagnostics/qbx_error.hpp"

#include <cstdint>

namespace QBX {
    typedef int64_t (*UEventHandlerPtr)();

    namespace UEvent {

        enum class State : uint8_t { Off = 0, On = 1, Stop = 2 };

        struct Invocation {
            UEventHandlerPtr handler = nullptr;
            int64_t channel = 0;
        };

        void Initialize();
        void SetHandlerAddress(int64_t channel, UEventHandlerPtr handler);
        void On(int64_t channel = 0);
        void Off(int64_t channel = 0);
        void Stop(int64_t channel = 0);
        void Trigger(int64_t channel = 1);
        Invocation TryFire();
        void EndHandler(int64_t channel);
        bool HasPending();

    } // namespace UEvent
} // namespace QBX

extern "C" {
void SetUEvent(int64_t channel = 1);
void QBX_SetUEvent(int64_t channel);
}
