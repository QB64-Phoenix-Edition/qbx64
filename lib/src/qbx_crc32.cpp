#include "qbx_codec.hpp"

#include "../external/raylib/include/raylib.h"

#include <cstdint>
#include <string_view>

namespace QBX {

    namespace Codec {

        uint32_t Crc32(std::string_view input) {
            if (input.empty()) {
                return 0;
            }
            return ComputeCRC32(const_cast<unsigned char *>(reinterpret_cast<const unsigned char *>(input.data())), static_cast<int>(input.size()));
        }

    } // namespace Codec

} // namespace QBX
