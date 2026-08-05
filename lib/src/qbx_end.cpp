#include "qbx_graphics.hpp"
#include "qbx_system.hpp"

#include "../raylib/include/raylib.h"

#include <cstdlib>

namespace QBC {

    void sub_end() {
        if (Graphics::IsActive()) {
            Graphics::Present();
            TraceLog(LOG_INFO, "Runtime: sub_end waiting for window close...");
            while (!WindowShouldClose()) {
                Graphics::Present();
            }
            Graphics::Cleanup();
        }
        std::exit(0);
    }

} // namespace QBC
