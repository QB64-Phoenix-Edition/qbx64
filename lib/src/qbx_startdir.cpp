#include "qbx_filesystem.hpp"

#include <filesystem>
#include <string>

namespace QBC {

    DString func__startdir() {
        return DString(std::filesystem::current_path().string());
    }

} // namespace QBC
