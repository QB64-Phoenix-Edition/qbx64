#include "qbx_console.hpp"
#include "qbx_graphics.hpp"
#include "qbx_mainloop.hpp"
#include "qbx_system.hpp"

#include "../raylib/include/raylib.h"

#include <cstdlib>

namespace QBC {
    namespace System {

        void End() {
            Console::Shutdown();
            if (Graphics::IsActive()) {
                MainLoop::RunOnMainThread([]() { Graphics::Cleanup(); });
            }
            std::exit(0);
        }

    } // namespace System
} // namespace QBC
