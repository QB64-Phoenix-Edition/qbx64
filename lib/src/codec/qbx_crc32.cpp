#include "qbx_codec.hpp"

#include "codec/miniz.h"

#include <cstdint>
#include <string_view>

namespace QBX {

    namespace Codec {

        uint32_t Crc32(std::string_view input) {
            if (input.empty()) {
                return 0;
            }

            return static_cast<uint32_t>(
                mz_crc32(
                    MZ_CRC32_INIT,
                    reinterpret_cast<const unsigned char *>(input.data()),
                    input.size()));
        }

    } // namespace Codec

} // namespace QBX
