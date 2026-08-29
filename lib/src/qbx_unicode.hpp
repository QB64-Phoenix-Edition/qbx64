#pragma once

#include "qbx_graphics.hpp"
#include <codecvt>
#include <cstdint>
#include <locale>
#include <string>

namespace QBX {

    namespace Unicode {

        class UTF32Converter {
            static constexpr uint32_t MAX_UNICODE_CODEPOINT = 0x10FFFFu;

            std::u32string string;

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
            std::wstring_convert<std::codecvt_utf8<char32_t>, char32_t> convUTF8;
            std::wstring_convert<std::codecvt_utf16<char32_t, MAX_UNICODE_CODEPOINT,
                                                    static_cast<std::codecvt_mode>(std::codecvt_mode::consume_header | std::codecvt_mode::little_endian)>,
                                 char32_t>
                convUTF16LEBOM;
            std::wstring_convert<std::codecvt_utf16<char32_t, MAX_UNICODE_CODEPOINT, std::codecvt_mode::consume_header>, char32_t> convUTF16BEBOM;
            std::wstring_convert<std::codecvt_utf16<char32_t, MAX_UNICODE_CODEPOINT, std::codecvt_mode::little_endian>, char32_t> convUTF16LENoBOM;
#pragma GCC diagnostic pop

          public:
            UTF32Converter() = default;
            UTF32Converter(const UTF32Converter &) = delete;
            UTF32Converter &operator=(const UTF32Converter &) = delete;
            UTF32Converter(UTF32Converter &&) noexcept = default;
            UTF32Converter &operator=(UTF32Converter &&) noexcept = default;

            size_t ConvertUTF8(const uint8_t *str, size_t len) {
                try {
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
                    string = convUTF8.from_bytes(reinterpret_cast<const char *>(str), reinterpret_cast<const char *>(str + len));
#pragma GCC diagnostic pop
                } catch (...) {
                    string.clear();
                }
                return string.size();
            }

            size_t ConvertUTF16(const uint8_t *str, size_t len) {
                try {
                    bool hasLEBOM = false, hasBEBOM = false;
                    if (len >= 2) {
                        hasLEBOM = (str[0] == 0xFF && str[1] == 0xFE);
                        hasBEBOM = (str[0] == 0xFE && str[1] == 0xFF);
                    }

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
                    if (hasLEBOM) {
                        string = convUTF16LEBOM.from_bytes(reinterpret_cast<const char *>(str), reinterpret_cast<const char *>(str + len));
                    } else if (hasBEBOM) {
                        string = convUTF16BEBOM.from_bytes(reinterpret_cast<const char *>(str), reinterpret_cast<const char *>(str + len));
                    } else {
                        string = convUTF16LENoBOM.from_bytes(reinterpret_cast<const char *>(str), reinterpret_cast<const char *>(str + len));
                    }
#pragma GCC diagnostic pop
                } catch (...) {
                    string.clear();
                }
                return string.size();
            }

            size_t ConvertUTF32(const uint8_t *str, size_t len) {
                string.clear();
                if (len % 4 != 0)
                    return 0;
                size_t chars = len / 4;
                string.reserve(chars);
                const char32_t *p = reinterpret_cast<const char32_t *>(str);
                for (size_t i = 0; i < chars; i++) {
                    string.push_back(p[i]);
                }
                return string.size();
            }

            inline size_t ConvertCP437(const uint8_t *str, size_t len);

            const std::u32string &GetString() const noexcept {
                return string;
            }
        };

    } // namespace Unicode

} // namespace QBX

inline size_t QBX::Unicode::UTF32Converter::ConvertCP437(const uint8_t *str, size_t len) {
    string.clear();
    string.reserve(len);
    for (size_t i = 0; i < len; i++) {
        string.push_back(QBX::Graphics::GetUnicodeForAscii(str[i]));
    }
    return string.size();
}
