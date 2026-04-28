#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <string_view>

namespace QBC {

    class String {
      public:
        String();
        String(const char *s);
        String(const char *s, intptr_t len);
        String(const std::string &s);
        String(const String &other);
        String(String &&other) noexcept;
        ~String();

        String &operator=(const String &other);
        String &operator=(String &&other) noexcept;

        intptr_t Length() const;
        const char *Data() const;

        static String Left(const String &s, int64_t count);
        static String Right(const String &s, int64_t count);
        static String Mid(const String &s, int64_t start, int64_t count = -1);
        static String UCase(const String &s);
        static String LCase(const String &s);
        static String LTrim(const String &s);
        static String RTrim(const String &s);
        static String Trim(const String &s);
        static String Chr(int32_t code);
        static int32_t Asc(const String &s, intptr_t pos = 1);
        static String Hex(int64_t value);
        static double Val(const String &s);
        static String Str(double value);
        static String Str(double value, int32_t digits);
        static String Str(double value, int32_t digits, int32_t flags);
        static intptr_t Length(const String &s);
        static int64_t InStr(int64_t start, const String &haystack, const String &needle);
        static int64_t InStr(const String &haystack, const String &needle);

        bool operator==(const String &other) const;
        bool operator!=(const String &other) const;
        bool operator<(const String &other) const;
        bool operator>(const String &other) const;
        bool operator<=(const String &other) const;
        bool operator>=(const String &other) const;

        String operator+(const String &other) const;

      private:
        std::string m_data;
    };

    String func_space(int32_t n);

    // Fixed-length string. N is the declared length in characters.
    // Default-initializes to NUL bytes on creation.
    // Assignment truncates longer sources and right-pads shorter ones with spaces.
    // Implicitly converts to String so all existing String operations work transparently.
    template <std::size_t N> struct FixedString {
        std::array<char, N> data{};

        FixedString() noexcept {
            data.fill('\0');
        }

        FixedString(std::string_view s) noexcept {
            Assign(s);
        }

        FixedString(const String &s) noexcept {
            Assign(std::string_view(s.Data(), static_cast<std::size_t>(s.Length())));
        }

        template <std::size_t M> FixedString(const FixedString<M> &other) noexcept {
            Assign(other.View());
        }

        FixedString &operator=(std::string_view s) noexcept {
            Assign(s);
            return *this;
        }

        FixedString &operator=(const String &s) noexcept {
            Assign(std::string_view(s.Data(), static_cast<std::size_t>(s.Length())));
            return *this;
        }

        template <std::size_t M> FixedString &operator=(const FixedString<M> &other) noexcept {
            Assign(other.View());
            return *this;
        }

        [[nodiscard]] std::string_view View() const noexcept {
            return std::string_view(data.data(), N);
        }

        static FixedString Zero() noexcept {
            return FixedString();
        }

        // Implicit conversion to String: exposes all N characters (including trailing spaces).
        operator String() const {
            return String(data.data(), static_cast<intptr_t>(N));
        }

        char &operator[](std::size_t index) {
            return data.at(index);
        }

        const char &operator[](std::size_t index) const {
            return data.at(index);
        }

        bool operator==(const String &other) const {
            return String(*this) == other;
        }

        bool operator!=(const String &other) const {
            return !(*this == other);
        }

        bool operator<(const String &other) const {
            return String(*this) < other;
        }

        bool operator>(const String &other) const {
            return String(*this) > other;
        }

        bool operator<=(const String &other) const {
            return !(*this > other);
        }

        bool operator>=(const String &other) const {
            return !(*this < other);
        }

      private:
        void Assign(std::string_view s) noexcept {
            const std::size_t len = std::min(N, s.size());
            std::copy_n(s.begin(), len, data.begin());
            if (len < N) {
                std::fill(data.begin() + static_cast<std::ptrdiff_t>(len), data.end(), ' ');
            }
        }
    };

    template <std::size_t N, std::size_t M> bool operator==(const FixedString<N> &lhs, const FixedString<M> &rhs) {
        return lhs.View() == rhs.View();
    }

    template <std::size_t N, std::size_t M> bool operator!=(const FixedString<N> &lhs, const FixedString<M> &rhs) {
        return !(lhs == rhs);
    }

    template <std::size_t N, std::size_t M> bool operator<(const FixedString<N> &lhs, const FixedString<M> &rhs) {
        return lhs.View() < rhs.View();
    }

    template <std::size_t N, std::size_t M> bool operator>(const FixedString<N> &lhs, const FixedString<M> &rhs) {
        return rhs < lhs;
    }

    template <std::size_t N, std::size_t M> bool operator<=(const FixedString<N> &lhs, const FixedString<M> &rhs) {
        return !(rhs < lhs);
    }

    template <std::size_t N, std::size_t M> bool operator>=(const FixedString<N> &lhs, const FixedString<M> &rhs) {
        return !(lhs < rhs);
    }

    template <std::size_t N> bool operator==(const String &lhs, const FixedString<N> &rhs) {
        return rhs == lhs;
    }

    template <std::size_t N> bool operator!=(const String &lhs, const FixedString<N> &rhs) {
        return !(lhs == rhs);
    }

    template <std::size_t N> bool operator<(const String &lhs, const FixedString<N> &rhs) {
        return lhs < String(rhs);
    }

    template <std::size_t N> bool operator>(const String &lhs, const FixedString<N> &rhs) {
        return lhs > String(rhs);
    }

    template <std::size_t N> bool operator<=(const String &lhs, const FixedString<N> &rhs) {
        return lhs <= String(rhs);
    }

    template <std::size_t N> bool operator>=(const String &lhs, const FixedString<N> &rhs) {
        return lhs >= String(rhs);
    }

} // namespace QBC
