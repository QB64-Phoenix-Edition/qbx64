// QBX64 Compiler
// Copyright (c) 2026, QB64 Phoenix Edition Team

#pragma once

#include "keywords.hpp"
#include "util.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace QBC {

    enum class SourceFormat : int32_t {
        PlainText = 0,
        Tokenized = 1,
        QuickBinary = 2,
    };

    struct SourceReadResult {
        bool ok = false;
        std::string text;
        std::string error;
        SourceFormat format = SourceFormat::PlainText;
    };

    class FormatPlugin {
      public:
        virtual ~FormatPlugin() = default;
        virtual bool Detect(const std::vector<uint8_t> &bytes) = 0;
        virtual bool Load(const std::vector<uint8_t> &bytes, SourceReadResult &out) = 0;
    };

    // Shared QuickBinary decoding support used by format-specific plugins.
    class QuickBinaryDecoderBase : public FormatPlugin {
      public:
        virtual bool Detect(const std::vector<uint8_t> &bytes) override = 0;

        bool Load(const std::vector<uint8_t> &bytes, SourceReadResult &out) override {
            std::string quickText;
            quickText.clear();
            if (!LoadFile(bytes)) {
                out.error = "QuickBASIC 4.5/PDS 7.1/VBDOS 1.0 quick-load binary could not be decoded";
                out.format = SourceFormat::QuickBinary;
                return false;
            }

            LoadParseRules();

            std::string line;
            std::string previousTrimmed;
            bool emitted = false;
            bool needBlankAfterDoUntil = false;
            while (ReadLine(line)) {
                line.erase(std::remove(line.begin(), line.end(), '\r'), line.end());
                line.erase(std::remove(line.begin(), line.end(), '\n'), line.end());

                std::string trimmed = line;
                trimmed.erase(trimmed.begin(),
                              std::find_if(trimmed.begin(), trimmed.end(), [](char c) { return !QBX::String::IsWhitespace(c) && !QBX::String::IsNewline(c); }));

                if (needBlankAfterDoUntil) {
                    if (line.empty()) {
                        needBlankAfterDoUntil = false;
                    } else if (emitted) {
                        quickText.push_back('\n');
                        needBlankAfterDoUntil = false;
                    }
                }

                if (!emitted && line.empty()) {
                    continue;
                }
                if (emitted) {
                    if (ShouldInsertBlankLineBetweenProcedureBlocks() && !previousTrimmed.empty() && !trimmed.empty() &&
                        (previousTrimmed == KeywordName(TokenKind::KwEnd) ||
                         previousTrimmed == (std::string(Keyword::K_END) + " " + std::string(Keyword::K_SUB)) ||
                         previousTrimmed == (std::string(Keyword::K_END) + " " + std::string(Keyword::K_FUNCTION))) &&
                        trimmed[0] == '\'') {
                        quickText.push_back('\n');
                    }
                    quickText.push_back('\n');
                }
                emitted = true;
                quickText += line;

                previousTrimmed = trimmed;
                needBlankAfterDoUntil = (QBX::String::BeginsWith(trimmed, std::string(Keyword::K_DO) + " " + std::string(Keyword::K_UNTIL) + " "));
            }

            if (!emitted) {
                out.error = "QuickBASIC 4.5/PDS 7.1/VBDOS 1.0 quick-load binary could not be decoded";
                out.format = SourceFormat::QuickBinary;
                return false;
            }

            if (emitted && ShouldAppendTrailingNewline()) {
                quickText.push_back('\n');
                if (ShouldInsertBlankLineBetweenProcedureBlocks()) {
                    quickText.push_back('\n');
                }
            }

            out.ok = true;
            out.text = std::move(quickText);
            out.format = SourceFormat::QuickBinary;
            return true;
        }

      protected:
        struct Rule {
            int32_t id = -1;
            std::string text;
        };

        struct RuleBucket {
            int32_t tokenLen = 0; // -1 means variable
            std::vector<Rule> rules;
        };

        std::unordered_map<int32_t, RuleBucket> parseRules;
        std::unordered_map<std::string, int32_t> symbols;

        std::vector<int16_t> symtbl;
        bool isPds71 = false;
        std::vector<int16_t> code;
        std::vector<std::vector<int16_t>> modules;
        std::vector<bool> moduleStatic;
        std::size_t moduleIndex = 0;

        std::vector<std::pair<int32_t, std::string>> stack;
        std::string pending;
        std::array<int32_t, 27> defType{};
        std::string procedureType;
        bool suppressLeadingDefType = false;
        bool pendingStaticProcedurePrefix = false;

        std::size_t ip = 0;
        bool eof = false;

        int32_t pcode = 0;
        int32_t hparam = 0;
        std::string token;

        void AppendUnsupportedTokenComment(const char *reason) {
            if (!stack[0].second.empty()) {
                stack[0].second += "\r\x01";
            }

            const uint16_t rawWord = static_cast<uint16_t>((static_cast<uint16_t>(hparam & 0x3F) << 10) | static_cast<uint16_t>(pcode & 0x03FF));

            std::ostringstream ss;
            ss << "REM QBX64 QUICKBINARY UNSUPPORTED TOKEN"
               << " [reason=" << reason << "]"
               << " [pcode=" << pcode << "]"
               << " [hparam=" << hparam << "]"
               << " [raw=0x" << std::uppercase << std::hex << std::setw(4) << std::setfill('0') << static_cast<uint32_t>(rawWord) << std::dec << "]"
               << " [wordIndex=" << (ip > 0 ? (ip - 1) : 0) << "]";

            stack[0].second += ss.str();
        }

        static int32_t ReadLe16(const std::vector<uint8_t> &bytes, std::size_t pos) {
            return static_cast<int32_t>(static_cast<uint16_t>(bytes[pos] | (static_cast<uint16_t>(bytes[pos + 1]) << 8)));
        }

        virtual bool LoadFile(const std::vector<uint8_t> &bytes) {
            if (bytes.size() < 32) {
                return false;
            }
            const int32_t magic = ReadLe16(bytes, 0);
            const int32_t version = ReadLe16(bytes, 2);

            // Accept QB45 (252) and PDS71 (764) magic values.
            if (version != 1) {
                return false;
            }
            if (magic != 252 && magic != 764) {
                return false;
            }
            isPds71 = (magic == 764);
            const std::size_t symLenPos = isPds71 ? 27 : 26;
            const std::size_t symStart = symLenPos + 2;
            if (symLenPos + 2 > bytes.size()) {
                return false;
            }
            const std::size_t symLen = static_cast<std::size_t>(ReadLe16(bytes, symLenPos));
            if (symStart + symLen > bytes.size()) {
                return false;
            }

            symtbl.clear();
            for (std::size_t i = 0; i < symLen; i += 2) {
                uint16_t word = bytes[symStart + i];
                if (i + 1 < symLen) {
                    word = static_cast<uint16_t>(word | (static_cast<uint16_t>(bytes[symStart + i + 1]) << 8));
                }
                symtbl.push_back(static_cast<int16_t>(word));
            }

            modules.clear();

            // Load main module.
            std::size_t modulePos = symStart + symLen;
            if (modulePos + 2 > bytes.size()) {
                return false;
            }
            const std::size_t moduleBytes = static_cast<std::size_t>(ReadLe16(bytes, modulePos));
            modulePos += 2;
            if (modulePos + moduleBytes > bytes.size()) {
                return false;
            }

            std::vector<int16_t> mainCode;
            mainCode.clear();
            for (std::size_t i = 0; i < moduleBytes; i += 2) {
                uint16_t word = bytes[modulePos + i];
                if (i + 1 < moduleBytes) {
                    word = static_cast<uint16_t>(word | (static_cast<uint16_t>(bytes[modulePos + i + 1]) << 8));
                }
                mainCode.push_back(static_cast<int16_t>(word));
            }
            modules.push_back(std::move(mainCode));

            modulePos += moduleBytes;
            if (modulePos + 16 <= bytes.size()) {
                modulePos += 16;
            }

            struct ProcedureModule {
                std::string name;
                std::vector<int16_t> code;
                bool isStatic;
            };

            std::vector<ProcedureModule> procedureModules;

            // Load procedure modules that follow the main block.
            while (modulePos + 6 <= bytes.size()) {
                modulePos += 1; // leading junk byte
                if (modulePos + 2 > bytes.size()) {
                    break;
                }
                const std::size_t procNameLen = static_cast<std::size_t>(ReadLe16(bytes, modulePos));
                modulePos += 2;
                if (modulePos + procNameLen + 3 + 2 > bytes.size()) {
                    break;
                }
                std::string procName;
                procName.reserve(procNameLen);
                for (std::size_t i = 0; i < procNameLen; ++i) {
                    procName.push_back(QBX::String::ToUpper(static_cast<char>(bytes[modulePos + i])));
                }
                modulePos += procNameLen;

                const bool isStatic = (bytes[modulePos + 2] & 0x80) != 0;
                modulePos += 3; // junk bytes

                const std::size_t procCodeBytes = static_cast<std::size_t>(ReadLe16(bytes, modulePos));
                modulePos += 2;
                if (modulePos + procCodeBytes > bytes.size()) {
                    break;
                }

                std::vector<int16_t> procCode;
                for (std::size_t i = 0; i < procCodeBytes; i += 2) {
                    uint16_t word = bytes[modulePos + i];
                    if (i + 1 < procCodeBytes) {
                        word = static_cast<uint16_t>(word | (static_cast<uint16_t>(bytes[modulePos + i + 1]) << 8));
                    }
                    procCode.push_back(static_cast<int16_t>(word));
                }
                procedureModules.push_back({std::move(procName), std::move(procCode), isStatic});
                modulePos += procCodeBytes;

                if (modulePos + 16 <= bytes.size()) {
                    modulePos += 16;
                } else {
                    break;
                }
            }

            std::sort(procedureModules.begin(), procedureModules.end(), [](const ProcedureModule &a, const ProcedureModule &b) { return a.name < b.name; });
            moduleStatic.clear();
            moduleStatic.push_back(false);
            for (auto &proc : procedureModules) {
                modules.push_back(std::move(proc.code));
                moduleStatic.push_back(proc.isStatic);
            }

            return InitializeDecodedModules();
        }

        bool InitializeDecodedModules() {
            if (modules.empty()) {
                return false;
            }

            moduleIndex = 0;
            code = modules[moduleIndex];
            ip = 0;
            eof = code.empty();
            stack.clear();
            stack.push_back({0, ""});
            pending.clear();
            defType.fill(3);
            procedureType = "MAIN";
            suppressLeadingDefType = false;
            pendingStaticProcedurePrefix = false;
            return true;
        }

        virtual int32_t GetProcedureArgStride() const {
            return isPds71 ? 8 : 6;
        }

        virtual int32_t NormalizeSymbolOffset(int32_t symOffset) const {
            return symOffset;
        }

        virtual bool UseCurrentDefTypeAtProcedureStart() const {
            return false;
        }

        virtual bool ShouldInsertBlankLineBetweenProcedureBlocks() const {
            return false;
        }

        virtual bool ShouldAppendTrailingNewline() const {
            return false;
        }

        virtual bool ShouldParenthesizeZeroArgProcedureDefinitions() const {
            return false;
        }

        virtual bool HasLocalSymbolTables() const {
            return true;
        }

        void MaybePrefixStaticProcedureLine(std::string &lineOut, std::string &lineTrim) {
            if (!pendingStaticProcedurePrefix) {
                return;
            }
            if (!QBX::String::BeginsWith(lineTrim, (std::string(Keyword::K_SUB) + " ")) &&
                !QBX::String::BeginsWith(lineTrim, (std::string(Keyword::K_FUNCTION) + " ")) &&
                !QBX::String::BeginsWith(lineTrim, (std::string(Keyword::K_DEF) + " "))) {
                return;
            }

            const std::size_t indentLen = lineOut.size() - lineTrim.size();
            lineOut.insert(indentLen, (std::string(Keyword::K_STATIC) + " "));
            lineTrim = (std::string(Keyword::K_STATIC) + " ") + lineTrim;
            pendingStaticProcedurePrefix = false;
        }

        int32_t GetSymbolId(const std::string &name) {
            int32_t n = 0;
            if (QBX::String::ParseInt32(name, n)) {
                return n;
            }

            auto it = symbols.find(name);
            if (it != symbols.end()) {
                return it->second;
            }

            int32_t next = 1024 + static_cast<int32_t>(symbols.size());
            symbols.insert({name, next});
            return next;
        }

        static std::vector<std::string> SplitOutsideBraces(const std::string &text, char sep) {
            std::vector<std::string> out;
            std::string cur;
            int depth = 0;
            for (char c : text) {
                if (c == '{') {
                    ++depth;
                    cur.push_back(c);
                    continue;
                }
                if (c == '}') {
                    if (depth > 0) {
                        --depth;
                    }
                    cur.push_back(c);
                    continue;
                }
                if (c == sep && depth == 0) {
                    out.push_back(cur);
                    cur.clear();
                    continue;
                }
                cur.push_back(c);
            }
            out.push_back(cur);
            return out;
        }

        void LoadParseRules() {
            parseRules.clear();
            symbols.clear();

            std::string defaultRuleId;
            std::size_t idx = 0;

            auto readItem = [&](std::string &value) -> bool {
                if (idx >= QuickBinaryParseRules.size()) {
                    return false;
                }
                value = std::string(QuickBinaryParseRules[idx++]);
                return true;
            };

            int32_t tokenId = 0;
            int32_t tokenLen = 0;
            std::string item;

            while (readItem(item)) {
                if (item == ".") {
                    break;
                }
                if (QBX::String::BeginsWith(item, ".default")) {
                    defaultRuleId = item.substr(8);
                    const std::size_t dfFirst = defaultRuleId.find_first_not_of(" \t");
                    defaultRuleId = (dfFirst == std::string::npos) ? "" : defaultRuleId.substr(dfFirst);
                    continue;
                }

                int32_t maybeToken = 0;
                bool hasNewToken = QBX::String::ParseInt32(item, maybeToken);
                if (hasNewToken) {
                    tokenId = maybeToken;
                    std::string lenOrRule;
                    if (!readItem(lenOrRule)) {
                        break;
                    }
                    int32_t maybeLen = 0;
                    if (QBX::String::ParseInt32(lenOrRule, maybeLen)) {
                        tokenLen = maybeLen;
                        if (!readItem(item)) {
                            break;
                        }
                    } else if (lenOrRule == "*") {
                        tokenLen = -1;
                        if (!readItem(item)) {
                            break;
                        }
                    } else {
                        tokenLen = 0;
                        item = lenOrRule;
                    }
                }

                RuleBucket &bucket = parseRules[tokenId];
                if (bucket.rules.empty()) {
                    bucket.tokenLen = tokenLen;
                }

                std::vector<std::string> variants = SplitOutsideBraces(item, '|');
                std::string inheritedLhs;
                for (std::size_t i = 0; i < variants.size(); ++i) {
                    std::string variant = variants[i];
                    std::size_t lhsPos = variant.find("::=");
                    std::string lhs;
                    if (lhsPos != std::string::npos) {
                        lhs = variant.substr(0, lhsPos);
                        inheritedLhs = lhs;
                    } else if (!inheritedLhs.empty()) {
                        lhs = inheritedLhs;
                        variant = lhs + "::=" + variant;
                    } else if (!defaultRuleId.empty()) {
                        lhs = defaultRuleId;
                        variant = lhs + "::=" + variant;
                    }

                    int32_t ruleId = tokenId;
                    if (!lhs.empty()) {
                        ruleId = GetSymbolId(lhs);
                    }
                    bucket.rules.push_back({ruleId, variant});
                }
            }
        }

        int32_t StackPeekId(int32_t offset) const {
            const std::size_t sp = stack.size() - 1;
            if (offset < 0 || static_cast<std::size_t>(offset) >= sp) {
                return -1;
            }
            const std::size_t idx = stack.size() - 1 - static_cast<std::size_t>(offset);
            return stack[idx].first;
        }

        std::string StackPeekText(int32_t offset) const {
            const std::size_t sp = stack.size() - 1;
            if (offset < 0 || static_cast<std::size_t>(offset) >= sp) {
                return "";
            }
            const std::size_t idx = stack.size() - 1 - static_cast<std::size_t>(offset);
            return stack[idx].second;
        }

        static uint16_t ReadU16(const std::string &blob, std::size_t pos) {
            if (pos + 1 >= blob.size()) {
                return 0;
            }
            return static_cast<uint16_t>(static_cast<uint8_t>(blob[pos]) | (static_cast<uint16_t>(static_cast<uint8_t>(blob[pos + 1])) << 8));
        }

        int32_t FetchInt(int32_t offset) const {
            const std::size_t p = 2 + static_cast<std::size_t>(offset);
            return static_cast<int16_t>(ReadU16(token, p));
        }

        int32_t FetchIntAsLong(int32_t offset) const {
            const std::size_t p = 2 + static_cast<std::size_t>(offset);
            return static_cast<int32_t>(ReadU16(token, p));
        }

        int32_t FetchLng(int32_t offset) const {
            const std::size_t p = 2 + static_cast<std::size_t>(offset);
            if (p + 3 >= token.size()) {
                return -1;
            }
            uint32_t value = static_cast<uint32_t>(static_cast<uint8_t>(token[p]));
            value |= static_cast<uint32_t>(static_cast<uint8_t>(token[p + 1])) << 8;
            value |= static_cast<uint32_t>(static_cast<uint8_t>(token[p + 2])) << 16;
            value |= static_cast<uint32_t>(static_cast<uint8_t>(token[p + 3])) << 24;
            return static_cast<int32_t>(value);
        }

        std::string FetchRaw(int32_t offset) const {
            const std::size_t p = 2 + static_cast<std::size_t>(offset);
            if (p >= token.size()) {
                return "";
            }
            return token.substr(p);
        }

        std::string GetId(int32_t symOffset) const {
            const int32_t normalizedOffset = NormalizeSymbolOffset(symOffset);
            const int32_t u = normalizedOffset & 0xFFFF;
            if (u == 0xFFFF) {
                return "0";
            }

            // In QBasic 1.1 (magic 2300), local variable names are completely discarded from the binary.
            // Vbdos1QuickBinaryPlugin overrides NormalizeSymbolOffset to return symOffset unmodified
            // for local variables (symOffset < 0x60). To avoid reading out-of-bounds junk strings from
            // the global symbol table (like MakeCityScape or seU...$$$), we must auto-generate a unique
            // generic name. QBasic IDE decompiles these to A, B, A$, etc. We use LVAR_<offset>.
            if (!HasLocalSymbolTables() && normalizedOffset == symOffset && symOffset >= 0 && symOffset < 0x60) {
                return "LVAR_" + std::to_string(symOffset);
            }

            if (u < 0 || static_cast<std::size_t>(u + 4) > symtbl.size() * 2) {
                return "QB45_SYMBOL_ERR";
            }

            std::vector<uint8_t> bytes;
            bytes.reserve(symtbl.size() * 2);
            for (int16_t w : symtbl) {
                const uint16_t uw = static_cast<uint16_t>(w);
                bytes.push_back(static_cast<uint8_t>(uw & 0xFF));
                bytes.push_back(static_cast<uint8_t>((uw >> 8) & 0xFF));
            }

            const std::size_t pos = static_cast<std::size_t>(u);
            if (pos + 4 > bytes.size()) {
                return "QB45_SYMBOL_ERR";
            }
            const uint8_t flags = bytes[pos + 2];
            if ((flags & 2) != 0) {
                if (pos + 6 > bytes.size()) {
                    return "0";
                }
                const uint16_t line = static_cast<uint16_t>(bytes[pos + 4] | (static_cast<uint16_t>(bytes[pos + 5]) << 8));
                return std::to_string(static_cast<uint32_t>(line));
            }

            const uint8_t len = bytes[pos + 3];
            if (pos + 4 + len > bytes.size()) {
                return "QB45_SYMBOL_ERR";
            }
            return std::string(reinterpret_cast<const char *>(&bytes[pos + 4]), reinterpret_cast<const char *>(&bytes[pos + 4 + len]));
        }

        std::string GetTypeSuffix(int32_t typeId) const {
            switch (typeId & 0xFFFF) {
            case 1:
                return "%";
            case 2:
                return "&";
            case 3:
                return "!";
            case 4:
                return "#";
            case 5:
                return "$";
            case 6:
                // PDS 7.1 shifted the string type code from 5 to 6.
                return "$";
            case 7:
                // VBDOS 1.0 shifted the string type code again from 6 to 7.
                return "$";
            default:
                return "";
            }
        }

        std::string GetTypeAbbr(int32_t typeId) const {
            switch (typeId & 0xFFFF) {
            case 1:
                return "INT";
            case 2:
                return "LNG";
            case 3:
                return "SNG";
            case 4:
                return "DBL";
            case 5:
            case 6:
            case 7:
                return "STR";
            default:
                return KeywordName(TokenKind::KwAny);
            }
        }

        std::string GetTypeName(int32_t typeId) const {
            switch (typeId & 0xFFFF) {
            case 0:
                return KeywordName(TokenKind::KwAny);
            case 1:
                return KeywordName(TokenKind::KwInteger);
            case 2:
                return KeywordName(TokenKind::KwLong);
            case 3:
                return KeywordName(TokenKind::KwSingle);
            case 4:
                return KeywordName(TokenKind::KwDouble);
            case 5:
            case 6:
            case 7:
                return KeywordName(TokenKind::KwString);
            default:
                return GetId(typeId);
            }
        }

        std::string FetchLiteralInt(int32_t offset, int32_t radix) const {
            const int32_t value = FetchInt(offset);
            if (radix == 16) {
                std::ostringstream os;
                os << "&H" << std::uppercase << std::hex << static_cast<uint16_t>(value);
                return os.str();
            }
            if (radix == 8) {
                std::ostringstream os;
                os << "&O" << std::oct << static_cast<uint16_t>(value);
                return os.str();
            }
            return std::to_string(value);
        }

        std::string FetchLiteralLng(int32_t offset, int32_t radix) const {
            const int32_t value = FetchLng(offset);
            std::string out;
            if (radix == 16) {
                std::ostringstream os;
                os << "&H" << std::uppercase << std::hex << static_cast<uint32_t>(value);
                out = os.str();
            } else if (radix == 8) {
                std::ostringstream os;
                os << "&O" << std::oct << static_cast<uint32_t>(value);
                out = os.str();
            } else {
                out = std::to_string(value);
            }
            if (value < 65536) {
                out += "&";
            }
            return out;
        }

        std::string FetchLiteralSng(int32_t offset) const {
            const std::size_t p = 2 + static_cast<std::size_t>(offset);
            if (p + 3 >= token.size()) {
                return "0";
            }
            float value = 0.0f;
            std::memcpy(&value, token.data() + p, sizeof(float));

            // Use BASIC-compatible formatting: up to 7 significant digits, no
            // trailing zeros, always produce a decimal point when fractional.
            char buf[64];
            std::snprintf(buf, sizeof(buf), "%.7g", static_cast<double>(value));
            std::string out(buf);

            // QB/QBX strips the leading zero before the decimal point.
            if (QBX::String::BeginsWith(out, "0.")) {
                out.erase(0, 1);
            } else if (QBX::String::BeginsWith(out, "-0.")) {
                out.erase(1, 1);
            }
            return out;
        }

        std::string FetchLiteralDbl(int32_t offset) const {
            const std::size_t p = 2 + static_cast<std::size_t>(offset);
            if (p + 7 >= token.size()) {
                return "0#";
            }
            double value = 0.0;
            std::memcpy(&value, token.data() + p, sizeof(double));

            // Use full double precision (up to 15 significant digits).
            char buf[64];
            std::snprintf(buf, sizeof(buf), "%.15g", value);
            std::string out(buf);

            // QB/QBX strips the leading zero before the decimal point.
            if (QBX::String::BeginsWith(out, "0.")) {
                out.erase(0, 1);
            } else if (QBX::String::BeginsWith(out, "-0.")) {
                out.erase(1, 1);
            }

            // Always append '#' suffix for double-precision literals.
            // QB stores these as 8-byte IEEE doubles; the suffix distinguishes
            // them from single-precision literals in the source.
            out += "#";
            return out;
        }

        std::string FetchBlockName(int32_t dp) const {
            const int32_t id = FetchInt(dp);
            if (id == -1) {
                return "";
            }
            return " /" + GetId(id) + "/";
        }

        std::string SubstDefxxx() {
            int32_t alphaMask = FetchLng(2);
            const int32_t defTypeCode = std::max(0, std::min(5, alphaMask & 7));
            std::string out = KeywordName(TokenKind::KwDef) + GetTypeAbbr(defTypeCode) + " ";

            alphaMask /= 2;
            int32_t initialLetter = 0;
            bool emitted = false;

            for (int32_t i = 0; i <= 26; ++i) {
                const bool bitSet = (alphaMask & 0x40000000) != 0;
                alphaMask &= 0x3FFFFFE0;
                alphaMask *= 2;

                if (i < 26 && bitSet) {
                    defType[static_cast<std::size_t>(i + 1)] = defTypeCode;
                }

                if (bitSet && initialLetter == 0) {
                    initialLetter = i + 65;
                } else if (initialLetter != 0 && !bitSet) {
                    if (emitted) {
                        out += ", ";
                    }
                    out.push_back(static_cast<char>(initialLetter));
                    const int32_t range = i + 65 - initialLetter;
                    if (range > 1) {
                        out += "-";
                        out.push_back(static_cast<char>(i + 64));
                    }
                    emitted = true;
                    initialLetter = 0;
                }
            }

            return out;
        }

        void ApplyDefTypeFromToken(std::array<int32_t, 27> &target) {
            int32_t alphaMask = FetchLng(2);
            const int32_t defType = std::max(0, std::min(5, alphaMask & 7));

            alphaMask /= 2;
            for (int32_t i = 0; i <= 26; ++i) {
                const bool bitSet = (alphaMask & 0x40000000) != 0;
                alphaMask &= 0x3FFFFFE0;
                alphaMask *= 2;

                if (i < 26 && bitSet) {
                    target[static_cast<std::size_t>(i + 1)] = defType;
                }
            }
        }

        void ProcessProcedureDefTypeAtModuleStart() {
            // QB45BIN starts each procedure with implicit SINGLE defaults,
            // consumes any leading DEFTYPE tokens, then emits only the
            // differences from the active defaults.
            std::array<int32_t, 27> procDefType{};
            if (UseCurrentDefTypeAtProcedureStart()) {
                procDefType = defType;
            } else {
                procDefType.fill(3);
            }

            // Mirror QB45BIN ProcessProcDefType: while look-ahead is newline,
            // consume newline; if next token is not DEFTYPE, unread newline.
            while (ip < code.size()) {
                const uint16_t lookAheadWord = static_cast<uint16_t>(code[ip]);
                const int32_t lookAhead = static_cast<int32_t>(lookAheadWord & 0x03FF);
                if (lookAhead != 0x000) {
                    break;
                }

                if (!ReadToken()) {
                    break;
                }

                if (ip >= code.size()) {
                    break;
                }
                const uint16_t nextWord = static_cast<uint16_t>(code[ip]);
                const int32_t nextPcode = static_cast<int32_t>(nextWord & 0x03FF);
                if (nextPcode != 0x01B) {
                    if (ip > 0) {
                        --ip;
                    }
                    break;
                }

                if (!ReadToken()) {
                    break;
                }
                ApplyDefTypeFromToken(procDefType);
            }

            for (int32_t i = 1; i <= 5; ++i) {
                std::string out;
                int32_t initialLetter = 0;
                bool anythingOutput = false;

                for (int32_t j = 1; j <= 27; ++j) {
                    bool bitSet = false;
                    if (j < 27) {
                        bitSet = (procDefType[static_cast<std::size_t>(j)] == i) && (defType[static_cast<std::size_t>(j)] != i);
                    }

                    if (bitSet && initialLetter == 0) {
                        initialLetter = j + 64;
                    } else if (initialLetter != 0 && !bitSet) {
                        if (anythingOutput) {
                            out += ", ";
                        }

                        out.push_back(static_cast<char>(initialLetter));
                        const int32_t range = j + 64 - initialLetter;
                        if (range > 1) {
                            out += "-";
                            out.push_back(static_cast<char>(j + 63));
                        }

                        anythingOutput = true;
                        initialLetter = 0;
                    }
                }

                if (anythingOutput) {
                    stack[0].second += "\r\x01";
                    stack[0].second += KeywordName(TokenKind::KwDef) + GetTypeAbbr(i) + " " + out;
                }
            }

            defType = procDefType;
        }

        std::string ParseProcDecl(int32_t dp, bool parenthesis) {
            std::string id = GetId(FetchInt(dp + 0));
            const int32_t flags = FetchIntAsLong(dp + 2);
            const int32_t argc = FetchIntAsLong(dp + 4);

            const int32_t lenAlias = (flags / 0x400) & 0x1F;
            std::string ts;
            if ((flags & 0x80) != 0) {
                ts = GetTypeSuffix(flags & 7);
            }

            const int32_t procType = (flags & 0x300) / 256;
            if (procType == 1) {
                id = (std::string(Keyword::K_SUB) + " ") + id + ts;
                procedureType = KeywordName(TokenKind::KwSub);
            } else if (procType == 2) {
                id = (std::string(Keyword::K_FUNCTION) + " ") + id + ts;
                procedureType = KeywordName(TokenKind::KwFunction);
            } else if (procType == 3) {
                id = (std::string(Keyword::K_DEF) + " ") + id + ts;
                procedureType = KeywordName(TokenKind::KwDef);
            }

            std::string args;
            for (int32_t argI = 1; argI <= argc; ++argI) {
                // PDS 7.1 pads each argument record from 6 to 8 bytes; QB45 uses 6.
                // The fixed header (proc_id + flags + argc) is always 6 bytes; only
                // the per-arg stride changes.
                const int32_t argStride = GetProcedureArgStride();
                const int32_t argBase = dp + 6 + (argI - 1) * argStride;
                std::string argName = GetId(FetchInt(argBase + 0));
                const int32_t argFlags = FetchInt(argBase + 2);
                const int32_t argType = FetchInt(argBase + 4);

                if ((argFlags & 0x200) != 0) {
                    argName += GetTypeSuffix(argType);
                }
                if ((argFlags & 0x400) != 0) {
                    argName += "()";
                }
                if ((argFlags & 0x800) != 0) {
                    argName = (std::string(Keyword::K_SEG) + " ") + argName;
                }
                if ((argFlags & 0x1000) != 0) {
                    argName = (std::string(Keyword::K_BYVAL) + " ") + argName;
                }
                if ((argFlags & 0x2000) != 0) {
                    argName += " AS " + GetTypeName(argType);
                }

                if (!args.empty()) {
                    args += ", ";
                }
                args += argName;
            }

            if (parenthesis || !args.empty() || (ShouldParenthesizeZeroArgProcedureDefinitions() && argc == 0 && (pcode == 0x58 || pcode == 0x76))) {
                args = " (" + args + ")";
            }

            if ((flags & 0x8000) != 0) {
                id += " CDECL";
            }

            if (lenAlias > 0) {
                const int32_t argStride = GetProcedureArgStride();
                const int32_t aliasPos = dp + 6 + argc * argStride;
                std::string alias = FetchRaw(aliasPos);
                if (static_cast<std::size_t>(lenAlias) < alias.size()) {
                    alias.resize(static_cast<std::size_t>(lenAlias));
                }
                if (!alias.empty()) {
                    id += " ALIAS " + alias;
                }
            }

            return id + args;
        }

        std::string GetTaggedItem(const std::string &tag, int32_t dp) {
            const std::string lower = QBX::String::ToLower(tag);
            if (lower == "id") {
                return GetId(FetchInt(dp));
            }
            if (lower == "id+") {
                return GetId(FetchInt(dp)) + GetTypeSuffix(hparam);
            }
            if (lower == "type") {
                return GetTypeName(FetchInt(dp));
            }
            if (lower == "proctype") {
                return procedureType;
            }
            if (lower == "defxxx") {
                return SubstDefxxx();
            }
            if (lower == "raw") {
                return FetchRaw(dp);
            }
            if (lower == "qstr") {
                return std::string("\"") + FetchRaw(dp) + "\"";
            }
            if (lower == "cstr") {
                std::string s = FetchRaw(dp);
                const std::size_t nul = s.find('\0');
                if (nul != std::string::npos) {
                    s.resize(nul);
                }
                return s;
            }
            if (lower == "int") {
                return FetchLiteralInt(dp, 10);
            }
            if (lower == "int&h") {
                return FetchLiteralInt(dp, 16);
            }
            if (lower == "int&o") {
                return FetchLiteralInt(dp, 8);
            }
            if (lower == "lng") {
                return FetchLiteralLng(dp, 10);
            }
            if (lower == "lng&h") {
                return FetchLiteralLng(dp, 16);
            }
            if (lower == "lng&o") {
                return FetchLiteralLng(dp, 8);
            }
            if (lower == "sng") {
                return FetchLiteralSng(dp);
            }
            if (lower == "dbl") {
                return FetchLiteralDbl(dp);
            }
            if (lower == "tabh") {
                const int32_t n = hparam & 0xFFFF;
                return std::string("\r\0", 2) + static_cast<char>(n & 0xFF) + static_cast<char>((n >> 8) & 0xFF);
            }
            if (lower == "tabi") {
                const int32_t n = FetchInt(dp) & 0xFFFF;
                return std::string("\r\0", 2) + static_cast<char>(n & 0xFF) + static_cast<char>((n >> 8) & 0xFF);
            }
            if (lower == "indent") {
                const int32_t nSpaces = FetchInt(dp) & 0xFFFF;
                // QuickBASIC/PDS canonical output uses 8-column tab stops.
                const int32_t nTabs = nSpaces / 8;
                const int32_t nExtra = nSpaces % 8;
                return std::string(static_cast<std::size_t>(nTabs), '\t') + std::string(static_cast<std::size_t>(nExtra), ' ');
            }
            if (lower == "newline") {
                return std::string("\r\x01");
            }
            if (lower == "newline-include") {
                return std::string("\r\x02");
            }
            if (lower == "label") {
                std::string id = GetId(FetchInt(dp));
                if (!id.empty() && QBX::String::IsDecimalDigit(id[0])) {
                    return id + " ";
                }
                return id + ":";
            }
            if (lower == "hprm") {
                return std::to_string(hparam);
            }
            if (lower == "nul") {
                return "";
            }
            if (lower == "type-abbr") {
                return GetTypeAbbr(hparam);
            }
            if (lower == "blockname") {
                return FetchBlockName(dp);
            }
            if (lower == "call") {
                return ParseCall(false);
            }
            if (lower == "call()") {
                return ParseCall(true);
            }
            if (lower == "procdecl") {
                return ParseProcDecl(dp, false);
            }
            if (lower == "procdecl()") {
                return ParseProcDecl(dp, true);
            }
            if (lower == "erase-args") {
                return ParseEraseArgs();
            }
            if (lower == "varargs") {
                return ParseVarArgs();
            }
            if (lower == "id-list") {
                return FetchIdList(dp);
            }
            if (lower == "open-args") {
                return SubstOpen();
            }
            if (lower == "line-args") {
                return SubstLine();
            }
            if (lower == "circle-args") {
                return SubstCircle();
            }
            if (lower == "lock-args") {
                return SubstLock();
            }
            if (lower == "keymode") {
                return SubstKey();
            }
            if (lower == "action-verb") {
                return SubstVerb();
            }
            if (lower == "input-args") {
                return SubstInput();
            }
            if (lower == "id(expr)") {
                return ParseArrayExpr();
            }
            if (lower == "id(decl)") {
                return ParseArrayDecl();
            }
            if (lower == "thaddr") {
                return "";
            }
            return "";
        }

        std::string FetchIdList(int32_t dp) {
            std::string out;
            for (std::size_t p = 2 + static_cast<std::size_t>(dp); p + 1 < token.size(); p += 2) {
                int16_t id = static_cast<int16_t>(ReadU16(token, p));
                if (!out.empty()) {
                    out += ", ";
                }
                out += GetId(id);
            }
            return out;
        }

        std::string ParseArrayExpr() {
            const int32_t n = FetchInt(0);
            std::string id = GetId(FetchInt(2)) + GetTypeSuffix(hparam);
            // QB45BIN: when next token is REDIM (0x1C), parse as declaration form.
            if (ip < code.size()) {
                const uint16_t nextWord = static_cast<uint16_t>(code[ip]);
                const int32_t lookAhead = static_cast<int32_t>(nextWord & 0x03FF);
                if (lookAhead == 0x1C) {
                    return ParseArrayDecl();
                }
            }
            if ((n & 0x8000) != 0) {
                return id;
            }
            // Return {N} tag strings (not text) so ExecuteRule processes them
            // as proper StackABS references and updates finalSp correctly.
            std::string idx;
            int32_t argC = 0;
            for (int32_t i = n - 1; i >= 0; --i) {
                if (i != 0) {
                    idx = ", {" + std::to_string(argC) + "}" + idx;
                } else {
                    idx = "{" + std::to_string(argC) + "}" + idx;
                }
                ++argC;
            }
            return id + "(" + idx + ")";
        }

        std::string ParseArrayDecl() {
            const int32_t nElmts = FetchInt(0);
            std::string id = GetId(FetchInt(2)) + GetTypeSuffix(hparam);

            const int32_t ruleAsTypeId = GetSymbolId("astype");
            const int32_t ruleDeclId = GetSymbolId("decl");
            const int32_t ruleDeclsId = GetSymbolId("decls");

            int32_t argC = 0;
            std::string asType;
            if (StackPeekId(0) == ruleAsTypeId) {
                argC = 1;
                asType = " {0}";
            }

            // Return {N} tag strings (not text) so ExecuteRule processes them
            // as proper StackABS references and updates finalSp correctly.
            std::string indices;
            int32_t remaining = nElmts;
            while (remaining > 0) {
                --remaining;
                indices = "{" + std::to_string(argC) + "}" + indices;
                ++argC;

                if ((remaining & 1) != 0) {
                    if (StackPeekId(argC) != 0x18) {
                        indices = " TO " + indices;
                    }
                } else if (remaining != 0) {
                    indices = ", " + indices;
                }
            }

            if (!indices.empty()) {
                indices = "(" + indices + ")";
            }

            if (StackPeekId(argC) == ruleDeclsId) {
                return "{" + std::to_string(argC) + "}, " + id + indices + asType;
            }
            if (StackPeekId(argC) == ruleDeclId) {
                return "{" + std::to_string(argC) + "} " + id + indices + asType;
            }
            return id + indices + asType;
        }

        std::string ParseCall(bool withParens) {
            const int32_t argc = FetchInt(0);
            // Return {N} tag strings (not text) so ExecuteRule processes them
            // as proper StackABS references and updates finalSp correctly.
            std::string args;
            for (int32_t i = 0; i < argc; ++i) {
                if (!args.empty()) {
                    args = ", " + args;
                }
                args = "{" + std::to_string(i) + "}" + args;
            }
            if (args.empty()) {
                return "";
            }
            return withParens ? ("(" + args + ")") : (" " + args);
        }

        std::string ParseVarArgs() {
            const int32_t argc = FetchInt(0);
            const int32_t nulArgId = GetSymbolId("nularg");
            // Return {N} tag strings (not text) matching QB45BIN.bas STAG() logic,
            // so ExecuteRule re-processes them as proper StackABS references and
            // updates finalSp correctly, consuming the vararg stack items.
            std::string out;
            for (int32_t i = 0; i < argc; ++i) {
                if (StackPeekId(i) != nulArgId) {
                    out = ", " + out; // prepend separator for non-nul args
                }
                out = "{" + std::to_string(i) + "}" + out; // always prepend {N}
            }
            // trim trailing commas/spaces
            const std::size_t last = out.find_last_not_of(" ,");
            if (last != std::string::npos) {
                out = out.substr(0, last + 1);
            } else {
                out.clear();
            }
            if (!out.empty()) {
                out = " " + out;
            }
            return out;
        }

        // ERASE has no inline payload; the number of arrays to erase is
        // encoded in hparam (argc = hparam + 1). The array names are on the
        // stack.
        std::string ParseEraseArgs() {
            const int32_t argc = hparam + 1;
            std::string out;
            for (int32_t i = argc - 1; i >= 0; --i) {
                if (!out.empty()) {
                    out += ", ";
                }
                out += "{" + std::to_string(i) + "}";
            }
            if (!out.empty()) {
                out = " " + out;
            }
            return out;
        }

        std::string SubstInput() {
            const uint8_t flags = token.size() > 2 ? static_cast<uint8_t>(token[2]) : 0;
            std::string out;
            if ((flags & 0x2) != 0) {
                out = "; ";
            }
            if ((flags & 0x4) != 0) {
                out += "{$+0}";
                // QB45BIN: prompt separator is ',' when fComma is set, otherwise ';'
                out.push_back(((flags & 0x1) != 0) ? ',' : ';');
            }
            return out;
        }

        std::string SubstKey() {
            const int32_t v = FetchInt(0);
            if (v == 1) {
                return KeywordName(TokenKind::KwOn);
            }
            if (v == 2) {
                return "LIST";
            }
            return "OFF";
        }

        std::string SubstVerb() {
            static const char *verbs[] = {KeywordName(TokenKind::KwOr), KeywordName(TokenKind::KwAnd), KeywordName(TokenKind::KwPreset),
                                          KeywordName(TokenKind::KwPset), KeywordName(TokenKind::KwXor)};
            int32_t v = FetchInt(0);
            if (v < 0) {
                v = 0;
            }
            if (v > 4) {
                v = 4;
            }
            return verbs[v];
        }

        std::string SubstCircle() {
            const int32_t firstCoordId = GetSymbolId("1st-coord");
            int32_t startOffset = -1;
            for (std::size_t i = 0; i < stack.size(); ++i) {
                if (StackPeekId(static_cast<int32_t>(i)) == firstCoordId) {
                    startOffset = static_cast<int32_t>(i);
                    break;
                }
            }
            if (startOffset == -1) {
                return "";
            }

            std::string out = "{" + std::to_string(startOffset) + "}";
            for (int32_t i = startOffset - 1; i >= 0; --i) {
                out += ", {" + std::to_string(i) + "}";
            }
            return out;
        }

        std::string SubstLock() {
            const int32_t flags = FetchIntAsLong(0);
            if ((flags & 2) == 0) {
                return "{0}";
            }
            const int32_t mode = (flags >> 14) & 0x3;
            if (mode == 0) {
                return "{2}, {1} TO {0}";
            }
            if (mode == 1) {
                return "{2}, TO {0}";
            }
            return "{1}, {0}";
        }

        std::string SubstOpen() {
            const int32_t flags = FetchIntAsLong(0);
            std::string forMode;
            switch (flags & 0x3F) {
            case 0x1:
                forMode = "FOR INPUT";
                break;
            case 0x2:
                forMode = "FOR OUTPUT";
                break;
            case 0x4:
                forMode = "FOR RANDOM";
                break;
            case 0x8:
                forMode = "FOR APPEND";
                break;
            case 0x20:
                forMode = "FOR BINARY";
                break;
            }
            std::string access;
            switch ((flags >> 8) & 0x3) {
            case 1:
                access = "ACCESS READ";
                break;
            case 2:
                access = "ACCESS WRITE";
                break;
            case 3:
                access = "ACCESS READ WRITE";
                break;
            }
            std::string lock;
            switch ((flags >> 12) & 0x7) {
            case 1:
                lock = "LOCK READ WRITE";
                break;
            case 2:
                lock = "LOCK WRITE";
                break;
            case 3:
                lock = "LOCK READ";
                break;
            case 4:
                lock = KeywordName(TokenKind::KwShared);
                break;
            }
            std::string out = forMode;
            if (!out.empty() && !access.empty()) {
                out += " ";
            }
            out += access;
            if (!out.empty() && !lock.empty()) {
                out += " ";
            }
            out += lock;
            return out;
        }

        std::string SubstLine() {
            const int32_t flags = FetchIntAsLong(0) & 3;
            std::string bf;
            if (flags == 1) {
                bf = "B";
            } else if (flags == 2) {
                bf = "BF";
            }

            if (stack.size() <= 1)
                return "";

            int32_t numArgs = 0;
            if (stack.back().first == 0x083 || stack.back().first == 0x084) {
                numArgs = 2; // [1st-coord or nularg], [2nd-coord]
            } else {
                numArgs = 3; // [1st-coord or nularg], [2nd-coord], [color]
            }
            numArgs = std::min(numArgs, static_cast<int32_t>(stack.size()) - 1);
            if (numArgs <= 0)
                return "";

            std::size_t firstCoordIdx = stack.size() - numArgs;
            bool has1stCoord = (stack[firstCoordIdx].first == GetSymbolId("1st-coord"));
            bool hasNulArg = (stack[firstCoordIdx].first == GetSymbolId("nularg"));

            std::string base;
            if (numArgs == 1) {
                base = "{0}";
            } else if (numArgs == 2) {
                if (has1stCoord || hasNulArg) {
                    base = "{1}{0}";
                } else {
                    base = "{1}, {0}";
                }
            } else {
                if (has1stCoord || hasNulArg) {
                    base = "{2}{1}, {0}";
                } else {
                    base = "{2}, {1}, {0}";
                }
            }

            if (!bf.empty()) {
                if (numArgs == 3) {
                    base += ", " + bf;
                } else {
                    base += ", , " + bf;
                }
            }
            return base;
        }

        bool TokenizeTag(std::string tag, int32_t &tagType, int32_t &tagParam, std::string &tagName) {
            tagType = 4; // abs stack default
            tagParam = 0;

            std::size_t prefixLen = 0;
            const std::size_t colon = tag.find(':');
            std::string param = (colon == std::string::npos) ? tag : tag.substr(colon + 1);
            param.erase(param.begin(),
                        std::find_if(param.begin(), param.end(), [](char c) { return !QBX::String::IsWhitespace(c) && !QBX::String::IsNewline(c); }));

            if (!param.empty() && param[0] == '$') {
                tagType = 3; // rel stack
                int32_t v = 0;
                if (QBX::String::ParseInt32(param.substr(1), v)) {
                    tagParam = v;
                    prefixLen = (colon == std::string::npos) ? 0 : colon;
                } else {
                    prefixLen = tag.size();
                }
            } else {
                tagType = 4; // abs stack
                int32_t v = 0;
                if (QBX::String::ParseInt32(param, v)) {
                    tagParam = v;
                    prefixLen = (colon == std::string::npos) ? 0 : colon;
                } else {
                    prefixLen = tag.size();
                }
            }

            tag = tag.substr(0, prefixLen);
            const std::size_t first = tag.find_first_not_of(" \t");
            if (first == std::string::npos) {
                tag.clear();
            } else {
                const std::size_t last = tag.find_last_not_of(" \t");
                tag = tag.substr(first, last - first + 1);
            }

            if (QBX::String::BeginsWith(tag, "##")) {
                tagType = 1;
                tag = tag.substr(2);
            } else if (QBX::String::BeginsWith(tag, '#')) {
                tagType = 2;
                tag = tag.substr(1);
            }
            tagName = tag;
            return true;
        }

        bool ValidateStackTag(int32_t ruleId, const std::string &tagName, int32_t offset) {
            const std::size_t sp = stack.size() - 1;
            if (offset < 0 || static_cast<std::size_t>(offset) >= sp) {
                return tagName.empty();
            }

            if (tagName.empty()) {
                return true;
            }

            std::vector<std::string> opts = SplitOutsideBraces(tagName, '|');
            int32_t actual = StackPeekId(offset);
            for (const std::string &optRaw : opts) {
                std::string opt = optRaw;
                opt.erase(std::remove_if(opt.begin(), opt.end(), [](char c) { return QBX::String::IsWhitespace(c) || QBX::String::IsNewline(c); }), opt.end());
                if (opt == "*") {
                    return true;
                }
                if (opt == "self") {
                    if (actual == ruleId) {
                        return true;
                    }
                    continue;
                }
                int32_t id = 0;
                if (!QBX::String::ParseInt32(opt, id)) {
                    id = GetSymbolId(opt);
                }
                if (actual == id) {
                    return true;
                }
            }
            return false;
        }

        bool ExecuteRule(int32_t ruleId, const std::string &ruleText) {
            std::string text = ruleText;
            std::size_t pos = 0;
            std::string out;
            std::size_t initialSp = stack.size() - 1;
            std::size_t finalSp = stack.size() - 1;

            if (!text.empty() && text[0] == '.') {
                FlushStack();
                text.erase(text.begin());
            }

            while (pos < text.size()) {
                std::size_t b = text.find('{', pos);
                if (b == std::string::npos) {
                    out += text.substr(pos);
                    break;
                }
                out += text.substr(pos, b - pos);
                std::size_t e = text.find('}', b + 1);
                if (e == std::string::npos) {
                    return false;
                }

                std::string tagExpr = text.substr(b + 1, e - b - 1);
                int32_t tagType = 0;
                int32_t tagParam = 0;
                std::string tagName;
                TokenizeTag(tagExpr, tagType, tagParam, tagName);

                if (tagType == 3) {
                    const uint32_t marker = 0;
                    const uint16_t tagLen = static_cast<uint16_t>(tagName.size());
                    out.append(reinterpret_cast<const char *>(&marker), sizeof(marker));
                    out.push_back(static_cast<char>(tagLen & 0xFF));
                    out.push_back(static_cast<char>((tagLen >> 8) & 0xFF));
                    out.push_back(static_cast<char>(tagParam & 0xFF));
                    out.push_back(static_cast<char>((tagParam >> 8) & 0xFF));
                    out += tagName;
                } else if (tagType == 4) {
                    if (!ValidateStackTag(ruleId, tagName, tagParam)) {
                        while (stack.size() > initialSp + 1) {
                            stack.pop_back();
                        }
                        return false;
                    }
                    out += StackPeekText(tagParam);
                    if (stack.size() > static_cast<std::size_t>(tagParam + 1)) {
                        const std::size_t newFinal = stack.size() - static_cast<std::size_t>(tagParam + 1) - 1;
                        finalSp = std::min(finalSp, newFinal);
                    }
                } else if (tagType == 2) {
                    out += GetTaggedItem(tagName, tagParam);
                } else {
                    text = text.substr(0, b) + GetTaggedItem(tagName, tagParam) + text.substr(e + 1);
                    pos = b;
                    continue;
                }

                pos = e + 1;
            }

            while (stack.size() > finalSp + 1) {
                stack.pop_back();
            }

            const std::string marker(4, '\0');
            std::size_t mpos = 0;
            while ((mpos = out.find(marker, mpos)) != std::string::npos) {
                if (mpos + 8 > out.size()) {
                    break;
                }
                const uint16_t tagLen =
                    static_cast<uint16_t>(static_cast<uint8_t>(out[mpos + 4]) | (static_cast<uint16_t>(static_cast<uint8_t>(out[mpos + 5])) << 8));
                const int32_t relParam =
                    static_cast<int32_t>(static_cast<uint8_t>(out[mpos + 6]) | (static_cast<uint16_t>(static_cast<uint8_t>(out[mpos + 7])) << 8));
                if (mpos + 8 + tagLen > out.size()) {
                    break;
                }
                const std::string relTag = out.substr(mpos + 8, tagLen);
                if (!ValidateStackTag(ruleId, relTag, relParam)) {
                    while (stack.size() > initialSp + 1) {
                        stack.pop_back();
                    }
                    return false;
                }

                const std::string repl = StackPeekText(relParam);
                out.replace(mpos, static_cast<std::size_t>(8) + tagLen, repl);

                if (stack.size() > static_cast<std::size_t>(relParam + 1)) {
                    const std::size_t newFinal = stack.size() - static_cast<std::size_t>(relParam + 1) - 1;
                    finalSp = std::min(finalSp, newFinal);
                }
                mpos += repl.size();
            }

            while (stack.size() > finalSp + 1) {
                stack.pop_back();
            }
            stack.push_back({ruleId, out});
            return true;
        }

        bool ReadToken() {
            if (ip >= code.size()) {
                return false;
            }

            const uint16_t w = static_cast<uint16_t>(code[ip]);
            pcode = static_cast<int32_t>(w & 0x03FF);
            hparam = static_cast<int32_t>((w >> 10) & 0x3F);

            auto it = parseRules.find(pcode);
            if (it == parseRules.end()) {
                auto isAsciiTextByte = [](uint8_t b) { return b == 9 || b == 32 || (b >= 33 && b <= 126); };

                // PDS 7.1 sources can occasionally contain inline raw text words in
                // places where QB45 has a parse rule. Recover by treating contiguous
                // ASCII words as literal text and resynchronize on the next token.
                const uint8_t lo = static_cast<uint8_t>(w & 0xFF);
                const uint8_t hi = static_cast<uint8_t>((w >> 8) & 0xFF);
                if (isAsciiTextByte(lo) && isAsciiTextByte(hi)) {
                    std::string rescued;
                    std::size_t scan = ip;
                    while (scan < code.size()) {
                        const uint16_t rw = static_cast<uint16_t>(code[scan]);
                        if (rw == 0) {
                            break;
                        }

                        const uint8_t rlo = static_cast<uint8_t>(rw & 0xFF);
                        const uint8_t rhi = static_cast<uint8_t>((rw >> 8) & 0xFF);
                        if (!isAsciiTextByte(rlo)) {
                            break;
                        }
                        rescued.push_back(static_cast<char>(rlo));

                        if (rhi == 0) {
                            ++scan;
                            break;
                        }
                        if (!isAsciiTextByte(rhi)) {
                            break;
                        }
                        rescued.push_back(static_cast<char>(rhi));
                        ++scan;
                    }

                    if (!rescued.empty()) {
                        stack[0].second += rescued;
                        ip = scan;
                        pcode = 9;
                        hparam = 0;
                        token.clear();
                        return true;
                    }
                }

                ++ip;
                token.clear();
                return true;
            }

            int32_t tokLen = it->second.tokenLen;
            std::size_t dataStartWord = ip + 1;
            if (tokLen < 0) {
                if (dataStartWord >= code.size()) {
                    return false;
                }
                tokLen = static_cast<int32_t>(static_cast<uint16_t>(code[dataStartWord]));
                ++dataStartWord;
            }

            token.clear();
            token.push_back(static_cast<char>(w & 0xFF));
            token.push_back(static_cast<char>((w >> 8) & 0xFF));
            const std::size_t words = (static_cast<std::size_t>(tokLen) + 1) / 2;
            for (std::size_t i = 0; i < words && dataStartWord + i < code.size(); ++i) {
                const uint16_t dw = static_cast<uint16_t>(code[dataStartWord + i]);
                token.push_back(static_cast<char>(dw & 0xFF));
                token.push_back(static_cast<char>((dw >> 8) & 0xFF));
            }
            token.resize(static_cast<std::size_t>(tokLen) + 2);

            ip = dataStartWord + words;
            return true;
        }

        void DefaultParseRule() {
            auto it = parseRules.find(pcode);
            if (it == parseRules.end()) {
                AppendUnsupportedTokenComment("missing-parse-rule");
                return;
            }
            for (const Rule &rule : it->second.rules) {
                std::string text = rule.text;
                std::size_t lhs = text.find("::=");
                if (lhs != std::string::npos) {
                    text = text.substr(lhs + 3);
                }
                if (ExecuteRule(rule.id, text)) {
                    if (pcode >= 0 && pcode <= 5) {
                        FlushStack();
                    }
                    return;
                }
            }

            AppendUnsupportedTokenComment("no-rule-matched");
        }

        void FlushStack() {
            for (std::size_t i = 1; i < stack.size(); ++i) {
                if (i > 1 && stack[i - 1].first == 172 && stack[i].first == 172) {
                    stack[0].second += ", " + stack[i].second.substr(6);
                } else {
                    stack[0].second += stack[i].second;
                }
            }
            stack.resize(1);
        }

        bool PostProcessLine(std::string &lineOut) {
            lineOut.clear();
            std::string &text = stack[0].second;
            std::string out;
            std::size_t pos = 0;
            bool ready = false;
            int32_t offsetFromNewline = 0;

            while (pos < text.size()) {
                std::size_t marker = text.find('\r', pos);
                if (marker == std::string::npos) {
                    out += text.substr(pos);
                    offsetFromNewline += static_cast<int32_t>(text.size() - pos);
                    pos = text.size();
                    break;
                }

                out += text.substr(pos, marker - pos);
                offsetFromNewline += static_cast<int32_t>(marker - pos);
                if (marker + 1 >= text.size()) {
                    pos = marker;
                    break;
                }
                unsigned char code = static_cast<unsigned char>(text[marker + 1]);
                if (code == 0 && marker + 3 < text.size()) {
                    int32_t n = static_cast<int32_t>(static_cast<uint16_t>(static_cast<unsigned char>(text[marker + 2]) |
                                                                           (static_cast<uint16_t>(static_cast<unsigned char>(text[marker + 3])) << 8)));
                    n -= offsetFromNewline;
                    if (n < 0) {
                        n = 1;
                    }
                    const int32_t nTabs = n / 8;
                    const int32_t nExtra = n % 8;
                    out.append(static_cast<std::size_t>(nTabs), '\t');
                    out.append(static_cast<std::size_t>(nExtra), ' ');
                    offsetFromNewline += n;
                    pos = marker + 4;
                    continue;
                }
                if (code == 1 || code == 2) {
                    ready = true;
                    offsetFromNewline = 0;
                    pos = marker + 2;
                    break;
                }
                if (marker + 2 < text.size()) {
                    out.append(static_cast<std::size_t>(code), text[marker + 2]);
                    offsetFromNewline += static_cast<int32_t>(code);
                    pos = marker + 3;
                } else {
                    pos = text.size();
                }
            }

            if (ready) {
                text = text.substr(pos);
            } else {
                text = out + text.substr(pos);
            }
            if (ready) {
                lineOut = out;
                const bool allSpace = !lineOut.empty() && std::all_of(lineOut.begin(), lineOut.end(),
                                                                      [](char c) { return QBX::String::IsWhitespace(c) || QBX::String::IsNewline(c); });
                if (!allSpace) {
                    while (!lineOut.empty() && QBX::String::IsWhitespace(lineOut.back())) {
                        lineOut.pop_back();
                    }
                }
            }
            return ready;
        }

        bool ReadLine(std::string &lineOut) {
            if (PostProcessLine(lineOut)) {
                std::string lineTrim = lineOut;
                lineTrim.erase(lineTrim.begin(), std::find_if(lineTrim.begin(), lineTrim.end(),
                                                              [](char c) { return !QBX::String::IsWhitespace(c) && !QBX::String::IsNewline(c); }));
                if (suppressLeadingDefType && lineTrim == (std::string(Keyword::K_DEFINT) + " A-Z")) {
                    return ReadLine(lineOut);
                }
                if (suppressLeadingDefType && (QBX::String::BeginsWith(lineTrim, (std::string(Keyword::K_SUB) + " ")) ||
                                               QBX::String::BeginsWith(lineTrim, (std::string(Keyword::K_FUNCTION) + " ")) ||
                                               QBX::String::BeginsWith(lineTrim, (std::string(Keyword::K_DEF) + " ")))) {
                    suppressLeadingDefType = false;
                }
                return true;
            }

            while (!eof) {
                if (!ReadToken()) {
                    eof = true;
                    break;
                }
                if (pcode == 8) {
                    // Let 0x008 run its parse rule first ('.' flush), matching QB45BIN behavior.
                    DefaultParseRule();
                    bool hasLine = false;
                    if (PostProcessLine(lineOut)) {
                        std::string lineTrim = lineOut;
                        lineTrim.erase(lineTrim.begin(), std::find_if(lineTrim.begin(), lineTrim.end(),
                                                                      [](char c) { return !QBX::String::IsWhitespace(c) && !QBX::String::IsNewline(c); }));
                        MaybePrefixStaticProcedureLine(lineOut, lineTrim);
                        if (suppressLeadingDefType && lineTrim == (std::string(Keyword::K_DEFINT) + " A-Z")) {
                            hasLine = false;
                        } else {
                            if (suppressLeadingDefType && (QBX::String::BeginsWith(lineTrim, (std::string(Keyword::K_SUB) + " ")) ||
                                                           QBX::String::BeginsWith(lineTrim, (std::string(Keyword::K_FUNCTION) + " ")) ||
                                                           QBX::String::BeginsWith(lineTrim, (std::string(Keyword::K_DEF) + " ")))) {
                                suppressLeadingDefType = false;
                            }
                            hasLine = true;
                        }
                    }
                    if (moduleIndex + 1 < modules.size()) {
                        ++moduleIndex;
                        code = modules[moduleIndex];
                        ip = 0;
                        if (ShouldInsertBlankLineBetweenProcedureBlocks()) {
                            stack[0].second += "\r\x01";
                        }
                        suppressLeadingDefType = false;
                        pendingStaticProcedurePrefix = (moduleIndex < moduleStatic.size()) ? moduleStatic[moduleIndex] : false;
                        ProcessProcedureDefTypeAtModuleStart();
                        if (hasLine) {
                            return true;
                        }
                        continue;
                    }
                    if (hasLine) {
                        return true;
                    }
                    eof = true;
                    break;
                }
                DefaultParseRule();
                if (PostProcessLine(lineOut)) {
                    std::string lineTrim = lineOut;
                    lineTrim.erase(lineTrim.begin(), std::find_if(lineTrim.begin(), lineTrim.end(),
                                                                  [](char c) { return !QBX::String::IsWhitespace(c) && !QBX::String::IsNewline(c); }));
                    MaybePrefixStaticProcedureLine(lineOut, lineTrim);
                    if (suppressLeadingDefType && lineTrim == (std::string(Keyword::K_DEFINT) + " A-Z")) {
                        continue;
                    }
                    if (suppressLeadingDefType && (QBX::String::BeginsWith(lineTrim, (std::string(Keyword::K_SUB) + " ")) ||
                                                   QBX::String::BeginsWith(lineTrim, (std::string(Keyword::K_FUNCTION) + " ")) ||
                                                   QBX::String::BeginsWith(lineTrim, (std::string(Keyword::K_DEF) + " ")))) {
                        suppressLeadingDefType = false;
                    }
                    return true;
                }
            }

            if (PostProcessLine(lineOut)) {
                std::string lineTrim = lineOut;
                lineTrim.erase(lineTrim.begin(), std::find_if(lineTrim.begin(), lineTrim.end(),
                                                              [](char c) { return !QBX::String::IsWhitespace(c) && !QBX::String::IsNewline(c); }));
                MaybePrefixStaticProcedureLine(lineOut, lineTrim);
                if (suppressLeadingDefType && lineTrim == (std::string(Keyword::K_DEFINT) + " A-Z")) {
                    return ReadLine(lineOut);
                }
                if (suppressLeadingDefType && (QBX::String::BeginsWith(lineTrim, (std::string(Keyword::K_SUB) + " ")) ||
                                               QBX::String::BeginsWith(lineTrim, (std::string(Keyword::K_FUNCTION) + " ")) ||
                                               QBX::String::BeginsWith(lineTrim, (std::string(Keyword::K_DEF) + " ")))) {
                    suppressLeadingDefType = false;
                }
                return true;
            }

            // Flush any final buffered text through marker-aware post-processing.
            if (!stack[0].second.empty()) {
                stack[0].second += "\r\x01";
                if (PostProcessLine(lineOut)) {
                    std::string lineTrim = lineOut;
                    lineTrim.erase(lineTrim.begin(), std::find_if(lineTrim.begin(), lineTrim.end(),
                                                                  [](char c) { return !QBX::String::IsWhitespace(c) && !QBX::String::IsNewline(c); }));
                    MaybePrefixStaticProcedureLine(lineOut, lineTrim);
                    if (suppressLeadingDefType && lineTrim == (std::string(Keyword::K_DEFINT) + " A-Z")) {
                        return ReadLine(lineOut);
                    }
                    if (suppressLeadingDefType && (QBX::String::BeginsWith(lineTrim, (std::string(Keyword::K_SUB) + " ")) ||
                                                   QBX::String::BeginsWith(lineTrim, (std::string(Keyword::K_FUNCTION) + " ")) ||
                                                   QBX::String::BeginsWith(lineTrim, (std::string(Keyword::K_DEF) + " ")))) {
                        suppressLeadingDefType = false;
                    }
                    return true;
                }
            }
            return false;
        }

        static constexpr std::array<std::string_view, 891> QuickBinaryParseRules = {
            "0x000",
            "newline::=.{#newline}{#tabh}",
            "0x001",
            "2",
            "newline::=.{#newline}{#tabi}",
            "0x002",
            "2",
            "newline::=.{#newline-include}",
            "0x003",
            "4",
            "newline::=.{#newline-include}{#indent:2} ",
            "0x004",
            "4",
            ".{#newline}{#thaddr:0}{#label:2}",
            "0x005",
            "6",
            ".{#newline}{#thaddr:0}{#label:2} {#indent:4}",
            "0x006",
            ": ",
            "0x007",
            "2",
            ":{#tabi}",
            "0x008",
            ".",
            "0x009",
            "",
            "0x00a",
            "*",
            "{#raw:2}",
            "0x00b",
            "2",
            "expr::={#id+}",
            "0x00c",
            "2",
            "consts::={const:1} {#id+} = {0}",
            "consts::={consts:1}, {#id+} = {0}",
            "{#id+} = {0}",
            "0x00d",
            "2",
            "decls::={decls:1}, {#id+:0} {astype:0}",
            "decls::={decls:0}, {#id+:0}",
            "decls::={decl:1} {#id+:0} {astype:0}",
            "decls::={decl:0} {#id+:0}",
            "{#id+:0} {astype:0}",
            "{#id+:0}",
            "0x00e",
            "4",
            "expr::={##id(expr)}",
            "0x00f",
            "4",
            "{##id(expr)} = {$+0}",
            "0x010",
            "4",
            "decls::={##id(decl)}",
            "0x011",
            "2",
            "expr::={0}.{#id}",
            "0x012",
            "2",
            "{0}.{#id} = {1}",
            "0x015",
            "4",
            "astype::={#tabi:2}AS {#type:0}",
            "0x016",
            "4",
            "astype::={#tabi:2}AS {#type:0}",
            "0x017",
            "0",
            "",
            "0x018",
            "",
            "0x019",
            "2",
            "{#id}",
            "0x01a",
            "declmod::=SHARED",
            "0x01b",
            "6",
            "deftype::={#thaddr:0}{#DEFxxx}",
            "0x01c",
            "{self:1}, {0}|REDIM {declmod:1} {0}|REDIM {0}",
            "0x01d",
            "2",
            "END TYPE",
            "0x01e",
            "2",
            "decl::=SHARED",
            "0x01f",
            "2",
            "decl::=STATIC",
            "0x020",
            "4",
            "TYPE {#id:2}",
            "0x021",
            "*",
            "$STATIC{#raw}",
            "0x022",
            "*",
            "$DYNAMIC{#raw}",
            "0x023",
            "const::=CONST",
            "0x024",
            "",
            "0x025",
            "BYVAL {0}",
            "0x026",
            "*",
            "{deffn:1} = {0}",
            "0x027",
            "COM({0})",
            "0x028",
            "2",
            "ON {0} GOSUB {#id}",
            "0x029",
            "KEY({0})",
            "0x02a",
            "{0} OFF",
            "0x02b",
            "{0} ON",
            "0x02c",
            "{0} STOP",
            "0x02d",
            KeywordName(TokenKind::KwPen),
            "0x02e",
            KeywordName(TokenKind::KwPlay),
            "0x02f",
            "PLAY({0})",
            "0x030",
            "SIGNAL({0})",
            "0x031",
            "STRIG({0})",
            "0x032",
            "TIMER",
            "0x033",
            "TIMER({0})",
            "0x034",
            "4",
            "newline::={#thaddr:0}{#label:2} ",
            "0x035",
            "6",
            "newline::={#thaddr:0}{#label:2} {#indent:4}",
            "0x037",
            "4",
            "CALL {#id:2}{##call()}",
            "0x038",
            "4",
            "{#id:2}{##call}",
            "0x039",
            "4",
            "CALLS {#id:2}{##call()}",
            "0x03a",
            "CASE ELSE",
            "0x03b",
            "case::={case:1}, {0}|CASE {0}",
            "0x03c",
            "case::={case:2}, {1} TO {0}|CASE {1} TO {0}",
            "0x03d",
            "case::={case:1}, IS = {0}|CASE IS = {0}",
            "0x03e",
            "case::={case:1}, IS < {0}|CASE IS < {0}",
            "0x03f",
            "case::={case:1}, IS > {0}|CASE IS > {0}",
            "0x040",
            "case::={case:1}, IS <= {0}|CASE IS <= {0}",
            "0x041",
            "case::={case:1}, IS >= {0}|CASE IS >= {0}",
            "0x042",
            "case::={case:1}, IS <> {0}|CASE IS <> {0}",
            "0x043",
            KeywordName(TokenKind::KwOn),
            "0x044",
            "*",
            "DECLARE {#procdecl()}",
            "0x045",
            "*",
            "deffn::={#procdecl:2}",
            "0x046",
            KeywordName(TokenKind::KwDo),
            "0x047",
            "DO UNTIL {0}",
            "0x048",
            "2",
            "DO WHILE {0}",
            "0x049",
            "2",
            "{newline:0}ELSE | ELSE ",
            "0x04a",
            "2",
            "{#id}",
            "0x04c",
            " ELSE ",
            "0x04d",
            "2",
            "ELSEIF {0} THEN",
            "0x04e",
            KeywordName(TokenKind::KwEnd),
            "0x04f",
            "*",
            "END DEF",
            "0x050",
            "END IF",
            "0x051",
            "END {#proctype}",
            "0x052",
            "END SELECT",
            "0x053",
            "2",
            "EXIT DO",
            "0x054",
            "2",
            "EXIT FOR",
            "0x055",
            "2",
            "EXIT {#proctype}",
            "0x056",
            "4",
            "FOR {2} = {1} TO {0}",
            "0x057",
            "4",
            "FOR {3} = {2} TO {1} STEP {0}",
            "0x058",
            "*",
            "funcdef::={#procdecl}",
            "0x059",
            "2",
            "GOSUB {#id}",
            "0x05b",
            "2",
            "GOTO {#id}",
            "0x05d",
            "2",
            "IF {0} THEN ",
            "0x05e",
            "2",
            "IF {0} THEN {#id}",
            "0x060",
            "2",
            "IF {0} GOTO {#id}",
            "0x061",
            "2",
            "IF {0} THEN",
            "0x062",
            "2",
            KeywordName(TokenKind::KwLoop),
            "0x063",
            "2",
            "LOOP UNTIL {0}",
            "0x064",
            "2",
            "LOOP WHILE {0}",
            "0x065",
            "4",
            KeywordName(TokenKind::KwNext),
            "0x066",
            "4",
            "{self:1}, {0}|NEXT {0}",
            "0x067",
            "2",
            "ON ERROR GOTO {#id}",
            "0x068",
            "*",
            "ON {0} GOSUB {#id-list}",
            "0x069",
            "*",
            "ON {0} GOTO {#id-list}",
            "0x06a",
            KeywordName(TokenKind::KwRestore),
            "0x06b",
            "2",
            "RESTORE {#id}",
            "0x06c",
            KeywordName(TokenKind::KwResume),
            "0x06d",
            "2",
            "RESUME {#id}",
            "0x06e",
            "RESUME NEXT",
            "0x06f",
            KeywordName(TokenKind::KwReturn),
            "0x070",
            "2",
            "RETURN {#id}",
            "0x071",
            "RUN {0}",
            "0x072",
            "2",
            "RUN {#id}",
            "0x073",
            KeywordName(TokenKind::KwRun),
            "0x074",
            "2",
            "SELECT CASE {0}",
            "0x075",
            "2",
            KeywordName(TokenKind::KwStop),
            "0x076",
            "*",
            "subdef::={#procdecl}",
            "0x077",
            "WAIT {1}, {0}",
            "0x078",
            "WAIT {2}, {1}, {0}",
            "0x079",
            "2",
            KeywordName(TokenKind::KwWend),
            "0x07a",
            "2",
            "WHILE {0}",
            "0x07b",
            "",
            "0x07c",
            "",
            "0x07d",
            "prnmod::={prnmod:1} {0},|PRINT {0},",
            "0x07e",
            "{0}",
            "0x07f",
            "{0}",
            "0x080",
            "{0}",
            "0x081",
            "1st-coord::=({1}, {0})",
            "0x082",
            "1st-coord::=STEP({1}, {0})",
            "0x083",
            "-({1}, {0})",
            "0x084",
            "-STEP ({1}, {0})",
            "0x085",
            "FIELD {0}",
            "0x086",
            ", {1} AS {0}",
            "0x087",
            "finput::=INPUT {0},",
            "0x088",
            "{input:1} {inputs:0}",
            "0x089",
            "*",
            "input::=INPUT {##input-args}",
            "0x08a",
            "#{0}",
            "0x08c",
            "2",
            "",
            "0x08f",
            "prnsmc::={self|prncma|prnsrl:1} SPC({0});",
            "prnsmc::=SPC({0});",
            "0x090",
            "prnsmc::={self|prncma|prnsrl:1} TAB({0});",
            "prnsmc::=TAB({0});",
            "0x091",
            "prncma::={self|prnsmc|prnsrl:0} ,|,",
            "0x092",
            "prnsmc::={self:0}|{prncma|prnsrl:0} ;|;",
            "0x093",
            "{prnmod:2} {prnuse:1} {prnsrl|prnsmc|prncma:0}",
            "{prnmod:1} {prnsrl|prnsmc|prncma:0}",
            "{prnmod:1} {prnuse:0}",
            "{prnmod:1}",
            "PRINT {prnuse:1} {prnsrl|prnsmc|prncma:0}",
            "PRINT {prnsrl|prnsmc|prncma:0}",
            "PRINT {prnuse:0}",
            KeywordName(TokenKind::KwPrint),
            "0x094",
            "prnsrl::={prncma|prnsmc|self:1} {expr:0},|{expr:0},",
            "0x095",
            "prnsrl::={prncma|prnsmc|self:1} {expr:0};|{expr:0};",
            "0x096",
            "{prnmod:3} {prnuse:2} {prnsmc|prncma|prnsrl:1} {expr:0}",
            "{prnmod:2} {prnuse:1} {expr:0}",
            "{prnmod:2} {prnsmc|prncma|prnsrl:1} {expr:0}",
            "{prnmod:1} {prnsmc|prncma|prnsrl|expr:0}",
            "PRINT {prnuse:2} {prnsmc|prncma|prnsrl:1} {expr:0}",
            "PRINT {prnuse:1} {expr:0}",
            "PRINT {prnsmc|prncma|prnsrl:1} {expr:0}",
            "PRINT {prnsmc|prncma|prnsrl|expr:0}",
            "0x097",
            "*",
            "{#tabi:0}'{#raw:2}",
            "0x099",
            "*",
            "$INCLUDE: '{#raw:0}",
            "0x09a",
            KeywordName(TokenKind::KwBeep),
            "0x09b",
            "BLOAD {0}",
            "0x09c",
            "BLOAD {1}, {0}",
            "0x09d",
            "BSAVE {2}, {1}, {0}",
            "0x09e",
            "CHDIR {0}",
            "0x09f",
            "CIRCLE {##circle-args}",
            "0x0a0",
            "CIRCLE {##circle-args}",
            "0x0a1",
            "2",
            "CLEAR{##varargs}",
            "0x0a2",
            "2",
            "CLOSE{##varargs}",
            "0x0a3",
            "CLS {expr:0}|CLS ",
            "0x0a4",
            "2",
            "COLOR{##varargs}",
            "0x0a5",
            "4",
            "decl::=COMMON {declmod:0}{#blockname:2}",
            "decl::=COMMON{#blockname:2}",
            "0x0a6",
            "*",
            "DATA{#cstr:2}",
            "0x0a7",
            "DATE$ = {0}",
            "0x0a8",
            "DEF SEG",
            "0x0a9",
            "DEF SEG = {0}",
            "0x0aa",
            "DRAW {0}",
            "0x0ab",
            "ENVIRON {0}",
            "0x0ac",
            "ERASE{##erase-args}",
            "0x0ad",
            "ERROR {0}",
            "0x0ae",
            "FILES",
            "0x0af",
            "FILES {0}",
            "0x0b0",
            "GET {0}",
            "0x0b1",
            "GET {1}, {0}",
            "0x0b2",
            "2",
            "GET {1}, , {0}",
            "0x0b3",
            "2",
            "GET {2}, {1}, {0}",
            "0x0b4",
            "GET {2}{1}, {0}",
            "0x0b5",
            "2",
            "PUT {1}, {0}, {#action-verb}",
            "0x0b6",
            "inputs::={inputs:1}, {0}|{0}",
            "0x0b7",
            "IOCTL {1}, {0}",
            "0x0b8",
            "2",
            "KEY {#keymode}",
            "0x0b9",
            "KEY {1}, {0}",
            "0x0ba",
            "KILL {0}",
            "0x0bb",
            "2",
            "LINE {##line-args}",
            "0x0bc",
            "2",
            "LINE {##line-args}",
            "0x0bd",
            "2",
            "LINE {##line-args}",
            "0x0be",
            "2",
            "LINE {##line-args}",
            "0x0bf",
            "LET ",
            "0x0c0",
            "2",
            "input::=LINE {finput:1} {0}",
            "input::=LINE INPUT {##input-args} {0}",
            "0x0c1",
            "2",
            "LOCATE{##varargs}",
            "0x0c2",
            "2",
            "LOCK {##lock-args}",
            "0x0c3",
            "prnmod::=LPRINT",
            "0x0c4",
            "LSET {0} = {1}",
            "0x0c5",
            "MID$({0}, {2}) = {1}",
            "0x0c6",
            "MID$({0}, {3}, {2}) = {1}",
            "0x0c7",
            "MKDIR {0}",
            "0x0c8",
            "NAME {1} AS {0}",
            "0x0c9",
            "2",
            "OPEN {1} {#open-args} AS {0}",
            "0x0ca",
            "2",
            "OPEN {2} {#open-args} AS {1} LEN = {0}",
            "0x0cb",
            "OPEN {2}, {1}, {0}",
            "0x0cc",
            "OPEN {3}, {2}, {1}, {0}",
            "0x0cd",
            "OPTION BASE 0",
            "0x0ce",
            "OPTION BASE 1",
            "0x0cf",
            "OUT {1}, {0}",
            "0x0d0",
            "PAINT {2}{nularg:1}{nularg:0}",
            "PAINT {2}, {nularg:1}, {0}",
            "PAINT {2}, {1}{nularg:0}",
            "PAINT {2}, {1}, {0}",
            "0x0d1",
            "PAINT {3}, {2}, {1}, {0}",
            "0x0d2",
            KeywordName(TokenKind::KwPalette),
            "0x0d3",
            "PALETTE {1}, {0}",
            "0x0d4",
            "PALETTE USING {0}",
            "0x0d5",
            "PCOPY {1}, {0}",
            "0x0d6",
            "PLAY {0}",
            "0x0d7",
            "POKE {1}, {0}",
            "0x0d8",
            "PRESET {0}",
            "0x0d9",
            "PRESET {0}, {1}",
            "0x0da",
            "PSET {0}",
            "0x0db",
            "PSET {1}, {0}",
            "0x0dd",
            "PUT {1}, {0}",
            "0x0de",
            "2",
            "PUT {1}, , {0}",
            "0x0df",
            "2",
            "PUT {2}, {1}, {0}",
            "0x0e0",
            KeywordName(TokenKind::KwRandomize),
            "0x0e1",
            "RANDOMIZE {0}",
            "0x0e2",
            "{self:1}, {0}|READ {0}",
            "0x0e3",
            "*",
            "REM{#raw}",
            "0x0e4",
            "RESET",
            "0x0e5",
            "RMDIR {0}",
            "0x0e6",
            "RSET {0} = {1}",
            "0x0e7",
            "2",
            "SCREEN{##varargs}",
            "0x0e8",
            "SEEK {1}, {0}",
            "0x0e9",
            KeywordName(TokenKind::KwShell),
            "0x0ea",
            "SHELL {0}",
            "0x0eb",
            KeywordName(TokenKind::KwSleep),
            "0x0ec",
            "SOUND {1}, {0}",
            "0x0ed",
            "2",
            "SWAP {1}, {0}",
            "0x0ee",
            KeywordName(TokenKind::KwSystem),
            "0x0ef",
            "TIME$ = {0}",
            "0x0f0",
            "TROFF",
            "0x0f1",
            "TRON",
            "0x0f2",
            "2",
            "UNLOCK {##lock-args}",
            "0x0f3",
            "VIEW ({5}, {4})-({3}, {2}){nularg:1}{nularg:0}",
            "VIEW ({5}, {4})-({3}, {2}), {nularg:1}, {0}",
            "VIEW ({5}, {4})-({3}, {2}), {1}{nularg:0}",
            "VIEW ({5}, {4})-({3}, {2})",
            "0x0f4",
            KeywordName(TokenKind::KwView),
            "0x0f5",
            "VIEW PRINT",
            "0x0f6",
            "VIEW PRINT {1} TO {0}",
            "0x0f7",
            "VIEW SCREEN ({5}, {4})-({3}, {2}){nularg:1}{nularg:0}",
            "VIEW SCREEN ({5}, {4})-({3}, {2}), {nularg:1}, {0}",
            "VIEW SCREEN ({5}, {4})-({3}, {2}), {1}{nularg:0}",
            "VIEW SCREEN ({5}, {4})-({3}, {2})",
            "0x0f8",
            "WIDTH {1}{nularg:0}|WIDTH {1}, {0}",
            "0x0f9",
            "WIDTH LPRINT {0}",
            "0x0fa",
            "WIDTH {1}, {0}",
            "0x0fb",
            "WINDOW ({3}, {2})-({1}, {0})",
            "0x0fc",
            KeywordName(TokenKind::KwWindow),
            "0x0fd",
            "WINDOW SCREEN ({3}, {2})-({1}, {0})",
            "0x0fe",
            "prnmod::=WRITE",
            "0x0ff",
            "prnuse::=USING {0};",
            ".default expr",
            "0x100",
            "{1} + {0}",
            "0x101",
            "{1} AND {0}",
            "0x102",
            "{1} / {0}",
            "0x103",
            "{1} = {0}",
            "0x104",
            "{1} EQV {0}",
            "0x105",
            "ABS({0})",
            "0x106",
            "ASC({0})",
            "0x107",
            "ATN({0})",
            "0x108",
            "C{#type-abbr}({0})",
            "0x109",
            "CHR$({0})",
            "0x10a",
            "COMMAND$",
            "0x10b",
            "COS({0})",
            "0x10c",
            "CSRLIN",
            "0x10d",
            "CVD({0})",
            "0x10e",
            "CVDMBD({0})",
            "0x10f",
            "CVI({0})",
            "0x110",
            "CVL({0})",
            "0x111",
            "CVS({0})",
            "0x112",
            "CVSMBF({0})",
            "0x113",
            "DATE$",
            "0x114",
            "ENVIRON$({0})",
            "0x115",
            "EOF({0})",
            "0x116",
            "ERDEV",
            "0x117",
            "ERDEV$",
            "0x118",
            "ERL",
            "0x119",
            "ERR",
            "0x11a",
            "EXP({0})",
            "0x11b",
            "FILEATTR({1}, {0})",
            "0x11c",
            "FIX({0})",
            "0x11d",
            "FRE({0})",
            "0x11e",
            "FREEFILE",
            "0x11f",
            "HEX$({0})",
            "0x120",
            "INKEY$",
            "0x121",
            "INP({0})",
            "0x122",
            "INPUT$({0})",
            "0x123",
            "INPUT$({1}, {0})",
            "0x124",
            "INSTR({1}, {0})",
            "0x125",
            "INSTR({2}, {1}, {0})",
            "0x126",
            "INT({0})",
            "0x127",
            "IOCTL$({0})",
            "0x128",
            "LBOUND({0})",
            "0x129",
            "LBOUND({1}, {0})",
            "0x12a",
            "LCASE$({0})",
            "0x12b",
            "LTRIM$({0})",
            "0x12c",
            "LEFT$({1}, {0})",
            "0x12d",
            "2",
            "LEN({0})",
            "0x12e",
            "LOC({0})",
            "0x12f",
            "LOF({0})",
            "0x130",
            "LOG({0})",
            "0x131",
            "LPOS({0})",
            "0x132",
            "MID$({1}, {0})",
            "0x133",
            "MID$({2}, {1}, {0})",
            "0x134",
            "MKD$({0})",
            "0x135",
            "MKDMBF$({0})",
            "0x136",
            "MKI$({0})",
            "0x137",
            "MKL$({0})",
            "0x138",
            "MKS$({0})",
            "0x139",
            "MKSMBF({0})",
            "0x13a",
            "OCT$({0})",
            "0x13b",
            "PEEK({0})",
            "0x13c",
            KeywordName(TokenKind::KwPen),
            "0x13d",
            KeywordName(TokenKind::KwPlay),
            "0x13e",
            "PMAP({1}, {0})",
            "0x13f",
            "POINT({0})",
            "0x140",
            "POINT({1}, {0})",
            "0x141",
            "POS({0})",
            "0x142",
            "RIGHT$({1}, {0})",
            "0x143",
            "RND",
            "0x144",
            "RND({0})",
            "0x145",
            "RTRIM$({0})",
            "0x146",
            "SADD({0})",
            "0x147",
            "SCREEN({1}, {0})",
            "0x148",
            "SCREEN({2}, {1}, {0})",
            "0x149",
            "SEEK({0})",
            "0x14a",
            "SETMEM({0})",
            "0x14b",
            "SGN({0})",
            "0x14c",
            "SHELL({0})",
            "0x14d",
            "SIN({0})",
            "0x14e",
            "SPACE$({0})",
            "0x14f",
            "SQR({0})",
            "0x150",
            "STICK({0})",
            "0x151",
            "STR$({0})",
            "0x152",
            "STRIG({0})",
            "0x153",
            "STRING$({1}, {0})",
            "0x154",
            "TAN({0})",
            "0x155",
            "TIME$",
            "0x156",
            "TIMER",
            "0x157",
            "UBOUND({0})",
            "0x158",
            "UBOUND({1}, {0})",
            "0x159",
            "UCASE$({0})",
            "0x15a",
            "VAL({0})",
            "0x15b",
            "VARPTR({0})",
            "0x15c",
            "2",
            "VARPTR$({0})",
            "0x15d",
            "VARSEG({0})",
            "0x15e",
            "{1} >= {0}",
            "0x15f",
            "{1} > {0}",
            "0x160",
            "{1} \\ {0}",
            "0x161",
            "{1} IMP {0}",
            "0x162",
            "{1} <= {0}",
            "0x163",
            "{1} < {0}",
            "0x164",
            "{#hprm}",
            "0x165",
            "2",
            "{#int}",
            "0x166",
            "4",
            "{#lng}",
            "0x167",
            "2",
            "{#int&h}",
            "0x168",
            "4",
            "{#lng&h}",
            "0x169",
            "2",
            "{#int&o}",
            "0x16a",
            "4",
            "{#lng&o}",
            "0x16b",
            "4",
            "{#sng}",
            "0x16c",
            "8",
            "{#dbl}",
            "0x16d",
            "*",
            "{#qstr}",
            "0x16e",
            "({0})",
            "0x16f",
            "{1} MOD {0}",
            "0x170",
            "{1} * {0}",
            "0x171",
            "{1} <> {0}",
            "0x172",
            "{#nul}",
            "0x173",
            "nularg::={#nul}",
            "0x174",
            "NOT {0}",
            "0x175",
            "{1} OR {0}",
            "0x176",
            "{1} ^ {0}",
            "0x177",
            "{1} - {0}",
            "0x178",
            "-{0}",
            "0x179",
            "{1} XOR {0}",
            ".default",
            "0x17a",
            "UEVENT",
            "0x17b",
            "SLEEP {0}",
            "0x17c",
            "6",
            "astype::={#tabi:4}AS STRING * {#int:2}",
            "0x17d",
            "2",
            "decl::=DIM {declmod:0}|DIM",
            "0x1e0",
            "_",
            "0x3ff",
            "",
            ".",
        };
    };

    class QuickBinaryPlugin final : public QuickBinaryDecoderBase {
      public:
        bool Detect(const std::vector<uint8_t> &bytes) override {
            if (bytes.size() < 4) {
                return false;
            }
            const uint16_t marker = static_cast<uint16_t>(bytes[0] | (bytes[1] << 8));
            return marker == 252 || marker == 764;
        }

      protected:
        bool ShouldParenthesizeZeroArgProcedureDefinitions() const override {
            return true;
        }
    };

    class Vbdos1QuickBinaryPlugin final : public QuickBinaryDecoderBase {
      public:
        bool Detect(const std::vector<uint8_t> &bytes) override {
            if (bytes.size() < 4) {
                return false;
            }
            const uint16_t marker = static_cast<uint16_t>(bytes[0] | (bytes[1] << 8));
            return marker == 2300;
        }

      protected:
        int32_t GetProcedureArgStride() const override {
            return 8;
        }

        bool HasLocalSymbolTables() const override {
            return false;
        }

        bool UseCurrentDefTypeAtProcedureStart() const override {
            return true;
        }

        bool ShouldInsertBlankLineBetweenProcedureBlocks() const override {
            return true;
        }

        bool ShouldAppendTrailingNewline() const override {
            return true;
        }

        bool ShouldParenthesizeZeroArgProcedureDefinitions() const override {
            return true;
        }

        int32_t NormalizeSymbolOffset(int32_t symOffset) const override {
            if (symOffset == -1) {
                return symOffset;
            }

            const uint32_t u = static_cast<uint32_t>(symOffset) & 0xFFFFu;
            if (u == 0xFFFFu || u < 0x60u) {
                return symOffset;
            }

            return static_cast<int32_t>(u - 0x60u);
        }

        bool LoadFile(const std::vector<uint8_t> &bytes) override {
            if (bytes.size() < 32) {
                return false;
            }

            const int32_t magic = ReadLe16(bytes, 0);
            const int32_t version = ReadLe16(bytes, 2);
            if (version != 1 || magic != 2300) {
                return false;
            }

            isPds71 = false;

            static constexpr std::size_t VbSymStart = 128;
            if (VbSymStart > bytes.size()) {
                return false;
            }

            std::size_t vbSymEnd = VbSymStart;
            while (vbSymEnd + 4 <= bytes.size()) {
                const uint8_t vbFlags = bytes[vbSymEnd + 2];
                if ((vbFlags & 2) != 0) {
                    if (vbFlags != 2 || bytes[vbSymEnd + 3] != 2) {
                        break;
                    }
                    if (vbSymEnd + 6 > bytes.size()) {
                        break;
                    }
                    vbSymEnd += 6;
                } else {
                    const uint8_t vbLen = bytes[vbSymEnd + 3];
                    if (vbSymEnd + 4 + vbLen > bytes.size()) {
                        break;
                    }
                    bool vbOk = true;
                    for (std::size_t k = 0; k < vbLen; ++k) {
                        const uint8_t ch = bytes[vbSymEnd + 4 + k];
                        if (ch < 9 || (ch > 13 && ch < 32) || ch > 126) {
                            vbOk = false;
                            break;
                        }
                    }
                    if (!vbOk) {
                        break;
                    }
                    vbSymEnd += 4 + vbLen;
                }
            }

            symtbl.clear();
            const std::size_t vbSymLen = vbSymEnd - VbSymStart;
            for (std::size_t i = 0; i < vbSymLen; i += 2) {
                uint16_t vbWord = bytes[VbSymStart + i];
                if (i + 1 < vbSymLen) {
                    vbWord = static_cast<uint16_t>(vbWord | (static_cast<uint16_t>(bytes[VbSymStart + i + 1]) << 8));
                }
                symtbl.push_back(static_cast<int16_t>(vbWord));
            }

            struct VbdosProcHeader {
                std::size_t recStart = 0;
                std::string name;
            };

            std::vector<VbdosProcHeader> vbProcs;

            auto isIdentChar = [](uint8_t ch, bool first) -> bool {
                char c = static_cast<char>(ch);
                return first ? QBX::String::IsAlphabetic(c) : QBX::String::IsAlphanumeric(c);
            };

            std::size_t vbScan = vbSymEnd;
            while (vbScan + 9 <= bytes.size()) {
                if (bytes[vbScan] == 0 && bytes[vbScan + 3] == 3 && bytes[vbScan + 5] == 0) {
                    const uint8_t nLen = bytes[vbScan + 6];
                    if (bytes[vbScan + 7] == 0 && nLen >= 1 && nLen <= 40 && vbScan + 8 + nLen <= bytes.size()) {
                        bool nameOk = isIdentChar(bytes[vbScan + 8], true);
                        for (uint8_t k = 1; nameOk && k < nLen; ++k) {
                            nameOk = isIdentChar(bytes[vbScan + 8 + k], false);
                        }
                        if (nameOk) {
                            std::string vbProcName(reinterpret_cast<const char *>(&bytes[vbScan + 8]), nLen);
                            vbProcs.push_back({vbScan, std::move(vbProcName)});
                            vbScan += 8 + nLen + 17;
                            continue;
                        }
                    }
                }
                ++vbScan;
            }

            auto vbLoadCode = [&](std::size_t start, std::size_t end) -> std::vector<int16_t> {
                std::vector<int16_t> vbCode;
                for (std::size_t i = start; i + 1 < end; i += 2) {
                    const uint16_t w = static_cast<uint16_t>(bytes[i]) | (static_cast<uint16_t>(bytes[i + 1]) << 8);
                    vbCode.push_back(static_cast<int16_t>(w));
                }
                return vbCode;
            };

            modules.clear();
            const std::size_t vbMainEnd = vbProcs.empty() ? bytes.size() : vbProcs[0].recStart;
            modules.push_back(vbLoadCode(vbSymEnd, vbMainEnd));

            struct VbProcModule {
                std::string name;
                std::vector<int16_t> code;
                bool isStatic = false;
            };

            std::vector<VbProcModule> vbProcModules;
            for (std::size_t pi = 0; pi < vbProcs.size(); ++pi) {
                const std::size_t headerStart = vbProcs[pi].recStart + 8 + vbProcs[pi].name.size();
                const std::size_t codeStart = headerStart + 17;
                const std::size_t codeEnd = (pi + 1 < vbProcs.size()) ? vbProcs[pi + 1].recStart : bytes.size();
                if (codeStart <= codeEnd) {
                    std::string upperName = vbProcs[pi].name;
                    for (char &c : upperName) {
                        c = QBX::String::ToUpper(c);
                    }
                    const bool isStatic = (headerStart + 2 < bytes.size()) && ((bytes[headerStart + 2] & 0x80) != 0);
                    vbProcModules.push_back({std::move(upperName), vbLoadCode(codeStart, codeEnd), isStatic});
                }
            }

            std::sort(vbProcModules.begin(), vbProcModules.end(), [](const VbProcModule &a, const VbProcModule &b) { return a.name < b.name; });
            moduleStatic.clear();
            moduleStatic.push_back(false);
            for (auto &pm : vbProcModules) {
                modules.push_back(std::move(pm.code));
                moduleStatic.push_back(pm.isStatic);
            }

            return InitializeDecodedModules();
        }
    };

    class TokenizedPlugin final : public FormatPlugin {
      public:
        bool Detect(const std::vector<uint8_t> &bytes) override {
            return !bytes.empty() && (bytes[0] == 0xFF || bytes[0] == 0xFE);
        }

        bool Load(const std::vector<uint8_t> &bytes, SourceReadResult &out) override {
            std::string gwText;
            SourceFormat gwFormat = SourceFormat::Tokenized;
            if (!DecodeGwBasicFile(bytes, gwText, gwFormat)) {
                out.error = "unable to decode tokenized BASIC source";
                out.format = SourceFormat::Tokenized;
                return false;
            }

            if (!gwText.empty() && gwText.back() != '\x1a') {
                if (gwText.back() != '\n') {
                    gwText.push_back('\n');
                }
                gwText += '\x1a';
            }

            out.ok = true;
            out.text = std::move(gwText);
            out.format = gwFormat;
            return true;
        }

      private:
        static bool DecodeGwBasicFile(const std::vector<uint8_t> &bytes, std::string &outText, SourceFormat &outFormat) {
            if (bytes.empty()) {
                return false;
            }

            if (bytes[0] != 0xFF && bytes[0] != 0xFE) {
                return false;
            }

            outFormat = SourceFormat::Tokenized;
            std::vector<uint8_t> decoded(bytes);
            if (decoded[0] == 0xFE) {
                UnprotectGwBasic(decoded);
            }

            return DecodeGwTokenizedBody(decoded, outText);
        }

        static void UnprotectGwBasic(std::vector<uint8_t> &bytes) {
            static constexpr uint8_t Key13[13] = {0xA9, 0x84, 0x8D, 0xCD, 0x75, 0x83, 0x43, 0x63, 0x24, 0x83, 0x19, 0xF7, 0x9A};
            static constexpr uint8_t Key11[11] = {0x1E, 0x1D, 0xC4, 0x77, 0x26, 0x97, 0xE0, 0x74, 0x59, 0x88, 0x7C};

            if (bytes.empty()) {
                return;
            }

            bytes[0] = 0xFF;
            if (bytes.size() <= 2) {
                return;
            }
            uint8_t idx11 = 0;
            uint8_t idx13 = 0;
            // PC-BASIC/GW-BASIC decryption drops the final EOF marker byte from the transform pass.
            const std::size_t transformEnd = bytes.size() - 1;
            for (std::size_t i = 1; i < transformEnd; ++i) {
                uint8_t value = bytes[i];
                value = static_cast<uint8_t>(value - static_cast<uint8_t>(11 - idx11));
                value = static_cast<uint8_t>(value ^ Key11[idx11]);
                value = static_cast<uint8_t>(value ^ Key13[idx13]);
                value = static_cast<uint8_t>(value + static_cast<uint8_t>(13 - idx13));
                bytes[i] = value;

                idx11 = static_cast<uint8_t>((idx11 + 1) % 11);
                idx13 = static_cast<uint8_t>((idx13 + 1) % 13);
            }
        }

        static bool DecodeGwTokenizedBody(const std::vector<uint8_t> &bytes, std::string &outText) {
            if (bytes.size() < 5 || bytes[0] != 0xFF) {
                return false;
            }

            outText.clear();
            std::size_t pos = 1;
            bool emittedAnyLine = false;

            while (pos + 4 <= bytes.size()) {
                const uint16_t nextLinePtr = ReadLe16(bytes, pos);
                if (nextLinePtr == 0) {
                    break;
                }

                const uint16_t lineNo = ReadLe16(bytes, pos + 2);
                pos += 4;

                if (emittedAnyLine) {
                    outText.push_back('\n');
                }
                emittedAnyLine = true;

                outText += std::to_string(lineNo);
                outText.push_back(' ');

                bool inQuotes = false;
                while (pos < bytes.size()) {
                    if (bytes[pos] == 0x00) {
                        ++pos;
                        break;
                    }
                    if (!DecodeGwToken(bytes, pos, outText, inQuotes)) {
                        return false;
                    }
                }
            }

            // Ctrl-Z is the canonical file EOF marker for GW-BASIC saves.
            // Some files carry trailing container/padding bytes after it.
            if (pos < bytes.size() && bytes[pos] == 0x1A) {
                return emittedAnyLine;
            }

            while (pos < bytes.size() && bytes[pos] == 0x00) {
                ++pos;
            }

            if (pos < bytes.size() && bytes[pos] == 0x1A) {
                return emittedAnyLine;
            }

            return emittedAnyLine && pos == bytes.size();
        }

        static bool DecodeGwToken(const std::vector<uint8_t> &bytes, std::size_t &pos, std::string &outText, bool &inQuotes) {
            if (pos >= bytes.size()) {
                return false;
            }

            if (!inQuotes) {
                if (bytes[pos] == 0x3A && pos + 1 < bytes.size() && bytes[pos + 1] == 0xA1) {
                    outText += KeywordName(TokenKind::KwElse);
                    pos += 2;
                    return true;
                }
                if (bytes[pos] == 0x3A && pos + 2 < bytes.size() && bytes[pos + 1] == 0x8F && bytes[pos + 2] == 0xD9) {
                    outText += "'";
                    pos += 3;
                    return true;
                }
                if (bytes[pos] == 0xB1 && pos + 1 < bytes.size() && bytes[pos + 1] == 0xE9) {
                    outText += KeywordName(TokenKind::KwWhile);
                    pos += 2;
                    return true;
                }
            }

            const uint8_t token = bytes[pos++];
            if (token == '"') {
                inQuotes = !inQuotes;
            }

            if (inQuotes || (token >= 0x20 && token <= 0x7E)) {
                // When inQuotes, all bytes are emitted literally (even >= 0x80)
                // However, since we want to output valid string text, wait, does
                // canonical output emit these as raw bytes?
                // Yes, RV-EDIT.BAS canonical output has literal extended ASCII chars.
                outText.push_back(static_cast<char>(token));
                return true;
            }

            // Outside quotes, handle tokens

            switch (token) {
            case 0x0B:
                if (!NeedBytes(bytes, pos, 2)) {
                    return false;
                }
                outText += "&O";
                outText += ToOctString(ReadLe16(bytes, pos));
                pos += 2;
                return true;
            case 0x0C:
                if (!NeedBytes(bytes, pos, 2)) {
                    return false;
                }
                outText += "&H";
                outText += ToHexString(ReadLe16(bytes, pos));
                pos += 2;
                return true;
            case 0x0E:
                if (!NeedBytes(bytes, pos, 2)) {
                    return false;
                }
                outText += std::to_string(ReadLe16(bytes, pos));
                pos += 2;
                return true;
            case 0x0F:
                if (!NeedBytes(bytes, pos, 1)) {
                    return false;
                }
                outText += std::to_string(static_cast<uint32_t>(bytes[pos]));
                ++pos;
                return true;
            case 0x1C:
                if (!NeedBytes(bytes, pos, 2)) {
                    return false;
                }
                outText += std::to_string(static_cast<int16_t>(ReadLe16(bytes, pos)));
                pos += 2;
                return true;
            case 0x1D:
                if (!NeedBytes(bytes, pos, 4)) {
                    return false;
                }
                outText += FormatFloat(ReadMbf32(bytes, pos), 9);
                pos += 4;
                return true;
            case 0x1F:
                if (!NeedBytes(bytes, pos, 8)) {
                    return false;
                }
                outText += FormatFloat(ReadMbf64(bytes, pos), 17);
                pos += 8;
                return true;
            default:
                break;
            }

            if (token >= 0x11 && token <= 0x1B) {
                outText += std::to_string(static_cast<uint32_t>(token - 0x11));
                return true;
            }

            if (token >= 0x81 && token <= 0xF4) {
                const char *kw = LookupGwToken(token);
                if (!kw) {
                    return false;
                }
                outText += kw;
                return true;
            }

            if ((token == 0xFD || token == 0xFE || token == 0xFF) && NeedBytes(bytes, pos, 1)) {
                const uint16_t ext = static_cast<uint16_t>((static_cast<uint16_t>(token) << 8) | bytes[pos]);
                ++pos;
                const char *kw = LookupGwToken(ext);
                if (!kw) {
                    return false;
                }
                outText += kw;
                return true;
            }

            return false;
        }

        static uint16_t ReadLe16(const std::vector<uint8_t> &bytes, std::size_t pos) {
            return static_cast<uint16_t>(bytes[pos] | (static_cast<uint16_t>(bytes[pos + 1]) << 8));
        }

        static bool NeedBytes(const std::vector<uint8_t> &bytes, std::size_t pos, std::size_t count) {
            return pos + count <= bytes.size();
        }

        static std::string ToOctString(uint16_t value) {
            std::ostringstream stream;
            stream << std::oct << value;
            return stream.str();
        }

        static std::string ToHexString(uint16_t value) {
            std::ostringstream stream;
            stream << std::uppercase << std::hex << value;
            return stream.str();
        }

        static double ReadMbf32(const std::vector<uint8_t> &bytes, std::size_t pos) {
            const uint8_t b0 = bytes[pos];
            const uint8_t b1 = bytes[pos + 1];
            const uint8_t b2 = bytes[pos + 2];
            const uint8_t exponentByte = bytes[pos + 3];
            if (exponentByte == 0) {
                return 0.0;
            }

            const int32_t exponent = static_cast<int32_t>(exponentByte) - 129;
            const uint32_t mantissa = static_cast<uint32_t>(b0) | (static_cast<uint32_t>(b1) << 8) | (static_cast<uint32_t>(b2 | 0x80) << 16);
            long double value = std::ldexp(static_cast<long double>(mantissa), exponent - 23);
            if ((b2 & 0x80) != 0) {
                value = -value;
            }
            return static_cast<double>(value);
        }

        static double ReadMbf64(const std::vector<uint8_t> &bytes, std::size_t pos) {
            const uint8_t b0 = bytes[pos];
            const uint8_t b1 = bytes[pos + 1];
            const uint8_t b2 = bytes[pos + 2];
            const uint8_t b3 = bytes[pos + 3];
            const uint8_t b4 = bytes[pos + 4];
            const uint8_t b5 = bytes[pos + 5];
            const uint8_t b6 = bytes[pos + 6];
            const uint8_t exponentByte = bytes[pos + 7];
            if (exponentByte == 0) {
                return 0.0;
            }

            const int32_t exponent = static_cast<int32_t>(exponentByte) - 129;
            const uint64_t mantissa = static_cast<uint64_t>(b0) | (static_cast<uint64_t>(b1) << 8) | (static_cast<uint64_t>(b2) << 16) |
                                      (static_cast<uint64_t>(b3) << 24) | (static_cast<uint64_t>(b4) << 32) | (static_cast<uint64_t>(b5) << 40) |
                                      (static_cast<uint64_t>(b6 | 0x80) << 48);
            long double value = std::ldexp(static_cast<long double>(mantissa), exponent - 55);
            if ((b6 & 0x80) != 0) {
                value = -value;
            }
            return static_cast<double>(value);
        }

        static std::string FormatFloat(double value, int32_t precision) {
            char buf[64];
            if (precision <= 9) {
                std::snprintf(buf, sizeof(buf), "%.7g", value);
            } else {
                std::snprintf(buf, sizeof(buf), "%.15g", value);
            }
            std::string text(buf);

            // Strip leading zero for numbers like 0.05 -> .05
            if (QBX::String::BeginsWith(text, "0.")) {
                text.erase(0, 1);
            } else if (QBX::String::BeginsWith(text, "-0.")) {
                text.erase(1, 1);
            }

            if (precision > 9) {
                text += "#";
            } else {
                if (text.find('.') == std::string::npos && text.find('E') == std::string::npos && text.find('e') == std::string::npos) {
                    text += "!"; // GW-BASIC/QB tokenize single literals without fractional part with ! to keep them single
                }
            }

            return text;
        }

        static const char *LookupGwToken(uint16_t token) {
            switch (token) {
            case 0x81:
                return KeywordName(TokenKind::KwEnd);
            case 0x82:
                return KeywordName(TokenKind::KwFor);
            case 0x83:
                return KeywordName(TokenKind::KwNext);
            case 0x84:
                return KeywordName(TokenKind::KwData);
            case 0x85:
                return KeywordName(TokenKind::KwInput);
            case 0x86:
                return KeywordName(TokenKind::KwDim);
            case 0x87:
                return KeywordName(TokenKind::KwRead);
            case 0x88:
                return KeywordName(TokenKind::KwLet);
            case 0x89:
                return KeywordName(TokenKind::KwGoto);
            case 0x8A:
                return KeywordName(TokenKind::KwRun);
            case 0x8B:
                return KeywordName(TokenKind::KwIf);
            case 0x8C:
                return KeywordName(TokenKind::KwRestore);
            case 0x8D:
                return KeywordName(TokenKind::KwGosub);
            case 0x8E:
                return KeywordName(TokenKind::KwReturn);
            case 0x8F:
                return KeywordName(TokenKind::KwRem);
            case 0x90:
                return KeywordName(TokenKind::KwStop);
            case 0x91:
                return KeywordName(TokenKind::KwPrint);
            case 0x92:
                return "CLEAR";
            case 0x93:
                return "LIST";
            case 0x94:
                return "NEW";
            case 0x95:
                return KeywordName(TokenKind::KwOn);
            case 0x96:
                return "WAIT";
            case 0x97:
                return KeywordName(TokenKind::KwDef);
            case 0x98:
                return KeywordName(TokenKind::KwPoke);
            case 0x99:
                return "CONT";
            case 0x9C:
                return KeywordName(TokenKind::KwOut);
            case 0x9D:
                return "LPRINT";
            case 0x9E:
                return "LLIST";
            case 0xA0:
                return KeywordName(TokenKind::KwWidth);
            case 0xA1:
                return KeywordName(TokenKind::KwElse);
            case 0xA2:
                return "TRON";
            case 0xA3:
                return "TROFF";
            case 0xA4:
                return KeywordName(TokenKind::KwSwap);
            case 0xA5:
                return KeywordName(TokenKind::KwErase);
            case 0xA6:
                return "EDIT";
            case 0xA7:
                return KeywordName(TokenKind::KwError);
            case 0xA8:
                return KeywordName(TokenKind::KwResume);
            case 0xA9:
                return "DELETE";
            case 0xAA:
                return "AUTO";
            case 0xAB:
                return "RENUM";
            case 0xAC:
                return KeywordName(TokenKind::KwDefStr);
            case 0xAD:
                return KeywordName(TokenKind::KwDefInt);
            case 0xAE:
                return KeywordName(TokenKind::KwDefSng);
            case 0xAF:
                return KeywordName(TokenKind::KwDefDbl);
            case 0xB0:
                return KeywordName(TokenKind::KwLine);
            case 0xB1:
                return KeywordName(TokenKind::KwWhile);
            case 0xB2:
                return KeywordName(TokenKind::KwWend);
            case 0xB3:
                return KeywordName(TokenKind::KwCall);
            case 0xB7:
                return KeywordName(TokenKind::KwWrite);
            case 0xB8:
                return KeywordName(TokenKind::KwOption);
            case 0xB9:
                return KeywordName(TokenKind::KwRandomize);
            case 0xBA:
                return KeywordName(TokenKind::KwOpen);
            case 0xBB:
                return KeywordName(TokenKind::KwClose);
            case 0xBC:
                return "LOAD";
            case 0xBD:
                return "MERGE";
            case 0xBE:
                return "SAVE";
            case 0xBF:
                return KeywordName(TokenKind::KwColor);
            case 0xC0:
                return KeywordName(TokenKind::KwCls);
            case 0xC1:
                return "MOTOR";
            case 0xC2:
                return "BSAVE";
            case 0xC3:
                return "BLOAD";
            case 0xC4:
                return KeywordName(TokenKind::KwSound);
            case 0xC5:
                return KeywordName(TokenKind::KwBeep);
            case 0xC6:
                return KeywordName(TokenKind::KwPset);
            case 0xC7:
                return KeywordName(TokenKind::KwPreset);
            case 0xC8:
                return KeywordName(TokenKind::KwScreen);
            case 0xC9:
                return "KEY";
            case 0xCA:
                return KeywordName(TokenKind::KwLocate);
            case 0xCC:
                return KeywordName(TokenKind::KwTo);
            case 0xCD:
                return KeywordName(TokenKind::KwThen);
            case 0xCE:
                return "TAB(";
            case 0xCF:
                return KeywordName(TokenKind::KwStep);
            case 0xD0:
                return "USR";
            case 0xD1:
                return "FN";
            case 0xD2:
                return "SPC(";
            case 0xD3:
                return KeywordName(TokenKind::KwNot);
            case 0xD4:
                return "ERL";
            case 0xD5:
                return "ERR";
            case 0xD6:
                return "STRING$";
            case 0xD7:
                return KeywordName(TokenKind::KwUsing);
            case 0xD8:
                return "INSTR";
            case 0xD9:
                return "'";
            case 0xDA:
                return "VARPTR";
            case 0xDB:
                return "CSRLIN";
            case 0xDC:
                return "POINT";
            case 0xDD:
                return "OFF";
            case 0xDE:
                return "INKEY$";
            case 0xE6:
                return ">";
            case 0xE7:
                return "=";
            case 0xE8:
                return "<";
            case 0xE9:
                return "+";
            case 0xEA:
                return "-";
            case 0xEB:
                return "*";
            case 0xEC:
                return "/";
            case 0xED:
                return "^";
            case 0xEE:
                return KeywordName(TokenKind::KwAnd);
            case 0xEF:
                return KeywordName(TokenKind::KwOr);
            case 0xF0:
                return KeywordName(TokenKind::KwXor);
            case 0xF1:
                return KeywordName(TokenKind::KwEqv);
            case 0xF2:
                return KeywordName(TokenKind::KwImp);
            case 0xF3:
                return KeywordName(TokenKind::KwMod);
            case 0xF4:
                return "\\";
            case 0xFD81:
                return "CVI";
            case 0xFD82:
                return "CVS";
            case 0xFD83:
                return "CVD";
            case 0xFD84:
                return "MKI$";
            case 0xFD85:
                return "MKS$";
            case 0xFD86:
                return "MKD$";
            case 0xFD8B:
                return "EXTERR";
            case 0xFE81:
                return "FILES";
            case 0xFE82:
                return KeywordName(TokenKind::KwField);
            case 0xFE83:
                return KeywordName(TokenKind::KwSystem);
            case 0xFE84:
                return "NAME";
            case 0xFE85:
                return KeywordName(TokenKind::KwLset);
            case 0xFE86:
                return KeywordName(TokenKind::KwRset);
            case 0xFE87:
                return KeywordName(TokenKind::KwKill);
            case 0xFE88:
                return KeywordName(TokenKind::KwPut);
            case 0xFE89:
                return KeywordName(TokenKind::KwGet);
            case 0xFE8A:
                return "RESET";
            case 0xFE8B:
                return KeywordName(TokenKind::KwCommon);
            case 0xFE8C:
                return KeywordName(TokenKind::KwChain);
            case 0xFE8D:
                return "DATE$";
            case 0xFE8E:
                return "TIME$";
            case 0xFE8F:
                return KeywordName(TokenKind::KwPaint);
            case 0xFE90:
                return "COM";
            case 0xFE91:
                return KeywordName(TokenKind::KwCircle);
            case 0xFE92:
                return KeywordName(TokenKind::KwDraw);
            case 0xFE93:
                return KeywordName(TokenKind::KwPlay);
            case 0xFE94:
                return "TIMER";
            case 0xFE95:
                return "ERDEV";
            case 0xFE96:
                return "IOCTL";
            case 0xFE97:
                return KeywordName(TokenKind::KwChdir);
            case 0xFE98:
                return KeywordName(TokenKind::KwMkdir);
            case 0xFE99:
                return KeywordName(TokenKind::KwRmdir);
            case 0xFE9A:
                return KeywordName(TokenKind::KwShell);
            case 0xFE9B:
                return KeywordName(TokenKind::KwEnviron);
            case 0xFE9C:
                return KeywordName(TokenKind::KwView);
            case 0xFE9D:
                return KeywordName(TokenKind::KwWindow);
            case 0xFE9E:
                return "PMAP";
            case 0xFE9F:
                return KeywordName(TokenKind::KwPalette);
            case 0xFEA0:
                return "LCOPY";
            case 0xFEA1:
                return KeywordName(TokenKind::KwCalls);
            case 0xFEA4:
                return "NOISE";
            case 0xFEA5:
                return KeywordName(TokenKind::KwPcopy);
            case 0xFEA6:
                return "TERM";
            case 0xFEA7:
                return KeywordName(TokenKind::KwLock);
            case 0xFEA8:
                return KeywordName(TokenKind::KwUnlock);
            case 0xFF81:
                return "LEFT$";
            case 0xFF82:
                return "RIGHT$";
            case 0xFF83:
                return "MID$";
            case 0xFF84:
                return "SGN";
            case 0xFF85:
                return "INT";
            case 0xFF86:
                return "ABS";
            case 0xFF87:
                return "SQR";
            case 0xFF88:
                return "RND";
            case 0xFF89:
                return "SIN";
            case 0xFF8A:
                return "LOG";
            case 0xFF8B:
                return "EXP";
            case 0xFF8C:
                return "COS";
            case 0xFF8D:
                return "TAN";
            case 0xFF8E:
                return "ATN";
            case 0xFF8F:
                return "FRE";
            case 0xFF90:
                return "INP";
            case 0xFF91:
                return "POS";
            case 0xFF92:
                return "LEN";
            case 0xFF93:
                return "STR$";
            case 0xFF94:
                return "VAL";
            case 0xFF95:
                return "ASC";
            case 0xFF96:
                return "CHR$";
            case 0xFF97:
                return "PEEK";
            case 0xFF98:
                return "SPACE$";
            case 0xFF99:
                return "OCT$";
            case 0xFF9A:
                return "HEX$";
            case 0xFF9B:
                return "LPOS";
            case 0xFF9C:
                return "CINT";
            case 0xFF9D:
                return "CSNG";
            case 0xFF9E:
                return "CDBL";
            case 0xFF9F:
                return "FIX";
            case 0xFFA0:
                return KeywordName(TokenKind::KwPen);
            case 0xFFA1:
                return "STICK";
            case 0xFFA2:
                return "STRIG";
            case 0xFFA3:
                return "EOF";
            case 0xFFA4:
                return "LOC";
            case 0xFFA5:
                return "LOF";
            default:
                return nullptr;
            }
        }
    };

    class PlainTextPlugin final : public FormatPlugin {
      public:
        bool Detect(const std::vector<uint8_t> &) override {
            return true;
        }

        bool Load(const std::vector<uint8_t> &bytes, SourceReadResult &out) override {
            out.ok = true;
            out.text = NormalizeText(bytes);
            out.format = SourceFormat::PlainText;
            return true;
        }

      private:
        static std::string NormalizeText(const std::vector<uint8_t> &bytes) {
            std::string out;
            out.reserve(bytes.size());
            for (std::size_t i = 0; i < bytes.size(); ++i) {
                uint8_t b = bytes[i];
                if (b == 0x1A) {
                    // Ctrl-Z is the canonical EOF marker for GW-BASIC plain-text saves.
                    break;
                }
                if (b == '\r') {
                    if (i + 1 < bytes.size() && bytes[i + 1] == '\n') {
                        ++i;
                    }
                    out.push_back('\n');
                } else {
                    out.push_back(static_cast<char>(b));
                }
            }
            return out;
        }
    };

    class SourceReader {
      public:
        SourceReadResult ReadFile(std::string_view filePath) const {
            SourceReadResult out;

            std::ifstream in(std::string(filePath), std::ios::binary);
            if (!in) {
                out.error = "unable to open input file";
                return out;
            }

            std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            if (bytes.empty()) {
                out.ok = true;
                out.text.clear();
                out.format = SourceFormat::PlainText;
                return out;
            }

            QuickBinaryPlugin quickBinary;
            Vbdos1QuickBinaryPlugin vbdos1QuickBinary;
            TokenizedPlugin tokenized;
            PlainTextPlugin plainText;

            const std::array<FormatPlugin *, 4> plugins = {&quickBinary, &vbdos1QuickBinary, &tokenized, &plainText};
            for (FormatPlugin *plugin : plugins) {
                if (!plugin->Detect(bytes)) {
                    continue;
                }
                if (plugin->Load(bytes, out)) {
                    return out;
                }
                return out;
            }

            out.error = "unable to decode source";
            return out;
        }
    };

} // namespace QBC
