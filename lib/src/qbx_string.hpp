#pragma once

#include "qbx64.hpp"
#include <string>
#include <iostream>

namespace qbx64 {

class String {
public:
    String();
    String(const char* s);
    String(const char* s, intptr_t len);
    String(const std::string& s);
    String(const String& other);
    String(String&& other) noexcept;
    ~String();

    String& operator=(const String& other);
    String& operator=(String&& other) noexcept;

    intptr_t Length() const;
    const char* Data() const;
    bool IsEmpty() const { return m_data.empty(); }

    // BASIC-like operations
    static String Left(const String& s, int64_t count);
    static String Right(const String& s, int64_t count);
    static String Mid(const String& s, int64_t start, int64_t count = -1);
    static String UCase(const String& s);
    static String LCase(const String& s);
    static String Trim(const String& s);
    static String LTrim(const String& s);
    static String RTrim(const String& s);
    static String Chr(int32_t code);
    static int32_t Asc(const String& s, intptr_t pos = 1);
    static String Hex(int64_t value);
    static double Val(const String& s);
    static String Str(double value);

    bool operator==(const String& other) const;
    bool operator!=(const String& other) const;
    bool operator<(const String& other) const;
    bool operator>(const String& other) const;
    bool operator<=(const String& other) const;
    bool operator>=(const String& other) const;
    String operator+(const String& other) const;

private:
    std::string m_data;
};

template<>
inline String DataStore::Read<String>() {
    if (m_index >= (intptr_t)m_data.size()) return String();
    std::any val = m_data[m_index++];
    if (val.type() == typeid(String)) return std::any_cast<String>(val);
    return String();
}

} // namespace qbx64
