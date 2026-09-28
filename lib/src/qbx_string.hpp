#include <cstring>
#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <sstream>
#include <string>
#include <string_view>

#include "qbx_string_util.hpp"

namespace QBX {

    class DString {
      public:
        DString() : data(""), extData(nullptr), extSize(0), isExternal(false) {}

        DString(const char *s);
        DString(const char *s, int64_t len);
        DString(const std::string &s);
        DString(const DString &other);
        DString(DString &&other) noexcept;
        ~DString() = default;

        DString &operator=(const DString &other);
        DString &operator=(DString &&other) noexcept;

        int64_t Length() const {
            return static_cast<int64_t>(isExternal ? extSize : data.length());
        }

        const char *Data() const {
            return isExternal ? extData : data.c_str();
        }

        [[nodiscard]] char *Data() {
            return isExternal ? extData : data.data();
        }

        operator std::string_view() const {
            return isExternal ? std::string_view(extData, extSize) : std::string_view(data.data(), data.size());
        }

        static DString Left(std::string_view s, int64_t count);
        static DString Right(std::string_view s, int64_t count);
        static DString Mid(std::string_view s, int64_t start, int64_t count = -1);
        static DString UCase(std::string_view s);
        static DString LCase(std::string_view s);
        static DString LTrim(std::string_view s);
        static DString RTrim(std::string_view s);
        static DString Trim(std::string_view s);
        static DString Chr(int64_t code);

        static constexpr int64_t Asc(std::string_view s, int64_t pos = 1) {
            if (pos < 1 || pos > static_cast<int64_t>(s.size())) {
                return 0;
            }
            return static_cast<int64_t>(static_cast<uint8_t>(s[static_cast<std::size_t>(pos - 1)]));
        }

        static DString Hex(int64_t value);
        static DString Oct(int64_t value);
        static DString Bin(int64_t value, int32_t bits);
        static DString Bin(long double value);
        static double Val(std::string_view s);
        static DString Str(double value);
        static DString Str(double value, int32_t digits);
        static DString Str(double value, int32_t digits, int32_t flags);
        static DString ToStr(int64_t value);
        static DString ToStr(int64_t value, int32_t digits);
        static DString ToStr(uint64_t value);
        static DString ToStr(uint64_t value, int32_t digits);
        static DString ToStr(float value);
        static DString ToStr(float value, int32_t digits);
        static DString ToStr(double value);
        static DString ToStr(double value, int32_t digits);
        static DString ToStr(long double value);
        static DString ToStr(long double value, int32_t digits);

        static constexpr int64_t Length(std::string_view s) {
            return static_cast<int64_t>(s.size());
        }

        static int64_t InStr(int64_t start, std::string_view haystack, std::string_view needle);
        static int64_t InStr(std::string_view haystack, std::string_view needle);
        static int64_t InStrRev(int64_t start, std::string_view haystack, std::string_view needle);
        static int64_t InStrRev(std::string_view haystack, std::string_view needle);

        bool operator==(const DString &other) const;
        bool operator!=(const DString &other) const;
        bool operator<(const DString &other) const;
        bool operator>(const DString &other) const;
        bool operator<=(const DString &other) const;
        bool operator>=(const DString &other) const;

        DString operator+(std::string_view other) const;

      private:
        std::string data;
        char *extData = nullptr;
        std::size_t extSize = 0;
        bool isExternal = false;

      public:
        void SetExternal(char *buf, std::size_t size) noexcept {
            isExternal = true;
            extData = buf;
            extSize = size;
            data.clear();
        }
    };

    namespace String {
        void RaiseIllegalFunctionCall();

        DString Space(int64_t n);
        int64_t Compare(std::string_view a, std::string_view b);
        int64_t ICompare(std::string_view a, std::string_view b);
        std::string Chr(int64_t code);
        int64_t Asc(const std::string &s, int64_t pos = 1);

        // Helpers for PRINT/ECHO numeric formatting (leading/trailing spaces, 'E' -> 'D').
        std::string FormatPrintInt(int64_t value);
        std::string FormatPrintUInt(uint64_t value);
        std::string FormatPrintFloat(double value);

    } // namespace String

