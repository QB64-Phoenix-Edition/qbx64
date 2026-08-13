#include "qbx_console.hpp"
#include "qbx_error.hpp"
#include "qbx_gl.hpp"
#include "qbx_graphics.hpp"
#include "qbx_mainloop.hpp"
#include "qbx_system.hpp"

#include "../external/raylib/include/raylib.h"

#include <cstdlib>

namespace QBX {
    namespace System {

        void End() {
            if (Gl::InSubGl()) {
                QBX::Error::Raise(QBX::Error::Code::EndSystemCalledWithinSubGLsScope);
                return;
            }
            Console::Shutdown();
            if (Graphics::IsActive()) {
                MainLoop::RunOnMainThread([]() { Graphics::Cleanup(); });
            }
            std::exit(0);
        }

    } // namespace System
} // namespace QBX
