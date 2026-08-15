#include "qbx_console.hpp"
#include "qbx_error.hpp"
#include "qbx_gl.hpp"
#include "qbx_graphics.hpp"
#include "qbx_mainloop.hpp"
#include "qbx_system.hpp"


#include <cstdlib>

namespace QBX {
    namespace System {

        void End() {
            if (Gl::InSubGl()) {
                QBX::Error::Raise(QBX::Error::Code::EndSystemCalledWithinSubGLsScope);
                return;
            }
            // Unwind the program thread; the main loop will perform cleanup and
            // return from main() so atexit/global destructors run single-threaded.
            throw EndException();
        }

    } // namespace System
} // namespace QBX
