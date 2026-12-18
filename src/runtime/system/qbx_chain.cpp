// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "diagnostics/qbx_error.hpp"
#include "filesystem/qbx_io.hpp"
#include "qbx_process.hpp"
#include "qbx_system.hpp"

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>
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

            Error::Code CommonFileError(const std::error_code &error) {
                if (error == std::errc::no_space_on_device) {
                    return Error::Code::DiskFull;
                }
#if defined(EDQUOT)
                if (error == std::error_code(EDQUOT, std::generic_category())) {
                    return Error::Code::DiskFull;
                }
#endif
                if (error == std::errc::permission_denied || error == std::errc::operation_not_permitted || error == std::errc::read_only_file_system) {
                    return Error::Code::PermissionDenied;
                }
                return Error::Code::PathFileAccessError;
            }

            std::string WriteTempCommonFile(const std::vector<uint8_t> &payload) {
                std::error_code ec;
                std::filesystem::path dir = std::filesystem::temp_directory_path(ec);
                if (ec || dir.empty()) {
                    dir = std::filesystem::current_path(ec);
                    if (ec || dir.empty()) {
                        Error::Raise(CommonFileError(ec));
                        return {};
                    }
                }
#if defined(_WIN32)
                const unsigned long pid = static_cast<unsigned long>(GetCurrentProcessId());
#else
                const unsigned long pid = static_cast<unsigned long>(getpid());
#endif
                const uint64_t seq = g_chainTempCounter.fetch_add(1, std::memory_order_relaxed);
                const std::filesystem::path filePath = dir / ("qbx_common_" + std::to_string(pid) + "_" + std::to_string(seq) + ".bin");
                errno = 0;
#if defined(_WIN32)
                std::FILE *file = _wfopen(filePath.c_str(), L"wbx");
#else
                std::FILE *file = std::fopen(filePath.c_str(), "wbx");
#endif
                if (!file) {
                    Error::Raise(CommonFileError(std::error_code(errno, std::generic_category())));
                    return {};
                }

                errno = 0;
                const bool written = std::fwrite(payload.data(), 1, payload.size(), file) == payload.size();
                const int writeError = errno;
                errno = 0;
                const bool closed = std::fclose(file) == 0;
                if (!written || !closed) {
                    const std::error_code error(written ? errno : writeError, std::generic_category());
                    std::filesystem::remove(filePath, ec);
                    Error::Raise(CommonFileError(error));
                    return {};
                }
                return filePath.string();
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
                    if (!payload.empty()) {
                        tempCommonPath = WriteTempCommonFile(payload);
                        if (tempCommonPath.empty()) {
                            return;
                        }
                    }
                }
                SetEnv("QBX_COMMON_FILE=" + tempCommonPath);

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
