#pragma once

#include "qbx.hpp"
#include "qbx_string.hpp"
#include <cstdint>

namespace QBX {
    namespace Audio {

        int64_t Open(const DString &source, const DString &mode = DString());
        float Len(int32_t handle);
        int64_t New(int64_t frames, int32_t channels, int32_t bits, int64_t sampleRate);
        type_mem_block MemSound(int32_t handle, int32_t targetChannel);
        void Close(int32_t handle);
        void LoadMidiSoundBank(const DString &bank, const DString &options = DString());

    } // namespace Audio
} // namespace QBX
