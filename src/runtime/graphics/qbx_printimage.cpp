// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "diagnostics/qbx_error.hpp"
#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"
#include "qbx_graphics_internal.hpp"

#ifdef _WIN32
#    ifndef WIN32_LEAN_AND_MEAN
#        define WIN32_LEAN_AND_MEAN
#    endif
#    define Rectangle GdiRectangle
#    ifndef NOMINMAX
#        define NOMINMAX
#    endif
#    include <windows.h>
#    undef Rectangle
#    include <wingdi.h>
#else
#    include "system/qbx_process.hpp"
#    include "stb/stb_image_write.h"
#    include <unistd.h>
#endif

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

namespace QBX {

    void Graphics::PrintImage(int64_t handle) {
        GraphicsContext::Instance().PrintImage(handle);
    }

    void GraphicsContext::PrintImage(int64_t handle) {
        const int64_t resolved = ResolveHandle(handle);
        if (Error::IsPending()) {
            return;
        }

        const std::size_t srcIndex = ImageHandleToIndex(resolved);
        if (srcIndex >= m_images.size()) {
            Error::Raise(Error::Code::InvalidHandle);
            return;
        }

        int64_t sourceToUse = resolved;
        int64_t tempTextRenderHandle = 0;

        if (m_imageModes[srcIndex] == 0) {
            int32_t tw = 0;
            int32_t th = 0;
            Image renderedText = RenderTextSurface(resolved, tw, th);
            if (renderedText.data && tw > 0 && th > 0) {
                tempTextRenderHandle = NewImageFromRenderer(renderedText, 32);
                if (tempTextRenderHandle < -1) {
                    sourceToUse = tempTextRenderHandle;
                }
            }
        }

        const std::size_t actualSrcIndex = ImageHandleToIndex(sourceToUse);
        const Image &srcImg = m_images[actualSrcIndex];
        const int32_t srcW = srcImg.width;
        const int32_t srcH = srcImg.height;

#ifdef _WIN32
        typedef BOOL(WINAPI * GetDefaultPrinterWFn)(LPWSTR, LPDWORD);
        HMODULE hWinspool = ::LoadLibraryW(L"winspool.drv");
        if (!hWinspool) {
            if (tempTextRenderHandle < -1) {
                FreeImage(tempTextRenderHandle);
            }
            return;
        }

        auto pGetDefaultPrinterW = reinterpret_cast<GetDefaultPrinterWFn>(::GetProcAddress(hWinspool, "GetDefaultPrinterW"));
        if (!pGetDefaultPrinterW) {
            ::FreeLibrary(hWinspool);
            if (tempTextRenderHandle < -1) {
                FreeImage(tempTextRenderHandle);
            }
            return;
        }

        DWORD dwNameLen = 0;
        pGetDefaultPrinterW(nullptr, &dwNameLen);
        std::vector<wchar_t> printerName(static_cast<std::size_t>(dwNameLen), L'\0');
        if (dwNameLen == 0 || !pGetDefaultPrinterW(printerName.data(), &dwNameLen) || printerName[0] == L'\0') {
            ::FreeLibrary(hWinspool);
            if (tempTextRenderHandle < -1) {
                FreeImage(tempTextRenderHandle);
            }
            return;
        }
        ::FreeLibrary(hWinspool);

        HDC dc = ::CreateDCW(L"WINSPOOL", printerName.data(), nullptr, nullptr);
        if (!dc) {
            if (tempTextRenderHandle < -1) {
                FreeImage(tempTextRenderHandle);
            }
            return;
        }

        const char *outEnv = std::getenv("QBX64_PRINT_OUTPUT");
        std::wstring wideOut;
        if (outEnv != nullptr && outEnv[0] != '\0') {
            int wideLen = ::MultiByteToWideChar(CP_UTF8, 0, outEnv, -1, nullptr, 0);
            if (wideLen > 1) {
                wideOut.resize(static_cast<std::size_t>(wideLen - 1));
                ::MultiByteToWideChar(CP_UTF8, 0, outEnv, -1, wideOut.data(), wideLen);
            }
        }

        DOCINFOW di{};
        di.cbSize = sizeof(di);
        di.lpszDocName = L"QBX64 Print";
        di.lpszOutput = wideOut.empty() ? nullptr : wideOut.c_str();

        if (::StartDocW(dc, &di) <= 0) {
            ::DeleteDC(dc);
            if (tempTextRenderHandle < -1) {
                FreeImage(tempTextRenderHandle);
            }
            return;
        }

        if (::StartPage(dc) <= 0) {
            ::EndDoc(dc);
            ::DeleteDC(dc);
            if (tempTextRenderHandle < -1) {
                FreeImage(tempTextRenderHandle);
            }
            return;
        }

        int32_t printW = ::GetDeviceCaps(dc, HORZRES);
        int32_t printH = ::GetDeviceCaps(dc, VERTRES);

        if (printW > 0 && printH > 0 && srcW > 0 && srcH > 0) {
            int64_t printImgHandle = NewImage(printW, printH, 32);
            if (printImgHandle < -1) {
                Graphics::PutImage(sourceToUse, printImgHandle, 0.0f, 0.0f, static_cast<float>(printW - 1), static_cast<float>(printH - 1), 0.0f, 0.0f,
                                   static_cast<float>(srcW - 1), static_cast<float>(srcH - 1), 3);

                std::size_t printImgIndex = ImageHandleToIndex(printImgHandle);
                const Image &pi = m_images[printImgIndex];

                BITMAPINFOHEADER bi;
                std::memset(&bi, 0, sizeof(bi));
                bi.biSize = sizeof(bi);
                bi.biWidth = printW;
                bi.biHeight = -printH; // top-down DIB
                bi.biPlanes = 1;
                bi.biBitCount = 32;
                bi.biCompression = BI_RGB;

                std::vector<uint32_t> dibPixels(static_cast<std::size_t>(printW) * printH);
                for (int32_t y = 0; y < printH; ++y) {
                    for (int32_t x = 0; x < printW; ++x) {
                        const uint8_t *p = static_cast<const uint8_t *>(pi.data) + (static_cast<std::size_t>(y) * printW + x) * 4;
                        dibPixels[static_cast<std::size_t>(y) * printW + x] =
                            static_cast<uint32_t>(p[0]) << 16 | static_cast<uint32_t>(p[1]) << 8 | static_cast<uint32_t>(p[2]);
                    }
                }

                ::SetDIBitsToDevice(dc, 0, 0, printW, printH, 0, 0, 0, printH, dibPixels.data(), reinterpret_cast<const BITMAPINFO *>(&bi), DIB_RGB_COLORS);

                FreeImage(printImgHandle);
            }
        }

        ::EndPage(dc);
        ::EndDoc(dc);
        ::DeleteDC(dc);
#else
        if (srcImg.data != nullptr && srcW > 0 && srcH > 0) {
            const std::size_t pixelCount = static_cast<std::size_t>(srcW) * static_cast<std::size_t>(srcH);
            std::vector<uint8_t> rgba(pixelCount * 4);
            const uint8_t *srcPixels = static_cast<const uint8_t *>(srcImg.data);

            if (srcImg.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
                const auto &palette = m_imageStates[actualSrcIndex].palette;
                for (std::size_t i = 0; i < pixelCount; ++i) {
                    const uint8_t idx = srcPixels[i];
                    const uint32_t argb = (idx < palette.size()) ? palette[idx] : PackColor(idx, idx, idx);
                    rgba[i * 4 + 0] = static_cast<uint8_t>((argb >> 16) & 0xFFu);
                    rgba[i * 4 + 1] = static_cast<uint8_t>((argb >> 8) & 0xFFu);
                    rgba[i * 4 + 2] = static_cast<uint8_t>(argb & 0xFFu);
                    rgba[i * 4 + 3] = static_cast<uint8_t>((argb >> 24) & 0xFFu);
                }
            } else if (srcImg.format == PIXELFORMAT_UNCOMPRESSED_R8G8B8) {
                for (std::size_t i = 0; i < pixelCount; ++i) {
                    rgba[i * 4 + 0] = srcPixels[i * 3 + 2];
                    rgba[i * 4 + 1] = srcPixels[i * 3 + 1];
                    rgba[i * 4 + 2] = srcPixels[i * 3 + 0];
                    rgba[i * 4 + 3] = 255;
                }
            } else {
                for (std::size_t i = 0; i < pixelCount; ++i) {
                    rgba[i * 4 + 0] = srcPixels[i * 4 + 2];
                    rgba[i * 4 + 1] = srcPixels[i * 4 + 1];
                    rgba[i * 4 + 2] = srcPixels[i * 4 + 0];
                    rgba[i * 4 + 3] = srcPixels[i * 4 + 3];
                }
            }

            const char *outEnv = std::getenv("QBX64_PRINT_OUTPUT");
            if (outEnv != nullptr && outEnv[0] != '\0') {
                stbi_write_png(outEnv, srcW, srcH, 4, rgba.data(), srcW * 4);
            } else {
                std::error_code ec;
                std::filesystem::path tmpDir = std::filesystem::temp_directory_path(ec);
                if (!ec && !tmpDir.empty()) {
                    std::filesystem::path tmpPng = tmpDir / ("qbx_print_" + std::to_string(static_cast<long>(::getpid())) + ".png");
                    if (stbi_write_png(tmpPng.string().c_str(), srcW, srcH, 4, rgba.data(), srcW * 4) != 0) {
                        int32_t rc = QBX::Process::Run({"lp", "-o", "fit-to-page", tmpPng.string()}, nullptr, true, true);
                        if (rc != 0) {
                            (void)QBX::Process::Run({"lpr", tmpPng.string()}, nullptr, true, true);
                        }
                    }
                    std::filesystem::remove(tmpPng, ec);
                }
            }
        }
#endif

        if (tempTextRenderHandle < -1) {
            FreeImage(tempTextRenderHandle);
        }
    }

} // namespace QBX
