// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "console/qbx_console.hpp"
#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"
#include "system/qbx_mainloop.hpp"

#include <string>

namespace QBX {

    void Graphics::PrintText(const char *text, int64_t x, int64_t y, uint32_t color) {
        (void)color;

        if (!Graphics::IsActive() || !text) {
            return;
        }

        if (!MainLoop::IsMainThread()) {
            std::string textCopy(text);
            MainLoop::RunOnMainThread([textCopy, x, y]() { Graphics::PrintText(textCopy.c_str(), x, y); });
            return;
        }

        GraphicsContext &gc = GraphicsContext::Instance();
        const int64_t dest = gc.GetDest();
        gc.PrintStringAt(x, y, text, dest);
    }

} // namespace QBX
