#include "test_utils.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>

#if defined(_WIN32)
#    ifndef NOMINMAX
#        define NOMINMAX
#    endif
#    ifndef WIN32_LEAN_AND_MEAN
#        define WIN32_LEAN_AND_MEAN
#    endif
#    include <windows.h>
#else
#    include <fcntl.h>
#    include <poll.h>
#    include <signal.h>
#    include <sys/wait.h>
#    include <unistd.h>
#endif

namespace QBC::Test {

    static TestConfig g_config;

    TestConfig &GetConfig() {
        return g_config;
    }

    void InitConfig(const std::filesystem::path &customQbcPath) {
#if defined(_WIN32)
        g_config.isWindows = true;
#elif defined(__APPLE__)
        g_config.isMacOS = true;
#elif defined(__linux__)
        g_config.isLinux = true;
#endif

        // Determine root directory (look up from current working dir or executable location)
        std::filesystem::path root = std::filesystem::current_path();
        while (!root.empty() && !std::filesystem::exists(root / "src" / "compiler" / "qbc.cpp")) {
            if (root == root.parent_path()) {
                // Reached filesystem root without finding repo
                root = std::filesystem::current_path();
                break;
            }
            root = root.parent_path();
        }
        g_config.rootDir = root;

        // Determine compiler path
        if (!customQbcPath.empty()) {
            g_config.qbcPath = customQbcPath;
        } else {
            std::filesystem::path defaultQbc = root / (g_config.isWindows ? "qbc.exe" : "qbc");
            g_config.qbcPath = defaultQbc;
        }

        g_config.compileTestsDir = root / "tests" / "compile_tests";
        g_config.qbasicTestsDir = root / "tests" / "qbasic_testcases";
        g_config.resultsDir = root / "tests" / "results";
        g_config.compileResultsDir = g_config.resultsDir / "compilation";
        g_config.qbasicResultsDir = g_config.resultsDir / "qbasic";

        std::filesystem::create_directories(g_config.compileResultsDir);
        std::filesystem::create_directories(g_config.qbasicResultsDir);

        // Check if xvfb-run is available on Linux
        if (g_config.isLinux) {
            const char *display = std::getenv("DISPLAY");
            if (!display || display[0] == '\0') {
                g_config.xvfbPrefix = "xvfb-run";
            }
        }
    }

    std::string NormalizeLineEndings(std::string_view text) {
        std::string result;
        result.reserve(text.size());
        for (std::size_t i = 0; i < text.size(); ++i) {
            if (text[i] == '\r') {
                if (i + 1 < text.size() && text[i + 1] == '\n') {
                    continue; // Skip \r in \r\n
                }
                result.push_back('\n'); // Bare \r -> \n
            } else {
                result.push_back(text[i]);
            }
        }
        // Strip trailing newlines
        while (!result.empty() && result.back() == '\n') {
            result.pop_back();
        }
        return result;
    }

    std::vector<std::string> ReadWordsFromFile(const std::filesystem::path &path) {
        std::vector<std::string> words;
        std::ifstream file(path);
        std::string word;
        while (file >> word) {
            words.push_back(word);
        }
        return words;
    }

    std::string ReadAllText(const std::filesystem::path &path) {
        std::ifstream file(path, std::ios::in | std::ios::binary);
        if (!file.is_open())
            return "";
        std::ostringstream ss;
        ss << file.rdbuf();
        return ss.str();
    }

    bool WriteAllText(const std::filesystem::path &path, std::string_view text) {
        std::ofstream file(path, std::ios::out | std::ios::binary);
        if (!file.is_open())
            return false;
        file.write(text.data(), text.size());
        return file.good();
    }

#if defined(_WIN32)

    static std::string EscapeWinArg(const std::string &arg) {
        if (arg.empty())
            return "\"\"";
        if (arg.find_first_of(" \t\n\v\"") == std::string::npos)
            return arg;
        std::string out = "\"";
        for (std::size_t i = 0; i < arg.size(); ++i) {
            std::size_t backslashes = 0;
            while (i < arg.size() && arg[i] == '\\') {
                backslashes++;
                i++;
            }
            if (i == arg.size()) {
                out.append(backslashes * 2, '\\');
                break;
            } else if (arg[i] == '"') {
                out.append(backslashes * 2 + 1, '\\');
                out.push_back('"');
            } else {
                out.append(backslashes, '\\');
                out.push_back(arg[i]);
            }
        }
        out.push_back('"');
        return out;
    }

