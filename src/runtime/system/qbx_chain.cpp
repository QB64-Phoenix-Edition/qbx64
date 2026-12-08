// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "../qbx_error.hpp"
#include "../qbx_io.hpp"
#include "../qbx_process.hpp"
#include "../qbx_system.hpp"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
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
#    include <process.h>
#    include <windows.h>
#else
#    include <unistd.h>
#endif

namespace QBX {
    namespace System {

        namespace {

            CommonSerializerFn g_commonSerializer = nullptr;
            CommonDeserializerFn g_commonDeserializer = nullptr;
            std::atomic<uint64_t> g_chainTempCounter{0};

            std::string WriteTempCommonFile(const std::vector<uint8_t> &payload) {
                std::error_code ec;
                std::filesystem::path dir = std::filesystem::temp_directory_path(ec);
                if (ec || dir.empty()) {
                    dir = std::filesystem::current_path(ec);
                }
#if defined(_WIN32)
                const unsigned long pid = static_cast<unsigned long>(GetCurrentProcessId());
#else
                const unsigned long pid = static_cast<unsigned long>(getpid());
#endif
                const uint64_t seq = g_chainTempCounter.fetch_add(1, std::memory_order_relaxed);
                const std::filesystem::path filePath = dir / ("qbx_common_" + std::to_string(pid) + "_" + std::to_string(seq) + ".bin");
                std::ofstream ofs(filePath, std::ios::binary | std::ios::trunc);
                if (!ofs.is_open()) {
                    return {};
                }
                if (!payload.empty()) {
                    ofs.write(reinterpret_cast<const char *>(payload.data()), static_cast<std::streamsize>(payload.size()));
                }
                ofs.close();
                return ofs ? filePath.string() : std::string{};
            }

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

            void ExecuteHandoff(const DString &target, const DString &params, bool preserveCommon) {
                if (target.Length() == 0) {
                    Error::Raise(Error::Code::IllegalFunctionCall);
                    return;
                }

                std::string resolved = ResolveExecutable(target.Data());
                if (resolved.empty()) {
                    Error::Raise(Error::Code::FileNotFound);
                    return;
                }

                std::string tempCommonPath;
                if (preserveCommon && g_commonSerializer) {
                    std::vector<uint8_t> payload;
                    g_commonSerializer(payload);
                    tempCommonPath = WriteTempCommonFile(payload);
                    if (!tempCommonPath.empty()) {
                        SetEnv("QBX_COMMON_FILE=" + tempCommonPath);
                    }
                } else {
                    SetEnv("QBX_COMMON_FILE=");
                }

                IO::CloseAll();
                std::fflush(nullptr);

                std::vector<std::string> args = {resolved};
                if (params.Length() > 0) {
                    auto extraArgs = TokenizeArguments(params.Data());
                    args.insert(args.end(), extraArgs.begin(), extraArgs.end());
                }

                std::string errText;
                int32_t rc = Process::Run(args, &errText, /*hideWindow=*/false, /*wait=*/true);

                if (!tempCommonPath.empty()) {
                    SetEnv("QBX_COMMON_FILE=");
                    std::error_code ec;
                    std::filesystem::remove(tempCommonPath, ec);
                }

                if (rc < 0) {
                    Error::Raise(Error::Code::IllegalFunctionCall);
                    return;
                }

                throw EndException(rc);
            }

        } // unnamed namespace

        void RegisterCommonHandlers(CommonSerializerFn serializer, CommonDeserializerFn deserializer) {
            g_commonSerializer = serializer;
            g_commonDeserializer = deserializer;
        }

        void LoadChainCommon() {
            const std::string filePath = GetEnv("QBX_COMMON_FILE");
            if (filePath.empty()) {
                return;
            }
            SetEnv("QBX_COMMON_FILE=");
            std::vector<uint8_t> bytes;
            {
                std::ifstream ifs(filePath, std::ios::binary | std::ios::ate);
                if (ifs.is_open()) {
                    const std::streamoff sz = ifs.tellg();
                    if (sz > 0) {
                        ifs.seekg(0, std::ios::beg);
                        bytes.resize(static_cast<std::size_t>(sz));
                        ifs.read(reinterpret_cast<char *>(bytes.data()), sz);
                    }
                }
            }
            std::error_code ec;
            std::filesystem::remove(filePath, ec);
            if (!bytes.empty() && g_commonDeserializer) {
                g_commonDeserializer(bytes.data(), bytes.size());
            }
        }

        void RunProgram(const DString &filespec, const DString &params) {
            ExecuteHandoff(filespec, params, false);
        }

        void Chain(const DString &moduleName, const DString &params) {
            ExecuteHandoff(moduleName, params, true);
        }

    } // namespace System
} // namespace QBX
