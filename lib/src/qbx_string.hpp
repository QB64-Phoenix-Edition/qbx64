#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <string_view>

#include "qbx_string_util.hpp"

namespace QBX {

    class DString {
      public:
        DString() : data("") {}

        DString(const char *s);
        DString(const char *s, int64_t len);
        DString(const std::string &s);
        DString(const DString &other);
        DString(DString &&other) noexcept;
        ~DString() = default;

        DString &operator=(const DString &other);
        DString &operator=(DString &&other) noexcept;

        int64_t Length() const;
        const char *Data() const;

        [[nodiscard]] char *Data() {
            return data.data();
        }

        operator std::string_view() const;

        static DString Left(std::string_view s, int64_t count);
        static DString Right(std::string_view s, int64_t count);
        static DString Mid(std::string_view s, int64_t start, int64_t count = -1);
        static DString UCase(std::string_view s);
        static DString LCase(std::string_view s);
        static DString LTrim(std::string_view s);
        static DString RTrim(std::string_view s);
        static DString Trim(std::string_view s);
        static DString Chr(int64_t code);
        static int64_t Asc(std::string_view s, int64_t pos = 1);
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
        static int64_t Length(std::string_view s);
        static int64_t InStr(int64_t start, std::string_view haystack, std::string_view needle);
        static int64_t InStr(std::string_view haystack, std::string_view needle);

        bool operator==(const DString &other) const;
        bool operator!=(const DString &other) const;
        bool operator<(const DString &other) const;
        bool operator>(const DString &other) const;
        bool operator<=(const DString &other) const;
        bool operator>=(const DString &other) const;

        DString operator+(std::string_view other) const;

      private:
        std::string data;
    };

    namespace String {

        DString Space(int64_t n);
        int64_t Compare(std::string_view a, std::string_view b);
        std::string Chr(int64_t code);
        int64_t Asc(const std::string &s, int64_t pos = 1);

        // Helpers for PRINT/ECHO numeric formatting (leading/trailing spaces, 'E' -> 'D').
        std::string FormatPrintInt(int64_t value);
        std::string FormatPrintUInt(uint64_t value);
        std::string FormatPrintFloat(double value);

    } // namespace String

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

    } // namespace String
} // namespace QBX
