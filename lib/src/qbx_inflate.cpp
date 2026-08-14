#include "qbx_codec.hpp"

#include "codec/miniz.h"

#include <cstdint>
#include <string_view>

namespace QBX {
    namespace Codec {

        namespace {
            DString TryDecompress(std::string_view input, int flags) {
                std::size_t outputSize = 0;
                void *output = tinfl_decompress_mem_to_heap(
                    input.data(),
                    input.size(),
                    &outputSize,
                    flags);

                if (!output || outputSize == 0) {
                    mz_free(output);
                    return DString();
                }

                DString result(static_cast<const char *>(output), static_cast<int64_t>(outputSize));
                mz_free(output);
                return result;
            }
        } // namespace

        DString Inflate(std::string_view input) {
            if (input.empty()) {
                return DString();
            }

            // Try interpreting the input as a zlib (RFC 1950) stream first.
            DString result = TryDecompress(input, TINFL_FLAG_PARSE_ZLIB_HEADER);
            if (result.Length() > 0) {
                return result;
            }

            // Fall back to a raw DEFLATE stream.
            return TryDecompress(input, 0);
        }

    } // namespace Codec
} // namespace QBX
