#pragma once

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#if defined(_WIN32)
#    ifndef _WIN32_WINNT
#        define _WIN32_WINNT 0x0600
#    endif
#    ifndef NOMINMAX
#        define NOMINMAX
#    endif
#    ifndef WIN32_LEAN_AND_MEAN
#        define WIN32_LEAN_AND_MEAN
#    endif
#    include <windows.h>

#    include <shellapi.h>
#    undef RGB
#    undef ERROR
#    undef MessageBox
#    undef CreateDirectory
#    undef RemoveDirectory
#else
#    include <errno.h>
#    include <fcntl.h>
#    include <signal.h>
#    include <spawn.h>
#    include <sys/wait.h>
#    include <unistd.h>
#    if defined(__APPLE__)
#        include <crt_externs.h>
#        define environ (*_NSGetEnviron())
#    else
extern "C" char **environ;
#    endif
#endif

namespace QBX {
    namespace Process {

        namespace detail {

#if defined(_WIN32)

            /// Quote a single argument for CreateProcessA command-line parsing.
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

            /// Locate the default command interpreter. Use COMSPEC first; this is the
            /// supported way to find cmd.exe (or whatever replaces it) on Windows.
            inline std::string GetDefaultShell() {
                DWORD len = GetEnvironmentVariableA("COMSPEC", nullptr, 0);
                if (len > 0 && len < 32768) {
                    std::string buffer(static_cast<std::size_t>(len - 1), '\0');
                    if (GetEnvironmentVariableA("COMSPEC", buffer.data(), len) == len - 1) {
                        return buffer;
                    }
                }

                char path[MAX_PATH + 1] = {0};
                if (SearchPathA(nullptr, "cmd.exe", nullptr, MAX_PATH + 1, path, nullptr) > 0) {
                    return path;
                }
                if (SearchPathA(nullptr, "pwsh.exe", nullptr, MAX_PATH + 1, path, nullptr) > 0) {
                    return path;
                }
                if (SearchPathA(nullptr, "powershell.exe", nullptr, MAX_PATH + 1, path, nullptr) > 0) {
                    return path;
                }
                return {};
            }

            /// Return the command-line switch to pass a single command to the given
            /// interpreter. cmd.exe and command.com use /c; PowerShell uses -Command.
            inline std::string GetShellSwitch(std::string_view shellPath) {
                std::size_t pos = shellPath.find_last_of("\\/");
                std::string_view name = (pos == std::string_view::npos) ? shellPath : shellPath.substr(pos + 1);

                std::string lower;
                lower.reserve(name.size());
                for (char c : name) {
                    if (c >= 'A' && c <= 'Z') {
                        lower.push_back(static_cast<char>(c + ('a' - 'A')));
                    } else {
                        lower.push_back(c);
                    }
                }

                if (lower == "pwsh.exe" || lower == "powershell.exe") {
                    return "-Command";
                }
                return "/c";
            }

            /// Return true if the command uses cmd metacharacters that require a shell.
            inline bool HasShellMetacharacters(const std::string &command) {
                bool inQuotes = false;
                for (char c : command) {
                    if (c == '"') {
                        inQuotes = !inQuotes;
                    } else if (!inQuotes) {
                        switch (c) {
                        case '&':
                        case '|':
                        case '>':
                        case '<':
                        case '^':
                        case '%':
                        case '(':
                        case ')':
                            return true;
                        default:
                            break;
                        }
                    }
                }
                return false;
            }

            inline void Trim(std::string &s) {
                auto notSpace = [](int ch) { return ch != ' ' && ch != '\t'; };
                s.erase(s.begin(), std::find_if(s.begin(), s.end(), notSpace));
                s.erase(std::find_if(s.rbegin(), s.rend(), notSpace).base(), s.end());
            }

            inline void Unquote(std::string &s) {
                if (s.size() >= 2 && s.front() == '"' && s.back() == '"') {
                    s = s.substr(1, s.size() - 2);
                }
            }

