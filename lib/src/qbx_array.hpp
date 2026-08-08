#pragma once

#include "qbx_error.hpp"

#include <cstdint>

namespace QBX {
    namespace Array {

        int64_t BoundsCheck(int64_t index, int64_t size);

    } // namespace Array
} // namespace QBX
