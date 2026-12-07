// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_string.hpp"

#include <cstring>
#include <string>

namespace QBX {

    DString::DString(const char *s) : data(s ? s : ""), extData(nullptr), extSize(0), isExternal(false) {}

    DString::DString(const char *s, int64_t len)
        : data(s && len > 0 ? std::string(s, static_cast<std::size_t>(len)) : ""), extData(nullptr), extSize(0), isExternal(false) {}

    DString::DString(const std::string &s) : data(s), extData(nullptr), extSize(0), isExternal(false) {}

    DString::DString(const DString &other)
        : data(other.isExternal ? std::string(other.extData, other.extSize) : other.data), extData(nullptr), extSize(0), isExternal(false) {}

    DString::DString(DString &&other) noexcept : data(std::move(other.data)), extData(other.extData), extSize(other.extSize), isExternal(other.isExternal) {
        other.isExternal = false;
        other.extData = nullptr;
        other.extSize = 0;
    }

    DString &DString::operator=(const DString &other) {
        if (this != &other) {
            isExternal = false;
            extData = nullptr;
            extSize = 0;
            data = other.isExternal ? std::string(other.extData, other.extSize) : other.data;
        }
        return *this;
    }

    DString &DString::operator=(DString &&other) noexcept {
        if (this != &other) {
            isExternal = other.isExternal;
            extData = other.extData;
            extSize = other.extSize;
            data = std::move(other.data);
            other.isExternal = false;
            other.extData = nullptr;
            other.extSize = 0;
        }
        return *this;
    }

    bool DString::operator==(const DString &other) const {
        return std::string_view(*this) == std::string_view(other);
    }

    bool DString::operator!=(const DString &other) const {
        return std::string_view(*this) != std::string_view(other);
    }

    bool DString::operator<(const DString &other) const {
        return std::string_view(*this) < std::string_view(other);
    }

    bool DString::operator>(const DString &other) const {
        return std::string_view(*this) > std::string_view(other);
    }

    bool DString::operator<=(const DString &other) const {
        return std::string_view(*this) <= std::string_view(other);
    }

    bool DString::operator>=(const DString &other) const {
        return std::string_view(*this) >= std::string_view(other);
    }

    DString DString::operator+(std::string_view other) const {
        std::string result;
        auto sv = std::string_view(*this);
        result.reserve(sv.size() + other.size());
        result.append(sv.data(), sv.size());
        result.append(other.data(), other.size());
        return DString(result);
    }

} // namespace QBX
