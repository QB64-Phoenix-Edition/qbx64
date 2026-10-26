#include "qbx_error.hpp"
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
        typedef BOOL(WINAPI * GetDefaultPrinterAFn)(LPSTR, LPDWORD);
        HMODULE hWinspool = ::LoadLibraryA("winspool.drv");
        if (!hWinspool) {
            if (tempTextRenderHandle < -1) {
                FreeImage(tempTextRenderHandle);
            }
            return;
        }

        auto pGetDefaultPrinterA = reinterpret_cast<GetDefaultPrinterAFn>(::GetProcAddress(hWinspool, "GetDefaultPrinterA"));
        if (!pGetDefaultPrinterA) {
            ::FreeLibrary(hWinspool);
            if (tempTextRenderHandle < -1) {
                FreeImage(tempTextRenderHandle);
            }
            return;
        }

        char szPrinterName[MAX_PATH] = {0};
        DWORD dwNameLen = sizeof(szPrinterName);
        if (!pGetDefaultPrinterA(szPrinterName, &dwNameLen)) {
            ::FreeLibrary(hWinspool);
            if (tempTextRenderHandle < -1) {
                FreeImage(tempTextRenderHandle);
            }
            return;
        }
        ::FreeLibrary(hWinspool);

        HDC dc = ::CreateDCA("WINSPOOL", szPrinterName, NULL, NULL);
        if (!dc) {
            if (tempTextRenderHandle < -1) {
                FreeImage(tempTextRenderHandle);
            }
            return;
        }

        std::string tempOut;
        std::error_code ec;
        auto tmpDir = std::filesystem::temp_directory_path(ec);
        if (!ec) {
            tempOut = (tmpDir / "qbx_print_output.tmp").string();
        }

        DOCINFOA di;
        std::memset(&di, 0, sizeof(di));
        di.cbSize = sizeof(di);
        di.lpszDocName = "QBX64 Print";
        if (!tempOut.empty()) {
            di.lpszOutput = tempOut.c_str();
        }

        if (::StartDocA(dc, &di) <= 0) {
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

        if (!tempOut.empty()) {
            std::filesystem::remove(tempOut, ec);
        }
#else
        (void)srcW;
        (void)srcH;
#endif

        if (tempTextRenderHandle < -1) {
            FreeImage(tempTextRenderHandle);
        }
    }

} // namespace QBX
