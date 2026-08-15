#include "../qbx_system.hpp"

#include <filesystem>
#include <string>

namespace QBX {
    namespace System {

        int g_argc = 0;
        char **g_argv = nullptr;

        int64_t CommandCount() {
            return g_argc > 0 ? static_cast<int64_t>(g_argc - 1) : 0;
        }

        DString Command() {
            std::string result;
            for (int i = 1; i < g_argc; ++i) {
                if (i > 1) {
                    result += ' ';
                }
                if (g_argv[i]) {
                    result += g_argv[i];
                }
            }
            return DString(result);
        }

        DString CurrentDirectory() {
            return DString(std::filesystem::current_path().string());
        }

        DString StartDirectory() {
            return DString(std::filesystem::current_path().string());
        }

        DString OperatingSystem() {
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

    } // namespace System
} // namespace QBX
