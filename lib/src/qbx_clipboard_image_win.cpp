// Windows image clipboard helper for _CLIPBOARDIMAGE (statement).
// Derived from the "clip" clipboard library by David Capello (MIT).

#include "qbx_clipboard_image.hpp"
#include "qbx_color.hpp"

#include "../external/raylib/include/raylib.h"
#include "graphics/stb/stb_image.h"
#include "graphics/stb/stb_image_write.h"

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>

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
                    const std::size_t pixelCount = static_cast<std::size_t>(img.width) * static_cast<std::size_t>(img.height);
                    const std::size_t pixelBytes = pixelCount * 4;
                    void *rgbaData = std::malloc(pixelBytes);
                    if (rgbaData == nullptr) {
                        return false;
                    }
                    std::memcpy(rgbaData, img.data, pixelBytes);

                    Image rgba{};
                    rgba.data = rgbaData;
                    rgba.width = img.width;
                    rgba.height = img.height;
                    rgba.mipmaps = 1;
                    rgba.format = img.format;
                    ImageSwapRedBlue(rgba);

                    struct PngBuffer {
                        std::vector<uint8_t> data;
                    } pngBuffer;
                    const auto pngWriteCallback = [](void *context, void *data, int size) {
                        auto *buffer = static_cast<PngBuffer *>(context);
                        const auto *bytes = static_cast<const uint8_t *>(data);
                        buffer->data.insert(buffer->data.end(), bytes, bytes + size);
                    };

                    const bool encoded =
                        (stbi_write_png_to_func(pngWriteCallback, &pngBuffer, rgba.width, rgba.height, 4, rgba.data, rgba.width * 4) != 0);
                    std::free(rgba.data);
                    rgba.data = nullptr;

                    if (!encoded || pngBuffer.data.empty()) {
                        return false;
                    }

                    Hglobal hmem(pngBuffer.data.size());
                    bool result = false;
                    if (hmem) {
                        void *locked = hmem.lock();
                        if (locked != nullptr) {
                            std::memcpy(locked, pngBuffer.data.data(), pngBuffer.data.size());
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

                    return result;
                }

            } // namespace

            std::string GetClipboardTextNative() {
                if (!OpenClipboard(nullptr)) {
                    return {};
                }

                std::string result;
                if (IsClipboardFormatAvailable(CF_UNICODETEXT)) {
                    HGLOBAL hglobal = GetClipboardData(CF_UNICODETEXT);
                    if (hglobal != nullptr) {
                        const wchar_t *text = static_cast<const wchar_t *>(GlobalLock(hglobal));
                        if (text != nullptr) {
                            const int size = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
                            if (size > 0) {
                                result.resize(static_cast<std::size_t>(size) - 1);
                                WideCharToMultiByte(CP_UTF8, 0, text, -1, result.data(), size, nullptr, nullptr);
                            }
                            GlobalUnlock(hglobal);
                        }
                    }
                } else if (IsClipboardFormatAvailable(CF_TEXT)) {
                    HGLOBAL hglobal = GetClipboardData(CF_TEXT);
                    if (hglobal != nullptr) {
                        const char *text = static_cast<const char *>(GlobalLock(hglobal));
                        if (text != nullptr) {
                            const int size = MultiByteToWideChar(CP_ACP, 0, text, -1, nullptr, 0);
                            if (size > 0) {
                                std::wstring wide;
                                wide.resize(static_cast<std::size_t>(size) - 1);
                                MultiByteToWideChar(CP_ACP, 0, text, -1, wide.data(), size);
                                const int utf8Size = WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), -1, nullptr, 0, nullptr, nullptr);
                                if (utf8Size > 0) {
                                    result.resize(static_cast<std::size_t>(utf8Size) - 1);
                                    WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), -1, result.data(), utf8Size, nullptr, nullptr);
                                }
                            }
                            GlobalUnlock(hglobal);
                        }
                    }
                }

                CloseClipboard();
                return result;
            }

            bool SetClipboardTextNative(const std::string &text) {
                if (!OpenClipboard(nullptr)) {
                    return false;
                }

                bool result = false;
                if (EmptyClipboard()) {
                    const int size = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()), nullptr, 0);
                    if (size >= 0) {
                        const std::size_t allocBytes = (static_cast<std::size_t>(size) + 1) * sizeof(wchar_t);
                        HGLOBAL hglobal = GlobalAlloc(GHND | GMEM_SHARE, allocBytes);
                        if (hglobal != nullptr) {
                            wchar_t *buffer = static_cast<wchar_t *>(GlobalLock(hglobal));
                            if (buffer != nullptr) {
                                MultiByteToWideChar(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()), buffer, size);
                                buffer[size] = L'\0';
                                GlobalUnlock(hglobal);
                                if (SetClipboardData(CF_UNICODETEXT, hglobal) != nullptr) {
                                    result = true;
                                } else {
                                    GlobalFree(hglobal);
                                }
                            } else {
                                GlobalFree(hglobal);
                            }
                        }
                    }
                }

                CloseClipboard();
                return result;
            }

            Image GetClipboardImageNative() {
                if (!OpenClipboard(nullptr)) {
                    return Image{};
                }

                std::vector<uint8_t> pngData;
                UINT pngFormat = RegisterClipboardFormatA("PNG");
                if (pngFormat != 0 && IsClipboardFormatAvailable(pngFormat)) {
                    HGLOBAL hglobal = GetClipboardData(pngFormat);
                    if (hglobal != nullptr) {
                        const uint8_t *data = static_cast<const uint8_t *>(GlobalLock(hglobal));
                        if (data != nullptr) {
                            SIZE_T size = GlobalSize(hglobal);
                            pngData.assign(data, data + size);
                            GlobalUnlock(hglobal);
                        }
                    }
                }

                CloseClipboard();

                if (pngData.empty()) {
                    return Image{};
                }

                int width = 0;
                int height = 0;
                unsigned char *pixels = stbi_load_from_memory(
                    pngData.data(), static_cast<int>(pngData.size()), &width, &height, nullptr, 4);
                if (pixels == nullptr) {
                    return Image{};
                }

                Image img{};
                img.data = pixels;
                img.width = width;
                img.height = height;
                img.mipmaps = 1;
                img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
                return img;
            }

            bool SetClipboardImageNative(Image image) {
                if (image.data == nullptr || image.width <= 0 || image.height <= 0) {
                    if (image.data != nullptr) {
                        std::free(image.data);
                        image.data = nullptr;
                    }
                    return false;
                }

                bool result = false;
                if (OpenClipboard(nullptr)) {
                    if (EmptyClipboard()) {
                        SetClipboardPng(image);
                        result = SetClipboardDibV5(image);
                    }
                    CloseClipboard();
                }

                std::free(image.data);
                image.data = nullptr;
                return result;
            }

        } // namespace detail
    } // namespace System
} // namespace QBX

#endif // _WIN32
