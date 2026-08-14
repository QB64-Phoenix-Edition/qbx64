#pragma once

#include <algorithm>
#include <cstdint>
#include <vector>

namespace QBX {
    namespace Audio {

        // Linear resample of interleaved float PCM. The input is assumed to be
        // 'srcChannels' interleaved at 'srcRate'; the output is written to 'dst'
        // as 'dstChannels' interleaved at 'dstRate'. Channels above the input
        // count are zero-filled; mono input is duplicated to stereo.
        inline void Resample(const std::vector<float> &src, std::vector<float> &dst,
                             uint32_t srcChannels, uint32_t dstChannels,
                             uint32_t srcRate, uint32_t dstRate) {
            const uint32_t srcFrames = srcChannels > 0 ? static_cast<uint32_t>(src.size() / srcChannels) : 0;
            const uint32_t dstFrames = srcRate == 0
                                         ? 0
                                         : static_cast<uint32_t>(static_cast<uint64_t>(srcFrames) * dstRate / srcRate);

            dst.resize(static_cast<std::size_t>(dstFrames) * dstChannels);
            if (dst.empty()) {
                return;
            }

            const float scale = static_cast<float>(srcRate) / static_cast<float>(dstRate);
            const uint32_t outCh = std::min<uint32_t>(srcChannels, dstChannels);

            for (uint32_t i = 0; i < dstFrames; ++i) {
                const float srcPos = static_cast<float>(i) * scale;
                const uint32_t srcIndex = static_cast<uint32_t>(srcPos);
                const float frac = srcPos - static_cast<float>(srcIndex);
                const uint32_t srcIndex2 = std::min<uint32_t>(srcIndex + 1, srcFrames > 0 ? srcFrames - 1 : 0);

                for (uint32_t ch = 0; ch < dstChannels; ++ch) {
                    if (ch < outCh) {
                        const float s1 = src[static_cast<std::size_t>(srcIndex) * srcChannels + ch];
                        const float s2 = src[static_cast<std::size_t>(srcIndex2) * srcChannels + ch];
                        dst[static_cast<std::size_t>(i) * dstChannels + ch] = s1 + (s2 - s1) * frac;
                    } else if (srcChannels == 1 && dstChannels == 2 && ch == 1) {
                        const float s1 = src[static_cast<std::size_t>(srcIndex) * srcChannels];
                        const float s2 = src[static_cast<std::size_t>(srcIndex2) * srcChannels];
                        dst[static_cast<std::size_t>(i) * dstChannels + ch] = s1 + (s2 - s1) * frac;
                    } else {
                        dst[static_cast<std::size_t>(i) * dstChannels + ch] = 0.0f;
                    }
                }
            }
        }

    } // namespace Audio
} // namespace QBX
