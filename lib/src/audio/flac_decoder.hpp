#pragma once

#include <cstdint>
#include <vector>

namespace QBX {
    namespace Audio {

        bool DecodeFlac(const char *filePath, const uint8_t *data, std::size_t size,
                        uint32_t targetSampleRate, uint32_t targetChannels,
                        std::vector<float> &outSamples,
                        uint32_t &outSampleRate, uint32_t &outChannels);

    } // namespace Audio
} // namespace QBX
