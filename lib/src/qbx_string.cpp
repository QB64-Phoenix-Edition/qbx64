#include "qbx_string.hpp"
#include "qbx_legacy.hpp"

#include "../raylib/include/raylib.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace QBC {

    static std::string FormatBasicFloat(double value, bool leadingSpace, int32_t digits = -1) {
        std::ostringstream ss;
        ss << std::uppercase; // Use uppercase for scientific notation
        if (digits >= 0) {
            ss << std::fixed << std::setprecision(digits);
        } else {
            ss << std::setprecision(15);
        }
        ss << value;

        std::string text = ss.str();
        if (digits < 0) {
            if (text.find('.') != std::string::npos && text.find('E') == std::string::npos) {
                while (!text.empty() && text.back() == '0')
                    text.pop_back();
                if (!text.empty() && text.back() == '.')
                    text.pop_back();
            }
        }

        if (text == "-0")
            text = "0";
        if (text.rfind("0.", 0) == 0) {
            text.erase(0, 1);
        } else if (text.rfind("-0.", 0) == 0) {
            text.erase(1, 1);
        }

        if (leadingSpace && value >= 0) {
            text.insert(text.begin(), ' ');
        }

        return text;
    }

    DString::DString() : m_data("") {}

    DString::DString(const char *s) : m_data(s ? s : "") {}

    DString::DString(const char *s, intptr_t len) : m_data(s && len > 0 ? std::string(s, (size_t)len) : "") {}

    DString::DString(const std::string &s) : m_data(s) {}

    DString::DString(const DString &other) : m_data(other.m_data) {}

    DString::DString(DString &&other) noexcept : m_data(std::move(other.m_data)) {}

    DString::~DString() = default;

    DString &DString::operator=(const DString &other) {
        if (this != &other) {
            m_data = other.m_data;
        }
        return *this;
    }

    DString &DString::operator=(DString &&other) noexcept {
        if (this != &other) {
            m_data = std::move(other.m_data);
        }
        return *this;
    }

    intptr_t DString::Length() const {
        return static_cast<intptr_t>(m_data.length());
    }

    const char *DString::Data() const {
        return m_data.c_str();
    }

    DString::operator std::string_view() const {
        return std::string_view(m_data.data(), m_data.size());
    }

    DString DString::Left(std::string_view s, int64_t count) {
        if (count <= 0)
            return {};
        if (count >= static_cast<int64_t>(s.size()))
            return DString(std::string(s));
        return DString(std::string(s.substr(0, static_cast<std::size_t>(count))));
    }

    DString DString::Right(std::string_view s, int64_t count) {
        if (count <= 0)
            return {};
        if (count >= static_cast<int64_t>(s.size()))
            return DString(std::string(s));
        return DString(std::string(s.substr(s.size() - static_cast<std::size_t>(count))));
    }

    DString DString::Mid(std::string_view s, int64_t start, int64_t count) {
        if (start <= 0)
            start = 1;
        if (start > static_cast<int64_t>(s.size()))
            return DString();
        std::size_t sub_start = static_cast<std::size_t>(start - 1);
        if (count < 0)
            return DString(std::string(s.substr(sub_start)));
        return DString(std::string(s.substr(sub_start, static_cast<std::size_t>(count))));
    }

    DString DString::UCase(std::string_view s) {
        std::string data(s);
        std::transform(data.begin(), data.end(), data.begin(), [](unsigned char c) { return (unsigned char)std::toupper(c); });
        return DString(data);
    }

    DString DString::LCase(std::string_view s) {
        std::string data(s);
        std::transform(data.begin(), data.end(), data.begin(), [](unsigned char c) { return (unsigned char)std::tolower(c); });
        return DString(data);
    }

    DString DString::LTrim(std::string_view s) {
        std::string data(s);
        data.erase(data.begin(), std::find_if(data.begin(), data.end(), [](unsigned char ch) { return !std::isspace(ch); }));
        return DString(data);
    }

    DString DString::RTrim(std::string_view s) {
        std::string data(s);
        data.erase(std::find_if(data.rbegin(), data.rend(), [](unsigned char ch) { return !std::isspace(ch); }).base(), data.end());
        return DString(data);
    }

    DString DString::Trim(std::string_view s) {
        return RTrim(LTrim(s));
    }

    DString DString::Chr(int32_t code) {
        char c = static_cast<char>(code);
        return DString(&c, 1);
    }

    int32_t DString::Asc(std::string_view s, intptr_t pos) {
        if (pos < 1 || pos > static_cast<intptr_t>(s.size()))
            return 0;
        return static_cast<uint8_t>(s[static_cast<std::size_t>(pos - 1)]);
    }

    DString DString::Hex(int64_t value) {
        std::stringstream ss;
        ss << std::hex << std::uppercase << value;
        return DString(ss.str());
    }

    double DString::Val(std::string_view s) {
        try {
            return std::stod(std::string(s));
        } catch (...) {
            return 0.0;
        }
    }

    DString DString::Str(double value) {
        return DString(FormatBasicFloat(value, true));
    }

    DString DString::Str(double value, int32_t digits) {
        return DString(FormatBasicFloat(value, false, digits));
    }

    DString DString::Str(double value, int32_t digits, int32_t flags) {
        if (flags != 0 && digits >= 0) {
            return DString(FormatBasicFloat(value, false, digits));
        }
        return DString(FormatBasicFloat(value, false));
    }

    intptr_t DString::Length(std::string_view s) {
        return static_cast<intptr_t>(s.size());
    }

    bool DString::operator==(const DString &other) const {
        return m_data == other.m_data;
    }

    bool DString::operator!=(const DString &other) const {
        return m_data != other.m_data;
    }

    bool DString::operator<(const DString &other) const {
        return m_data < other.m_data;
    }

    bool DString::operator>(const DString &other) const {
        return m_data > other.m_data;
    }

    bool DString::operator<=(const DString &other) const {
        return m_data <= other.m_data;
    }

    bool DString::operator>=(const DString &other) const {
        return m_data >= other.m_data;
    }

    DString DString::operator+(std::string_view other) const {
        std::string result;
        result.reserve(m_data.size() + other.size());
        result.append(m_data);
        result.append(other.data(), other.size());
        return DString(result);
    }

    int64_t DString::InStr(int64_t start, std::string_view haystack, std::string_view needle) {
        if (start <= 0)
            start = 1;
        if (start > static_cast<int64_t>(haystack.size()))
            return 0;

        std::size_t pos = haystack.find(needle, static_cast<std::size_t>(start - 1));
        return pos != std::string::npos ? static_cast<int64_t>(pos) + 1 : 0;
    }

    int64_t DString::InStr(std::string_view haystack, std::string_view needle) {
        return InStr(1, haystack, needle);
    }

    uint32_t var_uint32_qbs_tmp_base = 0;
    uint32_t var_uint32_qbs_tmp_list_nexti = 0;
    int32_t var_int32_qbevent = 1;

    void makefit(std::string_view s) {
        (void)s;
    }

    void qbs_cleanup(uint32_t base, int32_t limit) {
        (void)base;
        (void)limit;
    }

    DString func_space(int32_t n) {
        return DString(std::string((size_t)n, ' '));
    }

    int64_t funcscompare(std::string_view a, std::string_view b) {
        if (a == b)
            return 0;
        return (a < b) ? -1 : 1;
    }

    DString func__base64encode(std::string_view input) {
        int32_t outputSize = 0;
        char *encoded = EncodeDataBase64(reinterpret_cast<const unsigned char *>(input.data()), static_cast<int>(input.size()), &outputSize);
        if (!encoded || outputSize <= 0) {
            if (encoded)
                MemFree(encoded);
            return DString();
        }

        // Raylib can report a trailing NUL in output size; exclude it from BASIC string payload.
        if (encoded[outputSize - 1] == '\0')
            outputSize--;

        DString result(encoded, outputSize);
        MemFree(encoded);
        return result;
    }

    DString func__base64decode(std::string_view input) {
        int32_t outputSize = 0;
        const std::string inputText(input);
        unsigned char *decoded = DecodeDataBase64(inputText.c_str(), &outputSize);
        if (!decoded || outputSize <= 0) {
            if (decoded)
                MemFree(decoded);
            return {};
        }

        DString result(reinterpret_cast<const char *>(decoded), outputSize);
        MemFree(decoded);
        return result;
    }

    DString func__deflate(std::string_view input, int32_t level, int32_t hasLevelArg) {
        (void)level;
        (void)hasLevelArg;

        SetTraceLogLevel(LOG_ERROR);
        int32_t raylibSize = 0;
        unsigned char *raylibCompressed = CompressData(reinterpret_cast<const unsigned char *>(input.data()), static_cast<int>(input.size()), &raylibSize);
        SetTraceLogLevel(LOG_INFO);

        if (!raylibCompressed || raylibSize <= 0) {
            if (raylibCompressed)
                MemFree(raylibCompressed);
            return {};
        }

        DString result(reinterpret_cast<const char *>(raylibCompressed), raylibSize);
        MemFree(raylibCompressed);
        return result;
    }

    DString func__inflate(std::string_view input, int32_t originalSize, int32_t hasOriginalSizeArg) {
        (void)originalSize;
        (void)hasOriginalSizeArg;

        SetTraceLogLevel(LOG_ERROR);
        int32_t raylibSize = 0;
        unsigned char *raylibDecompressed = DecompressData(reinterpret_cast<const unsigned char *>(input.data()), static_cast<int>(input.size()), &raylibSize);
        SetTraceLogLevel(LOG_INFO);

        if (!raylibDecompressed || raylibSize <= 0) {
            if (raylibDecompressed)
                MemFree(raylibDecompressed);
            return {};
        }

        DString result(reinterpret_cast<const char *>(raylibDecompressed), raylibSize);
        MemFree(raylibDecompressed);
        return result;
    }

} // namespace QBC
