// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "mp3_decoder.hpp"
#include "resample.hpp"

#define DR_MP3_IMPLEMENTATION
#include "dr_mp3.h"

#include <algorithm>
#include <cstring>
#include <fstream>

namespace QBX {
    namespace Audio {

        bool DecodeMp3(const char *filePath, const uint8_t *data, std::size_t size, uint32_t targetSampleRate, uint32_t targetChannels,
                       std::vector<float> &outSamples, uint32_t &outSampleRate, uint32_t &outChannels) {
            outSampleRate = targetSampleRate;
            outChannels = targetChannels;
            outSamples.clear();

            std::vector<uint8_t> fileData;
            if (filePath) {
                std::ifstream file(filePath, std::ios::binary);
                if (!file) {
                    return false;
                }
                file.seekg(0, std::ios::end);
                const std::streamoff fileSize = file.tellg();
                file.seekg(0, std::ios::beg);
                if (fileSize <= 0) {
                    return false;
                }
                fileData.resize(static_cast<std::size_t>(fileSize));
                file.read(reinterpret_cast<char *>(fileData.data()), fileSize);
                if (!file) {
                    return false;
                }
                data = fileData.data();
                size = fileData.size();
            }

            if (!data || size == 0) {
                return false;
            }

            drmp3_config config{};
            drmp3_uint64 totalFrames = 0;
            float *frames = drmp3_open_memory_and_read_pcm_frames_f32(data, size, &config, &totalFrames, nullptr);
            if (!frames) {
                return false;
            }

            const uint32_t srcSampleRate = config.sampleRate;
            const uint32_t srcChannels = config.channels;
            const std::size_t totalSamples = static_cast<std::size_t>(totalFrames) * srcChannels;

            std::vector<float> rawSamples;
            rawSamples.resize(totalSamples);
            std::memcpy(rawSamples.data(), frames, totalSamples * sizeof(float));
            drmp3_free(frames, nullptr);

            if (rawSamples.empty()) {
                return false;
            }

            if (srcSampleRate == targetSampleRate && srcChannels == targetChannels) {
                outSamples = std::move(rawSamples);
            } else {
                Resample(rawSamples, outSamples, srcChannels, targetChannels, srcSampleRate, targetSampleRate);
            }

            return !outSamples.empty();
        }

    } // namespace Audio
} // namespace QBX