    inline DString DString::Chr(int64_t code) {
        char c = static_cast<char>(code);
        return DString(&c, 1);
    }

    inline DString DString::Left(std::string_view s, int64_t count) {
        if (count <= 0) {
            return {};
        }
        if (count >= static_cast<int64_t>(s.size())) {
            return DString(std::string(s));
        }
        return DString(std::string(s.substr(0, static_cast<std::size_t>(count))));
    }

    inline DString DString::Right(std::string_view s, int64_t count) {
        if (count <= 0) {
            return {};
        }
        if (count >= static_cast<int64_t>(s.size())) {
            return DString(std::string(s));
        }
        return DString(std::string(s.substr(s.size() - static_cast<std::size_t>(count))));
    }

    inline DString DString::Mid(std::string_view s, int64_t start, int64_t count) {
        if (start <= 0) {
            start = 1;
        }
        if (start > static_cast<int64_t>(s.size())) {
            return DString();
        }
        std::size_t sub_start = static_cast<std::size_t>(start - 1);
        if (count < 0) {
            return DString(std::string(s.substr(sub_start)));
        }
        return DString(std::string(s.substr(sub_start, static_cast<std::size_t>(count))));
    }

    inline DString DString::UCase(std::string_view s) {
        return DString(QBX::String::ToUpper(s));
    }

    inline DString DString::LCase(std::string_view s) {
        return DString(QBX::String::ToLower(s));
    }

    inline DString DString::LTrim(std::string_view s) {
        auto v = QBX::String::LeftTrim(s);
        return DString(v.data(), static_cast<int64_t>(v.size()));
    }

    inline DString DString::RTrim(std::string_view s) {
        auto v = QBX::String::RightTrim(s);
        return DString(v.data(), static_cast<int64_t>(v.size()));
    }

    inline DString DString::Trim(std::string_view s) {
        auto v = QBX::String::Trim(s);
        return DString(v.data(), static_cast<int64_t>(v.size()));
    }

    inline DString DString::Hex(int64_t value) {
        std::stringstream ss;
        ss << std::hex << std::uppercase << value;
        return DString(ss.str());
    }

    inline DString DString::Oct(int64_t value) {
        std::stringstream ss;
        ss << std::oct << value;
        return DString(ss.str());
    }

    inline double DString::Val(std::string_view s) {
        try {
            return std::stod(std::string(s));
        } catch (...) {
            return 0.0;
        }
    }

    inline int64_t DString::InStr(int64_t start, std::string_view haystack, std::string_view needle) {
        if (start <= 0) {
            start = 1;
        }
        if (start > static_cast<int64_t>(haystack.size())) {
            return 0;
        }

        std::size_t pos = haystack.find(needle, static_cast<std::size_t>(start - 1));
        return pos != std::string::npos ? static_cast<int64_t>(pos) + 1 : 0;
    }

    inline int64_t DString::InStr(std::string_view haystack, std::string_view needle) {
        return InStr(1, haystack, needle);
    }

    inline int64_t DString::InStrRev(int64_t start, std::string_view haystack, std::string_view needle) {
        if (haystack.empty() || needle.size() > haystack.size()) {
            return 0;
        }
        if (needle.empty()) {
            if (start >= 1 && start <= static_cast<int64_t>(haystack.size())) {
                return start;
            }
            return static_cast<int64_t>(haystack.size());
        }
        std::size_t pos = haystack.size() - needle.size();
        if (start >= 1 && start <= static_cast<int64_t>(haystack.size())) {
            pos = std::min(pos, static_cast<std::size_t>(start - 1));
        }
        std::size_t found = haystack.rfind(needle, pos);
        return found != std::string_view::npos ? static_cast<int64_t>(found + 1) : 0;
    }

    inline int64_t DString::InStrRev(std::string_view haystack, std::string_view needle) {
        return InStrRev(0, haystack, needle);
    }

