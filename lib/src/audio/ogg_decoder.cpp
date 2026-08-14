#include "ogg_decoder.hpp"
#include "resample.hpp"

extern "C" {
#include "stb_vorbis.c"
}

#include <cstring>
#include <fstream>
#include <vector>

namespace QBX {
    namespace Audio {

        bool DecodeOgg(const char *filePath, const uint8_t *data, std::size_t size,
                       uint32_t targetSampleRate, uint32_t targetChannels,
                       std::vector<float> &outSamples,
                       uint32_t &outSampleRate, uint32_t &outChannels) {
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

            int err = 0;
            stb_vorbis *v = nullptr;
            if (filePath) {
                v = stb_vorbis_open_filename(filePath, &err, nullptr);
            } else {
                v = stb_vorbis_open_memory(data, static_cast<int>(size), &err, nullptr);
            }
            if (!v) {
                return false;
            }

            stb_vorbis_info info = stb_vorbis_get_info(v);
            const uint32_t srcChannels = static_cast<uint32_t>(info.channels);
            const uint32_t srcSampleRate = static_cast<uint32_t>(info.sample_rate);
            const uint32_t totalFrames = static_cast<uint32_t>(stb_vorbis_stream_length_in_samples(v));

            std::vector<float> rawSamples;
            if (totalFrames > 0) {
                rawSamples.resize(static_cast<std::size_t>(totalFrames) * srcChannels);
                const uint32_t framesRead = static_cast<uint32_t>(
                    stb_vorbis_get_samples_float_interleaved(v, static_cast<int>(srcChannels),
                                                              rawSamples.data(),
                                                              static_cast<int>(rawSamples.size())));
                rawSamples.resize(static_cast<std::size_t>(framesRead) * srcChannels);
            } else {
                // No stream length available; decode in chunks.
                constexpr uint32_t ChunkFrames = 4096;
                std::vector<float> chunk(static_cast<std::size_t>(ChunkFrames) * srcChannels);
                for (;;) {
                    const uint32_t read = static_cast<uint32_t>(
                        stb_vorbis_get_samples_float_interleaved(v, static_cast<int>(srcChannels),
                                                                  chunk.data(),
                                                                  static_cast<int>(chunk.size())));
                    if (read == 0) {
                        break;
                    }
                    rawSamples.insert(rawSamples.end(), chunk.begin(), chunk.begin() + static_cast<std::ptrdiff_t>(read) * srcChannels);
                }
            }

            stb_vorbis_close(v);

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