            /// Return true when the leading command token is a built-in command
            /// of cmd.exe (so it is routed through cmd /c instead of direct spawn).
            inline bool IsCmdBuiltin(std::string_view command) {
                std::size_t i = 0;
                while (i < command.size() && (command[i] == ' ' || command[i] == '\t')) {
                    ++i;
                }
                if (i >= command.size() || command[i] == '"') {
                    return false;
                }
                const std::size_t start = i;
                while (i < command.size() && command[i] != ' ' && command[i] != '\t') {
                    ++i;
                }
                std::string upper;
                upper.reserve(i - start);
                for (std::size_t k = start; k < i; ++k) {
                    const unsigned char ch = static_cast<unsigned char>(command[k]);
                    upper.push_back(static_cast<char>((ch >= 'a' && ch <= 'z') ? (ch - ('a' - 'A')) : ch));
                }

                static constexpr std::string_view kBuiltins[] = {
                    "ASSOC", "BREAK",  "BCDBOOT",  "BCDEDIT",  "CALL",  "CD",   "CHDIR",  "CLS",   "COLOR", "COPY",     "DATE", "DEFRAG",
                    "DEL",   "DIR",    "ECHO",     "ENDLOCAL", "ERASE", "EXIT", "FOR",    "FTYPE", "GOTO",  "GRAFTABL", "IF",   "MD",
                    "MKDIR", "MKLINK", "MOVE",     "PATH",     "PAUSE", "POPD", "PROMPT", "PUSHD", "RD",    "REM",      "REN",  "RENAME",
                    "RMDIR", "SET",    "SETLOCAL", "SHIFT",    "START", "TIME", "TITLE",  "TYPE",  "VER",   "VERIFY",   "VOL"};
                for (std::string_view name : kBuiltins) {
                    if (upper == name) {
                        return true;
                    }
                }
                return false;
            }

            /// Launch a Windows command line. When hideWindow is true, attaches
            /// CREATE_NO_WINDOW and redirects std handles to NUL so headless/detached
            /// environments never fail child console writes (e.g. cmd /c echo).
            inline bool SpawnWinCommandLine(const std::string &commandLine, bool hideWindow, bool wait, int32_t *exitCode, std::string *errText) {
                std::vector<char> commandBuffer(commandLine.begin(), commandLine.end());
                commandBuffer.push_back('\0');

                STARTUPINFOEXA siEx{};
                siEx.StartupInfo.cb = sizeof(STARTUPINFOA);
                DWORD creationFlags = hideWindow ? CREATE_NO_WINDOW : 0;
                BOOL inheritHandles = FALSE;

                HANDLE hNul = INVALID_HANDLE_VALUE;
                LPPROC_THREAD_ATTRIBUTE_LIST attrList = nullptr;
                std::vector<uint8_t> attrStorage;

                if (hideWindow) {
                    SECURITY_ATTRIBUTES sa{};
                    sa.nLength = sizeof(sa);
                    sa.bInheritHandle = TRUE;
                    hNul = CreateFileA("NUL", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL,
                                       nullptr);
                    if (hNul != INVALID_HANDLE_VALUE) {
                        siEx.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
                        siEx.StartupInfo.hStdInput = hNul;
                        siEx.StartupInfo.hStdOutput = hNul;
                        siEx.StartupInfo.hStdError = hNul;
                        inheritHandles = TRUE;

                        SIZE_T attrSize = 0;
                        InitializeProcThreadAttributeList(nullptr, 1, 0, &attrSize);
                        if (attrSize > 0) {
                            attrStorage.resize(attrSize);
                            LPPROC_THREAD_ATTRIBUTE_LIST list = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(attrStorage.data());
                            if (InitializeProcThreadAttributeList(list, 1, 0, &attrSize) &&
                                UpdateProcThreadAttribute(list, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, &hNul, sizeof(hNul), nullptr, nullptr)) {
                                siEx.StartupInfo.cb = sizeof(STARTUPINFOEXA);
                                siEx.lpAttributeList = list;
                                creationFlags |= EXTENDED_STARTUPINFO_PRESENT;
                                attrList = list;
                            } else {
                                DeleteProcThreadAttributeList(list);
                            }
                        }
                    }
                }

                PROCESS_INFORMATION pi{};
                BOOL created =
                    CreateProcessA(nullptr, commandBuffer.data(), nullptr, nullptr, inheritHandles, creationFlags, nullptr, nullptr, &siEx.StartupInfo, &pi);

                if (attrList != nullptr) {
                    DeleteProcThreadAttributeList(attrList);
                }
                if (hNul != INVALID_HANDLE_VALUE) {
                    CloseHandle(hNul);
                }

                if (!created) {
                    if (errText) {
                        char msg[256];
                        std::snprintf(msg, sizeof(msg), "CreateProcess failed (error %lu)", static_cast<unsigned long>(GetLastError()));
                        *errText = msg;
                    }
                    return false;
                }

                if (wait) {
                    WaitForSingleObject(pi.hProcess, INFINITE);
                    DWORD rc = 0;
                    if (!GetExitCodeProcess(pi.hProcess, &rc)) {
                        rc = 1;
                    }
                    CloseHandle(pi.hProcess);
                    CloseHandle(pi.hThread);
                    if (exitCode) {
                        *exitCode = static_cast<int32_t>(rc);
                    }
                    return true;
                }

                CloseHandle(pi.hProcess);
                CloseHandle(pi.hThread);
                if (exitCode) {
                    *exitCode = 0;
                }
                return true;
            }

#endif // _WIN32

        } // namespace detail

