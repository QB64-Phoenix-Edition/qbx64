#include "qbx_string.hpp"

#include <string>

namespace QBC {

    namespace {

        template <typename T> DString BinImpl(T value, int bits) {
            if (value == 0) {
                return DString("0");
            }
            std::string result;
            result.reserve(static_cast<std::size_t>(bits));
            bool started = false;
            for (int i = bits - 1; i >= 0; --i) {
                if (value & (static_cast<T>(1) << i)) {
                    started = true;
                    result.push_back('1');
                } else if (started) {
                    result.push_back('0');
                }
            }
            return DString(result);
        }

    } // namespace

    DString DString::Bin(uint8_t value) {
        return BinImpl(value, 8);
    }

    DString DString::Bin(uint16_t value) {
        return BinImpl(value, 16);
    }

    DString DString::Bin(uint32_t value) {
        return BinImpl(value, 32);
    }

    DString DString::Bin(uint64_t value) {
        return BinImpl(value, 64);
    }

} // namespace QBC
