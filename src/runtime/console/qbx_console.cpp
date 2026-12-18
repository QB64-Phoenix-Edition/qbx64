// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_console.hpp"
#include "diagnostics/qbx_error.hpp"
#include "graphics/qbx_graphics.hpp"
#include "system/qbx_process.hpp"

#include <array>
#include <atomic>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#ifdef _WIN32
#    ifndef WIN32_LEAN_AND_MEAN
#        define WIN32_LEAN_AND_MEAN
#    endif
#    ifndef NOMINMAX
#        define NOMINMAX
#    endif
#    include <windows.h>
#    include <wingdi.h>
#else
#    include <unistd.h>
#endif

namespace QBX {

    int32_t Console::inputVariableTypes[256] = {};
    void *Console::inputVariableOffsets[256] = {};
    int64_t Console::textCursorX = 0;
    int64_t Console::textCursorY = 0;
    int64_t Console::textCursorCol = 0;
    int64_t Console::textCursorRow = 0;

    Console::Mode Console::s_mode = Console::Mode::None;
    ConsoleTerminalData *Console::s_terminal = nullptr;

    std::mutex Console::s_inputMutex;
    std::condition_variable Console::s_inputCv;
    std::string Console::s_inputBuffer;
    bool Console::s_inputClosed = false;
    std::deque<int32_t> Console::s_consoleKeyQueue;

    void Console::PrintSpc(int64_t count) {
        if (Error::IsPending()) {
            return;
        }
        if (count < 0) {
            count = 0;
        }
        const int64_t xsize = Width();
        if (xsize > 0) {
            count %= xsize;
        }
        if (count > 0) {
            std::string pad(static_cast<std::size_t>(count), ' ');
            Print(DString(pad), false);
        }
    }

    void Console::AdvanceTextCursor(std::string_view text, int64_t &cursorCol) {
        int64_t unusedRow = 0;
        AdvanceTextCursor(text, cursorCol, unusedRow);
    }

    void Console::AdvanceTextCursor(std::string_view text, int64_t &cursorCol, int64_t &cursorRow) {
        for (char ch : text) {
            if (ch == '\n') {
                cursorCol = 0;
                ++cursorRow;
            } else if (ch != '\r') {
                ++cursorCol;
            }
        }
    }

    std::string Console::FilterControlCharacters(std::string_view text) {
        std::string filtered;
        filtered.reserve(text.size());
        for (unsigned char ch : text) {
            if (ch < 0x20) {
                filtered.push_back(' ');
            } else {
                filtered.push_back(static_cast<char>(ch));
            }
        }
        return filtered;
    }

    namespace {
        bool g_lprintMode = false;
        std::mutex g_lprintMutex;
        std::string g_lprintBuffer;
        int64_t g_lprintCol = 1;
        std::atomic<bool> g_lprintAtexitRegistered{false};

        void EnsureLprintAtexit() {
            bool expected = false;
            if (g_lprintAtexitRegistered.compare_exchange_strong(expected, true)) {
                std::atexit(&Console::FlushLprint);
            }
        }
    } // namespace

    void Console::SetLprintMode(bool enabled) {
        g_lprintMode = enabled;
    }

    bool Console::IsLprintMode() {
        return g_lprintMode;
    }

    int64_t Console::Lpos(int32_t printer) {
        std::lock_guard<std::mutex> lock(g_lprintMutex);
        if (printer == 0 || printer == 1) {
            return g_lprintCol;
        }
        return 1;
    }

    void Console::LprintAppend(std::string_view text, bool newline) {
        EnsureLprintAtexit();
        std::lock_guard<std::mutex> lock(g_lprintMutex);
        for (char ch : text) {
            g_lprintBuffer.push_back(ch);
            if (ch == '\n' || ch == '\r' || ch == '\f') {
                g_lprintCol = 1;
            } else {
                ++g_lprintCol;
            }
        }
        if (newline) {
            g_lprintBuffer.push_back('\n');
            g_lprintCol = 1;
        }
    }

