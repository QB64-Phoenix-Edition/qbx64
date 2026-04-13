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

    String::String() : m_data("") {}

    String::String(const char *s) : m_data(s ? s : "") {}

    String::String(const char *s, intptr_t len) : m_data(s && len > 0 ? std::string(s, (size_t)len) : "") {}

    String::String(const std::string &s) : m_data(s) {}

    String::String(const String &other) : m_data(other.m_data) {}

    String::String(String &&other) noexcept : m_data(std::move(other.m_data)) {}

    String::~String() = default;

    String &String::operator=(const String &other) {
        if (this != &other) {
            m_data = other.m_data;
        }
        return *this;
    }

    String &String::operator=(String &&other) noexcept {
        if (this != &other) {
            m_data = std::move(other.m_data);
        }
        return *this;
    }

    intptr_t String::Length() const {
        return static_cast<intptr_t>(m_data.length());
    }

    const char *String::Data() const {
        return m_data.c_str();
    }

    String String::Left(const String &s, int64_t count) {
        if (count <= 0)
            return String();
        if (count >= s.Length())
            return s;
        return String(s.m_data.substr(0, (size_t)count));
    }

    String String::Right(const String &s, int64_t count) {
        if (count <= 0)
            return String();
        if (count >= s.Length())
            return s;
        return String(s.m_data.substr(s.Length() - (size_t)count));
    }

    String String::Mid(const String &s, int64_t start, int64_t count) {
        if (start <= 0)
            start = 1;
        if (start > s.Length())
            return String();
        size_t sub_start = (size_t)start - 1;
        if (count < 0)
            return String(s.m_data.substr(sub_start));
        return String(s.m_data.substr(sub_start, (size_t)count));
    }

    String String::UCase(const String &s) {
        std::string data = s.m_data;
        std::transform(data.begin(), data.end(), data.begin(), [](unsigned char c) { return (unsigned char)std::toupper(c); });
        return String(data);
    }

    String String::LCase(const String &s) {
        std::string data = s.m_data;
        std::transform(data.begin(), data.end(), data.begin(), [](unsigned char c) { return (unsigned char)std::tolower(c); });
        return String(data);
    }

    String String::LTrim(const String &s) {
        std::string data = s.m_data;
        data.erase(data.begin(), std::find_if(data.begin(), data.end(), [](unsigned char ch) { return !std::isspace(ch); }));
        return String(data);
    }

    String String::RTrim(const String &s) {
        std::string data = s.m_data;
        data.erase(std::find_if(data.rbegin(), data.rend(), [](unsigned char ch) { return !std::isspace(ch); }).base(), data.end());
        return String(data);
    }

    String String::Trim(const String &s) {
        return RTrim(LTrim(s));
    }

    String String::Chr(int32_t code) {
        char c = static_cast<char>(code);
        return String(&c, 1);
    }

    int32_t String::Asc(const String &s, intptr_t pos) {
        if (pos < 1 || pos > s.Length())
            return 0;
        return static_cast<uint8_t>(s.m_data[(size_t)pos - 1]);
    }

    String String::Hex(int64_t value) {
        std::stringstream ss;
        ss << std::hex << std::uppercase << value;
        return String(ss.str());
    }

    double String::Val(const String &s) {
        try {
            return std::stod(s.m_data);
        } catch (...) {
            return 0.0;
        }
    }

    String String::Str(double value) {
        return String(FormatBasicFloat(value, true));
    }

    String String::Str(double value, int32_t digits) {
        return String(FormatBasicFloat(value, false, digits));
    }

    String String::Str(double value, int32_t digits, int32_t flags) {
        if (flags != 0 && digits >= 0) {
            return String(FormatBasicFloat(value, false, digits));
        }
        return String(FormatBasicFloat(value, false));
    }

    intptr_t String::Length(const String &s) {
        return s.Length();
    }

    bool String::operator==(const String &other) const {
        return m_data == other.m_data;
    }

    bool String::operator!=(const String &other) const {
        return m_data != other.m_data;
    }

    bool String::operator<(const String &other) const {
        return m_data < other.m_data;
    }

    bool String::operator>(const String &other) const {
        return m_data > other.m_data;
    }

    bool String::operator<=(const String &other) const {
        return m_data <= other.m_data;
    }

    bool String::operator>=(const String &other) const {
        return m_data >= other.m_data;
    }

    String String::operator+(const String &other) const {
        return String(m_data + other.m_data);
    }

    int64_t String::InStr(int64_t start, const String &haystack, const String &needle) {
        if (start <= 0)
            start = 1;
        if (start > haystack.Length())
            return 0;

        size_t pos = haystack.m_data.find(needle.m_data, (size_t)start - 1);
        return pos != std::string::npos ? static_cast<int64_t>(pos) + 1 : 0;
    }

    int64_t String::InStr(const String &haystack, const String &needle) {
        return InStr(1, haystack, needle);
    }

    uint32_t var_uint32_qbs_tmp_base = 0;
    uint32_t var_uint32_qbs_tmp_list_nexti = 0;
    int32_t var_int32_qbevent = 1;

    void makefit(const String &s) {
        (void)s;
    }

    void qbs_cleanup(uint32_t base, int32_t limit) {
        (void)base;
        (void)limit;
    }

    void __qb64pe_init_fixed(String *s, intptr_t len) {
        if (s)
            *s = String(std::string((size_t)len, ' '));
    }

    void __qb64pe_assign_fixed(String *target, intptr_t length, const String &source) {
        if (!target)
            return;
        std::string s = source.Data();
        if ((intptr_t)s.length() > length) {
            s = s.substr(0, (size_t)length);
        } else {
            s.append((size_t)(length - s.length()), ' ');
        }
        *target = String(s);
    }

    void __qb64pe_ensure_string_target(String *s) {
        (void)s;
    }

    void __qb64pe_ensure_fixed_string_target(String *s, intptr_t len) {
        (void)s;
        (void)len;
    }

    void __qb64pe_free_string_range(String *s, intptr_t start, intptr_t count) {
        (void)s;
        (void)start;
        (void)count;
    }

    void __qb64pe_assign_string(String *target, const String &source) {
        if (target)
            *target = source;
    }

    void __qb64pe_init_string_array(String *s, intptr_t start, intptr_t count) {
        if (!s)
            return;
        for (intptr_t i = start; i < count; ++i) {
            s[i] = String();
        }
    }

    String func_space(int32_t n) {
        return String(std::string((size_t)n, ' '));
    }

    int64_t funcscompare(const String &a, const String &b) {
        if (a == b)
            return 0;
        return (a < b) ? -1 : 1;
    }

    String func__base64encode(const String &input) {
        int32_t outputSize = 0;
        char *encoded = EncodeDataBase64(reinterpret_cast<const unsigned char *>(input.Data()), static_cast<int>(input.Length()), &outputSize);
        if (!encoded || outputSize <= 0) {
            if (encoded)
                MemFree(encoded);
            return String();
        }

        // Raylib can report a trailing NUL in output size; exclude it from BASIC string payload.
        if (encoded[outputSize - 1] == '\0')
            outputSize--;

        String result(encoded, outputSize);
        MemFree(encoded);
        return result;
    }

    String func__base64decode(const String &input) {
        int32_t outputSize = 0;
        unsigned char *decoded = DecodeDataBase64(reinterpret_cast<const unsigned char *>(input.Data()), &outputSize);
        if (!decoded || outputSize <= 0) {
            if (decoded)
                MemFree(decoded);
            return String();
        }

        String result(reinterpret_cast<const char *>(decoded), outputSize);
        MemFree(decoded);
        return result;
    }

    String func__deflate(const String &input, int32_t level, int32_t hasLevelArg) {
        (void)level;
        (void)hasLevelArg;

        SetTraceLogLevel(LOG_ERROR);
        int32_t raylibSize = 0;
        unsigned char *raylibCompressed = CompressData(reinterpret_cast<const unsigned char *>(input.Data()), static_cast<int>(input.Length()), &raylibSize);
        SetTraceLogLevel(LOG_INFO);

        if (!raylibCompressed || raylibSize <= 0) {
            if (raylibCompressed)
                MemFree(raylibCompressed);
            return String();
        }

        String result(reinterpret_cast<const char *>(raylibCompressed), raylibSize);
        MemFree(raylibCompressed);
        return result;
    }

    String func__inflate(const String &input, int32_t originalSize, int32_t hasOriginalSizeArg) {
        (void)originalSize;
        (void)hasOriginalSizeArg;

        SetTraceLogLevel(LOG_ERROR);
        int32_t raylibSize = 0;
        unsigned char *raylibDecompressed =
            DecompressData(reinterpret_cast<const unsigned char *>(input.Data()), static_cast<int>(input.Length()), &raylibSize);
        SetTraceLogLevel(LOG_INFO);

        if (!raylibDecompressed || raylibSize <= 0) {
            if (raylibDecompressed)
                MemFree(raylibDecompressed);
            return String();
        }

        String result(reinterpret_cast<const char *>(raylibDecompressed), raylibSize);
        MemFree(raylibDecompressed);
        return result;
    }

} // namespace QBC
