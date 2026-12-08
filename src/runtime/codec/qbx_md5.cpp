// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_codec.hpp"

#include "codec/md5.h"

#include <array>
#include <cstdint>
#include <string_view>

namespace QBX {

    namespace Codec {

        DString Md5(std::string_view input) {
            MD5_CTX ctx;
            unsigned char digest[16];

            MD5_Init(&ctx);
            if (!input.empty()) {
                MD5_Update(&ctx, input.data(), static_cast<unsigned long>(input.size()));
            }
            MD5_Final(digest, &ctx);

            std::array<uint32_t, 4> words{};
            for (std::size_t i = 0; i < 4; ++i) {
                words[i] = static_cast<uint32_t>(digest[i * 4]) | (static_cast<uint32_t>(digest[i * 4 + 1]) << 8) |
                           (static_cast<uint32_t>(digest[i * 4 + 2]) << 16) | (static_cast<uint32_t>(digest[i * 4 + 3]) << 24);
            }

            return HashHex(words.data(), 4, true);
        }

    } // namespace Codec

} // namespace QBX