    // Fixed-length string. N is the declared length in characters.
    // Default-initializes to NUL bytes on creation.
    // Assignment truncates longer sources and right-pads shorter ones with spaces.
    // Implicitly converts to DString so all existing DString operations work transparently.
    template <std::size_t N> class FString {
      public:
        FString() noexcept {
            data.fill('\0');
        }

        FString(std::string_view s) noexcept {
            Assign(s);
        }

        FString(const DString &s) noexcept {
            Assign(std::string_view(s.Data(), static_cast<std::size_t>(s.Length())));
        }

        template <std::size_t M> FString(const FString<M> &other) noexcept {
            Assign(other.View());
        }

        FString &operator=(std::string_view s) noexcept {
            Assign(s);
            return *this;
        }

        FString &operator=(const DString &s) noexcept {
            Assign(std::string_view(s.Data(), static_cast<std::size_t>(s.Length())));
            return *this;
        }

        template <std::size_t M> FString &operator=(const FString<M> &other) noexcept {
            Assign(other.View());
            return *this;
        }

        [[nodiscard]] constexpr int64_t Length() const noexcept {
            return static_cast<int64_t>(N);
        }

        [[nodiscard]] std::string_view View() const noexcept {
            return std::string_view(data.data(), N);
        }

        [[nodiscard]] char *Data() noexcept {
            return data.data();
        }

        [[nodiscard]] const char *Data() const noexcept {
            return data.data();
        }

        operator std::string_view() const noexcept {
            return View();
        }

        // Implicit conversion to DString: exposes all N characters (including trailing spaces).
        operator DString() const {
            return DString(data.data(), static_cast<int64_t>(N));
        }

        char &operator[](std::size_t index) {
            return data.at(index);
        }

        const char &operator[](std::size_t index) const {
            return data.at(index);
        }

        bool operator==(const DString &other) const {
            return DString(*this) == other;
        }

        bool operator!=(const DString &other) const {
            return !(*this == other);
        }

        bool operator<(const DString &other) const {
            return DString(*this) < other;
        }

        bool operator>(const DString &other) const {
            return DString(*this) > other;
        }

        bool operator<=(const DString &other) const {
            return !(*this > other);
        }

        bool operator>=(const DString &other) const {
            return !(*this < other);
        }

      private:
        std::array<char, N> data{};

        void Assign(std::string_view s) noexcept {
            const std::size_t len = std::min(N, s.size());
            std::copy_n(s.begin(), len, data.begin());
            if (len < N) {
                std::fill(data.begin() + static_cast<std::ptrdiff_t>(len), data.end(), ' ');
            }
        }
    };

    template <std::size_t N, std::size_t M> bool operator==(const FString<N> &lhs, const FString<M> &rhs) {
        return lhs.View() == rhs.View();
    }

    template <std::size_t N, std::size_t M> bool operator!=(const FString<N> &lhs, const FString<M> &rhs) {
        return !(lhs == rhs);
    }

    template <std::size_t N, std::size_t M> bool operator<(const FString<N> &lhs, const FString<M> &rhs) {
        return lhs.View() < rhs.View();
    }

    template <std::size_t N, std::size_t M> bool operator>(const FString<N> &lhs, const FString<M> &rhs) {
        return rhs < lhs;
    }

    template <std::size_t N, std::size_t M> bool operator<=(const FString<N> &lhs, const FString<M> &rhs) {
        return !(rhs < lhs);
    }

    template <std::size_t N, std::size_t M> bool operator>=(const FString<N> &lhs, const FString<M> &rhs) {
        return !(lhs < rhs);
    }

    template <std::size_t N> bool operator==(const DString &lhs, const FString<N> &rhs) {
        return rhs == lhs;
    }

    template <std::size_t N> bool operator!=(const DString &lhs, const FString<N> &rhs) {
        return !(lhs == rhs);
    }

    template <std::size_t N> bool operator<(const DString &lhs, const FString<N> &rhs) {
        return lhs < DString(rhs);
    }

    template <std::size_t N> bool operator>(const DString &lhs, const FString<N> &rhs) {
        return lhs > DString(rhs);
    }

    template <std::size_t N> bool operator<=(const DString &lhs, const FString<N> &rhs) {
        return lhs <= DString(rhs);
    }

    template <std::size_t N> bool operator>=(const DString &lhs, const FString<N> &rhs) {
        return lhs >= DString(rhs);
    }

