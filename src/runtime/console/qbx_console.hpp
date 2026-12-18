#pragma once

#include "string/qbx_string.hpp"
#include <condition_variable>
#include <deque>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>

namespace QBX {

    // Platform-specific terminal state, kept opaque in the header.
    struct ConsoleTerminalData;

    class Console {
      public:
        enum class Mode : int32_t { None = 0, Console = 1, ConsoleOnly = 2 };

        static void Initialize(int32_t mode);
        static void Shutdown();
        static Mode GetMode();
        static bool IsActive();
        static bool IsConsoleOnly();
        static bool IsTerminalActive();
        static void SetBlink(bool enabled);
        static bool GetBlink();

        static void SetLprintMode(bool enabled);
        static bool IsLprintMode();
        static int64_t Lpos(int32_t printer = 1);
        static void LprintAppend(std::string_view text, bool newline);
        static void LprintTab(int64_t column = -1);
        static void FlushLprint();
        static void SetVisible(bool visible);
        static bool IsVisible();
        static void ConsoleCursor(int32_t visible, int32_t size);
        static void ConsoleFont(const char *name, int32_t size);
        static void ConsoleTitle(const char *title);
        static void SetControlChr(bool off);
        static int32_t ControlChr();
        static bool ControlChrOff();

        static void Print(std::string_view s, bool newline = true);

        inline static void Print(const char *s, bool newline = true) {
            Print(std::string_view(s ? s : ""), newline);
        }

        static void Print(int64_t i, bool newline = true);
        static void Print(uint64_t i, bool newline = true);

        template <typename T>
        requires(std::is_same_v<T, intptr_t> && !std::is_same_v<intptr_t, int64_t> && !std::is_same_v<intptr_t, int32_t>)
        inline static void Print(T i, bool newline = true) {
            Print(static_cast<int64_t>(i), newline);
        }

        template <typename T>
        requires(std::is_same_v<T, uintptr_t> && !std::is_same_v<uintptr_t, uint64_t> && !std::is_same_v<uintptr_t, uint32_t>)
        inline static void Print(T i, bool newline = true) {
            Print(static_cast<uint64_t>(i), newline);
        }

        static void Print(long double f, bool newline = true);
        static void Print(bool b, bool newline = true);

        static void Echo(std::string_view s, bool newline = true);

        inline static void Echo(const char *s, bool newline = true) {
            Echo(std::string_view(s ? s : ""), newline);
        }

        static void Echo(int64_t i, bool newline = true);
        static void Echo(uint64_t i, bool newline = true);
        static void Echo(long double f, bool newline = true);
        static void Echo(bool b, bool newline = true);

        template <typename T>
        requires(std::is_same_v<T, intptr_t> && !std::is_same_v<intptr_t, int64_t> && !std::is_same_v<intptr_t, int32_t>)
        inline static void Echo(T i, bool newline = true) {
            Echo(static_cast<int64_t>(i), newline);
        }

        template <typename T>
        requires(std::is_same_v<T, uintptr_t> && !std::is_same_v<uintptr_t, uint64_t> && !std::is_same_v<uintptr_t, uint32_t>)
        inline static void Echo(T i, bool newline = true) {
            Echo(static_cast<uint64_t>(i), newline);
        }

        // Explicit overloads to avoid ambiguity for all numeric types the codegen emits.
        inline static void Print(int8_t v, bool newline = true) {
            Print(static_cast<int64_t>(v), newline);
        }

        inline static void Print(int16_t v, bool newline = true) {
            Print(static_cast<int64_t>(v), newline);
        }

        inline static void Print(int32_t v, bool newline = true) {
            Print(static_cast<int64_t>(v), newline);
        }

        inline static void Print(uint8_t v, bool newline = true) {
            Print(static_cast<uint64_t>(v), newline);
        }

        inline static void Print(uint16_t v, bool newline = true) {
            Print(static_cast<uint64_t>(v), newline);
        }

        inline static void Print(uint32_t v, bool newline = true) {
            Print(static_cast<uint64_t>(v), newline);
        }

        inline static void Print(float v, bool newline = true) {
            std::ostringstream ss;
            ss << std::uppercase << std::setprecision(7) << static_cast<double>(v);
            std::string text = ss.str();
            if (text.find('.') != std::string::npos && text.find('E') == std::string::npos) {
                while (!text.empty() && text.back() == '0') {
                    text.pop_back();
                }
                if (!text.empty() && text.back() == '.') {
                    text.pop_back();
                }
            }
            if (text.starts_with("0.")) {
                text.erase(0, 1);
            } else if (text.starts_with("-0.")) {
                text.erase(1, 1);
            }
            if (v >= 0.0f) {
                text.insert(text.begin(), ' ');
            }
            text.push_back(' ');
            Print(DString(text), newline);
        }

