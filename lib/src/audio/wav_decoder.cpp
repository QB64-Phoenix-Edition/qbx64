#include "wav_decoder.hpp"
#include "resample.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <vector>

namespace QBX {
    namespace Audio {

        namespace {

            struct WavHeader {
                uint16_t audioFormat = 0;
                uint16_t numChannels = 0;
                uint32_t sampleRate = 0;
                uint32_t byteRate = 0;
                uint16_t blockAlign = 0;
                uint16_t bitsPerSample = 0;
            };

            uint16_t ReadU16LE(const uint8_t *p) {
                return static_cast<uint16_t>(p[0]) |
                       (static_cast<uint16_t>(p[1]) << 8);
            }

            uint32_t ReadU32LE(const uint8_t *p) {
                return static_cast<uint32_t>(p[0]) |
                       (static_cast<uint32_t>(p[1]) << 8) |
                       (static_cast<uint32_t>(p[2]) << 16) |
                       (static_cast<uint32_t>(p[3]) << 24);
            }

            int32_t SignExtend(uint32_t value, int bits) {
                if (bits >= 32) {
                    return static_cast<int32_t>(value);
                }
                const uint32_t mask = 1u << (bits - 1);
                if (value & mask) {
                    return static_cast<int32_t>(value | (~0u << bits));
                }
                return static_cast<int32_t>(value);
            }

            float SampleToFloat(const uint8_t *src, int bits, bool isFloat) {
                if (isFloat) {
                    // 32-bit IEEE float little-endian
                    if (bits == 32) {
                        float value = 0.0f;
                        std::memcpy(&value, src, sizeof(float));
                        return value;
                    }
                    return 0.0f;
                }

                switch (bits) {
                case 8:
                    return (static_cast<float>(*src) - 128.0f) / 128.0f;
                case 16: {
                    int32_t v = SignExtend(ReadU16LE(src), 16);
                    return static_cast<float>(v) / 32768.0f;
                }
                case 24: {
                    uint32_t raw = static_cast<uint32_t>(src[0]) |
                                   (static_cast<uint32_t>(src[1]) << 8) |
                                   (static_cast<uint32_t>(src[2]) << 16);
                    int32_t v = SignExtend(raw, 24);
                    return static_cast<float>(v) / 8388608.0f;
                }
                case 32: {
                    int32_t v = static_cast<int32_t>(ReadU32LE(src));
                    return static_cast<float>(v) / 2147483648.0f;
                }
                default:
                    return 0.0f;
                }
            }

            bool DecodeWavImpl(const uint8_t *data, std::size_t size,
                               uint32_t targetSampleRate, uint32_t targetChannels,
                               std::vector<float> &outSamples) {
                if (size < 44) {
                    return false;
                }

                if (data[0] != 'R' || data[1] != 'I' || data[2] != 'F' || data[3] != 'F') {
                    return false;
                }

                if (data[8] != 'W' || data[9] != 'A' || data[10] != 'V' || data[11] != 'E') {
                    return false;
                }

                WavHeader header{};
                std::size_t offset = 12;
                std::size_t dataOffset = 0;
                std::size_t dataSize = 0;

                while (offset + 8 <= size) {
                    char chunkId[5] = {0};
                    std::memcpy(chunkId, data + offset, 4);
                    const uint32_t chunkSize = ReadU32LE(data + offset + 4);
                    const std::size_t chunkStart = offset + 8;

                    if (std::strncmp(chunkId, "fmt ", 4) == 0 && chunkSize >= 16 && chunkStart + 16 <= size) {
                        header.audioFormat = ReadU16LE(data + chunkStart);
                        header.numChannels = ReadU16LE(data + chunkStart + 2);
                        header.sampleRate = ReadU32LE(data + chunkStart + 4);
                        header.byteRate = ReadU32LE(data + chunkStart + 8);
                        header.blockAlign = ReadU16LE(data + chunkStart + 12);
                        header.bitsPerSample = ReadU16LE(data + chunkStart + 14);
                    } else if (std::strncmp(chunkId, "data", 4) == 0) {
                        dataOffset = chunkStart;
                        dataSize = chunkSize;
                    }

                    offset = chunkStart + chunkSize;
                    // Pad to word boundary
                    if (chunkSize & 1) {
                        ++offset;
                    }
                }

                if (dataOffset == 0 || dataSize == 0 || header.numChannels == 0 ||
                    header.bitsPerSample == 0 || header.sampleRate == 0) {
                    return false;
                }

                // Supported formats: PCM (1) and IEEE float (3)
                bool isFloat = (header.audioFormat == 3);
                if (header.audioFormat != 1 && header.audioFormat != 3) {
                    return false;
                }

                const uint32_t bytesPerSample = header.bitsPerSample / 8;
                const uint32_t frameSize = header.blockAlign;
                const uint32_t totalFrames = static_cast<uint32_t>(dataSize / frameSize);

                std::vector<float> rawSamples;
                rawSamples.reserve(static_cast<std::size_t>(totalFrames) * header.numChannels);

                for (uint32_t f = 0; f < totalFrames; ++f) {
                    const std::size_t frameOffset = dataOffset + static_cast<std::size_t>(f) * frameSize;
                    for (uint32_t ch = 0; ch < header.numChannels; ++ch) {
                        const std::size_t sampleOffset = frameOffset + static_cast<std::size_t>(ch) * bytesPerSample;
                        rawSamples.push_back(SampleToFloat(data + sampleOffset, header.bitsPerSample, isFloat));
                    }
                }

                if (header.sampleRate == targetSampleRate && header.numChannels == targetChannels) {
                    outSamples = std::move(rawSamples);
                } else {
                    Resample(rawSamples, outSamples, header.numChannels, targetChannels, header.sampleRate, targetSampleRate);
                }

                return !outSamples.empty();
            }

        } // namespace

        bool DecodeWav(const char *filePath, const uint8_t *data, std::size_t size,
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

            if (!DecodeWavImpl(data, size, targetSampleRate, targetChannels, outSamples)) {
                return false;
            }

            return !outSamples.empty();
        }

    } // namespace Audio
} // namespace QBX
