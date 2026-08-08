#pragma once

#include "qbx_string.hpp"
#include <cstdint>

namespace QBX {
    namespace Audio {

        int64_t Open(const DString &filename);
        void LoadMidiSoundBank(const DString &bank, const DString &options = DString());

    } // namespace Audio
} // namespace QBX
