#include "qbx_string.hpp"

#include <cstring>
#include <string>

namespace QBC {

    DString::DString() : data("") {}

    DString::DString(const char *s) : data(s ? s : "") {}

    DString::DString(const char *s, int64_t len) : data(s && len > 0 ? std::string(s, static_cast<std::size_t>(len)) : "") {}

    DString::DString(const std::string &s) : data(s) {}

    DString::DString(const DString &other) : data(other.data) {}

    DString::DString(DString &&other) noexcept : data(std::move(other.data)) {}

    DString::~DString() = default;

    DString &DString::operator=(const DString &other) {
        if (this != &other) {
            data = other.data;
        }
        return *this;
    }

    DString &DString::operator=(DString &&other) noexcept {
        if (this != &other) {
            data = std::move(other.data);
        }
        return *this;
    }

    int64_t DString::Length() const {
        return static_cast<int64_t>(data.length());
    }

    const char *DString::Data() const {
        return data.c_str();
    }

    DString::operator std::string_view() const {
        return std::string_view(data.data(), data.size());
    }

    int64_t DString::Length(std::string_view s) {
        return static_cast<int64_t>(s.size());
    }

    bool DString::operator==(const DString &other) const {
        return data == other.data;
    }

    bool DString::operator!=(const DString &other) const {
        return data != other.data;
    }

    bool DString::operator<(const DString &other) const {
        return data < other.data;
    }

    bool DString::operator>(const DString &other) const {
        return data > other.data;
    }

    bool DString::operator<=(const DString &other) const {
        return data <= other.data;
    }

    bool DString::operator>=(const DString &other) const {
        return data >= other.data;
    }

    DString DString::operator+(std::string_view other) const {
        std::string result;
        result.reserve(data.size() + other.size());
        result.append(data);
        result.append(other.data(), other.size());
        return DString(result);
    }

} // namespace QBC
