// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_format.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>

namespace QBX {

    namespace {
        struct DecimalValue {
            bool isNeg = false;
            std::string digits = "0"; // Normalized non-empty ASCII digits (no leading zeros unless "0").
            int32_t intLen = 1;       // Count of digits left of the decimal point (may be <= 0 for |v| < 1).
        };

        void NormalizeDecimal(DecimalValue &v) {
            std::size_t firstNonZero = v.digits.find_first_not_of('0');
            if (firstNonZero == std::string::npos) {
                v.isNeg = false;
                v.digits = "0";
                v.intLen = 1;
                return;
            }
            if (firstNonZero > 0) {
                v.digits.erase(0, firstNonZero);
                v.intLen -= static_cast<int32_t>(firstNonZero);
            }
            while (v.digits.size() > 1 && v.digits.back() == '0') {
                v.digits.pop_back();
            }
        }

        DecimalValue DecimalFromString(std::string_view valueStr) {
            DecimalValue v;
            std::size_t i = 0;
            while (i < valueStr.size() && valueStr[i] == ' ') {
                ++i;
            }
            if (i < valueStr.size() && (valueStr[i] == '-' || valueStr[i] == '+')) {
                v.isNeg = (valueStr[i] == '-');
                ++i;
            }

            std::string rawDigits;
            rawDigits.reserve(valueStr.size());
            int32_t rawIntLen = 0;
            bool seenDot = false;
            while (i < valueStr.size()) {
                const char c = valueStr[i];
                if (c >= '0' && c <= '9') {
                    rawDigits.push_back(c);
                    if (!seenDot) {
                        ++rawIntLen;
                    }
                    ++i;
                } else if (c == '.' && !seenDot) {
                    seenDot = true;
                    ++i;
                } else {
                    break;
                }
            }

            int32_t expVal = 0;
            if (i < valueStr.size() &&
                (valueStr[i] == 'E' || valueStr[i] == 'e' || valueStr[i] == 'D' || valueStr[i] == 'd' || valueStr[i] == 'F' || valueStr[i] == 'f')) {
                ++i;
                bool expNeg = false;
                if (i < valueStr.size() && (valueStr[i] == '-' || valueStr[i] == '+')) {
                    expNeg = (valueStr[i] == '-');
                    ++i;
                }
                while (i < valueStr.size() && valueStr[i] >= '0' && valueStr[i] <= '9') {
                    expVal = expVal * 10 + (valueStr[i] - '0');
                    ++i;
                }
                if (expNeg) {
                    expVal = -expVal;
                }
            }

            if (rawDigits.empty()) {
                return DecimalValue{};
            }
            v.digits = std::move(rawDigits);
            v.intLen = rawIntLen + expVal;
            NormalizeDecimal(v);
            return v;
        }

        template <typename T> DecimalValue DecimalFromFloating(T value, bool isLongDouble) {
            if (!std::isfinite(value) || value == static_cast<T>(0)) {
                return DecimalValue{};
            }
            char buf[512];
            int len = 0;
            if (isLongDouble) {
#if defined(__MINGW32__) || defined(__MINGW64__)
                len = __mingw_snprintf(buf, sizeof(buf), "% .80LE", static_cast<long double>(value));
#else
                len = std::snprintf(buf, sizeof(buf), "% .80LE", static_cast<long double>(value));
#endif
            } else {
                len = std::snprintf(buf, sizeof(buf), "% .80E", static_cast<double>(value));
            }
            if (len <= 0 || len >= static_cast<int>(sizeof(buf))) {
                return DecimalValue{};
            }
            return DecimalFromString(std::string_view(buf, static_cast<std::size_t>(len)));
        }

        DecimalValue DecimalFromInt64(int64_t value) {
            DecimalValue v;
            v.isNeg = (value < 0);
            const uint64_t mag = v.isNeg ? (static_cast<uint64_t>(-(value + 1)) + 1ULL) : static_cast<uint64_t>(value);
            v.digits = std::to_string(mag);
            v.intLen = static_cast<int32_t>(v.digits.size());
            return v;
        }

        DecimalValue DecimalFromUInt64(uint64_t value) {
            DecimalValue v;
            v.digits = std::to_string(value);
            v.intLen = static_cast<int32_t>(v.digits.size());
            return v;
        }

        // Round v to keepCount significant digits starting at v.digits[0] using
        // decimal round-half-up (matching QB64-PE PRINT USING semantics).
        // Returns the rounded string of exactly keepCount digits (if keepCount <= 0
        // and rounding does not carry to index -1, v becomes zero). If rounding
        // carries out past index 0, v.intLen increments by 1 and the caller gets
        // an extra leading '1' when slicing or re-scaling.
        std::string RoundDecimalDigits(DecimalValue &v, int32_t keepCount) {
            if (keepCount < 0) {
                v = DecimalValue{};
                return {};
            }
            if (keepCount == 0) {
                if (!v.digits.empty() && v.digits[0] >= '5') {
                    v.digits = "1";
                    ++v.intLen;
                    return "1";
                }
                v = DecimalValue{};
                return {};
            }

            const std::size_t keep = static_cast<std::size_t>(keepCount);
            std::string out(keep, '0');
            const std::size_t copyCount = std::min(keep, v.digits.size());
            std::copy_n(v.digits.begin(), copyCount, out.begin());

            const char nextDigit = (keep < v.digits.size()) ? v.digits[keep] : '0';
            if (nextDigit >= '5') {
                int32_t idx = keepCount - 1;
                while (idx >= 0 && out[static_cast<std::size_t>(idx)] == '9') {
                    out[static_cast<std::size_t>(idx)] = '0';
                    --idx;
                }
                if (idx >= 0) {
                    ++out[static_cast<std::size_t>(idx)];
                } else {
                    out.insert(out.begin(), '1');
                    ++v.intLen;
                }
            }

            if (out.find_first_not_of('0') == std::string::npos) {
                v.isNeg = false;
            }
            return out;
        }

