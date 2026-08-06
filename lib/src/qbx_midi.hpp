#pragma once

#include "qbx_string.hpp"
#include <cstdint>

namespace QBC {
    namespace Audio {

        int32_t Open(const DString &filename);
        void LoadMidiSoundBank(const DString &bank, const DString &options = DString());

    } // namespace Audio
} // namespace QBC
