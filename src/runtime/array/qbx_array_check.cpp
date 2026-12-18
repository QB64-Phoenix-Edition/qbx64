// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_array.hpp"

#include <cstdint>

namespace QBX {
    namespace Array {

        int64_t BoundsCheck(int64_t index, int64_t size) {
            if (index < 0 || index >= size) {
                Error::SetPending(Error::Code::SubscriptOutOfRange);
            }
            return index;
        }

    } // namespace Array
} // namespace QBX
