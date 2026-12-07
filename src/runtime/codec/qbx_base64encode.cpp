// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_codec.hpp"

#include <array>
#include <cstdint>
#include <string_view>

namespace QBX {
    namespace Codec {

        DString Base64Encode(std::string_view input) {
            static constexpr std::array<char, 64> kEncodingTable = {'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P',
                                                                    'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z', 'a', 'b', 'c', 'd', 'e', 'f',
                                                                    'g', 'h', 'i', 'j', 'k', 'l', 'm', 'n', 'o', 'p', 'q', 'r', 's', 't', 'u', 'v',
                                                                    'w', 'x', 'y', 'z', '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', '+', '/'};

            const std::size_t inputSize = input.size();
            if (inputSize == 0) {
                return DString();
            }

            const std::size_t outputSize = ((inputSize + 2) / 3) * 4;
            std::string output;
            output.reserve(outputSize);

            for (std::size_t i = 0; i < inputSize; i += 3) {
                const uint8_t a = static_cast<uint8_t>(input[i]);
                const uint8_t b = (i + 1 < inputSize) ? static_cast<uint8_t>(input[i + 1]) : 0;
                const uint8_t c = (i + 2 < inputSize) ? static_cast<uint8_t>(input[i + 2]) : 0;

                const uint32_t triple = (static_cast<uint32_t>(a) << 16) | (static_cast<uint32_t>(b) << 8) | static_cast<uint32_t>(c);

                output.push_back(kEncodingTable[(triple >> 18) & 0x3F]);
                output.push_back(kEncodingTable[(triple >> 12) & 0x3F]);
                output.push_back((i + 1 < inputSize) ? kEncodingTable[(triple >> 6) & 0x3F] : '=');
                output.push_back((i + 2 < inputSize) ? kEncodingTable[triple & 0x3F] : '=');
            }

            return DString(output);
        }

    } // namespace Codec
} // namespace QBX