        inline static void Print(double v, bool newline = true) {
            Print(DString(String::FormatPrintFloat(v)), newline);
        }

        inline static void Echo(int8_t v, bool newline = true) {
            Echo(static_cast<int64_t>(v), newline);
        }

        inline static void Echo(int16_t v, bool newline = true) {
            Echo(static_cast<int64_t>(v), newline);
        }

        inline static void Echo(int32_t v, bool newline = true) {
            Echo(static_cast<int64_t>(v), newline);
        }

        inline static void Echo(uint8_t v, bool newline = true) {
            Echo(static_cast<uint64_t>(v), newline);
        }

        inline static void Echo(uint16_t v, bool newline = true) {
            Echo(static_cast<uint64_t>(v), newline);
        }

        inline static void Echo(uint32_t v, bool newline = true) {
            Echo(static_cast<uint64_t>(v), newline);
        }

        inline static void Echo(float v, bool newline = true) {
            std::ostringstream ss;
            ss << std::uppercase << std::setprecision(7) << static_cast<double>(v);
            std::string text = ss.str();
            if (text.find('.') != std::string::npos && text.find('E') == std::string::npos) {
                while (!text.empty() && text.back() == '0') {
                    text.pop_back();
                }
                if (!text.empty() && text.back() == '.') {
                    text.pop_back();
                }
            }
            if (text.starts_with("0.")) {
                text.erase(0, 1);
            } else if (text.starts_with("-0.")) {
                text.erase(1, 1);
            }
            if (v >= 0.0f) {
                text.insert(text.begin(), ' ');
            }
            text.push_back(' ');
            Echo(DString(text), newline);
        }

        inline static void Echo(double v, bool newline = true) {
            Echo(DString(String::FormatPrintFloat(v)), newline);
        }

        static void PrintNewline();
        static void PrintTab(int64_t column = -1);
        static void PrintSpc(int64_t count);
        static void EchoNewline();
        static void EchoTab(int64_t column = -1);
        static void EchoSpc(int64_t count);
        static void Locate(int64_t row, int64_t col, int32_t visible = -1);
        static int64_t CursorRow();
        static int64_t CursorCol();

        struct ClearOptions {
            std::optional<int32_t> method;
            std::optional<uint32_t> backgroundColor;
            std::optional<int64_t> image;
        };

        static void Cls();
        static void Cls(const ClearOptions &options);
        static void SetColor(int32_t fg, int32_t bg, int32_t border);
        static int64_t Width();
        static int64_t Height();
        static void Width(int64_t cols, int64_t rows);
        static int64_t ScreenWidth();
        static int64_t ScreenHeight();
        static void Input(int64_t count, int64_t newline);
        static DString InputLine();
        static DString InputString(int64_t count, int64_t fileNum);
        static int32_t inputVariableTypes[256];
        static void *inputVariableOffsets[256];

        // Console input functions used by generated code.
        static int32_t ConsoleInput();
        static int32_t Cinp();

        // Console input/output helpers used by the runtime and generated code.
        static void Poll();
        static int32_t ReadChar();
        static DString ReadLine();
        static bool InputWaiting();
        static void ClearInputBuffer();

      private:
        static constexpr int32_t CellWidth = 8;
        static constexpr int32_t CellHeight = 16;

        static int64_t textCursorX;
        static int64_t textCursorY;
        static int64_t textCursorCol;
        static int64_t textCursorRow;

        static Mode s_mode;
        static ConsoleTerminalData *s_terminal;

        static bool IsTerminal();
        static bool IsTerminalInput();
        static bool IsTerminalOutput();
        static void UpdateTerminalSize();
        static void TerminalResize(int64_t cols, int64_t rows);
        static void TerminalWrite(std::string_view s);
        static void TerminalWriteChar(char c);
        static void TerminalWriteLine(std::string_view s);
        static void TerminalSetCursor(int64_t col, int64_t row);
        static void TerminalSetCursorVisible(bool visible);
        static void TerminalClear(std::optional<uint8_t> backgroundColor);
        static void TerminalSetColor(uint8_t fg, uint8_t bg);
        static void TerminalFlush();

        static std::mutex s_inputMutex;
        static std::condition_variable s_inputCv;
        static std::string s_inputBuffer;
        static bool s_inputClosed;

        // Raw console key-event queue used by _CONSOLEINPUT / _CINP.
        // Positive values are make codes; negative values are break codes.
        static std::deque<int32_t> s_consoleKeyQueue;

        static bool ShouldUseTerminal();
        static int64_t TerminalWidth();
        static void AdvanceTextCursor(std::string_view text, int64_t &cursorCol);
        static void AdvanceTextCursor(std::string_view text, int64_t &cursorCol, int64_t &cursorRow);
        static std::string FilterControlCharacters(std::string_view text);

        static void FeedInput(char c);
    };

} // namespace QBX
