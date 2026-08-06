#pragma once

#include "qbx_string.hpp"
#include <cstdint>

namespace QBC {

    int32_t func__sndopen(const DString &filename);
    void sub__midisoundbank(const DString &bank, const DString &options = DString());

} // namespace QBC
