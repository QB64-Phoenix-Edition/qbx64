#include "qbx_string.hpp"

#include <cstdint>
#include <string>
#include <string_view>

namespace QBC {

    namespace {
        DString FormatPrintUsing(std::string_view format, int32_t &pos, std::string_view valueStr) {
            DString result;
            const char *fmt = format.data();
            const char *val = valueStr.data();
            std::size_t valIdx = 0;
            std::size_t valLen = valueStr.size();

            while (fmt[pos] != '\0') {
                if (fmt[pos] == '#') {
                    int32_t width = 0;
                    while (fmt[pos + width] == '#') {
                        width++;
                    }

                    std::string numeric(val, valLen);
                    std::size_t first = numeric.find_first_not_of(' ');
                    std::size_t last = numeric.find_last_not_of(' ');
                    if (first == std::string::npos) {
                        numeric.clear();
                    } else {
                        numeric = numeric.substr(first, last - first + 1);
                    }

                    if (static_cast<int32_t>(numeric.size()) > width) {
                        numeric = numeric.substr(numeric.size() - static_cast<std::size_t>(width));
                    }

                    int32_t pad = width - static_cast<int32_t>(numeric.size());
                    for (int32_t i = 0; i < pad; ++i) {
                        result = result + DString(" ", 1);
                    }
                    if (!numeric.empty()) {
                        result = result + DString(numeric);
                    }
                    pos += width;
                } else if (fmt[pos] == '&') {
                    result = result + DString(val + valIdx, static_cast<int64_t>(valLen - valIdx));
                    valIdx = valLen;
                    pos++;
                } else if (fmt[pos] == '!') {
                    if (valIdx < valLen) {
                        result = result + DString(&val[valIdx], 1);
                        valIdx++;
                    } else {
                        result = result + DString(" ", 1);
                    }
                    pos++;
                } else if (fmt[pos] == ',') {
                    pos++;
                    break;
                } else if (fmt[pos] == ';') {
                    pos++;
                } else if (fmt[pos] == '_') {
                    pos++;
                    if (fmt[pos] != '\0') {
                        result = result + DString(&fmt[pos], 1);
                        pos++;
                    }
                } else if (fmt[pos] == '\n' || fmt[pos] == '\r') {
                    result = result + DString(&fmt[pos], 1);
                    pos++;
                    break;
                } else {
                    result = result + DString(&fmt[pos], 1);
                    pos++;
                }
            }

            return result;
        }
    } // namespace

    int32_t print_using(std::string_view format, int32_t pos, DString &text, std::string_view value) {
        DString formatted = FormatPrintUsing(format, pos, value);
        text = text + formatted;
        return pos;
    }

    int32_t print_using_single(std::string_view format, float value, int32_t pos, DString &text) {
        DString valueStr = DString::Str(static_cast<double>(value));
        return print_using(format, pos, text, valueStr);
    }

    int32_t print_using_double(std::string_view format, double value, int32_t pos, DString &text) {
        DString valueStr = DString::Str(value);
        return print_using(format, pos, text, valueStr);
    }

    int32_t print_using_float(std::string_view format, long double value, int32_t pos, DString &text) {
        DString valueStr = DString::Str(static_cast<double>(value));
        return print_using(format, pos, text, valueStr);
    }

    int32_t print_using_integer64(std::string_view format, int64_t value, int32_t pos, DString &text) {
        DString valueStr = DString::Str(static_cast<double>(value));
        return print_using(format, pos, text, valueStr);
    }

    int32_t print_using_uinteger64(std::string_view format, uint64_t value, int32_t pos, DString &text) {
        DString valueStr = DString::Str(static_cast<double>(value));
        return print_using(format, pos, text, valueStr);
    }

} // namespace QBC
