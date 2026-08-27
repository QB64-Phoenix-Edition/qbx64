#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace QBX {
    namespace Audio {

        // Decoded audio sample, stored as interleaved float PCM (-1..1)
        // at the engine's sample rate and channel count.
        struct Sample {
            uint32_t sampleRate = 44100;
            uint32_t channels = 2;
            std::vector<float> data;

            uint32_t Frames() const {
                return channels > 0 ? static_cast<uint32_t>(data.size() / channels) : 0;
            }

            double Duration() const {
                return sampleRate > 0 ? static_cast<double>(Frames()) / static_cast<double>(sampleRate) : 0.0;
            }

            // Load from a file path. The format is detected by extension and header.
            bool LoadFromFile(const char *path);

            // Load from memory. 'hint' is an extension like ".wav" used when the
            // format cannot be detected from the header.
            bool LoadFromMemory(const uint8_t *data, std::size_t size, const char *hint);

            // Empty / failed load.
            bool IsEmpty() const {
                return data.empty();
            }
        };

    } // namespace Audio
} // namespace QBX
