#include "../qbx_error.hpp"
#include "../qbx_io.hpp"
#include "../qbx_process.hpp"
#include "../qbx_system.hpp"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

#if defined(_WIN32)
#    ifndef WIN32_LEAN_AND_MEAN
#        define WIN32_LEAN_AND_MEAN
#    endif
#    ifndef NOMINMAX
#        define NOMINMAX
#    endif
#    include <windows.h>
#endif

namespace QBX {
    namespace System {

        namespace {

            std::vector<std::string> TokenizeArguments(const std::string &params) {
                std::vector<std::string> args;
                std::string current;
                bool inQuotes = false;
                for (char c : params) {
                    if (c == '"') {
                        inQuotes = !inQuotes;
                    } else if ((c == ' ' || c == '\t' || c == '\r' || c == '\n') && !inQuotes) {
                        if (!current.empty()) {
                            args.push_back(current);
                            current.clear();
                        }
                    } else {
                        current.push_back(c);
                    }
                }
                if (!current.empty()) {
                    args.push_back(current);
                }
                return args;
            }

            std::string ResolveExecutable(const std::string &filespec) {
                if (filespec.empty()) {
                    return {};
                }

                std::filesystem::path p(filespec);
                auto isFile = [](const std::filesystem::path &candidate) -> bool {
                    std::error_code ec;
                    return std::filesystem::is_regular_file(candidate, ec);
                };

                // 1. Direct check as given
                if (isFile(p)) {
                    return p.string();
                }

                // 2. Try with .exe extension if not already present
                std::filesystem::path pExe = p;
                if (p.extension() != ".exe") {
                    pExe += ".exe";
                    if (isFile(pExe)) {
                        return pExe.string();
                    }
                }

                // 3. Check relative to application's StartDirectory
                if (p.is_relative()) {
                    std::filesystem::path startDir(QBX::System::StartDirectory().Data());
                    std::filesystem::path pStart = startDir / p;
                    if (isFile(pStart)) {
                        return pStart.string();
                    }
                    std::filesystem::path pStartExe = startDir / pExe;
                    if (isFile(pStartExe)) {
                        return pStartExe.string();
                    }
                }

                // 4. Search in PATH
#if defined(_WIN32)
                char found[MAX_PATH + 1] = {0};
                if (SearchPathA(nullptr, filespec.c_str(), ".exe", MAX_PATH + 1, found, nullptr) > 0) {
                    return std::string(found);
                }
#else
                const char *envPath = std::getenv("PATH");
                if (envPath && *envPath) {
                    std::stringstream ss(envPath);
                    std::string dir;
                    while (std::getline(ss, dir, ':')) {
                        if (dir.empty()) {
                            continue;
                        }
                        std::filesystem::path dirPath(dir);
                        std::filesystem::path candidate = dirPath / p;
                        if (isFile(candidate)) {
                            return candidate.string();
                        }
                        std::filesystem::path candidateExe = dirPath / pExe;
                        if (isFile(candidateExe)) {
                            return candidateExe.string();
                        }
                    }
                }
#endif

                return {};
            }

            void ExecuteHandoff(const DString &target, const DString &params) {
                if (target.Length() == 0) {
                    Error::Raise(Error::Code::IllegalFunctionCall);
                    return;
                }

                std::string resolved = ResolveExecutable(target.Data());
                if (resolved.empty()) {
                    Error::Raise(Error::Code::FileNotFound);
                    return;
                }

                IO::CloseAll();

                std::vector<std::string> args = {resolved};
                if (params.Length() > 0) {
                    auto extraArgs = TokenizeArguments(params.Data());
                    args.insert(args.end(), extraArgs.begin(), extraArgs.end());
                }

                std::string errText;
                int32_t rc = Process::Run(args, &errText, /*hideWindow=*/false, /*wait=*/false);
                if (rc < 0) {
                    Error::Raise(Error::Code::IllegalFunctionCall);
                    return;
                }

                throw EndException(0);
            }

        } // unnamed namespace

        void RunProgram(const DString &filespec, const DString &params) {
            ExecuteHandoff(filespec, params);
        }

        void Chain(const DString &moduleName, const DString &params) {
            ExecuteHandoff(moduleName, params);
        }

    } // namespace System
} // namespace QBX
