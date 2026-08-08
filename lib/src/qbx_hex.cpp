#include "qbx_string.hpp"

#include <sstream>
#include <string>

namespace QBX {

    DString DString::Hex(int64_t value) {
        std::stringstream ss;
        ss << std::hex << std::uppercase << value;
        return DString(ss.str());
    }

} // namespace QBX