        DString FormatNumericPrintUsing(std::string_view format, int32_t &pos, const DecimalValue &rawVal, bool &matched) {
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

            DecimalValue decVal = rawVal;
            const bool isZero = (decVal.digits == "0");
            bool isNeg = decVal.isNeg && !isZero;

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
                const int32_t keepTotal = std::max(0, digitSlotsBeforeDot + fracHashes);
                int32_t expVal = 0;
                std::string sigDigits(static_cast<std::size_t>(keepTotal), '0');

                if (!isZero) {
                    std::string rounded = RoundDecimalDigits(decVal, keepTotal);
                    if (rounded.find_first_not_of('0') == std::string::npos) {
                        isNeg = false;
                        expVal = 0;
                    } else {
                        if (static_cast<int32_t>(rounded.size()) > keepTotal) {
                            rounded.resize(static_cast<std::size_t>(keepTotal));
                        }
                        sigDigits = std::move(rounded);
                        expVal = decVal.intLen - digitSlotsBeforeDot;
                    }
                } else {
                    isNeg = false;
                }

                std::string mantissa;
                if (digitSlotsBeforeDot > 0) {
                    mantissa.append(sigDigits.substr(0, static_cast<std::size_t>(digitSlotsBeforeDot)));
                }
                if (hasDot) {
                    mantissa.push_back('.');
                    if (fracHashes > 0) {
                        const std::size_t fracStart = static_cast<std::size_t>(digitSlotsBeforeDot);
                        mantissa.append(sigDigits.substr(fracStart, static_cast<std::size_t>(fracHashes)));
                    }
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

            std::string intDigits;
            std::string fracDigits;
            const int32_t keepTotal = decVal.intLen + fracHashes;
            if (!isZero && keepTotal >= 0) {
                std::string rounded = RoundDecimalDigits(decVal, keepTotal);
                isNeg = decVal.isNeg;
                if (rounded.empty()) {
                    intDigits = "0";
                    fracDigits.assign(static_cast<std::size_t>(fracHashes), '0');
                    isNeg = false;
                } else if (decVal.intLen <= 0) {
                    intDigits = "0";
                    const int32_t leadingZeros = std::min(fracHashes, -decVal.intLen);
                    fracDigits.assign(static_cast<std::size_t>(leadingZeros), '0');
                    fracDigits.append(rounded);
                    if (static_cast<int32_t>(fracDigits.size()) > fracHashes) {
                        fracDigits.resize(static_cast<std::size_t>(fracHashes));
                    } else if (static_cast<int32_t>(fracDigits.size()) < fracHashes) {
                        fracDigits.append(static_cast<std::size_t>(fracHashes - static_cast<int32_t>(fracDigits.size())), '0');
                    }
                } else {
                    const std::size_t intLenSz = static_cast<std::size_t>(decVal.intLen);
                    if (rounded.size() >= intLenSz) {
                        intDigits = rounded.substr(0, intLenSz);
                        fracDigits = rounded.substr(intLenSz);
                    } else {
                        intDigits = rounded + std::string(intLenSz - rounded.size(), '0');
                    }
                    if (static_cast<int32_t>(fracDigits.size()) > fracHashes) {
                        fracDigits.resize(static_cast<std::size_t>(fracHashes));
                    } else if (static_cast<int32_t>(fracDigits.size()) < fracHashes) {
                        fracDigits.append(static_cast<std::size_t>(fracHashes - static_cast<int32_t>(fracDigits.size())), '0');
                    }
                }
            } else {
                intDigits = "0";
                fracDigits.assign(static_cast<std::size_t>(fracHashes), '0');
                isNeg = false;
            }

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

        DString FormatPrintUsing(std::string_view format, int32_t &pos, std::string_view valueStr, const DecimalValue *numericOverride = nullptr) {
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
                    DecimalValue parsedNum;
                    const DecimalValue &numVal = numericOverride ? *numericOverride : (parsedNum = DecimalFromString(valueStr));
                    DString numFormatted = FormatNumericPrintUsing(format, pos, numVal, matched);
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

        namespace {
            int32_t PrintUsingDecimal(std::string_view format, int32_t pos, DString &text, const DecimalValue &numVal) {
                if (pos >= static_cast<int32_t>(format.size())) {
                    pos = 0;
                }
                DString formatted = FormatPrintUsing(format, pos, std::string_view{}, &numVal);
                text = text + formatted;
                if (pos >= static_cast<int32_t>(format.size())) {
                    pos = 0;
                }
                return pos;
            }
        } // namespace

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
            return PrintUsingDecimal(format, pos, text, DecimalFromFloating(static_cast<double>(value), false));
        }

        int32_t PrintUsingDouble(std::string_view format, double value, int32_t pos, DString &text) {
            return PrintUsingDecimal(format, pos, text, DecimalFromFloating(value, false));
        }

        int32_t PrintUsingFloat(std::string_view format, long double value, int32_t pos, DString &text) {
            return PrintUsingDecimal(format, pos, text, DecimalFromFloating(value, true));
        }

        int32_t PrintUsingInteger64(std::string_view format, int64_t value, int32_t pos, DString &text) {
            return PrintUsingDecimal(format, pos, text, DecimalFromInt64(value));
        }

        int32_t PrintUsingUnsigned64(std::string_view format, uint64_t value, int32_t pos, DString &text) {
            return PrintUsingDecimal(format, pos, text, DecimalFromUInt64(value));
        }

    } // namespace Format

} // namespace QBX
