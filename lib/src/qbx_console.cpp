#include "qbx_console.hpp"
#include "qbx_graphics.hpp"
#include "qbx_legacy.hpp"
#include <cstdio>
#include <iomanip>

namespace QBC {

    namespace {
        constexpr int32_t ConsoleCellWidth = 8;
        constexpr int32_t ConsoleCellHeight = 16;

        std::string FormatPrintInt(int64_t i) {
            std::string out;
            if (i >= 0) {
                out.push_back(' ');
            }
            out += std::to_string(i);
            out.push_back(' ');
            return out;
        }

        std::string FormatPrintUInt(uint64_t i) {
            return " " + std::to_string(i) + " ";
        }

        std::string FormatPrintFloat(long double f) {
            std::string out = String::Str(static_cast<double>(f)).Data();
            for (char &ch : out) {
                if (ch == 'E' || ch == 'e') {
                    ch = 'D';
                }
            }
            out.push_back(' ');
            return out;
        }

        std::string FormatPrintBool(bool b) {
            return b ? "-1 " : " 0 ";
        }
    } // namespace

    // --- Console ---

    int32_t Console::inputVariableTypes[256];
    void *Console::inputVariableOffsets[256];
    int32_t Console::textCursorX = 0;
    int32_t Console::textCursorY = 0;
    int32_t Console::textCursorCol = 0;

    static void AdvanceTextCursor(const std::string &text, int32_t &cursorCol) {
        for (char ch : text) {
            if (ch == '\n') {
                cursorCol = 0;
            } else if (ch != '\r') {
                ++cursorCol;
            }
        }
    }

    void Console::Print(const String &s, bool newline) {
        const std::string text = s.Data();
        if (Graphics::IsActive()) {
            Graphics::PrintText(text.c_str(), textCursorX, textCursorY);
            textCursorX += static_cast<int32_t>(text.size()) * ConsoleCellWidth;
            if (newline) {
                textCursorX = 0;
                textCursorY += ConsoleCellHeight;
                Graphics::Present();
            }
        } else {
            std::cout << text;
            AdvanceTextCursor(text, textCursorCol);
            if (newline) {
                std::cout << std::endl;
                textCursorCol = 0;
            }
        }
        if (newline) {
            if (Graphics::IsActive()) {
                return;
            }
        }
    }

    void Console::Print(int64_t i, bool newline) {
        Print(String(FormatPrintInt(i)), newline);
    }

    void Console::Print(uint64_t i, bool newline) {
        Print(String(FormatPrintUInt(i)), newline);
    }

    void Console::Print(long double f, bool newline) {
        Print(String(FormatPrintFloat(f)), newline);
    }

    void Console::Print(bool b, bool newline) {
        Print(String(FormatPrintBool(b)), newline);
    }

    void Console::Echo(const String &s, bool newline) {
        std::fputs(s.Data(), stderr);
        if (newline) {
            std::fputc('\n', stderr);
        }
        if (Graphics::IsActive()) {
            Console::Print(s, newline);
        }
    }

    void Console::Echo(int64_t i, bool newline) {
        Echo(String(FormatPrintInt(i)), newline);
    }

    void Console::Echo(uint64_t i, bool newline) {
        Echo(String(FormatPrintUInt(i)), newline);
    }

    void Console::Echo(long double f, bool newline) {
        Echo(String(FormatPrintFloat(f)), newline);
    }

    void Console::Echo(bool b, bool newline) {
        Echo(String(FormatPrintBool(b)), newline);
    }

    void Console::PrintNewline() {
        if (Graphics::IsActive()) {
            textCursorX = 0;
            textCursorY += ConsoleCellHeight;
            Graphics::Present();
            return;
        }
        std::cout << std::endl;
        textCursorCol = 0;
    }

    void Console::PrintTab(int32_t column) {
        constexpr int32_t ColumnWidth = 14;
        if (Graphics::IsActive()) {
            int32_t currentCol = textCursorX / ConsoleCellWidth;
            int32_t xsize = Width();
            int32_t targetCol = 0;
            if (column < 0) {
                targetCol = ((currentCol / ColumnWidth) + 1) * ColumnWidth;
            } else {
                targetCol = column - 1;
                if (targetCol < 0) {
                    targetCol = 0;
                }
                if (xsize > 0) {
                    targetCol %= xsize;
                }
                if (targetCol < currentCol) {
                    textCursorX = 0;
                    textCursorY += ConsoleCellHeight;
                    targetCol = 0;
                }
            }
            textCursorX = targetCol * ConsoleCellWidth;
            return;
        }

        int32_t currentCol = textCursorCol;
        int32_t xsize = Width();
        int32_t targetCol = 0;
        if (column < 0) {
            targetCol = ((currentCol / ColumnWidth) + 1) * ColumnWidth;
        } else {
            targetCol = column - 1;
            if (targetCol < 0) {
                targetCol = 0;
            }
            if (xsize > 0) {
                targetCol %= xsize;
            }
            if (targetCol < currentCol) {
                std::cout << std::endl;
                textCursorCol = 0;
                currentCol = 0;
                targetCol = 0;
            }
        }

        if (targetCol > currentCol) {
            const int32_t spaces = targetCol - currentCol;
            std::string pad(static_cast<size_t>(spaces), ' ');
            std::cout << pad;
            textCursorCol += spaces;
        }
    }

