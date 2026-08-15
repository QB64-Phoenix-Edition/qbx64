#pragma once

#include "qbx_string.hpp"

#include <cstdint>
#include <string>

namespace QBX {
    namespace System {

        void End();
        int64_t CommandCount();
        DString Command();
        DString CurrentDirectory();
        DString StartDirectory();
        DString OperatingSystem();
        DString Clipboard();
        void SetClipboard(const DString &text);
        int64_t ClipboardImage();
        void SetClipboardImage(int64_t handle);
        std::string GetEnv(const std::string &name);
        void SetEnv(const std::string &expr);
        int64_t EnvironmentCount();
        int64_t Exit();
        bool CheckExit();

        extern int g_argc;
        extern char **g_argv;

    } // namespace System
} // namespace QBX
