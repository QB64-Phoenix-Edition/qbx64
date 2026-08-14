#pragma once

#include <cstdint>
#include <vector>

namespace QBX {
    namespace Audio {

        // Decode a WAV file (file or memory) into interleaved float PCM.
        // On success, 'outSamples' is filled with 'channels' interleaved floats
        // resampled to 'targetSampleRate' and 'targetChannels'. 'outSampleRate' and
        // 'outChannels' are set to the requested target values.
        bool DecodeWav(const char *filePath, const uint8_t *data, std::size_t size,
                       uint32_t targetSampleRate, uint32_t targetChannels,
                       std::vector<float> &outSamples,
                       uint32_t &outSampleRate, uint32_t &outChannels);

    } // namespace Audio
} // namespace QBX
