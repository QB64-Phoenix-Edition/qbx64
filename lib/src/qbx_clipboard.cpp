// QBX64 runtime: cross-platform clipboard text and image support.
//
// Text clipboard reads/writes still use Raylib 6.0 helpers pending a native OS
// clipboard text port; image reads use Raylib's GetClipboardImage() and are
// converted to QBX's BGRA 32-bit layout. The _CLIPBOARDIMAGE statement uses
// native OS clipboard APIs in the platform-specific helper files.
//
// If no OS backend is reachable, a process-local fallback is kept so
// set/get pairs in the same program still work.

#include "qbx_system.hpp"

#include "qbx_clipboard_image.hpp"
#include "qbx_color.hpp"
#include "qbx_error.hpp"
#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"
#include "qbx_mainloop.hpp"
#include "qbx_string.hpp"

#include "../external/raylib/include/raylib.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>

namespace QBX {
    namespace System {

        namespace {
            std::mutex g_clipboardMutex;
            std::string g_fallbackClipboard;

            std::mutex g_imageMutex;
            bool g_hasFallbackImage = false;
            Image g_fallbackImage{};

            // Allocate and copy a 32-bit Raylib-style image. The returned Image
            // owns the new buffer (allocated with std::malloc).
            Image CloneImage(const Image &src) {
                if (src.data == nullptr || src.width <= 0 || src.height <= 0 ||
                    src.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
                    return Image{};
                }

                const std::size_t pixelBytes = static_cast<std::size_t>(src.width) * static_cast<std::size_t>(src.height) * 4;
                void *data = std::malloc(pixelBytes);
                if (data == nullptr) {
                    return Image{};
                }
                std::memcpy(data, src.data, pixelBytes);

                Image dst{};
                dst.data = data;
                dst.width = src.width;
                dst.height = src.height;
                dst.mipmaps = 1;
                dst.format = src.format;
                return dst;
            }

            // Free the pixel buffer owned by an Image and clear the handle.
            void FreeImageData(Image &img) {
                if (img.data != nullptr) {
                    std::free(img.data);
                    img.data = nullptr;
                }
            }

            void StoreFallbackImage(Image &img) {
                std::lock_guard<std::mutex> lock(g_imageMutex);
                FreeImageData(g_fallbackImage);
                g_fallbackImage = img;
                g_hasFallbackImage = true;
            }

            int64_t HandleFromFallbackImage() {
                std::lock_guard<std::mutex> lock(g_imageMutex);
                if (!g_hasFallbackImage || g_fallbackImage.data == nullptr) {
                    return -1;
                }
                Image copy = CloneImage(g_fallbackImage);
                if (copy.data == nullptr) {
                    return -1;
                }
                return GraphicsContext::Instance().NewImageFromRaylib(copy, 32);
            }

            // Raylib returns RGBA in R8G8B8A8 images. QBX stores little-endian
            // 0xAARRGGBB (BGRA bytes), so swap red and blue.
            Image ConvertClipboardImageToQBX(Image source) {
                if (source.data == nullptr || source.width <= 0 || source.height <= 0) {
                    return Image{};
                }

                Image copy = CloneImage(source);
                FreeImageData(source);

                if (copy.data == nullptr) {
                    return Image{};
                }

                ImageSwapRedBlue(copy);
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
                    Image fallback = CloneImage(qbxImg);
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
            Image fallback = CloneImage(src);
            if (fallback.data != nullptr) {
                StoreFallbackImage(fallback);
            }

            // Hand a BGRA copy to the platform-specific helper. It takes
            // ownership of the Image data and must free it before returning.
            Image bgraCopy = CloneImage(src);
            if (bgraCopy.data == nullptr) {
                return;
            }
            detail::SetClipboardImageNative(bgraCopy);
        }

    } // namespace System
} // namespace QBX
