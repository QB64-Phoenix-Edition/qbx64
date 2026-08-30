#include "qbx_system.hpp"
#include "qbx_error.hpp"

namespace QBX {
    namespace System {
        void Chain(const DString &program) {
            (void)program;
            Error::Raise(Error::Code::IllegalFunctionCall); // CHAIN is obsolete and not supported on modern platforms
        }
    }
}
