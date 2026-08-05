#include "qbx_console.hpp"
#include "qbx_graphics.hpp"

#include <cstdio>
#include <iomanip>
#include <sstream>
#include <string>

namespace QBC {

    namespace {
        std::string FormatPrintInt(int64_t i) {
            std::string out;
            if (i >= 0) {
                out.push_back(' ');
            }
            out += std::to_string(i);
            out.push_back(' ');
            return out;
        }

        std::string FormatPrintUInt(uint64_t i) {
            return " " + std::to_string(i) + " ";
        }

        std::string FormatPrintFloat(long double f) {
            std::string out = DString::Str(static_cast<double>(f)).Data();
            for (char &ch : out) {
                if (ch == 'E' || ch == 'e') {
                    ch = 'D';
                }
            }
            out.push_back(' ');
            return out;
        }
    } // namespace

    void Console::Echo(std::string_view s, bool newline) {
        std::fwrite(s.data(), 1, s.size(), stderr);
        if (newline) {
            std::fputc('\n', stderr);
        }
        if (Graphics::IsActive()) {
            Console::Print(s, newline);
        }
    }

    void Console::Echo(int64_t i, bool newline) {
        Echo(DString(FormatPrintInt(i)), newline);
    }

    void Console::Echo(uint64_t i, bool newline) {
        Echo(DString(FormatPrintUInt(i)), newline);
    }

    void Console::Echo(long double f, bool newline) {
        Echo(DString(FormatPrintFloat(f)), newline);
    }

    void Console::Echo(bool b, bool newline) {
        Echo(b ? static_cast<int64_t>(-1) : static_cast<int64_t>(0), newline);
    }

} // namespace QBC
