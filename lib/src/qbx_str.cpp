#include "qbx_string.hpp"

#include <iomanip>
#include <sstream>
#include <string>

namespace QBX {

    namespace {
        std::string FormatBasicFloat(double value, bool leadingSpace, int32_t digits = -1) {
            std::ostringstream ss;
            ss << std::uppercase;
            if (digits >= 0) {
                ss << std::fixed << std::setprecision(digits);
            } else {
                ss << std::setprecision(15);
            }
            ss << value;

            std::string text = ss.str();
            if (digits < 0) {
                if (text.find('.') != std::string::npos && text.find('E') == std::string::npos) {
                    while (!text.empty() && text.back() == '0')
                        text.pop_back();
                    if (!text.empty() && text.back() == '.')
                        text.pop_back();
                }
            }

            if (text == "-0")
                text = "0";
            if (QBX::String::BeginsWith(text, "0.")) {
                text.erase(0, 1);
            } else if (QBX::String::BeginsWith(text, "-0.")) {
                text.erase(1, 1);
            }

            if (leadingSpace && value >= 0) {
                text.insert(text.begin(), ' ');
            }

            return text;
        }
    } // namespace

    DString DString::Str(double value) {
        return DString(FormatBasicFloat(value, true));
    }

    DString DString::Str(double value, int32_t digits) {
        return DString(FormatBasicFloat(value, false, digits));
    }

    DString DString::Str(double value, int32_t digits, int32_t flags) {
        if (flags != 0 && digits >= 0) {
            return DString(FormatBasicFloat(value, false, digits));
        }
        return DString(FormatBasicFloat(value, false));
    }

    namespace String {

        std::string FormatPrintInt(int64_t value) {
            std::string out;
            if (value >= 0) {
                out.push_back(' ');
            }
            out += std::to_string(value);
            out.push_back(' ');
            return out;
        }

        std::string FormatPrintUInt(uint64_t value) {
            return " " + std::to_string(value) + " ";
        }

        std::string FormatPrintFloat(double value) {
            std::string out = DString::Str(value).Data();
            for (char &ch : out) {
                if (ch == 'E' || ch == 'e') {
                    ch = 'D';
                }
            }
            out.push_back(' ');
            return out;
        }

    } // namespace String

} // namespace QBX
