#include "qbx_filesystem.hpp"

#include <cstdint>
#include <string_view>

namespace QBC {

    void sub_put(int32_t fileNum, int64_t pos, std::string_view data, int32_t hasPos) {
        (void)fileNum;
        (void)pos;
        (void)data;
        (void)hasPos;
    }

} // namespace QBC
