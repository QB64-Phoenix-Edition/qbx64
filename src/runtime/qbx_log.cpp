// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_log.hpp"
#include "qbx_error.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <sstream>
#include <string>
#include <vector>

namespace QBX {

    namespace {

        std::mutex s_logMutex;
        bool s_initialized = false;
        LogLevel s_minLevel = LogLevel::None;
        bool s_consoleHandler = false;
        FILE *s_fileHandler = nullptr;
        std::array<bool, static_cast<std::size_t>(LogScope::Count)> s_enabledScopes{};
        std::chrono::steady_clock::time_point s_startTime;

        const char *LevelToString(LogLevel level) {
            switch (level) {
            case LogLevel::Trace:
                return "TRACE";
            case LogLevel::Information:
                return "INFO";
            case LogLevel::Warning:
                return "WARN";
            case LogLevel::Error:
                return "ERROR";
            default:
                return "UNKNOWN";
            }
        }

        const char *ScopeToString(LogScope scope) {
            switch (scope) {
            case LogScope::Runtime:
                return "runtime";
            case LogScope::QB64:
                return "QB64";
            case LogScope::Audio:
                return "libqb-audio";
            case LogScope::Image:
                return "libqb-image";
            case LogScope::System:
                return "system";
            case LogScope::Network:
                return "network";
            case LogScope::Console:
                return "console";
            default:
                return "";
            }
        }

        const char *GetEnvVar(const char *name1, const char *name2) {
            const char *val = std::getenv(name1);
            if (val && *val) {
                return val;
            }
            if (name2) {
                val = std::getenv(name2);
                if (val && *val) {
                    return val;
                }
            }
            return nullptr;
        }

    } // namespace

