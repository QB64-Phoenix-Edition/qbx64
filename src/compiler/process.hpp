#pragma once

#include <string>
#include <vector>

#if defined(_WIN32)
#    ifndef NOMINMAX
#        define NOMINMAX
#    endif
#    ifndef WIN32_LEAN_AND_MEAN
#        define WIN32_LEAN_AND_MEAN
#    endif
#    include <windows.h>
#else
#    include <sys/types.h>
#    include <sys/wait.h>
#    include <unistd.h>
#endif

namespace QBC {
    namespace Process {

#if defined(_WIN32)
        inline std::string EscapeWinArg(const std::string &arg) {
            if (arg.empty()) {
                return "\"\"";
            }

            bool needsQuotes = arg.find_first_of(" \t\n\v\"") != std::string::npos;
            if (!needsQuotes) {
                return arg;
            }

            std::string out;
            out.reserve(arg.size() + 2);
            out.push_back('"');

            std::size_t backslashes = 0;
            for (char c : arg) {
                if (c == '\\') {
                    ++backslashes;
                } else if (c == '"') {
                    out.append(backslashes * 2 + 1, '\\');
                    backslashes = 0;
                    out.push_back(c);
                } else {
                    if (backslashes > 0) {
                        out.append(backslashes, '\\');
                        backslashes = 0;
                    }
                    out.push_back(c);
                }
            }

            if (backslashes > 0) {
                out.append(backslashes * 2, '\\');
            }
            out.push_back('"');
            return out;
        }
#endif

        inline int Run(const std::vector<std::string> &command, std::string *errText = nullptr) {
            if (command.empty()) {
                if (errText) {
                    *errText = "empty command";
                }
                return -1;
            }

#if defined(_WIN32)
            std::string commandLine;
            commandLine.reserve(1024);
            for (const std::string &arg : command) {
                if (!commandLine.empty()) {
                    commandLine.push_back(' ');
                }
                commandLine += EscapeWinArg(arg);
            }

            STARTUPINFOA startupInfo{};
            startupInfo.cb = sizeof(startupInfo);
            PROCESS_INFORMATION processInfo{};

            if (!CreateProcessA(nullptr, commandLine.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startupInfo, &processInfo)) {
                if (errText) {
                    *errText = "failed to create process";
                }
                return -1;
            }

            WaitForSingleObject(processInfo.hProcess, INFINITE);

            DWORD exitCode = 0;
            if (!GetExitCodeProcess(processInfo.hProcess, &exitCode)) {
                exitCode = 1;
            }

            CloseHandle(processInfo.hProcess);
            CloseHandle(processInfo.hThread);

            return static_cast<int>(exitCode);
#else
            std::vector<std::string> mutableCommand = command;
            std::vector<char *> argv;
            argv.reserve(mutableCommand.size() + 1);
            for (std::string &arg : mutableCommand) {
                argv.push_back(arg.data());
            }
            argv.push_back(nullptr);

            pid_t pid = fork();
            if (pid < 0) {
                if (errText) {
                    *errText = "fork failed";
                }
                return 1;
            }
            if (pid == 0) {
                execvp(argv[0], argv.data());
                _exit(127);
            }

            int status = 0;
            if (waitpid(pid, &status, 0) < 0) {
                if (errText) {
                    *errText = "waitpid failed";
                }
                return 1;
            }

            if (WIFEXITED(status)) {
                return WEXITSTATUS(status);
            }

            if (errText) {
                *errText = "process did not exit normally";
            }
            return 1;
#endif
        }

    } // namespace Process
} // namespace QBC
