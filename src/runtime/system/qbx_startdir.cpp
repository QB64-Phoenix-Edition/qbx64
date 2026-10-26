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

        DString CommandArg(int64_t index) {
            if (index >= 1 && index < g_argc) {
                return DString(g_argv[index]);
            }
            return DString("");
        }

        DString CurrentDirectory() {
            return DString(std::filesystem::current_path().string());
        }

        DString StartDirectory() {
            return DString(std::filesystem::current_path().string());
        }

        DString OperatingSystem() {
#if defined(_WIN32)
#    define QBX_OS_SYSTEM_STR "[WINDOWS]"
#elif defined(__APPLE__)
#    define QBX_OS_SYSTEM_STR "[MACOSX][LINUX]"
#elif defined(__linux__)
#    define QBX_OS_SYSTEM_STR "[LINUX]"
#else
#    define QBX_OS_SYSTEM_STR "[UNKNOWN]"
#endif

#if INTPTR_MAX == INT64_MAX || defined(__x86_64__) || defined(_M_X64) || defined(__aarch64__) || defined(_M_ARM64)
#    define QBX_OS_BITS_STR "[64BIT]"
#else
#    define QBX_OS_BITS_STR "[32BIT]"
#endif

#if defined(__arm__) || defined(__aarch64__) || defined(_M_ARM) || defined(_M_ARM64)
#    define QBX_OS_ARCH_STR "[ARM]"
#else
#    define QBX_OS_ARCH_STR ""
#endif

            return DString(QBX_OS_SYSTEM_STR QBX_OS_BITS_STR QBX_OS_ARCH_STR);
        }

    } // namespace System
} // namespace QBX
