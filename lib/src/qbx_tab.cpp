#include "qbx_console.hpp"
#include "qbx_graphics.hpp"

#include <iostream>
#include <string>

namespace QBC {

    void Console::PrintTab(int32_t column) {
        constexpr int32_t ColumnWidth = 14;
        if (Graphics::IsActive()) {
            int32_t currentCol = textCursorX / CellWidth;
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
                    textCursorY += CellHeight;
                    targetCol = 0;
                }
            }
            textCursorX = targetCol * CellWidth;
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
            std::string pad(static_cast<std::size_t>(spaces), ' ');
            std::cout << pad;
            textCursorCol += spaces;
        }
    }

} // namespace QBC