    void Log::Initialize() {
        std::lock_guard<std::mutex> lock(s_logMutex);
        if (s_initialized) {
            return;
        }
        s_initialized = true;
        s_startTime = std::chrono::steady_clock::now();

        // Default scopes: Runtime and QB64 are enabled
        s_enabledScopes[static_cast<std::size_t>(LogScope::Runtime)] = true;
        s_enabledScopes[static_cast<std::size_t>(LogScope::QB64)] = true;

        const char *handlersStr = GetEnvVar("QBX64_LOG_HANDLERS", "QB64PE_LOG_HANDLERS");
        if (handlersStr) {
            std::stringstream ss(handlersStr);
            std::string item;
            while (std::getline(ss, item, ',')) {
                std::transform(item.begin(), item.end(), item.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                if (item == "console") {
                    s_consoleHandler = true;
                } else if (item == "file") {
                    const char *filePath = GetEnvVar("QBX64_LOG_FILE_PATH", "QB64PE_LOG_FILE_PATH");
                    if (filePath && !s_fileHandler) {
                        s_fileHandler = std::fopen(filePath, "a");
                    }
                }
            }
        }

        const char *scopesStr = GetEnvVar("QBX64_LOG_SCOPES", "QB64PE_LOG_SCOPES");
        if (scopesStr) {
            std::fill(s_enabledScopes.begin(), s_enabledScopes.end(), false);
            s_enabledScopes[static_cast<std::size_t>(LogScope::Runtime)] = true;

            std::stringstream ss(scopesStr);
            std::string item;
            while (std::getline(ss, item, ',')) {
                std::transform(item.begin(), item.end(), item.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                if (item == "all") {
                    std::fill(s_enabledScopes.begin(), s_enabledScopes.end(), true);
                } else if (item == "qb64") {
                    s_enabledScopes[static_cast<std::size_t>(LogScope::QB64)] = true;
                } else if (item == "audio" || item == "libqb-audio") {
                    s_enabledScopes[static_cast<std::size_t>(LogScope::Audio)] = true;
                } else if (item == "image" || item == "libqb-image") {
                    s_enabledScopes[static_cast<std::size_t>(LogScope::Image)] = true;
                } else if (item == "system") {
                    s_enabledScopes[static_cast<std::size_t>(LogScope::System)] = true;
                } else if (item == "network") {
                    s_enabledScopes[static_cast<std::size_t>(LogScope::Network)] = true;
                } else if (item == "console") {
                    s_enabledScopes[static_cast<std::size_t>(LogScope::Console)] = true;
                }
            }
        }

        const char *levelStr = GetEnvVar("QBX64_LOG_LEVEL", "QB64PE_LOG_LEVEL");
        if (levelStr) {
            std::string lvl(levelStr);
            std::transform(lvl.begin(), lvl.end(), lvl.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
            if (lvl == "TRACE") {
                s_minLevel = LogLevel::Trace;
            } else if (lvl == "INFO" || lvl == "INFORMATION") {
                s_minLevel = LogLevel::Information;
            } else if (lvl == "WARN" || lvl == "WARNING") {
                s_minLevel = LogLevel::Warning;
            } else if (lvl == "ERROR") {
                s_minLevel = LogLevel::Error;
            } else if (lvl == "NONE") {
                s_minLevel = LogLevel::None;
            }
            if (!s_consoleHandler && !s_fileHandler && s_minLevel != LogLevel::None) {
                s_consoleHandler = true;
            }
        }
    }

    void Log::Shutdown() {
        std::lock_guard<std::mutex> lock(s_logMutex);
        if (s_fileHandler) {
            std::fclose(s_fileHandler);
            s_fileHandler = nullptr;
        }
    }

    int32_t Log::GetMinLevel() {
        Initialize();
        std::lock_guard<std::mutex> lock(s_logMutex);
        return static_cast<int32_t>(s_minLevel);
    }

    void Log::SetMinLevel(int32_t level) {
        Initialize();
        if (level < 1 || level > 5) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }
        std::lock_guard<std::mutex> lock(s_logMutex);
        s_minLevel = static_cast<LogLevel>(level);
        if (s_minLevel != LogLevel::None && !s_consoleHandler && !s_fileHandler) {
            s_consoleHandler = true;
        }
    }

    void Log::Write(LogLevel level, LogScope scope, std::string_view message, const char *file, int32_t line) {
        Initialize();
        std::lock_guard<std::mutex> lock(s_logMutex);
        if (s_minLevel == LogLevel::None) {
            return;
        }
        if (level < s_minLevel && level != LogLevel::Error) {
            return;
        }
        const std::size_t scopeIndex = static_cast<std::size_t>(scope);
        if (scopeIndex < s_enabledScopes.size() && !s_enabledScopes[scopeIndex] && level != LogLevel::Error) {
            return;
        }

        const auto now = std::chrono::steady_clock::now();
        const std::chrono::duration<double> elapsed = now - s_startTime;
        const double timestamp = elapsed.count();
        const char *levelName = LevelToString(level);
        const char *scopeName = ScopeToString(scope);

        auto outputTo = [&](FILE *out) {
            if (!out) {
                return;
            }
            if (file && *file) {
                std::fprintf(out, "[%0.5lf] %s %s %s: %d: %.*s\n", timestamp, levelName, scopeName, file, line, static_cast<int>(message.size()),
                             message.data());
            } else {
                std::fprintf(out, "[%0.5lf] %s %s %.*s\n", timestamp, levelName, scopeName, static_cast<int>(message.size()), message.data());
            }
            std::fflush(out);
        };

        if (s_consoleHandler) {
            outputTo(stderr);
        }
        if (s_fileHandler) {
            outputTo(s_fileHandler);
        }
    }

    void Log::Trace(const DString &message, const char *file, int32_t line) {
        Write(LogLevel::Trace, LogScope::QB64, static_cast<std::string_view>(message), file, line);
    }

    void Log::Info(const DString &message, const char *file, int32_t line) {
        Write(LogLevel::Information, LogScope::QB64, static_cast<std::string_view>(message), file, line);
    }

    void Log::Warn(const DString &message, const char *file, int32_t line) {
        Write(LogLevel::Warning, LogScope::QB64, static_cast<std::string_view>(message), file, line);
    }

    void Log::Error(const DString &message, const char *file, int32_t line) {
        Write(LogLevel::Error, LogScope::QB64, static_cast<std::string_view>(message), file, line);
    }

    void Log::Trace(std::string_view message, LogScope scope) {
        Write(LogLevel::Trace, scope, message);
    }

    void Log::Info(std::string_view message, LogScope scope) {
        Write(LogLevel::Information, scope, message);
    }

    void Log::Warn(std::string_view message, LogScope scope) {
        Write(LogLevel::Warning, scope, message);
    }

    void Log::Error(std::string_view message, LogScope scope) {
        Write(LogLevel::Error, scope, message);
    }

} // namespace QBX
