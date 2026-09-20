#include "qbx_format.hpp"

#include <cstdint>
#include <iomanip>
#include <sstream>
#include <string>
#include <string_view>

namespace QBX {

    namespace {
        long double ParseNumericString(std::string_view valueStr) {
            std::size_t first = valueStr.find_first_not_of(' ');
            if (first == std::string::npos) {
                return 0.0L;
            }
            std::size_t last = valueStr.find_last_not_of(' ');
            std::string trimmed(valueStr.substr(first, last - first + 1));
            try {
                return std::stold(trimmed);
            } catch (...) {
                return 0.0L;
            }
        }

        DString FormatNumericPrintUsing(std::string_view format, int32_t &pos, std::string_view valueStr) {
            DString result;
            const char *fmt = format.data();
            const std::size_t fmtLen = format.size();

            auto peek = [&](std::size_t offset) -> char { return offset < fmtLen ? fmt[offset] : '\0'; };

            // Count integer digit positions.
            int32_t intWidth = 0;
            while (peek(pos + intWidth) == '#') {
                intWidth++;
            }

            // Check for a fractional part.
            bool hasDot = false;
            int32_t fracWidth = 0;
            if (peek(pos + intWidth) == '.' && peek(pos + intWidth + 1) == '#') {
                hasDot = true;
                std::size_t p = static_cast<std::size_t>(pos + intWidth + 1);
                while (peek(p) == '#') {
                    fracWidth++;
                    p++;
                }
            }

            const int32_t fieldWidth = intWidth + (hasDot ? 1 + fracWidth : 0);

            long double value = ParseNumericString(valueStr);
            std::ostringstream ss;
            ss << std::fixed << std::setprecision(fracWidth) << value;
            std::string formatted = ss.str();

            // Pad on the left so the number is right-aligned in the field.
            if (static_cast<int32_t>(formatted.size()) < fieldWidth) {
                result = result + DString(std::string(fieldWidth - formatted.size(), ' '));
            }
            result = result + DString(formatted);

            pos += fieldWidth;
            return result;
        }

        DString FormatPrintUsing(std::string_view format, int32_t &pos, std::string_view valueStr) {
            DString result;
            const char *fmt = format.data();
            const char *val = valueStr.data();
            std::size_t valIdx = 0;
            std::size_t valLen = valueStr.size();
            const std::size_t fmtLen = format.size();

            auto isFieldSpecifier = [](char c) -> bool { return c == '#' || c == '&' || c == '!' || c == '\\' || c == '$' || c == '*'; };

            auto consumeTrailingLiterals = [&]() {
                while (pos < static_cast<int32_t>(fmtLen) && fmt[pos] != '\0') {
                    if (isFieldSpecifier(fmt[pos])) {
                        break;
                    }
                    if (fmt[pos] == ',') {
                        pos++;
                        break;
                    }
                    if (fmt[pos] == '_') {
                        pos++;
                        if (pos < static_cast<int32_t>(fmtLen) && fmt[pos] != '\0') {
                            result = result + DString(&fmt[pos], 1);
                            pos++;
                        }
                    } else {
                        result = result + DString(&fmt[pos], 1);
                        pos++;
                    }
                }
            };

            while (pos < static_cast<int32_t>(fmtLen) && fmt[pos] != '\0') {
                if (fmt[pos] == '#') {
                    // Numeric field: a run of '#' optionally followed by '.' and more '#'.
                    result = result + FormatNumericPrintUsing(format, pos, valueStr);
                    consumeTrailingLiterals();
                    break;
                } else if (fmt[pos] == '&') {
                    result = result + DString(val + valIdx, static_cast<int64_t>(valLen - valIdx));
                    valIdx = valLen;
                    pos++;
                    consumeTrailingLiterals();
                    break;
                } else if (fmt[pos] == '!') {
                    if (valIdx < valLen) {
                        result = result + DString(&val[valIdx], 1);
                        valIdx++;
                    } else {
                        result = result + DString(" ", 1);
                    }
                    pos++;
                    consumeTrailingLiterals();
                    break;
                } else if (fmt[pos] == ',') {
                    pos++;
                } else if (fmt[pos] == ';') {
                    pos++;
                } else if (fmt[pos] == '_') {
                    pos++;
                    if (pos < static_cast<int32_t>(fmtLen) && fmt[pos] != '\0') {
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

    namespace Format {

        int32_t PrintUsing(std::string_view format, int32_t pos, DString &text, std::string_view value) {
            if (pos >= static_cast<int32_t>(format.size())) {
                pos = 0;
            }
            DString formatted = FormatPrintUsing(format, pos, value);
            text = text + formatted;
            if (pos >= static_cast<int32_t>(format.size())) {
                pos = 0;
            }
            return pos;
        }

        int32_t PrintUsingSingle(std::string_view format, float value, int32_t pos, DString &text) {
            DString valueStr = DString::Str(static_cast<double>(value));
            return PrintUsing(format, pos, text, valueStr);
        }

        int32_t PrintUsingDouble(std::string_view format, double value, int32_t pos, DString &text) {
            DString valueStr = DString::Str(value);
            return PrintUsing(format, pos, text, valueStr);
        }

        int32_t PrintUsingFloat(std::string_view format, long double value, int32_t pos, DString &text) {
            DString valueStr = DString::Str(static_cast<double>(value));
            return PrintUsing(format, pos, text, valueStr);
        }

        int32_t PrintUsingInteger64(std::string_view format, int64_t value, int32_t pos, DString &text) {
            DString valueStr = DString::Str(static_cast<double>(value));
            return PrintUsing(format, pos, text, valueStr);
        }

        int32_t PrintUsingUnsigned64(std::string_view format, uint64_t value, int32_t pos, DString &text) {
            DString valueStr = DString::Str(static_cast<double>(value));
            return PrintUsing(format, pos, text, valueStr);
        }

    } // namespace Format

} // namespace QBX
