#include "qbx_console.hpp"
#include "qbx_error.hpp"
#include "qbx_graphics.hpp"

#include <string>

namespace QBX {

    void Console::Echo(std::string_view s, bool newline) {
        if (Error::IsPending()) {
            return;
        }
        const int64_t oldDest = Graphics::GetDest();
        Graphics::Dest(Graphics::ConsoleImageHandle());
        Print(s, newline);
        Graphics::Dest(oldDest);
    }

    void Console::Echo(int64_t i, bool newline) {
        Echo(DString(String::FormatPrintInt(i)), newline);
    }

    void Console::Echo(uint64_t i, bool newline) {
        Echo(DString(String::FormatPrintUInt(i)), newline);
    }

    void Console::Echo(long double f, bool newline) {
        Echo(DString(String::FormatPrintFloat(static_cast<double>(f))), newline);
    }

    void Console::Echo(bool b, bool newline) {
        Echo(b ? static_cast<int64_t>(-1) : static_cast<int64_t>(0), newline);
    }

} // namespace QBX
