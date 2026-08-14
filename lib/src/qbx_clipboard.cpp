// QBX64 runtime: cross-platform clipboard text support.
//
// _CLIPBOARD$ reads and writes the OS clipboard where a suitable backend is
// available.  When no OS backend is reachable (for example, a headless Linux
// build without xclip/xsel installed), the last value set within the process is
// used as a fallback so that set/get pairs in the same program still work.

#include "qbx_string.hpp"
#include "qbx_system.hpp"

#include <atomic>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <string>

#if defined(_WIN32)
#    include <windows.h>
#else
#    include "qbx_process.hpp"

#    include <cstdlib>
#    include <filesystem>
#    include <fstream>
#    include <sstream>
#    include <unistd.h>
#endif

namespace QBX {
    namespace System {

        namespace {
            std::mutex g_clipboardMutex;
            std::string g_fallbackClipboard;

#if !defined(_WIN32)
            std::filesystem::path MakeTempPath(const char *suffix) {
                static std::atomic<int64_t> counter{0};
                return std::filesystem::temp_directory_path() /
                       ("qbx_clip_" + std::to_string(static_cast<int64_t>(getpid())) + "_" + std::to_string(++counter) + "_" + suffix);
            }

            bool WriteTempFile(const std::filesystem::path &path, const std::string &data) {
                std::ofstream file(path, std::ios::binary);
                if (!file) {
                    return false;
                }
                file.write(data.data(), static_cast<std::streamsize>(data.size()));
                return file.good();
            }

            bool ReadTempFile(const std::filesystem::path &path, std::string &data) {
                std::ifstream file(path, std::ios::binary | std::ios::ate);
                if (!file) {
                    return false;
                }
                const auto size = file.tellg();
                if (size <= 0) {
                    data.clear();
                    return true;
                }
                file.seekg(0, std::ios::beg);
                data.resize(static_cast<size_t>(size));
                file.read(data.data(), size);
                return file.good();
            }

            bool RunClipboardCommand(const std::string &command) {
                int32_t exitCode = 1;
                if (QBX::Process::RunShellCommand(command, true, true, &exitCode, nullptr) != 0) {
                    return false;
                }
                return exitCode == 0;
            }

            std::string ShellQuotePath(const std::filesystem::path &path) {
                // Use single quotes for POSIX shells and escape any embedded single quote.
                std::string raw = path.string();
                std::string result;
                result.reserve(raw.size() + 2);
                result.push_back('\'');
                for (char c : raw) {
                    if (c == '\'') {
                        result += "'\\''";
                    } else {
                        result.push_back(c);
                    }
                }
                result.push_back('\'');
                return result;
            }

            bool GetViaCommand(const std::string &command, std::string &out) {
                const std::filesystem::path tempPath = MakeTempPath("get");
                const std::string redirectCommand = command + " > " + ShellQuotePath(tempPath);
                if (!RunClipboardCommand(redirectCommand)) {
                    std::error_code ec;
                    std::filesystem::remove(tempPath, ec);
                    return false;
                }
                const bool ok = ReadTempFile(tempPath, out);
                std::error_code ec;
                std::filesystem::remove(tempPath, ec);
                return ok;
            }

            bool SetViaCommand(const std::string &command, const std::string &data) {
                const std::filesystem::path tempPath = MakeTempPath("set");
                if (!WriteTempFile(tempPath, data)) {
                    return false;
                }
                const std::string redirectCommand = command + " < " + ShellQuotePath(tempPath);
                const bool ok = RunClipboardCommand(redirectCommand);
                std::error_code ec;
                std::filesystem::remove(tempPath, ec);
                return ok;
            }

#    if defined(__APPLE__)
            bool TryGetClipboard(std::string &out) {
                return GetViaCommand("pbpaste", out);
            }

            bool TrySetClipboard(const std::string &data) {
                return SetViaCommand("pbcopy", data);
            }
#    else
            bool TryGetClipboard(std::string &out) {
                if (GetViaCommand("xclip -selection clipboard -o", out)) {
                    return true;
                }
                if (GetViaCommand("xsel -b -o", out)) {
                    return true;
                }
                if (std::getenv("WAYLAND_DISPLAY") != nullptr && GetViaCommand("wl-paste", out)) {
                    return true;
                }
                return false;
            }

            bool TrySetClipboard(const std::string &data) {
                if (SetViaCommand("xclip -selection clipboard", data)) {
                    return true;
                }
                if (SetViaCommand("xsel -b -i", data)) {
                    return true;
                }
                if (std::getenv("WAYLAND_DISPLAY") != nullptr && SetViaCommand("wl-copy", data)) {
                    return true;
                }
                return false;
            }
#    endif
#endif
        } // namespace

        DString Clipboard() {
#if defined(_WIN32)
            std::string result;
            if (OpenClipboard(nullptr)) {
                if (IsClipboardFormatAvailable(CF_TEXT)) {
                    HANDLE hClipboardData = GetClipboardData(CF_TEXT);
                    if (hClipboardData) {
                        const char *pchData = static_cast<const char *>(GlobalLock(hClipboardData));
                        if (pchData) {
                            result.assign(pchData, std::strlen(pchData));
                            GlobalUnlock(hClipboardData);
                        }
                    }
                }
                CloseClipboard();
            }
            if (result.empty()) {
                std::lock_guard<std::mutex> lock(g_clipboardMutex);
                return DString(g_fallbackClipboard);
            }
            return DString(result);
#else
            std::string result;
            if (TryGetClipboard(result)) {
                // Keep the fallback in sync so a failed later get still returns
                // the most recent OS value.
                std::lock_guard<std::mutex> lock(g_clipboardMutex);
                g_fallbackClipboard = result;
                return DString(result);
            }
            std::lock_guard<std::mutex> lock(g_clipboardMutex);
            return DString(g_fallbackClipboard);
#endif
        }

        void SetClipboard(const DString &text) {
            const std::string data(text.Data(), static_cast<size_t>(text.Length()));
            {
                std::lock_guard<std::mutex> lock(g_clipboardMutex);
                g_fallbackClipboard = data;
            }

#if defined(_WIN32)
            if (!OpenClipboard(nullptr)) {
                return;
            }
            if (!EmptyClipboard()) {
                CloseClipboard();
                return;
            }

            const size_t len = data.size();
            HGLOBAL hClipboardData = GlobalAlloc(GMEM_MOVEABLE, len + 1);
            if (!hClipboardData) {
                CloseClipboard();
                return;
            }

            uint8_t *pchData = static_cast<uint8_t *>(GlobalLock(hClipboardData));
            if (!pchData) {
                GlobalFree(hClipboardData);
                CloseClipboard();
                return;
            }

            if (len > 0) {
                std::memcpy(pchData, data.data(), len);
            }
            pchData[len] = '\0';

            GlobalUnlock(hClipboardData);
            SetClipboardData(CF_TEXT, hClipboardData);
            CloseClipboard();
#else
            TrySetClipboard(data);
#endif
        }

    } // namespace System
} // namespace QBX
