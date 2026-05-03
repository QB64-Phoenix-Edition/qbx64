#include "qbx_system.hpp"
#include "../raylib/include/raylib.h"
#include "qbx_graphics.hpp"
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

    void evnt(int32_t id, int32_t event, const char *file) {
        (void)id;
        (void)event;
        (void)file;
    }

    int32_t func__console() {
        return 0;
    }

} // namespace QBC
