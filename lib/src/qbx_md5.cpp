#include "qbx_codec.hpp"

#include "../external/raylib/include/raylib.h"

#include <array>
#include <cstdint>
#include <cstdio>

namespace QBX {

    namespace Codec {

        DString Md5(std::string_view input) {
            const unsigned int *digest =
                ComputeMD5(const_cast<unsigned char *>(reinterpret_cast<const unsigned char *>(input.data())), static_cast<int>(input.size()));
            std::array<char, 33> buffer{};
            // Raylib returns 4 little-endian words; emit the 16 bytes in order.
            std::snprintf(buffer.data(), buffer.size(), "%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X", digest[0] & 0xFF,
                          (digest[0] >> 8) & 0xFF, (digest[0] >> 16) & 0xFF, (digest[0] >> 24) & 0xFF, digest[1] & 0xFF, (digest[1] >> 8) & 0xFF,
                          (digest[1] >> 16) & 0xFF, (digest[1] >> 24) & 0xFF, digest[2] & 0xFF, (digest[2] >> 8) & 0xFF, (digest[2] >> 16) & 0xFF,
                          (digest[2] >> 24) & 0xFF, digest[3] & 0xFF, (digest[3] >> 8) & 0xFF, (digest[3] >> 16) & 0xFF, (digest[3] >> 24) & 0xFF);
            return DString(buffer.data());
        }

    } // namespace Codec

} // namespace QBX