    void Console::PrintSpc(int32_t count) {
        if (count < 0) {
            count = 0;
        }
        const int32_t xsize = Width();
        if (xsize > 0) {
            count %= xsize;
        }
        if (count > 0) {
            std::string pad(static_cast<size_t>(count), ' ');
            Print(String(pad), false);
        }
    }

    void Console::Locate(int32_t row, int32_t col, bool visible) {
        (void)row;
        (void)col;
        (void)visible;
    }

    void Console::Cls() {
        if (Graphics::IsActive()) {
            Graphics::Cls();
            textCursorX = 0;
            textCursorY = 0;
        }
    }

    int32_t Console::Width() {
        return Graphics::IsActive() ? Graphics::GetWidth() / ConsoleCellWidth : 80;
    }

    int32_t Console::Height() {
        return Graphics::IsActive() ? Graphics::GetHeight() / ConsoleCellHeight : 25;
    }

    void Console::Input(int32_t count, int32_t newline) {
        (void)count;
        (void)newline;
    }

    // --- PRINT USING Helpers ---

    // Helper to format a value into a PRINT USING formatted string
    static String FormatPrintUsing(const String &format, int32_t &pos, const String &valueStr) {
        String result;
        const char *fmt = format.Data();
        const char *val = valueStr.Data();
        size_t valIdx = 0;
        size_t valLen = valueStr.Length();

        while (fmt[pos] != '\0') {
            if (fmt[pos] == '#') {
                // Numeric field: consume a full run of # and right-align the numeric text.
                int32_t width = 0;
                while (fmt[pos + width] == '#') {
                    width++;
                }

                std::string numeric(val, valLen);
                size_t first = numeric.find_first_not_of(' ');
                size_t last = numeric.find_last_not_of(' ');
                if (first == std::string::npos) {
                    numeric.clear();
                } else {
                    numeric = numeric.substr(first, last - first + 1);
                }

                if ((int32_t)numeric.size() > width) {
                    numeric = numeric.substr(numeric.size() - (size_t)width);
                }

                int32_t pad = width - (int32_t)numeric.size();
                for (int32_t i = 0; i < pad; ++i) {
                    result = result + String(" ", 1);
                }
                if (!numeric.empty()) {
                    result = result + String(numeric);
                }
                pos += width;
            } else if (fmt[pos] == '&') {
                // String field - insert entire string
                result = result + String(val + valIdx, valLen - valIdx);
                valIdx = valLen;
                pos++;
            } else if (fmt[pos] == '!') {
                // Single character field
                if (valIdx < valLen) {
                    result = result + String(&val[valIdx], 1);
                    valIdx++;
                } else {
                    result = result + String(" ", 1);
                }
                pos++;
            } else if (fmt[pos] == ',') {
                // Field separator - return for next field
                pos++;
                break;
            } else if (fmt[pos] == ';') {
                // Suppress newline - skip
                pos++;
            } else if (fmt[pos] == '_') {
                // Escape sequence - next character is literal
                pos++;
                if (fmt[pos] != '\0') {
                    result = result + String(&fmt[pos], 1);
                    pos++;
                }
            } else if (fmt[pos] == '\n' || fmt[pos] == '\r') {
                // Newline in format
                result = result + String(&fmt[pos], 1);
                pos++;
                break;
            } else {
                // Literal character
                result = result + String(&fmt[pos], 1);
                pos++;
            }
        }

        return result;
    }

    int32_t print_using(const String &format, int32_t pos, String &text, const String &value) {
        String formatted = FormatPrintUsing(format, pos, value);
        text = text + formatted;
        return pos;
    }

    int32_t print_using_single(const String &format, float value, int32_t pos, String &text) {
        String valueStr = String::Str(static_cast<double>(value));
        return print_using(format, pos, text, valueStr);
    }

    int32_t print_using_double(const String &format, double value, int32_t pos, String &text) {
        String valueStr = String::Str(value);
        return print_using(format, pos, text, valueStr);
    }

    int32_t print_using_float(const String &format, long double value, int32_t pos, String &text) {
        String valueStr = String::Str(static_cast<double>(value));
        return print_using(format, pos, text, valueStr);
    }

    int32_t print_using_integer64(const String &format, int64_t value, int32_t pos, String &text) {
        String valueStr = String::Str(static_cast<double>(value));
        return print_using(format, pos, text, valueStr);
    }

    int32_t print_using_uinteger64(const String &format, uint64_t value, int32_t pos, String &text) {
        String valueStr = String::Str(static_cast<double>(value));
        return print_using(format, pos, text, valueStr);
    }

    // SPC function wrapper - returns a string of spaces
    String func_spc(int32_t count) {
        if (count <= 0)
            return String();
        return String(std::string((size_t)count, ' '));
    }

