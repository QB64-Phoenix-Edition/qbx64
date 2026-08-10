#include "qbx_codec.hpp"

#include "../external/raylib/include/raylib.h"

#include <cstdint>
#include <string_view>

namespace QBX {

    namespace Codec {

        DString Md5(std::string_view input) {
            const unsigned int *digest =
                ComputeMD5(const_cast<unsigned char *>(reinterpret_cast<const unsigned char *>(input.data())), static_cast<int>(input.size()));
            return HashHex(digest, 4, true);
        }

    } // namespace Codec

} // namespace QBX
