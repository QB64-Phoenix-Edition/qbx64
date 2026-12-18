// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "diagnostics/qbx_error.hpp"
#include "qbx_mbf.hpp"
#include "qbx_string.hpp"

#include <cstdio>
#include <cstring>
#include <iomanip>
#include <sstream>
#include <string>

namespace QBX {

    namespace {
        std::string StripFloatTrailingZeros(std::string text) {
            if (text.find('.') != std::string::npos && text.find('E') == std::string::npos && text.find('e') == std::string::npos) {
                while (!text.empty() && text.back() == '0') {
                    text.pop_back();
                }
                if (!text.empty() && text.back() == '.') {
                    text.pop_back();
                }
            }
            if (text == "-0") {
                text = "0";
            }
            if (QBX::String::BeginsWith(text, "0.")) {
                text.erase(0, 1);
            } else if (QBX::String::BeginsWith(text, "-0.")) {
                text.erase(1, 1);
            }
            return text;
        }

        std::string FormatBasicFloat(double value, bool leadingSpace, int32_t digits = -1) {
            std::string text;
            if (digits >= 0) {
                std::ostringstream ss;
                ss << std::uppercase << std::fixed << std::setprecision(digits) << value;
                text = ss.str();
            } else {
                // Default PRINT formatting: if the double holds exactly a 32-bit float value,
                // format it with SINGLE precision (7 significant digits) to avoid exposing the
                // binary floating-point approximation. Otherwise use full double precision.
                const float asFloat = static_cast<float>(value);
                if (static_cast<double>(asFloat) == value) {
                    std::ostringstream ss;
                    ss << std::uppercase << std::setprecision(7) << value;
                    text = ss.str();
                } else {
                    std::ostringstream ss;
                    ss << std::uppercase << std::setprecision(15) << value;
                    text = ss.str();
                }
                text = StripFloatTrailingZeros(std::move(text));
            }

            if (leadingSpace && value >= 0) {
                text.insert(text.begin(), ' ');
            }

            return text;
        }
    } // namespace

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

    DString DString::ToStr(int64_t value) {
        return DString(std::to_string(value));
    }

    DString DString::ToStr(int64_t value, int32_t /*digits*/) {
        return DString(std::to_string(value));
    }

    DString DString::ToStr(uint64_t value) {
        return DString(std::to_string(value));
    }

    DString DString::ToStr(uint64_t value, int32_t /*digits*/) {
        return DString(std::to_string(value));
    }

    namespace {
        std::string FormatToStrFloat(double value, int32_t digits, int32_t maxDigits) {
            if (digits < 1) {
                digits = 1;
            }
            if (digits > maxDigits) {
                digits = maxDigits;
            }
            char buffer[64];
            int32_t len = std::snprintf(buffer, sizeof(buffer), "%.*G", digits, value);
            if (len < 0 || len >= static_cast<int32_t>(sizeof(buffer))) {
                return "0";
            }
            return std::string(buffer, static_cast<std::size_t>(len));
        }

        std::string FormatToStrFloat(long double value, int32_t digits, int32_t maxDigits, char exponentChar) {
            if (digits < 1) {
                digits = 1;
            }
            if (digits > maxDigits) {
                digits = maxDigits;
            }
            char buffer[64];
#if defined(__MINGW32__) || defined(__MINGW64__)
            int32_t len = __mingw_snprintf(buffer, sizeof(buffer), "%.*LG", digits, value);
#else
            int32_t len = std::snprintf(buffer, sizeof(buffer), "%.*LG", digits, value);
#endif
            if (len < 0 || len >= static_cast<int32_t>(sizeof(buffer))) {
                return "0";
            }
            std::string text(buffer, static_cast<std::size_t>(len));
            if (exponentChar != 'E') {
                char *ex = std::strrchr(buffer, 'E');
                if (ex != nullptr) {
                    *ex = exponentChar;
                    text = std::string(buffer, static_cast<std::size_t>(len));
                }
            }
            return text;
        }
    } // namespace

    DString DString::ToStr(float value) {
        return DString(FormatToStrFloat(static_cast<double>(value), 7, 7));
    }

    DString DString::ToStr(float value, int32_t digits) {
        return DString(FormatToStrFloat(static_cast<double>(value), digits, 7));
    }

    DString DString::ToStr(double value) {
        std::string text = FormatToStrFloat(value, 16, 16);
        for (char &ch : text) {
            if (ch == 'E') {
                ch = 'D';
            }
        }
        return DString(text);
    }

