#pragma once

#include <cstdint>
#include <string>

namespace qbx64 {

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

} // namespace qbx64
