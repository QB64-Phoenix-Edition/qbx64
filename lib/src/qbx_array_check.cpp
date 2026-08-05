#include "qbx64.hpp"

#include <cstdint>

namespace QBC {

    int64_t array_check(int64_t index, int64_t size) {
        if (index < 0 || index >= size) {
            Error_SetPending(Error::SubscriptOutOfRange);
        }
        return index;
    }

} // namespace QBC
