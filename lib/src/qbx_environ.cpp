#include "qbx_error.hpp"
#include "qbx_system.hpp"

#include <cstdlib>
#include <string>

namespace QBC {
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
                Error::Raise(static_cast<int32_t>(Error::IllegalFunctionCall));
                return;
            }

            std::string name = expr.substr(0, sep);
            std::string value = expr.substr(sep + 1);
            if (name.empty()) {
                Error::Raise(static_cast<int32_t>(Error::IllegalFunctionCall));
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

    } // namespace System
} // namespace QBC
