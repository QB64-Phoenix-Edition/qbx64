#include "qbx_console.hpp"
#include "qbx_string.hpp"

#include <string>

namespace QBC {

    void Console::PrintSpc(int32_t count) {
        if (count < 0) {
            count = 0;
        }
        const int32_t xsize = Width();
        if (xsize > 0) {
            count %= xsize;
        }
        if (count > 0) {
            std::string pad(static_cast<std::size_t>(count), ' ');
            Print(DString(pad), false);
        }
    }

    DString func_spc(int32_t count) {
        if (count <= 0) {
            return DString();
        }
        return DString(std::string(static_cast<std::size_t>(count), ' '));
    }

} // namespace QBC
