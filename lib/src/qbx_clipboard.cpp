// QBX64 runtime: cross-platform clipboard text and image support.
//
// Text clipboard and image reads use Raylib 6.0 clipboard functions:
//   _CLIPBOARD$      -> Get/SetClipboardText
//   _CLIPBOARDIMAGE  -> GetClipboardImage
//
// Raylib does not provide a SetClipboardImage equivalent, so the
// _CLIPBOARDIMAGE statement calls SetClipboardImageNative() in the
// platform-specific helper files (qbx_clipboard_image_*.cpp/mm) which
// were derived from the "clip" clipboard library by David Capello (MIT).
//
// If no OS backend is reachable, a process-local fallback is kept so
// set/get pairs in the same program still work.

#include "qbx_system.hpp"

#include "qbx_clipboard_image.hpp"
#include "qbx_error.hpp"
#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"
#include "qbx_mainloop.hpp"
#include "qbx_string.hpp"

#include "../external/raylib/include/raylib.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <string>
#include <utility>

namespace QBX {
    namespace System {

        namespace {
            std::mutex g_clipboardMutex;
            std::string g_fallbackClipboard;

            std::mutex g_imageMutex;
            bool g_hasFallbackImage = false;
            Image g_fallbackImage{};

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

            // Hand a BGRA copy to the platform-specific helper. It takes
            // ownership of the Raylib Image and must call UnloadImage().
            Image bgraCopy = ImageCopy(src);
            if (bgraCopy.data == nullptr) {
                return;
            }
            if (bgraCopy.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
                ImageFormat(&bgraCopy, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
            }
            detail::SetClipboardImageNative(bgraCopy);
        }

    } // namespace System
} // namespace QBX
