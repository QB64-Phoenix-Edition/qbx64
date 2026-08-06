#pragma once

#include "qbx_string.hpp"

#include <cstdint>
#include <string>

namespace QBC {
    namespace System {

        void End();
        DString Command();
        DString CurrentDirectory();
        DString StartDirectory();
        DString OperatingSystem();
        std::string GetEnv(const std::string &name);
        void SetEnv(const std::string &expr);

        extern int g_argc;
        extern char **g_argv;

    } // namespace System
} // namespace QBC
