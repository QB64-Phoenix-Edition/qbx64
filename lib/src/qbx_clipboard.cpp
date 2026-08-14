// QBX64 runtime: cross-platform clipboard text and image support.
//
// Uses Raylib 6.0 clipboard functions where they exist:
//   _CLIPBOARD$      -> Get/SetClipboardText
//   _CLIPBOARDIMAGE  -> GetClipboardImage
//
// Raylib does not provide a SetClipboardImage equivalent, so _CLIPBOARDIMAGE
// (statement) writes the source image to a temporary PNG and invokes a
// platform-specific helper to place it on the OS clipboard:
//   Windows : PowerShell + System.Windows.Forms.Clipboard
//   macOS   : osascript
//   Linux   : wl-copy (Wayland) or xclip (X11)
//
// If no OS backend is reachable, a process-local image fallback is kept so
// set/get pairs in the same program still work.

#include "qbx_system.hpp"

#include "qbx_error.hpp"
#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"
#include "qbx_mainloop.hpp"
#include "qbx_process.hpp"
#include "qbx_string.hpp"

#include "../external/raylib/include/raylib.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace QBX {
    namespace System {

        namespace {
            std::mutex g_clipboardMutex;
            std::string g_fallbackClipboard;

            std::mutex g_imageMutex;
            bool g_hasFallbackImage = false;
            Image g_fallbackImage{};

            std::mutex g_tempMutex;
            std::filesystem::path g_lastTempPath;
            uint64_t g_tempCounter = 0;

            void StoreFallbackImage(Image &img) {
                std::lock_guard<std::mutex> lock(g_imageMutex);
                if (g_hasFallbackImage && g_fallbackImage.data != nullptr) {
                    UnloadImage(g_fallbackImage);
                }
                g_fallbackImage = img;
                g_hasFallbackImage = true;
            }

            int64_t HandleFromFallbackImage() {
                std::lock_guard<std::mutex> lock(g_imageMutex);
                if (!g_hasFallbackImage || g_fallbackImage.data == nullptr) {
                    return -1;
                }
                Image copy = ImageCopy(g_fallbackImage);
                if (copy.data == nullptr) {
                    return -1;
                }
                return GraphicsContext::Instance().NewImageFromRaylib(copy, 32);
            }

            void SwapRedBlue(Image &img) {
                if (img.data == nullptr || img.width <= 0 || img.height <= 0) {
                    return;
                }

                uint8_t *p = static_cast<uint8_t *>(img.data);
                const int32_t pixelCount = img.width * img.height;
                for (int32_t i = 0; i < pixelCount; ++i) {
                    std::swap(p[0], p[2]);
                    p += 4;
                }
            }

            // Raylib returns RGBA in R8G8B8A8 images. QBX stores little-endian
            // 0xAARRGGBB (BGRA bytes), so swap red and blue.
            Image ConvertClipboardImageToQBX(Image source) {
                if (!IsImageValid(source)) {
                    return Image{};
                }

                Image copy = ImageCopy(source);
                UnloadImage(source);

                if (!IsImageValid(copy)) {
                    return Image{};
                }

                if (copy.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
                    ImageFormat(&copy, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
                }

                SwapRedBlue(copy);
                return copy;
            }

            std::filesystem::path MakeTempPngPath() {
                std::lock_guard<std::mutex> lock(g_tempMutex);

                if (!g_lastTempPath.empty()) {
                    std::error_code ec;
                    std::filesystem::remove(g_lastTempPath, ec);
                }

                std::filesystem::path tempDir = std::filesystem::temp_directory_path();
                g_lastTempPath = tempDir / ("qbx_clip_" + std::to_string(++g_tempCounter) + ".png");
                return g_lastTempPath;
            }

            bool SetClipboardImageOS(const std::filesystem::path &pngPath) {
#if defined(_WIN32)
                auto powerShellEscapePath = [](const std::string &path) {
                    std::string out;
                    out.reserve(path.size());
                    for (char c : path) {
                        if (c == '\'') {
                            out += "''";
                        } else {
                            out += c;
                        }
                    }
                    return out;
                };

                const std::string psPath = powerShellEscapePath(pngPath.string());
                const std::string script =
                    "Add-Type -AssemblyName System.Windows.Forms; "
                    "Add-Type -AssemblyName System.Drawing; "
                    "$ms = New-Object IO.MemoryStream ([IO.File]::ReadAllBytes('" +
                    psPath +
                    "')); "
                    "$img = [System.Drawing.Image]::FromStream($ms); "
                    "[System.Windows.Forms.Clipboard]::SetImage($img); "
                    "$img.Dispose(); $ms.Dispose()";

                const std::vector<std::string> args = {"powershell.exe", "-Command", script};
                return Process::Run(args, nullptr, true, true) == 0;

#elif defined(__APPLE__)
                auto appleScriptEscapePath = [](const std::string &path) {
                    std::string out;
                    out.reserve(path.size());
                    for (char c : path) {
                        if (c == '\\') {
                            out += "\\\\";
                        } else if (c == '"') {
                            out += "\\\"";
                        } else {
                            out += c;
                        }
                    }
                    return out;
                };

                const std::string asPath = appleScriptEscapePath(pngPath.string());
                const std::string script =
                    "set the clipboard to (read (POSIX file \"" + asPath +
                    "\") as «class PNGf»)";

                const std::vector<std::string> args = {"osascript", "-e", script};
                return Process::Run(args, nullptr, true, true) == 0;

#elif defined(__linux__)
                auto shellQuoteSingle = [](const std::string &s) {
                    std::string out = "'";
                    for (char c : s) {
                        if (c == '\'') {
                            out += "'\"'\"'";
                        } else {
                            out += c;
                        }
                    }
                    out += '\'';
                    return out;
                };

                auto commandAvailable = [](const char *command) {
                    std::string check = "command -v ";
                    check += command;
                    check += " >/dev/null 2>&1";

                    int32_t exitCode = 1;
                    if (Process::RunShellCommand(check, true, true, &exitCode) != 0) {
                        return false;
                    }
                    return exitCode == 0;
                };

                const std::string pathStr = pngPath.string();
                const char *wayland = std::getenv("WAYLAND_DISPLAY");
                const char *display = std::getenv("DISPLAY");

                if (wayland && *wayland && commandAvailable("wl-copy")) {
                    const std::string cmd = "wl-copy --type image/png < " + shellQuoteSingle(pathStr);
                    return Process::RunShellCommand(cmd, true, false) == 0;
                }

                if (display && *display && commandAvailable("xclip")) {
                    const std::vector<std::string> args = {
                        "xclip", "-selection", "clipboard",
                        "-t", "image/png", "-i", pathStr, "-quiet"};
                    return Process::Run(args, nullptr, true, false) == 0;
                }

                return false;
#else
                return false;
#endif
            }
        } // namespace

        DString Clipboard() {
            if (Graphics::IsActive()) {
                DString value = MainLoop::RunOnMainThread([]() -> DString {
                    const char *text = GetClipboardText();
                    if (text != nullptr) {
                        return DString(text);
                    }
                    return DString{};
                });

                if (value.Length() > 0) {
                    std::lock_guard<std::mutex> lock(g_clipboardMutex);
                    g_fallbackClipboard = std::string(value.Data(), static_cast<size_t>(value.Length()));
                    return value;
                }
            }

            std::lock_guard<std::mutex> lock(g_clipboardMutex);
            return DString(g_fallbackClipboard);
        }

        void SetClipboard(const DString &text) {
            std::string value(text.Data(), static_cast<size_t>(text.Length()));
            {
                std::lock_guard<std::mutex> lock(g_clipboardMutex);
                g_fallbackClipboard = value;
            }

            if (Graphics::IsActive()) {
                MainLoop::RunOnMainThread([value]() {
                    SetClipboardText(value.c_str());
                });
            }
        }

        int64_t ClipboardImage() {
            if (Graphics::IsActive()) {
                Image img = MainLoop::RunOnMainThread([]() -> Image {
                    return ::GetClipboardImage();
                });

                Image qbxImg = ConvertClipboardImageToQBX(img);
                if (qbxImg.data != nullptr) {
                    Image fallback = ImageCopy(qbxImg);
                    if (fallback.data != nullptr) {
                        StoreFallbackImage(fallback);
                    }
                    return GraphicsContext::Instance().NewImageFromRaylib(qbxImg, 32);
                }
            }

            return HandleFromFallbackImage();
        }

        void SetClipboardImage(int64_t handle) {
            GraphicsContext &ctx = GraphicsContext::Instance();
            if (!ctx.IsImageHandleValid(handle) || ctx.IsConsoleImage(handle)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return;
            }

            Image &src = ctx.GetImage(handle);
            if (src.data == nullptr || src.width <= 0 || src.height <= 0) {
                Error::Raise(Error::Code::InvalidHandle);
                return;
            }

            // Keep a fallback copy in QBX's native BGRA layout.
            Image fallback = ImageCopy(src);
            if (fallback.data != nullptr && fallback.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
                ImageFormat(&fallback, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
            }
            if (fallback.data != nullptr) {
                StoreFallbackImage(fallback);
            }

            // Convert to RGBA so the exported PNG has the right color channels.
            Image rgbaImg = ImageCopy(src);
            if (rgbaImg.data == nullptr) {
                return;
            }

            if (rgbaImg.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
                ImageFormat(&rgbaImg, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
            }
            SwapRedBlue(rgbaImg);

            const std::filesystem::path pngPath = MakeTempPngPath();
            const std::string pngPathStr = pngPath.string();
            if (ExportImage(rgbaImg, pngPathStr.c_str())) {
                SetClipboardImageOS(pngPath);
            }

            UnloadImage(rgbaImg);
        }

    } // namespace System
} // namespace QBX