    ProcessResult RunProcessAndCapture(const std::vector<std::string> &args, const std::filesystem::path &workingDir,
                                       const std::vector<std::pair<std::string, std::string>> &env, int timeoutSeconds) {
        ProcessResult result;
        if (args.empty())
            return result;

        SECURITY_ATTRIBUTES saAttr{};
        saAttr.nLength = sizeof(SECURITY_ATTRIBUTES);
        saAttr.bInheritHandle = TRUE;
        saAttr.lpSecurityDescriptor = NULL;

        HANDLE hReadPipe = NULL;
        HANDLE hWritePipe = NULL;
        if (!CreatePipe(&hReadPipe, &hWritePipe, &saAttr, 0)) {
            result.output = "Failed to create pipe";
            return result;
        }
        SetHandleInformation(hReadPipe, HANDLE_FLAG_INHERIT, 0);

        std::string cmdLine;
        for (const auto &arg : args) {
            if (!cmdLine.empty())
                cmdLine.push_back(' ');
            cmdLine += EscapeWinArg(arg);
        }

        STARTUPINFOA si{};
        si.cb = sizeof(si);
        si.dwFlags |= STARTF_USESTDHANDLES;
        si.hStdOutput = hWritePipe;
        si.hStdError = hWritePipe;
        si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

        PROCESS_INFORMATION pi{};

        // Apply temporary environment variables
        for (const auto &[k, v] : env) {
            SetEnvironmentVariableA(k.c_str(), v.c_str());
        }

        std::string workDirStr = workingDir.empty() ? "" : workingDir.string();
        const char *pWorkDir = workDirStr.empty() ? NULL : workDirStr.c_str();

        std::vector<char> cmdBuffer(cmdLine.begin(), cmdLine.end());
        cmdBuffer.push_back('\0');

        BOOL success = CreateProcessA(NULL, cmdBuffer.data(), NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, pWorkDir, &si, &pi);

        // Restore environment variables
        for (const auto &[k, v] : env) {
            SetEnvironmentVariableA(k.c_str(), NULL);
        }

        // Close write pipe in parent immediately so ReadFile sees EOF
        CloseHandle(hWritePipe);

        if (!success) {
            CloseHandle(hReadPipe);
            result.output = "Failed to start process: " + cmdLine;
            return result;
        }

        AllowSetForegroundWindow(pi.dwProcessId);

        // Read pipe non-blockingly with timeout
        DWORD startTick = GetTickCount();
        bool processExited = false;
        while (true) {
            DWORD bytesAvail = 0;
            if (!PeekNamedPipe(hReadPipe, NULL, 0, NULL, &bytesAvail, NULL)) {
                break; // Broken pipe or child closed handle
            }

            if (bytesAvail > 0) {
                char buf[4096];
                DWORD bytesRead = 0;
                DWORD toRead = (bytesAvail < sizeof(buf)) ? bytesAvail : sizeof(buf);
                if (ReadFile(hReadPipe, buf, toRead, &bytesRead, NULL) && bytesRead > 0) {
                    result.output.append(buf, bytesRead);
                }
            } else {
                if (!processExited) {
                    DWORD exitCode = 0;
                    if (GetExitCodeProcess(pi.hProcess, &exitCode) && exitCode != STILL_ACTIVE) {
                        processExited = true;
                        result.exitCode = static_cast<int>(exitCode);
                    }
                } else {
                    break;
                }

                if (timeoutSeconds > 0) {
                    DWORD elapsed = (GetTickCount() - startTick) / 1000;
                    if (elapsed >= static_cast<DWORD>(timeoutSeconds)) {
                        result.timedOut = true;
                        TerminateProcess(pi.hProcess, 1);
                        break;
                    }
                }
                Sleep(10);
            }
        }

        // Final drain
        char buf[4096];
        DWORD bytesRead = 0;
        while (ReadFile(hReadPipe, buf, sizeof(buf), &bytesRead, NULL) && bytesRead > 0) {
            result.output.append(buf, bytesRead);
        }

        if (!processExited && !result.timedOut) {
            WaitForSingleObject(pi.hProcess, 5000);
            DWORD exitCode = 0;
            if (GetExitCodeProcess(pi.hProcess, &exitCode)) {
                result.exitCode = static_cast<int>(exitCode);
            }
        }

        CloseHandle(hReadPipe);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);

