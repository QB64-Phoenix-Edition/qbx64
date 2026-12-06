#include "qbx_format.hpp"

#include <algorithm>
#include <cmath>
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

        DString FormatNumericPrintUsing(std::string_view format, int32_t &pos, std::string_view valueStr, bool &matched) {
            matched = false;
            const char *fmt = format.data();
            const std::size_t fmtLen = format.size();
            const std::size_t start = static_cast<std::size_t>(pos);
            auto peek = [&](std::size_t offset) -> char { return offset < fmtLen ? fmt[offset] : '\0'; };

            std::size_t cur = start;
            char leadSign = '\0';
            if (peek(cur) == '+') {
                leadSign = peek(cur);
                ++cur;
            }

            bool asteriskFill = false;
            bool floatDollar = false;
            int32_t prefixChars = 0;
            if (peek(cur) == '*' && peek(cur + 1) == '*') {
                asteriskFill = true;
                cur += 2;
                prefixChars += 2;
                if (peek(cur) == '$') {
                    floatDollar = true;
                    ++cur;
                    ++prefixChars;
                }
            } else if (peek(cur) == '$' && peek(cur + 1) == '$') {
                floatDollar = true;
                cur += 2;
                prefixChars += 2;
            }

            int32_t intHashes = 0;
            int32_t commaCount = 0;
            while (cur < fmtLen) {
                if (peek(cur) == '#') {
                    ++intHashes;
                    ++cur;
                } else if (peek(cur) == ',' && (intHashes > 0 || prefixChars > 0)) {
                    // Comma qualifies as thousands-grouping inside integer digits or immediately before '.'.
                    if (peek(cur + 1) == '#' || peek(cur + 1) == ',' || peek(cur + 1) == '.') {
                        ++commaCount;
                        ++cur;
                    } else {
                        break;
                    }
                } else {
                    break;
                }
            }

            bool hasDot = false;
            int32_t fracHashes = 0;
            if (peek(cur) == '.') {
                if (intHashes > 0 || prefixChars > 0 || commaCount > 0 || peek(cur + 1) == '#') {
                    hasDot = true;
                    ++cur;
                    while (peek(cur) == '#') {
                        ++fracHashes;
                        ++cur;
                    }
                }
            }

            if (intHashes == 0 && prefixChars == 0 && (!hasDot || fracHashes == 0)) {
                return DString();
            }

            int32_t expCarets = 0;
            if (peek(cur) == '^' && peek(cur + 1) == '^' && peek(cur + 2) == '^' && peek(cur + 3) == '^') {
                expCarets = 4;
                cur += 4;
                if (peek(cur) == '^') {
                    expCarets = 5;
                    ++cur;
                }
            }

            char trailSign = '\0';
            if (leadSign == '\0' && (peek(cur) == '+' || peek(cur) == '-')) {
                trailSign = peek(cur);
                ++cur;
            }

            matched = true;
            pos = static_cast<int32_t>(cur);

            long double value = ParseNumericString(valueStr);
            bool isNeg = (value < 0.0L);
            long double mag = std::fabs(value);

            const bool hasComma = (commaCount > 0);
            const int32_t expWidthCharCount = (expCarets == 5) ? 3 : 2;
            const int32_t intFieldWidth = (leadSign ? 1 : 0) + prefixChars + intHashes + commaCount;

            auto formatSignString = [&](bool leading, bool allowDollar) -> std::string {
                std::string s;
                const char signSpec = leading ? leadSign : trailSign;
                if (signSpec == '+') {
                    s.push_back(isNeg ? '-' : '+');
                } else if (signSpec == '-') {
                    if (isNeg) {
                        s.push_back('-');
                    } else if (!leading) {
                        s.push_back(' ');
                    }
                } else if (leading && !trailSign && isNeg) {
                    s.push_back('-');
                }
                if (allowDollar && floatDollar) {
                    s.push_back('$');
                }
                return s;
            };

            if (expCarets >= 4) {
                const int32_t digitSlotsBeforeDot = (leadSign || trailSign) ? (prefixChars + intHashes) : std::max(0, prefixChars + intHashes - 1);
                int32_t expVal = 0;
                long double scaled = 0.0L;
                if (mag > 0.0L) {
                    const int32_t baseExp = static_cast<int32_t>(std::floor(std::log10(mag)));
                    expVal = baseExp - (digitSlotsBeforeDot > 0 ? (digitSlotsBeforeDot - 1) : 0);
                    scaled = mag / std::pow(10.0L, static_cast<long double>(expVal));
                    // Handle rounding overflow (e.g. 9.999 -> 10.00).
                    std::ostringstream chk;
                    chk << std::fixed << std::setprecision(fracHashes) << scaled;
                    const std::string chkStr = chk.str();
                    const std::size_t dotPos = chkStr.find('.');
                    const int32_t gotIntLen = static_cast<int32_t>(dotPos == std::string::npos ? chkStr.size() : dotPos);
                    if (gotIntLen > std::max(1, digitSlotsBeforeDot)) {
                        scaled /= 10.0L;
                        ++expVal;
                    }
                } else {
                    isNeg = false;
                }

                std::ostringstream ms;
                ms << std::fixed << std::setprecision(fracHashes) << scaled;
                std::string mantissa = ms.str();
                if (digitSlotsBeforeDot == 0 && mantissa.rfind("0.", 0) == 0) {
                    mantissa.erase(0, 1); // Strip leading '0' for formats like .####^^^^.
                }
                if (hasDot && fracHashes == 0 && mantissa.find('.') == std::string::npos) {
                    mantissa.push_back('.');
                }

                std::string signLead = formatSignString(true, false);
                if (!leadSign && !trailSign && !isNeg && prefixChars + intHashes > 0) {
                    signLead = " ";
                }
                std::string expStr = (expVal < 0) ? "E-" : "E+";
                std::string absExpDigits = std::to_string(std::abs(expVal));
                if (static_cast<int32_t>(absExpDigits.size()) < expWidthCharCount) {
                    absExpDigits.insert(absExpDigits.begin(), static_cast<std::size_t>(expWidthCharCount - absExpDigits.size()), '0');
                }
                expStr += absExpDigits;

                std::string trail = trailSign ? formatSignString(false, false) : std::string{};
                std::string assembled = (floatDollar ? "$" : "") + signLead + mantissa + expStr + trail;
                if (static_cast<int32_t>(absExpDigits.size()) > expWidthCharCount) {
                    return DString("%" + assembled);
                }
                return DString(assembled);
            }

            std::ostringstream ss;
            ss << std::fixed << std::setprecision(fracHashes) << mag;
            std::string raw = ss.str();
            const std::size_t dotPos = raw.find('.');
            std::string intDigits = (dotPos == std::string::npos) ? raw : raw.substr(0, dotPos);
            std::string fracDigits = (dotPos == std::string::npos) ? std::string{} : raw.substr(dotPos + 1);
            if (intDigits == "0" && fracDigits.find_first_not_of('0') == std::string::npos) {
                isNeg = false;
            }

            if (hasComma && intDigits.size() > 3) {
                std::string grouped;
                grouped.reserve(intDigits.size() + intDigits.size() / 3);
                int32_t count = 0;
                for (std::size_t i = intDigits.size(); i-- > 0;) {
                    if (count > 0 && (count % 3) == 0) {
                        grouped.push_back(',');
                    }
                    grouped.push_back(intDigits[i]);
                    ++count;
                }
                std::reverse(grouped.begin(), grouped.end());
                intDigits = std::move(grouped);
            }

            if (intDigits == "0" && hasDot && fracHashes > 0 && intHashes == 0 && prefixChars == 0) {
                intDigits.clear(); // Format like .## prints .50 without leading 0.
            }

            std::string signAndDollar = formatSignString(true, true);
            std::string trail = trailSign ? formatSignString(false, false) : std::string{};
            std::string fracPart = hasDot ? ("." + fracDigits) : std::string{};
            const std::string unpaddedInt = signAndDollar + intDigits;

            if (static_cast<int32_t>(unpaddedInt.size()) > intFieldWidth) {
                return DString("%" + unpaddedInt + fracPart + trail);
            }

            const char padCh = asteriskFill ? '*' : ' ';
            const std::size_t padLen = static_cast<std::size_t>(intFieldWidth - static_cast<int32_t>(unpaddedInt.size()));
            std::string paddedInt;
            if (asteriskFill && leadSign != '\0' && !signAndDollar.empty()) {
                paddedInt = std::string(1, signAndDollar[0]) + std::string(padLen, padCh) + signAndDollar.substr(1) + intDigits;
            } else {
                paddedInt = std::string(padLen, padCh) + unpaddedInt;
            }
            return DString(paddedInt + fracPart + trail);
        }

        DString FormatPrintUsing(std::string_view format, int32_t &pos, std::string_view valueStr) {
            DString result;
            const char *fmt = format.data();
            const char *val = valueStr.data();
            std::size_t valIdx = 0;
            std::size_t valLen = valueStr.size();
            const std::size_t fmtLen = format.size();

            auto isStartOfNumeric = [&](std::size_t offset) -> bool {
                auto at = [&](std::size_t idx) -> char { return idx < fmtLen ? fmt[idx] : '\0'; };
                char c = at(offset);
                if (c == '+') {
                    ++offset;
                    c = at(offset);
                }
                if (c == '#') {
                    return true;
                }
                if (c == '.' && at(offset + 1) == '#') {
                    return true;
                }
                if (c == '$' && at(offset + 1) == '$') {
                    return true;
                }
                if (c == '*' && at(offset + 1) == '*') {
                    return true;
                }
                return false;
            };

            auto isFixedStringSlash = [&](std::size_t offset, std::size_t &outEnd) -> bool {
                if (offset >= fmtLen || fmt[offset] != '\\') {
                    return false;
                }
                std::size_t j = offset + 1;
                while (j < fmtLen && fmt[j] == ' ') {
                    ++j;
                }
                if (j < fmtLen && fmt[j] == '\\') {
                    outEnd = j;
                    return true;
                }
                return false;
            };

            auto isFieldSpecifier = [&](std::size_t offset) -> bool {
                if (offset >= fmtLen) {
                    return false;
                }
                const char c = fmt[offset];
                if (c == '&' || c == '!') {
                    return true;
                }
                std::size_t dummy = 0;
                if (c == '\\' && isFixedStringSlash(offset, dummy)) {
                    return true;
                }
                return isStartOfNumeric(offset);
            };

            auto consumeTrailingLiterals = [&]() {
                while (pos < static_cast<int32_t>(fmtLen) && fmt[pos] != '\0') {
                    if (isFieldSpecifier(static_cast<std::size_t>(pos))) {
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
                std::size_t slashEnd = 0;
                if (isStartOfNumeric(static_cast<std::size_t>(pos))) {
                    bool matched = false;
                    DString numFormatted = FormatNumericPrintUsing(format, pos, valueStr, matched);
                    if (matched) {
                        result = result + numFormatted;
                        consumeTrailingLiterals();
                        break;
                    }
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
                } else if (isFixedStringSlash(static_cast<std::size_t>(pos), slashEnd)) {
                    const std::size_t fieldWidth = slashEnd - static_cast<std::size_t>(pos) + 1;
                    const std::size_t avail = (valIdx < valLen) ? (valLen - valIdx) : 0;
                    const std::size_t take = std::min(fieldWidth, avail);
                    if (take > 0) {
                        result = result + DString(val + valIdx, static_cast<int64_t>(take));
                        valIdx += take;
                    }
                    if (take < fieldWidth) {
                        result = result + DString(std::string(fieldWidth - take, ' '));
                    }
                    pos = static_cast<int32_t>(slashEnd + 1);
                    consumeTrailingLiterals();
                    break;
                }

                if (fmt[pos] == '_') {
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
