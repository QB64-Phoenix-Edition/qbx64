#include "qbx64.hpp"

#include <cstdlib>
#include <string>

namespace QBC {

    std::string qbc_getenv(const std::string &name) {
        const char *value = std::getenv(name.c_str());
        return value ? value : "";
    }

    void qbc_setenv(const std::string &expr) {
        if (expr.empty()) {
            return;
        }

        std::size_t sep = expr.find('=');
        if (sep == std::string::npos) {
            sep = expr.find(' ');
        }
        if (sep == std::string::npos) {
            sub_error(static_cast<int32_t>(Error::IllegalFunctionCall));
            return;
        }

        std::string name = expr.substr(0, sep);
        std::string value = expr.substr(sep + 1);
        if (name.empty()) {
            sub_error(static_cast<int32_t>(Error::IllegalFunctionCall));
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

} // namespace QBC
