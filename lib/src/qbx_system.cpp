#include "qbx_system.hpp"
#include "qbx_graphics.hpp"
#include <cstdlib>

namespace qbx64 {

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

    void error(int32_t code) {
        TraceLog(LOG_ERROR, "Runtime: error called with code %d", code);
        if (Graphics::IsActive()) {
            Graphics::Present();
            while (!WindowShouldClose()) {
                Graphics::Present();
            }
            Graphics::Cleanup();
        }
        std::exit(99);
    }

    bool is_error_pending() {
        return false;
    }

    void evnt(int32_t id, int32_t event, const char *file) {
        (void)id;
        (void)event;
        (void)file;
    }

    int32_t func__console() {
        return 0;
    }

} // namespace qbx64
