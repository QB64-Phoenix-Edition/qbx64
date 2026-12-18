// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "console/qbx_console.hpp"
#include "diagnostics/qbx_error.hpp"
#include "qbx_graphics_context.hpp"

namespace QBX {

    void Console::Cls() {
        Cls({});
    }

    void Console::Cls(const ClearOptions &options) {
        if (Error::IsPending()) {
            return;
        }

        using ClearMethod = GraphicsContext::ClearMethod;
        if (options.method &&
            (*options.method < static_cast<int32_t>(ClearMethod::EntirePage) || *options.method > static_cast<int32_t>(ClearMethod::TextViewport))) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }
        const auto method = options.method ? static_cast<ClearMethod>(*options.method) : ClearMethod::ActiveViewport;
        auto &context = GraphicsContext::Instance();
        const int64_t target = context.ResolveHandle(options.image.value_or(context.GetDest()));
        if (Error::IsPending()) {
            return;
        }

        const auto graphicsCursorRow = context.Cls(target, method, options.backgroundColor);
        if (Error::IsPending()) {
            return;
        }
        if (method != ClearMethod::GraphicsViewport && context.IsConsoleImage(target) && IsTerminal()) {
            TerminalClear(std::optional<uint8_t>(options.backgroundColor));
            textCursorCol = 0;
            textCursorRow = 0;
            TerminalFlush();
        } else if (graphicsCursorRow && target == context.GetDest()) {
            textCursorX = 0;
            textCursorY = (*graphicsCursorRow - 1) * CellHeight;
        }
    }

} // namespace QBX
