#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"
#include "qbx_console.hpp"
#include "qbx_mainloop.hpp"

#include "fonts/vga8x16.hh"

#include <string>

namespace QBX {

    void Graphics::PrintText(const char *text, int64_t x, int64_t y, uint32_t color) {
        if (!Graphics::IsActive() || !text)
            return;

        if (!MainLoop::IsMainThread()) {
            std::string textCopy(text);
            MainLoop::RunOnMainThread([textCopy, x, y, color]() { Graphics::PrintText(textCopy.c_str(), x, y, color); });
            return;
        }

        Image &img = GraphicsInternal::GetImage(GetDest());
        if (img.data == nullptr || img.width <= 0 || img.height <= 0)
            return;

        constexpr int32_t charWidth = 8;
        constexpr int32_t charHeight = 16;
        const Color col = GetQbcColor(color);

        int32_t cursorX = static_cast<int32_t>(x);
        int32_t cursorY = static_cast<int32_t>(y);
        const bool controlChrOff = Console::ControlChrOff();
        for (const char *p = text; *p != '\0'; ++p) {
            if (!controlChrOff && *p == '\n') {
                cursorX = static_cast<int32_t>(x);
                cursorY += charHeight;
                continue;
            }
            if (!controlChrOff && *p == '\r')
                continue;

            const auto ch = static_cast<uint8_t>(*p);
            const uint8_t *charData = &vga8x16[static_cast<std::size_t>(ch) * charHeight];
            for (int32_t row = 0; row < charHeight; ++row) {
                const uint8_t bits = charData[row];
                const int32_t py = cursorY + row;
                for (int32_t bit = 0; bit < charWidth; ++bit) {
                    if ((bits & (0x80 >> bit)) != 0) {
                        const int32_t px = cursorX + bit;
                        DrawPixel(img, px, py, col, true);
                    }
                }
            }
            cursorX += charWidth;
        }
    }

} // namespace QBX
