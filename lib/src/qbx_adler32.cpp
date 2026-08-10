#include "qbx_codec.hpp"

#include <cstdint>
#include <string_view>

namespace QBX {

    namespace Codec {

        uint32_t Adler32(std::string_view input) {
            constexpr uint32_t ModAdler = 65521;
            uint32_t a = 1;
            uint32_t b = 0;
            for (char ch : input) {
                a = (a + static_cast<uint8_t>(ch)) % ModAdler;
                b = (b + a) % ModAdler;
            }
            return (b << 16) | a;
        }

    } // namespace Codec

} // namespace QBX
