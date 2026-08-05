#include "qbx_filesystem.hpp"

#include <filesystem>

namespace QBC {

    void sub_kill(std::string_view path) {
        std::error_code ec;
        std::filesystem::remove(std::filesystem::path(path), ec);
    }

} // namespace QBC
