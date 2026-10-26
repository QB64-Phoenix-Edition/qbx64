#pragma once

#include "qbx_string.hpp"

#include <cstdint>
#include <string>

namespace QBX {
    namespace System {

        // Thrown by End() / SYSTEM / END to unwind the qbx_main stack and let
        // the main thread drive graceful shutdown instead of calling std::exit
        // from the program thread (which races with main-thread cleanup).
        class EndException {
          public:
            int32_t exitCode = 0;

            explicit EndException(int32_t code = 0) : exitCode(code) {}
        };

        // Thrown by RUN (bare or with line number) to unwind the procedure call stack
        // back to qbx_main() without leaking stack frames or resources.
        class RunRestartException {
          public:
            int32_t targetLabelId = 0; // 0 = first statement of main module; >0 = label ID

            explicit RunRestartException(int32_t labelId = 0) : targetLabelId(labelId) {}
        };

        void End(int32_t exitCode = 0);
        void System(int32_t exitCode = 0);
        int64_t CommandCount();
        DString Command();
        DString CommandArg(int64_t index);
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
        void RunProgram(const DString &filespec, const DString &params = DString(""));
        void Chain(const DString &moduleName, const DString &params = DString(""));
        int64_t Exit();
        bool CheckExit();

        extern int g_argc;
        extern char **g_argv;

    } // namespace System
} // namespace QBX
