#include "qbx_filesystem.hpp"

#include <filesystem>
#include <string>

namespace QBC {

    int __qbc_argc = 0;
    char **__qbc_argv = nullptr;

    DString func_command() {
        std::string result;
        for (int i = 1; i < __qbc_argc; ++i) {
            if (i > 1) {
                result += ' ';
            }
            if (__qbc_argv[i]) {
                result += __qbc_argv[i];
            }
        }
        return DString(result);
    }

    DString func_curdir() {
        return DString(std::filesystem::current_path().string());
    }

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
