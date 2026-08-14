#include "qbx_codec.hpp"

#include "codec/miniz.h"

#include <algorithm>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace QBX {
    namespace Codec {

        DString Deflate(std::string_view input, std::optional<int32_t> level) {
            if (input.empty()) {
                return DString();
            }

            int32_t compressionLevel = level.value_or(MZ_DEFAULT_LEVEL);
            if (compressionLevel < 0) {
                compressionLevel = MZ_DEFAULT_LEVEL;
            } else if (compressionLevel > MZ_BEST_COMPRESSION) {
                compressionLevel = MZ_BEST_COMPRESSION;
            }

            const mz_ulong sourceLength = static_cast<mz_ulong>(input.size());
            const mz_ulong bound = mz_compressBound(sourceLength);

            std::vector<unsigned char> buffer(static_cast<std::size_t>(bound));
            mz_ulong compressedSize = bound;

            const int result = mz_compress2(
                buffer.data(),
                &compressedSize,
                reinterpret_cast<const unsigned char *>(input.data()),
                sourceLength,
                static_cast<int>(compressionLevel));

            if (result != MZ_OK) {
                return DString();
            }

            return DString(
                reinterpret_cast<const char *>(buffer.data()),
                static_cast<int64_t>(compressedSize));
        }

    } // namespace Codec
} // namespace QBX
