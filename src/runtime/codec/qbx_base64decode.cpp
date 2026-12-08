// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_codec.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <string_view>

namespace QBX {
    namespace Codec {

        DString Base64Decode(std::string_view input) {
            static constexpr std::array<int8_t, 256> kDecodingTable = []() {
                std::array<int8_t, 256> table{};
                for (std::size_t i = 0; i < table.size(); ++i) {
                    table[i] = -1;
                }
                const char *chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
                for (int8_t i = 0; chars[i] != '\0'; ++i) {
                    table[static_cast<uint8_t>(chars[i])] = i;
                }
                return table;
            }();

            std::string cleaned;
            cleaned.reserve(input.size());
            for (char ch : input) {
                if (ch == '=') {
                    cleaned.push_back(ch);
                } else if (kDecodingTable[static_cast<uint8_t>(ch)] != -1) {
                    cleaned.push_back(ch);
                }
                // Whitespace and other characters are ignored.
            }

            const std::size_t inputSize = cleaned.size();
            if (inputSize == 0) {
                return DString();
            }

            if (inputSize % 4 != 0) {
                return DString();
            }

            const std::size_t paddingCount = (cleaned[inputSize - 1] == '=') + (cleaned[inputSize - 2] == '=');
            const std::size_t outputSize = (inputSize / 4) * 3 - paddingCount;

            std::string output;
            output.reserve(outputSize);

            for (std::size_t i = 0; i < inputSize; i += 4) {
                const uint8_t a = static_cast<uint8_t>(kDecodingTable[static_cast<uint8_t>(cleaned[i])]);
                const uint8_t b = static_cast<uint8_t>(kDecodingTable[static_cast<uint8_t>(cleaned[i + 1])]);
                const uint8_t c = (cleaned[i + 2] == '=') ? 0 : static_cast<uint8_t>(kDecodingTable[static_cast<uint8_t>(cleaned[i + 2])]);
                const uint8_t d = (cleaned[i + 3] == '=') ? 0 : static_cast<uint8_t>(kDecodingTable[static_cast<uint8_t>(cleaned[i + 3])]);

                const uint32_t triple =
                    (static_cast<uint32_t>(a) << 18) | (static_cast<uint32_t>(b) << 12) | (static_cast<uint32_t>(c) << 6) | static_cast<uint32_t>(d);

                output.push_back(static_cast<char>((triple >> 16) & 0xFF));
                if (cleaned[i + 2] != '=') {
                    output.push_back(static_cast<char>((triple >> 8) & 0xFF));
                }
                if (cleaned[i + 3] != '=') {
                    output.push_back(static_cast<char>(triple & 0xFF));
                }
            }

            return DString(output);
        }

    } // namespace Codec
} // namespace QBX
