#include "../qbx_error.hpp"
#include "../qbx_system.hpp"

#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>

#if defined(_WIN32)
#    ifndef WIN32_LEAN_AND_MEAN
#        define WIN32_LEAN_AND_MEAN
#    endif
#    ifndef NOMINMAX
#        define NOMINMAX
#    endif
#    include <windows.h>
#endif

#if defined(__APPLE__)
#    include <crt_externs.h>
#elif !defined(_WIN32)
extern "C" char **__environ;
#endif

namespace QBX {
    namespace System {

        std::string GetEnv(const std::string &name) {
            const char *value = std::getenv(name.c_str());
            return value ? value : "";
        }

        void SetEnv(const std::string &expr) {
            if (expr.empty()) {
                return;
            }

            std::size_t sep = expr.find('=');
            if (sep == std::string::npos) {
                sep = expr.find(' ');
            }
            if (sep == std::string::npos) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return;
            }

            std::string name = expr.substr(0, sep);
            std::string value = expr.substr(sep + 1);
            if (name.empty()) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return;
            }

            if (value.empty()) {
#if defined(_WIN32)
                _putenv_s(name.c_str(), "");
#else
                unsetenv(name.c_str());
#endif
                return;
            }

#if defined(_WIN32)
            _putenv_s(name.c_str(), value.c_str());
#else
            setenv(name.c_str(), value.c_str(), 1);
#endif
        }

        int64_t EnvironmentCount() {
#if defined(_WIN32)
            char *env = GetEnvironmentStringsA();
            if (!env)
                return 0;
            int64_t count = 0;
            for (char *p = env; *p != '\0'; p += std::strlen(p) + 1) {
                // Windows often includes hidden environment variables starting with '=' like '=C:=C:\'
                if (*p != '=') {
                    ++count;
                }
            }
            FreeEnvironmentStringsA(env);
            return count;
#elif defined(__linux__)
            // /proc/self/environ avoids copy-relocation issues with the public
            // 'environ' and '__environ' variables in dynamically-linked binaries.
            std::ifstream file("/proc/self/environ", std::ios::binary);
            if (!file) {
                return 0;
            }
            int64_t count = 0;
            char ch = 0;
            while (file.get(ch)) {
                if (ch == '\0') {
                    ++count;
                }
            }
            return count;
#elif defined(__APPLE__)
            int64_t count = 0;
            char **env = *_NSGetEnviron();
            if (env) {
                while (env[count] != nullptr) {
                    ++count;
                }
            }
            return count;
#else
            int64_t count = 0;
            if (__environ) {
                while (__environ[count] != nullptr) {
                    ++count;
                }
            }
            return count;
#endif
        }

    } // namespace System
} // namespace QBX
