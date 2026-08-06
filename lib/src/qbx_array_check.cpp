#include "qbx_array.hpp"

#include <cstdint>

namespace QBC {
    namespace Array {

        int64_t BoundsCheck(int64_t index, int64_t size) {
            if (index < 0 || index >= size) {
                Error::SetPending(static_cast<int32_t>(Error::SubscriptOutOfRange));
            }
            return index;
        }

    } // namespace Array
} // namespace QBC
