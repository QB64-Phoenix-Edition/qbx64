// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "diagnostics/qbx_error.hpp"
#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"
#include "memory/qbx_memory.hpp"
#include "string/qbx_string.hpp"

#include <cctype>
#include <cmath>
#include <string>

namespace QBX {

    static void ExecuteDrawCommand(std::string_view cmdView) {
        std::string cmd(cmdView);
        auto &ctx = GraphicsContext::Instance();

        float scale = 1.0f;
        float angle = 0.0f; // degrees
        uint32_t color = Graphics::DefaultColor();

        bool isB = false;
        bool isN = false;

        size_t i = 0;

        auto skipSpaces = [&]() {
            while (i < cmd.length() && (cmd[i] == ' ' || cmd[i] == '\t' || cmd[i] == '\n' || cmd[i] == '\r')) {
                i++;
            }
        };

        auto readNumber = [&]() -> int32_t {
            skipSpaces();
            int32_t val = 0;
            bool negative = false;
            if (i < cmd.length() && cmd[i] == '+') {
                i++;
            } else if (i < cmd.length() && cmd[i] == '-') {
                negative = true;
                i++;
            }
            bool hasDigit = false;
            while (i < cmd.length() && std::isdigit(cmd[i])) {
                val = val * 10 + (cmd[i] - '0');
                i++;
                hasDigit = true;
            }
            if (!hasDigit)
                return 1; // default is 1 if no number provided
            return negative ? -val : val;
        };

        static thread_local int32_t s_drawDepth = 0;

        auto readNumberOrVar = [&]() -> int32_t {
            skipSpaces();
            if (i < cmd.length() && (cmd[i] == '+' || cmd[i] == '-')) {
                if (i + 1 < cmd.length() && cmd[i + 1] == '=') {
                    bool negative = (cmd[i] == '-');
                    i += 2; // skip '+' or '-' and '='
                    skipSpaces();
                    double num = 0.0;
                    const DString *str = nullptr;
                    if (Memory::TryUnpackVarPtr(cmd, i, num, str)) {
                        if (i < cmd.length() && cmd[i] == ';') {
                            i++;
                        }
                        int32_t val = static_cast<int32_t>(std::round(num));
                        return negative ? -val : val;
                    }
                }
            }
            if (i < cmd.length() && cmd[i] == '=') {
                i++; // skip '='
                skipSpaces();
                double num = 0.0;
                const DString *str = nullptr;
                if (Memory::TryUnpackVarPtr(cmd, i, num, str)) {
                    if (i < cmd.length() && cmd[i] == ';') {
                        i++;
                    }
                    return static_cast<int32_t>(std::round(num));
                }
                // unsupported '=' variable assignment in DRAW
                while (i < cmd.length() && cmd[i] != ';')
                    i++;
                if (i < cmd.length() && cmd[i] == ';')
                    i++;
                return 1;
            }
            return readNumber();
        };

        auto moveAndDraw = [&](float dx, float dy) {
            // Apply rotation
            float rad = angle * (3.14159265358979323846f / 180.0f);
            float rx = dx * std::cos(rad) - dy * std::sin(rad);
            float ry = dx * std::sin(rad) + dy * std::cos(rad);

            // Apply scale
            rx *= scale;
            ry *= scale;

            float startX = ctx.GetDrawCursorX();
            float startY = ctx.GetDrawCursorY();
            float endX = startX + rx;
            float endY = startY + ry;

            if (!isB) {
                Graphics::Line(startX, startY, endX, endY, color);
            }

            if (!isN) {
                ctx.SetDrawCursor(endX, endY);
            }

            isB = false;
            isN = false;
        };

        while (i < cmd.length()) {
            skipSpaces();
            if (i >= cmd.length())
                break;

            char c = std::toupper(cmd[i++]);

            switch (c) {
            case 'B':
                isB = true;
                break;
            case 'N':
                isN = true;
                break;
            case 'U':
                moveAndDraw(0, -readNumberOrVar());
                break;
            case 'D':
                moveAndDraw(0, readNumberOrVar());
                break;
            case 'L':
                moveAndDraw(-readNumberOrVar(), 0);
                break;
            case 'R':
                moveAndDraw(readNumberOrVar(), 0);
                break;
            case 'E': {
                float n = readNumberOrVar();
                moveAndDraw(n, -n);
                break;
            }
            case 'F': {
                float n = readNumberOrVar();
                moveAndDraw(n, n);
                break;
            }
            case 'G': {
                float n = readNumberOrVar();
                moveAndDraw(-n, n);
                break;
            }
            case 'H': {
                float n = readNumberOrVar();
                moveAndDraw(-n, -n);
                break;
            }
            case 'M': {
                skipSpaces();
                bool relX = false, relY = false;
                if (i < cmd.length() && (cmd[i] == '+' || cmd[i] == '-'))
                    relX = true;
                int32_t x = readNumberOrVar();

                skipSpaces();
                if (i < cmd.length() && cmd[i] == ',')
                    i++;

                skipSpaces();
                if (i < cmd.length() && (cmd[i] == '+' || cmd[i] == '-'))
                    relY = true;
                int32_t y = readNumberOrVar();

                float startX = ctx.GetDrawCursorX();
                float startY = ctx.GetDrawCursorY();
                float endX = relX ? startX + x : x;
                float endY = relY ? startY + y : y;

                if (!isB) {
                    Graphics::Line(startX, startY, endX, endY, color);
                }
                if (!isN) {
                    ctx.SetDrawCursor(endX, endY);
                }
                isB = false;
                isN = false;
                break;
            }
            case 'A': {
                int32_t a = readNumberOrVar();
                angle = (a % 4) * 90.0f;
                break;
            }
            case 'T': {
                if (i < cmd.length() && std::toupper(cmd[i]) == 'A') {
                    i++;
                    angle = readNumberOrVar();
                }
                break;
            }
            case 'C': {
                color = readNumberOrVar(); // Note: Palette mapping should happen here, but we pass raw value to Line for now
                break;
            }
            case 'S': {
                scale = readNumberOrVar() / 4.0f;
                break;
            }
            case 'P': {
                int32_t p = readNumberOrVar();
                skipSpaces();
                if (i < cmd.length() && cmd[i] == ',')
                    i++;
                int32_t b = readNumberOrVar();
                Graphics::Paint(ctx.GetDrawCursorX(), ctx.GetDrawCursorY(), p, b);
                break;
            }
            case 'X': {
                skipSpaces();
                double num = 0.0;
                const DString *str = nullptr;
                if (Memory::TryUnpackVarPtr(cmd, i, num, str) && str != nullptr) {
                    if (i < cmd.length() && cmd[i] == ';') {
                        i++;
                    }
                    if (s_drawDepth < 16) {
                        s_drawDepth++;
                        ExecuteDrawCommand(std::string_view(*str));
                        s_drawDepth--;
                    }
                    break;
                }
                while (i < cmd.length() && cmd[i] != ';')
                    i++;
                if (i < cmd.length() && cmd[i] == ';')
                    i++;
                break;
            }
            default:
                // Ignore unknown characters
                break;
            }
        }
    }

    void Graphics::Draw(const DString &command) {
        ExecuteDrawCommand(std::string_view(command));
    }

} // namespace QBX
