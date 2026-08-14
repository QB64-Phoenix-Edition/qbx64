// Windows image clipboard helper for _CLIPBOARDIMAGE (statement).
// Derived from the "clip" clipboard library by David Capello (MIT).

#include "qbx_clipboard_image.hpp"

#include "../external/raylib/include/raylib.h"

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <utility>

namespace QBX {
    namespace System {
        namespace detail {

            namespace {

                // Scoped GlobalAlloc / GlobalFree wrapper.
                class Hglobal {
                  public:
                    Hglobal() : m_handle(nullptr) {
                    }

                    explicit Hglobal(size_t len) : m_handle(GlobalAlloc(GHND, len)) {
                    }

                    ~Hglobal() {
                        if (m_handle) {
                            GlobalFree(m_handle);
                        }
                    }

                    Hglobal(const Hglobal &) = delete;
                    Hglobal &operator=(const Hglobal &) = delete;

                    Hglobal(Hglobal &&other) : m_handle(other.m_handle) {
                        other.m_handle = nullptr;
                    }

                    Hglobal &operator=(Hglobal &&other) {
                        if (this != &other) {
                            if (m_handle) {
                                GlobalFree(m_handle);
                            }
                            m_handle = other.m_handle;
                            other.m_handle = nullptr;
                        }
                        return *this;
                    }

                    HGLOBAL release() {
                        HGLOBAL handle = m_handle;
                        m_handle = nullptr;
                        return handle;
                    }

                    explicit operator bool() const {
                        return m_handle != nullptr;
                    }

                    operator HGLOBAL() {
                        return m_handle;
                    }

                    void *lock() const {
                        if (!m_handle) {
                            return nullptr;
                        }
                        return GlobalLock(m_handle);
                    }

                    void unlock() const {
                        if (m_handle) {
                            GlobalUnlock(m_handle);
                        }
                    }

                  private:
                    HGLOBAL m_handle;
                };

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

                // Builds a bottom-up premultiplied BGRA DIBV5 from the image data
                // and places it on the clipboard as CF_DIBV5.
                bool SetClipboardDibV5(const Image &img) {
                    if (img.data == nullptr || img.width <= 0 || img.height <= 0) {
                        return false;
                    }

                    const int32_t w = img.width;
                    const int32_t h = img.height;
                    const size_t bytesPerRow = static_cast<size_t>(w) * 4;
                    const size_t pixelBytes = bytesPerRow * h;

                    Hglobal hmem(sizeof(BITMAPV5HEADER) + pixelBytes);
                    if (!hmem) {
                        return false;
                    }

                    void *locked = hmem.lock();
                    if (locked == nullptr) {
                        return false;
                    }

                    BITMAPV5HEADER *bi = static_cast<BITMAPV5HEADER *>(locked);
                    std::memset(bi, 0, sizeof(BITMAPV5HEADER));

                    bi->bV5Size = sizeof(BITMAPV5HEADER);
                    bi->bV5Width = w;
                    bi->bV5Height = h;
                    bi->bV5Planes = 1;
                    bi->bV5BitCount = 32;
                    bi->bV5Compression = BI_RGB;
                    bi->bV5SizeImage = static_cast<DWORD>(pixelBytes);
                    bi->bV5RedMask = 0x00FF0000;
                    bi->bV5GreenMask = 0x0000FF00;
                    bi->bV5BlueMask = 0x000000FF;
                    bi->bV5AlphaMask = 0xFF000000;
                    bi->bV5CSType = LCS_WINDOWS_COLOR_SPACE;
                    bi->bV5Intent = LCS_GM_GRAPHICS;
                    bi->bV5ClrUsed = 0;

                    uint8_t *dst = reinterpret_cast<uint8_t *>(bi) + sizeof(BITMAPV5HEADER);
                    const uint8_t *src = static_cast<const uint8_t *>(img.data);

                    // DIBs are bottom-up, so copy the last source row first.
                    for (int32_t y = h - 1; y >= 0; --y) {
                        const uint8_t *srcRow = src + y * bytesPerRow;
                        for (int32_t x = 0; x < w; ++x) {
                            uint8_t b = srcRow[x * 4 + 0];
                            uint8_t g = srcRow[x * 4 + 1];
                            uint8_t r = srcRow[x * 4 + 2];
                            uint8_t a = srcRow[x * 4 + 3];

                            // Windows DIBV5 expects premultiplied alpha.
                            if (a < 255) {
                                r = static_cast<uint8_t>((static_cast<uint16_t>(r) * a) / 255);
                                g = static_cast<uint8_t>((static_cast<uint16_t>(g) * a) / 255);
                                b = static_cast<uint8_t>((static_cast<uint16_t>(b) * a) / 255);
                            }

                            dst[x * 4 + 0] = b;
                            dst[x * 4 + 1] = g;
                            dst[x * 4 + 2] = r;
                            dst[x * 4 + 3] = a;
                        }
                        dst += bytesPerRow;
                    }

                    hmem.unlock();

                    if (!SetClipboardData(CF_DIBV5, hmem)) {
                        return false;
                    }

                    hmem.release(); // System now owns the handle.
                    return true;
                }

                bool SetClipboardPng(const Image &img) {
                    // Work on a RGBA copy of the image for PNG export.
                    Image rgba = ImageCopy(img);
                    if (rgba.data == nullptr) {
                        return false;
                    }
                    if (rgba.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
                        ImageFormat(&rgba, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
                    }
                    SwapRedBlue(rgba);

                    int fileSize = 0;
                    unsigned char *pngData = ExportImageToMemory(rgba, "png", &fileSize);
                    UnloadImage(rgba);

                    if (pngData == nullptr || fileSize <= 0) {
                        return false;
                    }

                    Hglobal hmem(static_cast<size_t>(fileSize));
                    bool result = false;
                    if (hmem) {
                        void *locked = hmem.lock();
                        if (locked != nullptr) {
                            std::memcpy(locked, pngData, static_cast<size_t>(fileSize));
                            hmem.unlock();

                            UINT pngFormat = RegisterClipboardFormatA("PNG");
                            if (pngFormat != 0) {
                                result = (SetClipboardData(pngFormat, hmem) != nullptr);
                                if (result) {
                                    hmem.release();
                                }
                            }
                        }
                    }

                    MemFree(pngData);
                    return result;
                }

            } // namespace

            bool SetClipboardImageNative(Image image) {
                if (image.data == nullptr || image.width <= 0 || image.height <= 0) {
                    if (image.data != nullptr) {
                        UnloadImage(image);
                    }
                    return false;
                }

                if (image.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
                    ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
                }

                bool result = false;
                if (OpenClipboard(nullptr)) {
                    if (EmptyClipboard()) {
                        SetClipboardPng(image);
                        result = SetClipboardDibV5(image);
                    }
                    CloseClipboard();
                }

                UnloadImage(image);
                return result;
            }

        } // namespace detail
    } // namespace System
} // namespace QBX

#endif // _WIN32