    namespace String {
        void RaiseIllegalFunctionCall();

        // String repetition (STRING$)
        DString Repeat(int64_t count, int64_t code);
        DString Repeat(int64_t count, std::string_view s);

        // MK$ packing functions
        DString Mki(int16_t v);
        DString Mkl(int32_t v);
        DString Mks(float v);
        DString Mkd(double v);
        DString MksMbf(float v);
        DString MkdMbf(double v);

        template <typename T> inline DString Mk(const T &val, std::size_t size = sizeof(T)) {
            std::string s(size, '\0');
            std::memcpy(s.data(), &val, size);
            return DString(s.data(), static_cast<int64_t>(size));
        }

        // CV unpacking functions
        int16_t Cvi(const DString &s);
        int32_t Cvl(const DString &s);
        float Cvs(const DString &s);
        double Cvd(const DString &s);
        float CvsMbf(const DString &s);
        double CvdMbf(const DString &s);

        template <typename T> inline T Cv(const DString &s, std::size_t size = sizeof(T)) {
            const std::size_t n = std::min(size, static_cast<std::size_t>(std::max<int64_t>(0, s.Length())));
            T val{};
            if (n > 0) {
                std::memcpy(&val, s.Data(), n);
            }
            return val;
        }

        template <typename T, typename RawT> inline T CvBit(const DString &s, std::size_t size) {
            const std::size_t n = std::min(size, static_cast<std::size_t>(std::max<int64_t>(0, s.Length())));
            RawT raw = 0;
            if (n > 0) {
                std::memcpy(&raw, s.Data(), n);
            }
            return static_cast<T>(raw);
        }

        inline DString Space(int64_t n) {
            return DString(std::string(static_cast<std::size_t>(n), ' '));
        }

        inline int64_t Compare(std::string_view a, std::string_view b) {
            if (a < b) {
                return -1;
            }
            if (a > b) {
                return 1;
            }
            return 0;
        }

        inline int64_t ICompare(std::string_view a, std::string_view b) {
            auto len = std::min(a.size(), b.size());
            for (std::size_t i = 0; i < len; ++i) {
                int c1 = std::tolower(static_cast<unsigned char>(a[i]));
                int c2 = std::tolower(static_cast<unsigned char>(b[i]));
                if (c1 < c2)
                    return -1;
                if (c1 > c2)
                    return 1;
            }
            if (a.size() < b.size())
                return -1;
            if (a.size() > b.size())
                return 1;
            return 0;
        }

        inline std::string Chr(int64_t code) {
            char c = static_cast<char>(code);
            return std::string(1, c);
        }

        inline int64_t Asc(const std::string &s, int64_t pos) {
            if (pos < 1 || pos > static_cast<int64_t>(s.size())) {
                return 0;
            }
            return static_cast<int64_t>(static_cast<uint8_t>(s[static_cast<std::size_t>(pos - 1)]));
        }

        [[nodiscard]] static inline DString ToUpper(const DString &s) {
            return DString(ToUpper(std::string_view(s)));
        }

        [[nodiscard]] static inline DString ToLower(const DString &s) {
            return DString(ToLower(std::string_view(s)));
        }

        template <std::size_t N> [[nodiscard]] static inline FString<N> ToUpper(const FString<N> &s) {
            return FString<N>(ToUpper(s.View()));
        }

        template <std::size_t N> [[nodiscard]] static inline FString<N> ToLower(const FString<N> &s) {
            return FString<N>(ToLower(s.View()));
        }

        [[nodiscard]] static inline DString LeftTrim(const DString &s) {
            auto v = LeftTrim(std::string_view(s));
            return DString(v.data(), static_cast<int64_t>(v.size()));
        }

        [[nodiscard]] static inline DString RightTrim(const DString &s) {
            auto v = RightTrim(std::string_view(s));
            return DString(v.data(), static_cast<int64_t>(v.size()));
        }

        [[nodiscard]] static inline DString Trim(const DString &s) {
            auto v = Trim(std::string_view(s));
            return DString(v.data(), static_cast<int64_t>(v.size()));
        }

