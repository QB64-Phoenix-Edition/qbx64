// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_console.hpp"
#include "diagnostics/qbx_error.hpp"
#include "graphics/qbx_graphics.hpp"
#include "input/qbx_input_state.hpp"
#include "filesystem/qbx_io.hpp"

#include <chrono>
#include <iostream>
#include <string>
#include <thread>

namespace QBX {

    void Console::Input(int64_t count, int64_t newline) {
        if (count > 0) {
            (void)InputString(count, 0);
        } else {
            (void)InputLine();
        }
        if (newline != 0 && IsActive()) {
            Print(DString(""), true);
        }
    }

    DString Console::InputLine() {
        if (IsTerminalInput()) {
            DString line = ReadLine();
            textCursorCol = 0;
            return line;
        }
        std::string line;
        std::getline(std::cin, line);
        return DString(line);
    }

    DString Console::InputString(int64_t count, int64_t fileNum) {
        if (fileNum != 0) {
            return IO::InputString(count, fileNum);
        }
        if (count <= 0) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return DString("");
        }

        std::string result;
        result.reserve(static_cast<std::size_t>(count));
        while (static_cast<int64_t>(result.size()) < count) {
            int32_t ch = ReadChar();
            if (ch > 0 && ch <= 255) {
                result.push_back(static_cast<char>(ch));
                continue;
            }
            ch = InputState::CharPressed();
            if (ch > 0 && ch <= 255) {
                result.push_back(static_cast<char>(ch));
                continue;
            }
            if (!IsActive() && !Graphics::IsActive()) {
                int c = std::cin.get();
                if (c == EOF) {
                    break;
                }
                result.push_back(static_cast<char>(c));
                continue;
            }
            Poll();
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        return DString(result.data(), static_cast<int64_t>(result.size()));
    }

} // namespace QBX