        /// Direct argv execution. Inherits stdin/stdout/stderr. If wait is true, the
        /// call blocks and returns the child's exit code; otherwise it launches the
        /// process asynchronously and returns 0 on success. Returns -1 if the process
        /// could not be started.
        inline int32_t Run(const std::vector<std::string> &args, std::string *errText = nullptr, [[maybe_unused]] bool hideWindow = false, bool wait = true) {
            if (args.empty()) {
                if (errText) {
                    *errText = "empty command";
                }
                return -1;
            }

#if defined(_WIN32)
            std::string commandLine;
            commandLine.reserve(1024);
            for (const std::string &arg : args) {
                if (!commandLine.empty()) {
                    commandLine.push_back(' ');
                }
                commandLine += detail::EscapeWinArg(arg);
            }

            int32_t exitCode = 0;
            if (!detail::SpawnWinCommandLine(commandLine, hideWindow, wait, &exitCode, errText)) {
                return -1;
            }
            return exitCode;
#else
            std::vector<char *> argv;
            argv.reserve(args.size() + 1);
            for (const std::string &arg : args) {
                argv.push_back(const_cast<char *>(arg.c_str()));
            }
            argv.push_back(nullptr);

            if (!wait) {
                // Double-fork so the grandchild is reparented and does not
                // become a zombie, without touching the global SIGCHLD disposition.
                pid_t pid = fork();
                if (pid < 0) {
                    if (errText) {
                        *errText = std::strerror(errno);
                    }
                    return -1;
                }
                if (pid == 0) {
                    setsid();
                    pid_t pid2 = fork();
                    if (pid2 < 0) {
                        _exit(127);
                    }
                    if (pid2 == 0) {
                        if (hideWindow) {
                            int devNull = open("/dev/null", O_WRONLY);
                            if (devNull >= 0) {
                                dup2(devNull, STDOUT_FILENO);
                                dup2(devNull, STDERR_FILENO);
                                close(devNull);
                            }
                        }
                        execvp(args[0].c_str(), argv.data());
                        _exit(127);
                    }
                    _exit(0);
                }

                int stat = 0;
                waitpid(pid, &stat, 0);
                return 0;
            }

            pid_t pid = 0;
            int status = posix_spawnp(&pid, args[0].c_str(), nullptr, nullptr, argv.data(), environ);
            if (status != 0) {
                if (errText) {
                    *errText = std::strerror(status);
                }
                return -1;
            }

            int stat = 0;
            if (waitpid(pid, &stat, 0) < 0) {
                if (errText) {
                    *errText = std::strerror(errno);
                }
                return -1;
            }

            if (WIFEXITED(stat)) {
                return static_cast<int32_t>(WEXITSTATUS(stat));
            }
            if (WIFSIGNALED(stat)) {
                if (errText) {
                    *errText = "process terminated by signal";
                }
                return -1;
            }
            if (errText) {
                *errText = "process did not exit normally";
            }
            return -1;
#endif
        }

