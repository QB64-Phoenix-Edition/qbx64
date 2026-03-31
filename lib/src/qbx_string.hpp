#pragma once

#include "qbx64.hpp"
#include <string>
#include <iostream>

namespace qbx64 {

class String {
public:
    String();
    String(const char* s);
    String(const std::string& s);
    String(const String& other);
    String(String&& other) noexcept;
    ~String();

    String& operator=(const String& other);
    String& operator=(String&& other) noexcept;

    size_t Length() const;
    const char* Data() const;

    // BASIC-like operations
    static String Left(const String& s, int64_t count);
    static String Right(const String& s, int64_t count);
    static String Mid(const String& s, int64_t start, int64_t count = -1);
    static String UCase(const String& s);
    static String LCase(const String& s);
    static String Trim(const String& s);

    bool operator==(const String& other) const;
    bool operator!=(const String& other) const;
    String operator+(const String& other) const;

private:
    std::string m_data;
};

template<>
inline qbs* DataStore::Read<qbs*>() {
    if (m_index >= (intptr_t)m_data.size()) return nothingstring;
    std::any val = m_data[m_index++];
    if (val.type() == typeid(qbs*)) return std::any_cast<qbs*>(val);
    return nothingstring;
}

} // namespace qbx64
