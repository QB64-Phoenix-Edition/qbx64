#include "qbx_filesystem.hpp"

#include <filesystem>
#include <string>

namespace QBC {

    DString func__startdir() {
        return DString(std::filesystem::current_path().string());
    }

    DString func__os() {
#if defined(_WIN32)
        return DString("WINDOWS");
#elif defined(__APPLE__)
        return DString("MACOSX");
#elif defined(__linux__)
        return DString("LINUX");
#else
        return DString("UNKNOWN");
#endif
    }

} // namespace QBC
