#include "qbx_codec.hpp"

#include "../external/raylib/include/raylib.h"

#include <cstdint>
#include <string_view>

namespace QBX {

    namespace Codec {

        DString Sha256(std::string_view input) {
            const unsigned int *digest =
                ComputeSHA256(const_cast<unsigned char *>(reinterpret_cast<const unsigned char *>(input.data())), static_cast<int>(input.size()));
            return HashHex(digest, 8, false);
        }

    } // namespace Codec

} // namespace QBX
