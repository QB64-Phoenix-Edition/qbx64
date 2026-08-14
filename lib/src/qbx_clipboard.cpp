// QBX64 runtime: cross-platform clipboard text and image support.
//
// Uses the clip library (MIT, David Capello) where an OS backend is available.
// When the OS clipboard cannot be reached (e.g. headless builds, missing X/Wayland
// display, unsupported format), the last value set within the process is retained
// as a fallback so that set/get pairs in the same program still work.

#include "qbx_system.hpp"

#include "clip/clip.h"
#include "qbx_error.hpp"
#include "qbx_graphics_context.hpp"
#include "qbx_string.hpp"

#include "../external/raylib/include/raylib.h"

#include <atomic>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <string>

namespace QBX {
    namespace System {

        namespace {
            std::once_flag g_clipInit;

            std::mutex g_clipboardMutex;
            std::string g_fallbackClipboard;

            std::mutex g_imageMutex;
            bool g_hasFallbackImage = false;
            Image g_fallbackImage{};

            void InitClip() {
                // Suppress clip's default error handler, which would throw on failures.
                clip::set_error_handler([](clip::ErrorCode) {});
            }

            Image ClipImageToRaylib(const clip::image &img) {
                const clip::image_spec &spec = img.spec();
                if (spec.width == 0 || spec.height == 0 || img.data() == nullptr) {
                    return Image{};
                }

                const int32_t w = static_cast<int32_t>(spec.width);
                const int32_t h = static_cast<int32_t>(spec.height);
                const int32_t bytesPerRow = static_cast<int32_t>(spec.bytes_per_row);
                const int32_t bytesPerPixel = (static_cast<int32_t>(spec.bits_per_pixel) + 7) / 8;

                uint8_t *pixels = static_cast<uint8_t *>(std::malloc(static_cast<size_t>(w) * h * 4));
                if (pixels == nullptr) {
                    return Image{};
                }

                for (int32_t y = 0; y < h; ++y) {
                    const uint8_t *srcRow = reinterpret_cast<const uint8_t *>(img.data()) + y * bytesPerRow;
                    uint8_t *dstRow = pixels + static_cast<size_t>(y) * w * 4;
                    for (int32_t x = 0; x < w; ++x) {
                        const uint8_t *src = srcRow + static_cast<size_t>(x) * bytesPerPixel;
                        uint8_t r = 0;
                        uint8_t g = 0;
                        uint8_t b = 0;
                        uint8_t a = 255;

                        if (spec.bits_per_pixel == 32) {
                            uint32_t v = 0;
                            std::memcpy(&v, src, sizeof(v));
                            r = static_cast<uint8_t>((v & spec.red_mask) >> spec.red_shift);
                            g = static_cast<uint8_t>((v & spec.green_mask) >> spec.green_shift);
                            b = static_cast<uint8_t>((v & spec.blue_mask) >> spec.blue_shift);
                            a = static_cast<uint8_t>((v & spec.alpha_mask) >> spec.alpha_shift);
                        } else if (spec.bits_per_pixel == 24) {
                            uint32_t v = static_cast<uint32_t>(src[0]) | (static_cast<uint32_t>(src[1]) << 8) |
                                         (static_cast<uint32_t>(src[2]) << 16);
                            r = static_cast<uint8_t>((v & spec.red_mask) >> spec.red_shift);
                            g = static_cast<uint8_t>((v & spec.green_mask) >> spec.green_shift);
                            b = static_cast<uint8_t>((v & spec.blue_mask) >> spec.blue_shift);
                            a = static_cast<uint8_t>((v & spec.alpha_mask) >> spec.alpha_shift);
                        }

                        // QBX images store 32-bit colors as little-endian 0xAARRGGBB,
                        // i.e. BGRA bytes in memory.
                        uint8_t *dst = dstRow + static_cast<size_t>(x) * 4;
                        dst[0] = b;
                        dst[1] = g;
                        dst[2] = r;
                        dst[3] = a;
                    }
                }

                return Image{pixels, w, h, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
            }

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

            clip::image_spec MakeBgraImageSpec(int32_t w, int32_t h) {
                clip::image_spec spec{};
                spec.width = static_cast<unsigned long>(w);
                spec.height = static_cast<unsigned long>(h);
                spec.bits_per_pixel = 32;
                spec.bytes_per_row = static_cast<unsigned long>(w) * 4;
                spec.red_mask = 0x00FF0000;
                spec.red_shift = 16;
                spec.green_mask = 0x0000FF00;
                spec.green_shift = 8;
                spec.blue_mask = 0x000000FF;
                spec.blue_shift = 0;
                spec.alpha_mask = 0xFF000000;
                spec.alpha_shift = 24;
                return spec;
            }
        } // namespace

        DString Clipboard() {
            std::call_once(g_clipInit, InitClip);

            std::string value;
            if (clip::has(clip::text_format()) && clip::get_text(value)) {
                std::lock_guard<std::mutex> lock(g_clipboardMutex);
                g_fallbackClipboard = value;
                return DString(value);
            }

            std::lock_guard<std::mutex> lock(g_clipboardMutex);
            return DString(g_fallbackClipboard);
        }

        void SetClipboard(const DString &text) {
            std::call_once(g_clipInit, InitClip);

            const std::string data(text.Data(), static_cast<size_t>(text.Length()));
            {
                std::lock_guard<std::mutex> lock(g_clipboardMutex);
                g_fallbackClipboard = data;
            }

            clip::set_text(data);
        }

        int64_t ClipboardImage() {
            std::call_once(g_clipInit, InitClip);

            clip::image img;
            if (clip::has(clip::image_format()) && clip::get_image(img)) {
                Image rayImg = ClipImageToRaylib(img);
                if (rayImg.data != nullptr) {
                    Image fallbackCopy = ImageCopy(rayImg);
                    if (fallbackCopy.data != nullptr) {
                        StoreFallbackImage(fallbackCopy);
                    }
                    return GraphicsContext::Instance().NewImageFromRaylib(rayImg, 32);
                }
            }

            return HandleFromFallbackImage();
        }

        void SetClipboardImage(int64_t handle) {
            std::call_once(g_clipInit, InitClip);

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

            // Convert source image to BGRA32 if it is not already in that layout.
            Image bgraImg = src;
            if (src.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
                Image copy = ImageCopy(src);
                if (copy.data == nullptr) {
                    Error::Raise(Error::Code::OutOfMemory);
                    return;
                }
                if (copy.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
                    ImageFormat(&copy, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
                }
                // ImageFormat returns RGBA, but QBX images are BGRA.  However the
                // source QBX image already is BGRA, so a copy in R8G8B8A8 format is
                // fine.  For non-R8G8B8A8 source we just use the Raylib-converted
                // copy; this path is not expected for QBX-created images.
                bgraImg = copy;
            }

            Image fallbackCopy = ImageCopy(bgraImg);
            if (fallbackCopy.data != nullptr) {
                StoreFallbackImage(fallbackCopy);
            }

            clip::image_spec spec = MakeBgraImageSpec(bgraImg.width, bgraImg.height);
            clip::image clipImg(bgraImg.data, spec);
            clip::set_image(clipImg);

            if (bgraImg.data != src.data) {
                UnloadImage(bgraImg);
            }
        }

    } // namespace System
} // namespace QBX