        /// Execute a shell command string. Inherits stdio by default (so interactive
        /// programs work). On POSIX a true "window" does not exist; hideWindow
        /// redirects stdout/stderr to /dev/null instead. Returns 0 on success and
        /// fills *exitCode when wait is true. Returns -1 and fills errText on error.
        inline int32_t RunShellCommand(const std::string &command, bool hideWindow, bool wait, int32_t *exitCode = nullptr, std::string *errText = nullptr) {
            if (command.empty()) {
                if (errText) {
                    *errText = "empty command";
                }
                return -1;
            }

#if defined(_WIN32)
            // If the command does not contain shell metacharacters and is not a
            // cmd.exe builtin, try to run it directly. This avoids launching
            // cmd.exe for simple program invocations like SHELL "notepad file.txt".
            if (!detail::HasShellMetacharacters(command) && !detail::IsCmdBuiltin(command)) {
                if (detail::SpawnWinCommandLine(command, hideWindow, wait, exitCode, nullptr)) {
                    return 0;
                }

                // Direct execution failed. Try ShellExecuteEx so that SHELL "file.txt"
                // opens with the default application/verb.
                std::string file;
                std::string params;
                bool inQuotes = false;
                std::size_t split = std::string::npos;
                for (std::size_t i = 0; i < command.size(); ++i) {
                    char c = command[i];
                    if (c == '"') {
                        inQuotes = !inQuotes;
                    } else if (c == ' ' && !inQuotes) {
                        split = i;
                        break;
                    }
                }
                if (split != std::string::npos) {
                    file = command.substr(0, split);
                    params = command.substr(split + 1);
                } else {
                    file = command;
                }
                detail::Trim(file);
                detail::Trim(params);
                detail::Unquote(file);
                detail::Unquote(params);

                SHELLEXECUTEINFOA sei{};
                sei.cbSize = sizeof(sei);
                sei.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_FLAG_NO_UI;
                sei.lpFile = file.c_str();
                sei.lpParameters = params.empty() ? nullptr : params.c_str();
                sei.nShow = hideWindow ? SW_HIDE : SW_SHOW;

                if (ShellExecuteExA(&sei) && sei.hProcess) {
                    if (wait) {
                        WaitForSingleObject(sei.hProcess, INFINITE);
                        DWORD rc = 0;
                        GetExitCodeProcess(sei.hProcess, &rc);
                        CloseHandle(sei.hProcess);
                        if (exitCode) {
                            *exitCode = static_cast<int32_t>(rc);
                        }
                        return 0;
                    }
                    CloseHandle(sei.hProcess);
                    if (exitCode) {
                        *exitCode = 0;
                    }
                    return 0;
                }
            }

            // Fall back to the default command interpreter (COMSPEC, or a search of
            // cmd.exe / pwsh.exe / powershell.exe).
            std::string shell = detail::GetDefaultShell();
            if (shell.empty()) {
                if (errText) {
                    *errText = "no command interpreter found";
                }
                return -1;
            }

            // NOTE: We intentionally do not wrap the user's command in extra quotes.
            // The interpreter receives argv like ["/c", command] or ["-Command", command],
            // so redirection, pipelines and internal commands work as expected.
            std::string shellCommand = detail::EscapeWinArg(shell) + " " + detail::GetShellSwitch(shell) + " " + command;
            return detail::SpawnWinCommandLine(shellCommand, hideWindow, wait, exitCode, errText) ? 0 : -1;
#else
            const char *shell = std::getenv("SHELL");
            if (!shell || !*shell) {
                shell = "/bin/sh";
            }

            if (wait) {
                posix_spawn_file_actions_t *actions = nullptr;
                posix_spawn_file_actions_t actionsObj;
                bool actionsInited = false;

                if (hideWindow) {
                    if (posix_spawn_file_actions_init(&actionsObj) == 0) {
                        actionsInited = true;
                        actions = &actionsObj;
                        posix_spawn_file_actions_addopen(actions, STDOUT_FILENO, "/dev/null", O_WRONLY, 0666);
                        posix_spawn_file_actions_addopen(actions, STDERR_FILENO, "/dev/null", O_WRONLY, 0666);
                    }
                }

                char *const argv[] = {const_cast<char *>(shell), const_cast<char *>("-c"), const_cast<char *>(command.c_str()), nullptr};
                pid_t pid = 0;
                int status = posix_spawnp(&pid, shell, actions, nullptr, argv, environ);

                if (actionsInited) {
                    posix_spawn_file_actions_destroy(actions);
                }

                if (status != 0) {
                    if (errText) {
                        *errText = std::strerror(status);
                    }
                    return -1;
                }

                int stat = 0;
                if (waitpid(pid, &stat, 0) < 0) {
                    if (errText) {
                        *errText = std::strerror(errno);
                    }
                    return -1;
                }

                if (exitCode) {
                    *exitCode = WIFEXITED(stat) ? static_cast<int32_t>(WEXITSTATUS(stat)) : 1;
                }
                return 0;
            }

            // _DONTWAIT path: double-fork so the grandchild is reparented and does not
            // become a zombie, without touching the global SIGCHLD disposition.
            pid_t pid = fork();
            if (pid < 0) {
                if (errText) {
                    *errText = std::strerror(errno);
                }
                return -1;
            }
            if (pid == 0) {
                setsid();
                pid_t pid2 = fork();
                if (pid2 < 0) {
                    _exit(127);
                }
                if (pid2 == 0) {
                    if (hideWindow) {
                        int devNull = open("/dev/null", O_WRONLY);
                        if (devNull >= 0) {
                            dup2(devNull, STDOUT_FILENO);
                            dup2(devNull, STDERR_FILENO);
                            close(devNull);
                        }
                    }
                    execlp(shell, shell, "-c", command.c_str(), reinterpret_cast<char *>(0));
                    _exit(127);
                }
                _exit(0);
            }

            int stat = 0;
            waitpid(pid, &stat, 0);
            if (exitCode) {
                *exitCode = 0;
            }
            return 0;
#endif
        }

        /// Open an interactive shell. If wait is true, blocks until the shell is
        /// closed; otherwise the shell is launched asynchronously.
        inline int32_t OpenShell(bool hideWindow = false, bool wait = true, std::string *errText = nullptr) {
#if defined(_WIN32)
            std::string shell = detail::GetDefaultShell();
            if (shell.empty()) {
                if (errText) {
                    *errText = "no command interpreter found";
                }
                return -1;
            }
            return Run({shell}, errText, hideWindow, wait);
#else
            const char *shell = std::getenv("SHELL");
            if (!shell || !*shell) {
                shell = "/bin/sh";
            }
            return Run({std::string(shell)}, errText, hideWindow, wait);
#endif
        }

    } // namespace Process
} // namespace QBX