    void Console::LprintTab(int64_t column) {
        constexpr int64_t ColumnWidth = 14;
        constexpr int64_t PageWidth = 80;
        EnsureLprintAtexit();
        std::lock_guard<std::mutex> lock(g_lprintMutex);
        int64_t currentCol = g_lprintCol - 1;
        int64_t targetCol = 0;
        if (column < 0) {
            targetCol = ((currentCol / ColumnWidth) + 1) * ColumnWidth;
        } else {
            targetCol = column - 1;
            if (targetCol < 0) {
                targetCol = 0;
            }
            targetCol %= PageWidth;
            if (targetCol < currentCol) {
                g_lprintBuffer.push_back('\n');
                g_lprintCol = 1;
                currentCol = 0;
            }
        }
        if (targetCol > currentCol) {
            const int64_t spaces = targetCol - currentCol;
            g_lprintBuffer.append(static_cast<std::size_t>(spaces), ' ');
            g_lprintCol += spaces;
        }
    }

    void Console::FlushLprint() {
        std::string payload;
        {
            std::lock_guard<std::mutex> lock(g_lprintMutex);
            if (g_lprintBuffer.empty()) {
                return;
            }
            payload.swap(g_lprintBuffer);
        }

        const char *outEnv = std::getenv("QBX64_PRINT_OUTPUT");
        if (outEnv != nullptr && outEnv[0] != '\0') {
            std::ofstream out(outEnv, std::ios::binary | std::ios::app);
            if (out) {
                out.write(payload.data(), static_cast<std::streamsize>(payload.size()));
            }
            return;
        }

#ifdef _WIN32
        typedef BOOL(WINAPI * GetDefaultPrinterWFn)(LPWSTR, LPDWORD);
        HMODULE hWinspool = ::LoadLibraryW(L"winspool.drv");
        if (!hWinspool) {
            return;
        }
        auto pGetDefaultPrinterW = reinterpret_cast<GetDefaultPrinterWFn>(::GetProcAddress(hWinspool, "GetDefaultPrinterW"));
        if (!pGetDefaultPrinterW) {
            ::FreeLibrary(hWinspool);
            return;
        }
        DWORD dwNameLen = 0;
        pGetDefaultPrinterW(nullptr, &dwNameLen);
        if (dwNameLen == 0) {
            ::FreeLibrary(hWinspool);
            return;
        }
        std::vector<wchar_t> printerName(static_cast<std::size_t>(dwNameLen), L'\0');
        if (!pGetDefaultPrinterW(printerName.data(), &dwNameLen) || printerName[0] == L'\0') {
            ::FreeLibrary(hWinspool);
            return;
        }
        ::FreeLibrary(hWinspool);

        HDC dc = ::CreateDCW(L"WINSPOOL", printerName.data(), nullptr, nullptr);
        if (!dc) {
            return;
        }

        DOCINFOW di{};
        di.cbSize = sizeof(di);
        di.lpszDocName = L"QBX64 LPRINT";
        di.lpszOutput = nullptr;
        if (::StartDocW(dc, &di) <= 0) {
            ::DeleteDC(dc);
            return;
        }

        const int dpiY = ::GetDeviceCaps(dc, LOGPIXELSY);
        const int dpiX = ::GetDeviceCaps(dc, LOGPIXELSX);
        const int pageW = ::GetDeviceCaps(dc, HORZRES);
        const int pageH = ::GetDeviceCaps(dc, VERTRES);
        const int marginX = dpiX > 0 ? dpiX / 2 : 50;
        const int marginY = dpiY > 0 ? dpiY / 2 : 50;
        const int fontHeight = dpiY > 0 ? -::MulDiv(10, dpiY, 72) : -16;

        HFONT hFont = ::CreateFontW(fontHeight, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                    DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN, L"Courier New");
        HGDIOBJ oldFont = hFont ? ::SelectObject(dc, hFont) : nullptr;
        TEXTMETRICW tm{};
        ::GetTextMetricsW(dc, &tm);
        const int lineH = (tm.tmHeight + tm.tmExternalLeading > 0) ? (tm.tmHeight + tm.tmExternalLeading) : 20;

        bool pageOpen = (::StartPage(dc) > 0);
        int curY = marginY;
        auto flushLine = [&](const std::string &line, bool formFeedAfter) {
            if (!pageOpen) {
                return;
            }
            if (curY + lineH > pageH - marginY && curY > marginY) {
                ::EndPage(dc);
                pageOpen = (::StartPage(dc) > 0);
                curY = marginY;
            }
            if (!line.empty() && pageOpen) {
                int wideLen = ::MultiByteToWideChar(CP_UTF8, 0, line.data(), static_cast<int>(line.size()), nullptr, 0);
                if (wideLen > 0) {
                    std::wstring wide(static_cast<std::size_t>(wideLen), L'\0');
                    ::MultiByteToWideChar(CP_UTF8, 0, line.data(), static_cast<int>(line.size()), wide.data(), wideLen);
                    const int maxW = (pageW > 2 * marginX) ? (pageW - 2 * marginX) : pageW;
                    RECT rc{marginX, curY, marginX + maxW, curY + lineH};
                    ::ExtTextOutW(dc, marginX, curY, ETO_CLIPPED, &rc, wide.c_str(), static_cast<UINT>(wide.size()), nullptr);
                }
            }
            curY += lineH;
            if (formFeedAfter && pageOpen) {
                ::EndPage(dc);
                pageOpen = (::StartPage(dc) > 0);
                curY = marginY;
            }
        };

        std::string currentLine;
        for (char ch : payload) {
            if (ch == '\r') {
                continue;
            }
            if (ch == '\n') {
                flushLine(currentLine, false);
                currentLine.clear();
            } else if (ch == '\f') {
                flushLine(currentLine, true);
                currentLine.clear();
            } else {
                currentLine.push_back(ch);
            }
        }
        if (!currentLine.empty()) {
            flushLine(currentLine, false);
        }

        if (pageOpen) {
            ::EndPage(dc);
        }
        ::EndDoc(dc);
        if (oldFont) {
            ::SelectObject(dc, oldFont);
        }
        if (hFont) {
            ::DeleteObject(hFont);
        }
        ::DeleteDC(dc);
#else
        std::error_code ec;
        std::filesystem::path tmpDir = std::filesystem::temp_directory_path(ec);
        if (ec || tmpDir.empty()) {
            return;
        }
        std::filesystem::path tmpFile = tmpDir / ("qbx_lprint_" + std::to_string(static_cast<long>(::getpid())) + ".txt");
        {
            std::ofstream out(tmpFile, std::ios::binary | std::ios::trunc);
            if (!out) {
                return;
            }
            out.write(payload.data(), static_cast<std::streamsize>(payload.size()));
        }
        int32_t rc = QBX::Process::Run({"lp", tmpFile.string()}, nullptr, true, true);
        if (rc != 0) {
            (void)QBX::Process::Run({"lpr", tmpFile.string()}, nullptr, true, true);
        }
        std::filesystem::remove(tmpFile, ec);
#endif
    }

    bool Console::ShouldUseTerminal() {
        if (IsConsoleOnly() && !Graphics::IsTextMode(Graphics::GetDest())) {
            return true;
        }
        if (!IsTerminal()) {
            return false;
        }
        return Graphics::IsConsoleImage(Graphics::GetDest());
    }

    int32_t Console::ConsoleInput() {
        std::lock_guard<std::mutex> lock(s_inputMutex);
        return s_consoleKeyQueue.empty() ? 0 : 1;
    }

    int32_t Console::Cinp() {
        std::lock_guard<std::mutex> lock(s_inputMutex);
        if (s_consoleKeyQueue.empty()) {
            return 0;
        }
        const int32_t code = s_consoleKeyQueue.front();
        s_consoleKeyQueue.pop_front();
        return code;
    }

} // namespace QBX