    // --- Graphics ---

    bool Graphics::m_active = false;
    int32_t Graphics::m_destHandle = 0;
    int32_t Graphics::m_sourceHandle = 0;
    std::vector<Image> Graphics::m_images;
    std::vector<Texture2D> Graphics::m_textures;
    RenderTexture2D Graphics::m_screenTarget;

    void Graphics::Init() {
        if (m_active)
            return;
        SetConfigFlags(FLAG_WINDOW_RESIZABLE);
        InitWindow(640, 480, "QBX64");
        SetTargetFPS(60);
        m_screenTarget = LoadRenderTexture(640, 480);

        // Clear the screen target initially
        BeginTextureMode(m_screenTarget);
        ClearBackground(BLACK);
        EndTextureMode();

        m_active = true;
        m_destHandle = 0;
        m_sourceHandle = 0;
    }

    void Graphics::Cleanup() {
        if (!m_active)
            return;
        UnloadRenderTexture(m_screenTarget);
        CloseWindow();
        m_active = false;
    }

    bool Graphics::IsActive() {
        return m_active;
    }

    void Graphics::Screen(int32_t mode) {
        if (mode == 0) {
            Cleanup();
            return;
        }
        if (!m_active) {
            Init();
        }
    }

    int32_t Graphics::NewImage(int32_t w, int32_t h, int32_t bpp) {
        (void)w;
        (void)h;
        (void)bpp;
        TraceLog(LOG_INFO, "Runtime: func__newimage(%d, %d, %d)", w, h, bpp);
        return 1;
    }

    void Graphics::FreeImage(int32_t handle) {
        (void)handle;
    }

    void Graphics::Dest(int32_t handle) {
        m_destHandle = handle;
    }

    void Graphics::Source(int32_t handle) {
        m_sourceHandle = handle;
    }

    int32_t Graphics::GetDest() {
        return m_destHandle;
    }

    int32_t Graphics::GetSource() {
        return m_sourceHandle;
    }

    void Graphics::Cls(uint32_t color, int32_t method) {
        (void)method;
        if (!m_active)
            return;
        BeginTextureMode(m_screenTarget);
        ClearBackground(GetColor(color));
        EndTextureMode();
    }

    void Graphics::PSet(float x, float y, uint32_t color, int32_t flags) {
        (void)flags;
        if (!m_active)
            return;
        BeginTextureMode(m_screenTarget);
        DrawPixel((int)x, (int)y, GetColor(color));
        EndTextureMode();
    }

    void Graphics::Line(float x1, float y1, float x2, float y2, uint32_t color, int32_t style, uint32_t pattern, int32_t flags) {
        (void)style;
        (void)pattern;
        if (!m_active)
            return;
        BeginTextureMode(m_screenTarget);
        if (flags & 1) {     // B
            if (flags & 2) { // BF
                DrawRectangle((int)x1, (int)y1, (int)(x2 - x1), (int)(y2 - y1), GetColor(color));
            } else {
                DrawRectangleLines((int)x1, (int)y1, (int)(x2 - x1), (int)(y2 - y1), GetColor(color));
            }
        } else {
            DrawLine((int)x1, (int)y1, (int)x2, (int)y2, GetColor(color));
        }
        EndTextureMode();
    }

    void Graphics::Circle(double x, double y, double r, uint32_t color, double start, double end, double aspect, int32_t flags) {
        (void)start;
        (void)end;
        (void)aspect;
        if (!m_active)
            return;
        BeginTextureMode(m_screenTarget);
        if (flags & 4) {
            DrawCircle((int)x, (int)y, (float)r, GetColor(color));
        } else {
            DrawCircleLines((int)x, (int)y, (float)r, GetColor(color));
        }
        EndTextureMode();
    }

    void Graphics::PrintText(const char *text, int32_t x, int32_t y, uint32_t color) {
        if (!m_active || !text) {
            return;
        }
        BeginTextureMode(m_screenTarget);
        DrawText(text, x, y, 16, GetColor(color));
        EndTextureMode();
    }

    void Graphics::Present() {
        if (!m_active)
            return;

        BeginDrawing();
        ClearBackground(BLACK);

        // Draw the target texture to the screen
        // Note: Raylib texture coordinates are flipped
        DrawTextureRec(m_screenTarget.texture, {0, 0, (float)m_screenTarget.texture.width, (float)-m_screenTarget.texture.height}, {0, 0}, WHITE);

        EndDrawing();
    }

    uint32_t Graphics::RGB32(int32_t r, int32_t g, int32_t b, int32_t a) {
        Color c = {(unsigned char)r, (unsigned char)g, (unsigned char)b, (unsigned char)a};
        return (uint32_t)ColorToInt(c);
    }

    int32_t Graphics::GetWidth(int32_t handle) {
        (void)handle;
        return 640;
    }

    int32_t Graphics::GetHeight(int32_t handle) {
        (void)handle;
        return 480;
    }

    int32_t Graphics::GetPixelSize(int32_t handle) {
        (void)handle;
        return 4;
    }

} // namespace QBC
