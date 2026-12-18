#pragma once

#include "string/qbx_string.hpp"

#include <cstdint>
#include <string_view>

namespace QBX {

    enum class LogLevel : int32_t { Trace = 1, Information = 2, Warning = 3, Error = 4, None = 5 };

    enum class LogScope : int32_t { Runtime = 0, QB64 = 1, Audio = 2, Image = 3, System = 4, Network = 5, Console = 6, Count = 7 };

    class Log {
      public:
        static void Initialize();
        static void Shutdown();

        static int32_t GetMinLevel();
        static void SetMinLevel(int32_t level);

        static void Write(LogLevel level, LogScope scope, std::string_view message, const char *file = nullptr, int32_t line = 0);

        // BASIC statement entry points
        static void Trace(const DString &message, const char *file = nullptr, int32_t line = 0);
        static void Info(const DString &message, const char *file = nullptr, int32_t line = 0);
        static void Warn(const DString &message, const char *file = nullptr, int32_t line = 0);
        static void Error(const DString &message, const char *file = nullptr, int32_t line = 0);

        // C++ internal runtime helpers
        static void Trace(std::string_view message, LogScope scope = LogScope::Runtime);
        static void Info(std::string_view message, LogScope scope = LogScope::Runtime);
        static void Warn(std::string_view message, LogScope scope = LogScope::Runtime);
        static void Error(std::string_view message, LogScope scope = LogScope::Runtime);
    };

} // namespace QBX
