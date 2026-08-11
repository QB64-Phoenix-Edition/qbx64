#include "qbx_string.hpp"

#include <sstream>
#include <string>

namespace QBX {

    DString DString::Oct(int64_t value) {
        std::stringstream ss;
        ss << std::oct << value;
        return DString(ss.str());
    }

} // namespace QBX