    DString DString::ToStr(double value, int32_t digits) {
        std::string text = FormatToStrFloat(value, digits, 16);
        for (char &ch : text) {
            if (ch == 'E') {
                ch = 'D';
            }
        }
        return DString(text);
    }

    DString DString::ToStr(long double value) {
        std::string text = FormatToStrFloat(value, 19, 19, 'F');
        return DString(text);
    }

    DString DString::ToStr(long double value, int32_t digits) {
        std::string text = FormatToStrFloat(value, digits, 19, 'F');
        return DString(text);
    }

    namespace String {

        std::string FormatPrintInt(int64_t value) {
            std::string out;
            if (value >= 0) {
                out.push_back(' ');
            }
            out += std::to_string(value);
            out.push_back(' ');
            return out;
        }

        std::string FormatPrintUInt(uint64_t value) {
            return " " + std::to_string(value) + " ";
        }

        std::string FormatPrintFloat(double value) {
            std::string out = DString::Str(value).Data();
            for (char &ch : out) {
                if (ch == 'E' || ch == 'e') {
                    ch = 'D';
                }
            }
            out.push_back(' ');
            return out;
        }

    } // namespace String

} // namespace QBX

namespace QBX::String {
    void RaiseIllegalFunctionCall() {
        Error::Raise(Error::Code::IllegalFunctionCall);
    }

    DString Repeat(int64_t count, int64_t code) {
        if (count < 0) {
            count = 0;
        }
        return DString(std::string(static_cast<std::size_t>(count), static_cast<char>(code)));
    }

    DString Repeat(int64_t count, std::string_view s) {
        if (count < 0) {
            count = 0;
        }
        const char ch = s.empty() ? ' ' : s[0];
        return DString(std::string(static_cast<std::size_t>(count), ch));
    }

    DString Mki(int16_t v) {
        return DString(reinterpret_cast<const char *>(&v), sizeof(v));
    }

    DString Mkl(int32_t v) {
        return DString(reinterpret_cast<const char *>(&v), sizeof(v));
    }

    DString Mks(float v) {
        return DString(reinterpret_cast<const char *>(&v), sizeof(v));
    }

    DString Mkd(double v) {
        return DString(reinterpret_cast<const char *>(&v), sizeof(v));
    }

    DString MksMbf(float v) {
        char buf[4];
        if (MBF::IEEEToMSBinSingle(v, buf)) {
            RaiseIllegalFunctionCall();
        }
        return DString(buf, 4);
    }

    DString MkdMbf(double v) {
        char buf[8];
        if (MBF::IEEEToMSBinDouble(v, buf)) {
            RaiseIllegalFunctionCall();
        }
        return DString(buf, 8);
    }

    int16_t Cvi(const DString &s) {
        if (s.Length() < static_cast<int64_t>(sizeof(int16_t))) {
            return 0;
        }
        int16_t v;
        std::memcpy(&v, s.Data(), sizeof(v));
        return v;
    }

    int32_t Cvl(const DString &s) {
        if (s.Length() < static_cast<int64_t>(sizeof(int32_t))) {
            return 0;
        }
        int32_t v;
        std::memcpy(&v, s.Data(), sizeof(v));
        return v;
    }

    float Cvs(const DString &s) {
        if (s.Length() < static_cast<int64_t>(sizeof(float))) {
            return 0.0f;
        }
        float v;
        std::memcpy(&v, s.Data(), sizeof(v));
        return v;
    }

    double Cvd(const DString &s) {
        if (s.Length() < static_cast<int64_t>(sizeof(double))) {
            return 0.0;
        }
        double v;
        std::memcpy(&v, s.Data(), sizeof(v));
        return v;
    }

    float CvsMbf(const DString &s) {
        if (s.Length() < static_cast<int64_t>(sizeof(float))) {
            return 0.0f;
        }
        float v = 0.0f;
        if (MBF::MSBinToIEEESingle(s.Data(), &v)) {
            RaiseIllegalFunctionCall();
        }
        return v;
    }

    double CvdMbf(const DString &s) {
        if (s.Length() < static_cast<int64_t>(sizeof(double))) {
            return 0.0;
        }
        double v = 0.0;
        if (MBF::MSBinToIEEEDouble(s.Data(), &v)) {
            RaiseIllegalFunctionCall();
        }
        return v;
    }
} // namespace QBX::String