        return result;
    }

#else

    ProcessResult RunProcessAndCapture(const std::vector<std::string> &args, const std::filesystem::path &workingDir,
                                       const std::vector<std::pair<std::string, std::string>> &env, int timeoutSeconds) {
        ProcessResult result;
        if (args.empty())
            return result;

        int pipefd[2];
        if (pipe(pipefd) < 0) {
            result.output = "Failed to create pipe";
            return result;
        }

        pid_t pid = fork();
        if (pid < 0) {
            close(pipefd[0]);
            close(pipefd[1]);
            result.output = "Failed to fork process";
            return result;
        }

        if (pid == 0) {
            // Child process
            close(pipefd[0]);

            if (!workingDir.empty()) {
                if (chdir(workingDir.c_str()) != 0) {
                    perror("chdir failed");
                }
            }

            for (const auto &[k, v] : env) {
                setenv(k.c_str(), v.c_str(), 1);
            }

            dup2(pipefd[1], STDOUT_FILENO);
            dup2(pipefd[1], STDERR_FILENO);
            close(pipefd[1]);

            std::vector<char *> argv;
            argv.reserve(args.size() + 1);
            for (const auto &arg : args) {
                argv.push_back(const_cast<char *>(arg.c_str()));
            }
            argv.push_back(nullptr);

            execvp(argv[0], argv.data());
            _exit(127);
        }

        // Parent process
        close(pipefd[1]);

        // Make read end non-blocking
        int flags = fcntl(pipefd[0], F_GETFL, 0);
        fcntl(pipefd[0], F_SETFL, flags | O_NONBLOCK);

        auto startTime = std::chrono::steady_clock::now();
        struct pollfd pfd{};
        pfd.fd = pipefd[0];
        pfd.events = POLLIN;

        bool childDead = false;

        while (true) {
            int ret = poll(&pfd, 1, 20);
            if (ret > 0 && (pfd.revents & POLLIN)) {
                char buf[4096];
                ssize_t n = read(pipefd[0], buf, sizeof(buf));
                if (n > 0) {
                    result.output.append(buf, n);
                } else if (n == 0) {
                    break;
                }
            } else if (pfd.revents & (POLLERR | POLLHUP)) {
                // Drain any final data
                char buf[4096];
                ssize_t n;
                while ((n = read(pipefd[0], buf, sizeof(buf))) > 0) {
                    result.output.append(buf, n);
                }
                break;
            }

            if (!childDead) {
                int status = 0;
                pid_t wp = waitpid(pid, &status, WNOHANG);
                if (wp == pid) {
                    childDead = true;
                    if (WIFEXITED(status)) {
                        result.exitCode = WEXITSTATUS(status);
                    } else if (WIFSIGNALED(status)) {
                        result.exitCode = 128 + WTERMSIG(status);
                    }
                }
            } else {
                break;
            }

            if (timeoutSeconds > 0) {
                auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - startTime).count();
                if (elapsed >= timeoutSeconds) {
                    result.timedOut = true;
                    kill(pid, SIGKILL);
                    waitpid(pid, nullptr, 0);
                    break;
                }
            }
        }

        close(pipefd[0]);

        if (!childDead && !result.timedOut) {
            int status = 0;
            waitpid(pid, &status, 0);
            if (WIFEXITED(status)) {
                result.exitCode = WEXITSTATUS(status);
            } else {
                result.exitCode = 1;
            }
        }

        return result;
    }

#endif

} // namespace QBC::Test