        [[nodiscard]] static inline std::string TrimCopy(const DString &s) {
            return TrimCopy(std::string_view(s));
        }

        template <std::size_t N> [[nodiscard]] static inline FString<N> LeftTrim(const FString<N> &s) {
            return FString<N>(LeftTrim(s.View()));
        }

        template <std::size_t N> [[nodiscard]] static inline FString<N> RightTrim(const FString<N> &s) {
            return FString<N>(RightTrim(s.View()));
        }

        template <std::size_t N> [[nodiscard]] static inline FString<N> Trim(const FString<N> &s) {
            return FString<N>(Trim(s.View()));
        }

        template <std::size_t N> [[nodiscard]] static inline std::string TrimCopy(const FString<N> &s) {
            return TrimCopy(s.View());
        }

        template <typename T> static inline void SetAsc(T &s, int64_t pos, int64_t code) {
            if (pos >= 1 && pos <= static_cast<int64_t>(std::string_view(s).size())) {
                s.Data()[static_cast<std::size_t>(pos - 1)] = static_cast<char>(static_cast<uint8_t>(code));
            } else {
                QBX::String::RaiseIllegalFunctionCall();
            }
        }

        template <typename T> static inline void LSet(T &dest, std::string_view srcView) {
            char *destPtr = dest.Data();
            std::size_t destLen = dest.Length();
            std::size_t copyLen = std::min(destLen, srcView.size());
            if (copyLen > 0) {
                std::memcpy(destPtr, srcView.data(), copyLen);
            }
            if (copyLen < destLen) {
                std::memset(destPtr + copyLen, ' ', destLen - copyLen);
            }
        }

        template <typename T> static inline void RSet(T &dest, std::string_view srcView) {
            char *destPtr = dest.Data();
            std::size_t destLen = dest.Length();
            std::size_t copyLen = std::min(destLen, srcView.size());
            if (copyLen < destLen) {
                std::memset(destPtr, ' ', destLen - copyLen);
                if (copyLen > 0) {
                    std::memcpy(destPtr + (destLen - copyLen), srcView.data(), copyLen);
                }
            } else {
                if (copyLen > 0) {
                    std::memcpy(destPtr, srcView.data(), copyLen);
                }
            }
        }

        inline void MidStatement(char *targetData, int64_t targetLen, int64_t start, int64_t length, std::string_view replacement) {
            if (start <= 0 || start > targetLen) {
                RaiseIllegalFunctionCall();
                return;
            }
            if (length < -1) {
                RaiseIllegalFunctionCall();
                return;
            }
            int64_t remLen = static_cast<int64_t>(replacement.size());
            int64_t copyLen = (length >= 0 && length < remLen) ? length : remLen;
            int64_t space = targetLen - (start - 1);
            if (copyLen > space) {
                copyLen = space;
            }
            if (copyLen <= 0 || !targetData) {
                return;
            }
            std::memcpy(targetData + (start - 1), replacement.data(), static_cast<std::size_t>(copyLen));
        }

        inline void MidStatement(DString &target, int64_t start, int64_t length, std::string_view replacement) {
            MidStatement(target.Data(), target.Length(), start, length, replacement);
        }

        template <std::size_t N> inline void MidStatement(FString<N> &target, int64_t start, int64_t length, std::string_view replacement) {
            MidStatement(target.Data(), static_cast<int64_t>(N), start, length, replacement);
        }

        inline void AscStatement(char *targetData, int64_t targetLen, int64_t position, int64_t code) {
            if (position <= 0 || position > targetLen) {
                RaiseIllegalFunctionCall();
                return;
            }
            if (code < 0 || code > 255) {
                RaiseIllegalFunctionCall();
                return;
            }
            if (!targetData) {
                return;
            }
            targetData[position - 1] = static_cast<char>(static_cast<uint8_t>(code));
        }

        inline void AscStatement(DString &target, int64_t position, int64_t code) {
            AscStatement(target.Data(), target.Length(), position, code);
        }

        template <std::size_t N> inline void AscStatement(FString<N> &target, int64_t position, int64_t code) {
            AscStatement(target.Data(), static_cast<int64_t>(N), position, code);
        }
    } // namespace String
} // namespace QBX
