// QBX64 Compiler
// Copyright (c) 2026 Samuel Gomes

#pragma once

#include "qb45_data_items.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <optional>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace QBC {

    class Qb45Decoder {
      public:
        bool Decode(const std::vector<uint8_t> &bytes, std::string &outText) {
            outText.clear();
            if (!LoadFile_(bytes)) {
                return false;
            }

            LoadParseRules_();

            std::string line;
            bool emitted = false;
            while (ReadLine_(line)) {
                if (line.empty()) {
                    continue;
                }
                if (emitted) {
                    outText.push_back('\n');
                }
                emitted = true;
                outText += line;
            }

            return emitted;
        }

      private:
        struct Rule {
            int32_t id = -1;
            std::string text;
        };

        struct RuleBucket {
            int32_t tokenLen = 0; // -1 means variable
            std::vector<Rule> rules;
        };

        std::unordered_map<int32_t, RuleBucket> parseRules_;
        std::unordered_map<std::string, int32_t> symbols_;

        std::vector<int16_t> symtbl_;
        std::vector<int16_t> code_;
        std::vector<std::vector<int16_t>> modules_;
        std::size_t moduleIndex_ = 0;

        std::vector<std::pair<int32_t, std::string>> stack_;
        std::string pending_;
        std::array<int32_t, 27> defType_{};
        std::string procedureType_;

        std::size_t ip_ = 0;
        bool eof_ = false;

        int32_t pcode_ = 0;
        int32_t hparam_ = 0;
        std::string token_;

        static int32_t ReadLe16_(const std::vector<uint8_t> &bytes, std::size_t pos) {
            return static_cast<int32_t>(static_cast<uint16_t>(bytes[pos] | (static_cast<uint16_t>(bytes[pos + 1]) << 8)));
        }

        bool LoadFile_(const std::vector<uint8_t> &bytes) {
            if (bytes.size() < 32) {
                return false;
            }
            const int32_t magic = ReadLe16_(bytes, 0);
            const int32_t version = ReadLe16_(bytes, 2);
            if (magic != 252 || version != 1) {
                return false;
            }

            const std::size_t symLenPos = 26;
            if (symLenPos + 2 > bytes.size()) {
                return false;
            }
            const std::size_t symLen = static_cast<std::size_t>(ReadLe16_(bytes, symLenPos));
            const std::size_t symStart = 28;
            if (symStart + symLen > bytes.size()) {
                return false;
            }

            symtbl_.clear();
            for (std::size_t i = 0; i < symLen; i += 2) {
                uint16_t word = bytes[symStart + i];
                if (i + 1 < symLen) {
                    word = static_cast<uint16_t>(word | (static_cast<uint16_t>(bytes[symStart + i + 1]) << 8));
                }
                symtbl_.push_back(static_cast<int16_t>(word));
            }

            modules_.clear();

            // Load main module.
            std::size_t modulePos = symStart + symLen;
            if (modulePos + 2 > bytes.size()) {
                return false;
            }
            const std::size_t moduleBytes = static_cast<std::size_t>(ReadLe16_(bytes, modulePos));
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
            modules_.push_back(std::move(mainCode));

            modulePos += moduleBytes;
            if (modulePos + 16 <= bytes.size()) {
                modulePos += 16;
            }

            // Load procedure modules that follow the main block.
            while (modulePos + 6 <= bytes.size()) {
                modulePos += 1; // leading junk byte
                if (modulePos + 2 > bytes.size()) {
                    break;
                }
                const std::size_t procNameLen = static_cast<std::size_t>(ReadLe16_(bytes, modulePos));
                modulePos += 2;
                if (modulePos + procNameLen + 3 + 2 > bytes.size()) {
                    break;
                }
                modulePos += procNameLen;
                modulePos += 3; // junk bytes

                const std::size_t procCodeBytes = static_cast<std::size_t>(ReadLe16_(bytes, modulePos));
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
                modules_.push_back(std::move(procCode));
                modulePos += procCodeBytes;

                if (modulePos + 16 <= bytes.size()) {
                    modulePos += 16;
                } else {
                    break;
                }
            }

            if (modules_.empty()) {
                return false;
            }

            moduleIndex_ = 0;
            code_ = modules_[moduleIndex_];

            ip_ = 0;
            eof_ = code_.empty();
            stack_.clear();
            stack_.push_back({0, ""});
            pending_.clear();
            defType_.fill(3);
            procedureType_ = "MAIN";
            return true;
        }

        static bool ParseInt_(const std::string &text, int32_t &outValue) {
            std::string s;
            for (char c : text) {
                if (!std::isspace(static_cast<unsigned char>(c))) {
                    s.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(c))));
                }
            }
            if (s.empty()) {
                return false;
            }

            int sign = 1;
            if (s[0] == '+' || s[0] == '-') {
                sign = (s[0] == '-') ? -1 : 1;
                s.erase(s.begin());
            }
            if (s.empty()) {
                return false;
            }

            int base = 10;
            std::size_t pos = 0;
            if (s.rfind("&H", 0) == 0 || s.rfind("0X", 0) == 0) {
                base = 16;
                pos = 2;
            } else if (s.rfind("&O", 0) == 0) {
                base = 8;
                pos = 2;
            }

            int64_t value = 0;
            if (pos >= s.size()) {
                return false;
            }
            for (; pos < s.size(); ++pos) {
                char ch = s[pos];
                int digit = -1;
                if (ch >= '0' && ch <= '9') {
                    digit = ch - '0';
                } else if (ch >= 'A' && ch <= 'F') {
                    digit = 10 + (ch - 'A');
                }
                if (digit < 0 || digit >= base) {
                    return false;
                }
                value = value * base + digit;
            }

            outValue = static_cast<int32_t>(value * sign);
            return true;
        }

        int32_t GetSymbolId_(const std::string &name) {
            int32_t n = 0;
            if (ParseInt_(name, n)) {
                return n;
            }

            auto it = symbols_.find(name);
            if (it != symbols_.end()) {
                return it->second;
            }

            int32_t next = 1024 + static_cast<int32_t>(symbols_.size());
            symbols_.insert({name, next});
            return next;
        }

        static std::vector<std::string> SplitOutsideBraces_(const std::string &text, char sep) {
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

        void LoadParseRules_() {
            parseRules_.clear();
            symbols_.clear();

            std::string defaultRuleId;
            std::size_t idx = 0;

            auto readItem = [&](std::string &value) -> bool {
                if (idx >= Qb45DataItems.size()) {
                    return false;
                }
                value = std::string(Qb45DataItems[idx++]);
                return true;
            };

            int32_t tokenId = 0;
            int32_t tokenLen = 0;
            std::string item;

            while (readItem(item)) {
                if (item == ".") {
                    break;
                }
                if (item.rfind(".default", 0) == 0) {
                    defaultRuleId = item.substr(8);
                    continue;
                }

                int32_t maybeToken = 0;
                bool hasNewToken = ParseInt_(item, maybeToken);
                if (hasNewToken) {
                    tokenId = maybeToken;
                    std::string lenOrRule;
                    if (!readItem(lenOrRule)) {
                        break;
                    }
                    int32_t maybeLen = 0;
                    if (ParseInt_(lenOrRule, maybeLen)) {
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

                RuleBucket &bucket = parseRules_[tokenId];
                if (bucket.rules.empty()) {
                    bucket.tokenLen = tokenLen;
                }

                std::vector<std::string> variants = SplitOutsideBraces_(item, '|');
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
                        ruleId = GetSymbolId_(lhs);
                    }
                    bucket.rules.push_back({ruleId, variant});
                }
            }
        }

        int32_t StackPeekId_(int32_t offset) const {
            const std::size_t sp = stack_.size() - 1;
            if (offset < 0 || static_cast<std::size_t>(offset) >= sp) {
                return -1;
            }
            const std::size_t idx = stack_.size() - 1 - static_cast<std::size_t>(offset);
            return stack_[idx].first;
        }

        std::string StackPeekText_(int32_t offset) const {
            const std::size_t sp = stack_.size() - 1;
            if (offset < 0 || static_cast<std::size_t>(offset) >= sp) {
                return "";
            }
            const std::size_t idx = stack_.size() - 1 - static_cast<std::size_t>(offset);
            return stack_[idx].second;
        }

        static uint16_t ReadU16_(const std::string &blob, std::size_t pos) {
            if (pos + 1 >= blob.size()) {
                return 0;
            }
            return static_cast<uint16_t>(static_cast<uint8_t>(blob[pos]) | (static_cast<uint16_t>(static_cast<uint8_t>(blob[pos + 1])) << 8));
        }

        int32_t FetchInt_(int32_t offset) const {
            const std::size_t p = 2 + static_cast<std::size_t>(offset);
            return static_cast<int16_t>(ReadU16_(token_, p));
        }

        int32_t FetchIntAsLong_(int32_t offset) const {
            const std::size_t p = 2 + static_cast<std::size_t>(offset);
            return static_cast<int32_t>(ReadU16_(token_, p));
        }

        int32_t FetchLng_(int32_t offset) const {
            const std::size_t p = 2 + static_cast<std::size_t>(offset);
            if (p + 3 >= token_.size()) {
                return -1;
            }
            uint32_t value = static_cast<uint32_t>(static_cast<uint8_t>(token_[p]));
            value |= static_cast<uint32_t>(static_cast<uint8_t>(token_[p + 1])) << 8;
            value |= static_cast<uint32_t>(static_cast<uint8_t>(token_[p + 2])) << 16;
            value |= static_cast<uint32_t>(static_cast<uint8_t>(token_[p + 3])) << 24;
            return static_cast<int32_t>(value);
        }

        std::string FetchRaw_(int32_t offset) const {
            const std::size_t p = 2 + static_cast<std::size_t>(offset);
            if (p >= token_.size()) {
                return "";
            }
            return token_.substr(p);
        }

        std::string GetId_(int32_t symOffset) const {
            const int32_t u = symOffset & 0xFFFF;
            if (u == 0xFFFF) {
                return "0";
            }
            if (u < 0 || static_cast<std::size_t>(u + 4) > symtbl_.size() * 2) {
                return "QB45_SYMBOL_ERR";
            }

            std::vector<uint8_t> bytes;
            bytes.reserve(symtbl_.size() * 2);
            for (int16_t w : symtbl_) {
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

        std::string GetTypeSuffix_(int32_t typeId) const {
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
            default:
                return "";
            }
        }

        std::string GetTypeAbbr_(int32_t typeId) const {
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
                return "STR";
            default:
                return "ANY";
            }
        }

        std::string GetTypeName_(int32_t typeId) const {
            switch (typeId & 0xFFFF) {
            case 0:
                return "";
            case 1:
                return "INTEGER";
            case 2:
                return "LONG";
            case 3:
                return "SINGLE";
            case 4:
                return "DOUBLE";
            case 5:
                return "STRING";
            default:
                return GetId_(typeId);
            }
        }

        std::string FetchLiteralInt_(int32_t offset, int32_t radix) const {
            const int32_t value = FetchInt_(offset);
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

        std::string FetchLiteralLng_(int32_t offset, int32_t radix) const {
            const int32_t value = FetchLng_(offset);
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

        std::string FetchLiteralSng_(int32_t offset) const {
            const std::size_t p = 2 + static_cast<std::size_t>(offset);
            if (p + 3 >= token_.size()) {
                return "0";
            }
            float value = 0.0f;
            std::memcpy(&value, token_.data() + p, sizeof(float));
            std::ostringstream os;
            os << value;
            return os.str();
        }

        std::string FetchLiteralDbl_(int32_t offset) const {
            const std::size_t p = 2 + static_cast<std::size_t>(offset);
            if (p + 7 >= token_.size()) {
                return "0#";
            }
            double value = 0.0;
            std::memcpy(&value, token_.data() + p, sizeof(double));
            std::ostringstream os;
            os << value;
            std::string out = os.str();
            if (static_cast<double>(static_cast<float>(value)) == value) {
                out += "#";
            }
            return out;
        }

        std::string FetchBlockName_(int32_t dp) const {
            const int32_t id = FetchInt_(dp);
            if (id == -1) {
                return "";
            }
            return " /" + GetId_(id) + "/";
        }

        std::string SubstDefxxx_() {
            int32_t alphaMask = FetchLng_(2);
            const int32_t defType = std::max(0, std::min(5, alphaMask & 7));
            std::string out = "DEF" + GetTypeAbbr_(defType) + " ";

            alphaMask /= 2;
            int32_t initialLetter = 0;
            bool emitted = false;

            for (int32_t i = 0; i <= 26; ++i) {
                const bool bitSet = (alphaMask & 0x40000000) != 0;
                alphaMask &= 0x3FFFFFE0;
                alphaMask *= 2;

                if (i < 26 && bitSet) {
                    defType_[static_cast<std::size_t>(i + 1)] = defType;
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

        std::string ParseProcDecl_(int32_t dp, bool parenthesis) {
            std::string id = GetId_(FetchInt_(dp + 0));
            const int32_t flags = FetchIntAsLong_(dp + 2);
            const int32_t argc = FetchIntAsLong_(dp + 4);

            const int32_t lenAlias = (flags / 0x400) & 0x1F;
            std::string ts;
            if ((flags & 0x80) != 0) {
                ts = GetTypeSuffix_(flags & 7);
            }

            const int32_t procType = (flags & 0x300) / 256;
            if (procType == 1) {
                id = "SUB " + id + ts;
                procedureType_ = "SUB";
            } else if (procType == 2) {
                id = "FUNCTION " + id + ts;
                procedureType_ = "FUNCTION";
            } else if (procType == 3) {
                id = "DEF " + id + ts;
                procedureType_ = "DEF";
            }

            std::string args;
            for (int32_t argI = 1; argI <= argc; ++argI) {
                std::string argName = GetId_(FetchInt_(dp + argI * 6 + 0));
                const int32_t argFlags = FetchInt_(dp + argI * 6 + 2);
                const int32_t argType = FetchInt_(dp + argI * 6 + 4);

                if ((argFlags & 0x200) != 0) {
                    argName += GetTypeSuffix_(argType);
                }
                if ((argFlags & 0x400) != 0) {
                    argName += "()";
                }
                if ((argFlags & 0x800) != 0) {
                    argName = "SEG " + argName;
                }
                if ((argFlags & 0x1000) != 0) {
                    argName = "BYVAL " + argName;
                }
                if ((argFlags & 0x2000) != 0) {
                    argName += " AS " + GetTypeName_(argType);
                }

                if (!args.empty()) {
                    args += ", ";
                }
                args += argName;
            }

            if (parenthesis || !args.empty()) {
                args = " (" + args + ")";
            }

            if ((flags & 0x8000) != 0) {
                id += " CDECL";
            }

            if (lenAlias > 0) {
                const int32_t aliasPos = dp + (argc + 1) * 6;
                std::string alias = FetchRaw_(aliasPos);
                if (static_cast<std::size_t>(lenAlias) < alias.size()) {
                    alias.resize(static_cast<std::size_t>(lenAlias));
                }
                if (!alias.empty()) {
                    id += " ALIAS " + alias;
                }
            }

            return id + args;
        }

        std::string GetTaggedItem_(const std::string &tag, int32_t dp) {
            const std::string lower = Lower_(tag);
            if (lower == "id") {
                return GetId_(FetchInt_(dp));
            }
            if (lower == "id+") {
                return GetId_(FetchInt_(dp)) + GetTypeSuffix_(hparam_);
            }
            if (lower == "type") {
                return GetTypeName_(FetchInt_(dp));
            }
            if (lower == "proctype") {
                return procedureType_;
            }
            if (lower == "defxxx") {
                return SubstDefxxx_();
            }
            if (lower == "raw") {
                return FetchRaw_(dp);
            }
            if (lower == "qstr") {
                return std::string("\"") + FetchRaw_(dp) + "\"";
            }
            if (lower == "cstr") {
                std::string s = FetchRaw_(dp);
                const std::size_t nul = s.find('\0');
                if (nul != std::string::npos) {
                    s.resize(nul);
                }
                return s;
            }
            if (lower == "int") {
                return FetchLiteralInt_(dp, 10);
            }
            if (lower == "int&h") {
                return FetchLiteralInt_(dp, 16);
            }
            if (lower == "int&o") {
                return FetchLiteralInt_(dp, 8);
            }
            if (lower == "lng") {
                return FetchLiteralLng_(dp, 10);
            }
            if (lower == "lng&h") {
                return FetchLiteralLng_(dp, 16);
            }
            if (lower == "lng&o") {
                return FetchLiteralLng_(dp, 8);
            }
            if (lower == "sng") {
                return FetchLiteralSng_(dp);
            }
            if (lower == "dbl") {
                return FetchLiteralDbl_(dp);
            }
            if (lower == "tabh") {
                const int32_t n = hparam_ & 0xFFFF;
                return std::string("\r\0", 2) + static_cast<char>(n & 0xFF) + static_cast<char>((n >> 8) & 0xFF);
            }
            if (lower == "tabi") {
                const int32_t n = FetchInt_(dp) & 0xFFFF;
                return std::string("\r\0", 2) + static_cast<char>(n & 0xFF) + static_cast<char>((n >> 8) & 0xFF);
            }
            if (lower == "indent") {
                return std::string(static_cast<std::size_t>(FetchInt_(dp) & 0xFFFF), ' ');
            }
            if (lower == "newline") {
                return std::string("\r\x01");
            }
            if (lower == "newline-include") {
                return std::string("\r\x02");
            }
            if (lower == "label") {
                std::string id = GetId_(FetchInt_(dp));
                if (!id.empty() && std::isdigit(static_cast<unsigned char>(id[0]))) {
                    return id + " ";
                }
                return id + ":";
            }
            if (lower == "hprm") {
                return std::to_string(hparam_);
            }
            if (lower == "nul") {
                return "";
            }
            if (lower == "type-abbr") {
                return GetTypeAbbr_(hparam_);
            }
            if (lower == "blockname") {
                return FetchBlockName_(dp);
            }
            if (lower == "call") {
                return ParseCall_(false);
            }
            if (lower == "call()") {
                return ParseCall_(true);
            }
            if (lower == "procdecl") {
                return ParseProcDecl_(dp, false);
            }
            if (lower == "procdecl()") {
                return ParseProcDecl_(dp, true);
            }
            if (lower == "varargs") {
                return ParseVarArgs_();
            }
            if (lower == "id-list") {
                return FetchIdList_(dp);
            }
            if (lower == "open-args") {
                return SubstOpen_();
            }
            if (lower == "line-args") {
                return SubstLine_();
            }
            if (lower == "lock-args") {
                return SubstLock_();
            }
            if (lower == "keymode") {
                return SubstKey_();
            }
            if (lower == "action-verb") {
                return SubstVerb_();
            }
            if (lower == "input-args") {
                return SubstInput_();
            }
            if (lower == "id(expr)") {
                return ParseArrayExpr_();
            }
            if (lower == "id(decl)") {
                return ParseArrayDecl_();
            }
            if (lower == "thaddr") {
                return "";
            }
            return "";
        }

        static std::string Lower_(const std::string &s) {
            std::string out = s;
            std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return out;
        }

        std::string FetchIdList_(int32_t dp) {
            std::string out;
            for (std::size_t p = 2 + static_cast<std::size_t>(dp); p + 1 < token_.size(); p += 2) {
                int16_t id = static_cast<int16_t>(ReadU16_(token_, p));
                if (!out.empty()) {
                    out += ", ";
                }
                out += GetId_(id);
            }
            return out;
        }

        std::string ParseArrayExpr_() {
            const int32_t n = FetchInt_(0);
            std::string id = GetId_(FetchInt_(2)) + GetTypeSuffix_(hparam_);
            if (n <= 0) {
                return id;
            }
            std::string idx;
            for (int32_t i = n - 1; i >= 0; --i) {
                if (!idx.empty()) {
                    idx = ", " + idx;
                }
                idx = StackPeekText_(i) + idx;
            }
            return id + "(" + idx + ")";
        }

        std::string ParseArrayDecl_() {
            const int32_t nElmts = FetchInt_(0);
            std::string id = GetId_(FetchInt_(2)) + GetTypeSuffix_(hparam_);

            const int32_t ruleAsTypeId = GetSymbolId_("astype");
            const int32_t ruleDeclId = GetSymbolId_("decl");
            const int32_t ruleDeclsId = GetSymbolId_("decls");

            int32_t argC = 0;
            std::string asType;
            if (StackPeekId_(0) == ruleAsTypeId) {
                argC = 1;
                asType = " {0}";
            }

            std::string indices;
            int32_t remaining = nElmts;
            while (remaining > 0) {
                --remaining;
                indices = StackPeekText_(argC) + indices;
                ++argC;

                if ((remaining & 1) != 0) {
                    if (StackPeekId_(argC) != 0x18) {
                        indices = " TO " + indices;
                    }
                } else if (remaining != 0) {
                    indices = ", " + indices;
                }
            }

            if (!indices.empty()) {
                indices = "(" + indices + ")";
            }

            if (StackPeekId_(argC) == ruleDeclsId) {
                return StackPeekText_(argC) + ", " + id + indices + asType;
            }
            if (StackPeekId_(argC) == ruleDeclId) {
                return StackPeekText_(argC) + " " + id + indices + asType;
            }
            return id + indices + asType;
        }

        std::string ParseCall_(bool withParens) {
            const int32_t argc = FetchInt_(0);
            std::string args;
            for (int32_t i = 0; i < argc; ++i) {
                if (!args.empty()) {
                    args = ", " + args;
                }
                args = StackPeekText_(i) + args;
            }
            if (args.empty()) {
                return "";
            }
            return withParens ? ("(" + args + ")") : (" " + args);
        }

        std::string ParseVarArgs_() {
            const int32_t argc = FetchInt_(0);
            const int32_t nulArgId = GetSymbolId_("nularg");
            std::string out;
            for (int32_t i = 0; i < argc; ++i) {
                if (StackPeekId_(i) == nulArgId) {
                    continue;
                }
                std::string s = StackPeekText_(i);
                if (!s.empty()) {
                    out = ", " + s + out;
                }
            }
            if (!out.empty()) {
                out.erase(0, 2);
                out = " " + out;
            }
            return out;
        }

        std::string SubstInput_() {
            const uint8_t flags = token_.size() > 2 ? static_cast<uint8_t>(token_[2]) : 0;
            std::string out;
            if ((flags & 0x2) != 0) {
                out = "; ";
            }
            if ((flags & 0x4) != 0) {
                out += "{$+0}";
                out.push_back(((flags & 0x1) != 0) ? ';' : ',');
            }
            return out;
        }

        std::string SubstKey_() {
            const int32_t v = FetchInt_(0);
            if (v == 1) {
                return "ON";
            }
            if (v == 2) {
                return "LIST";
            }
            return "OFF";
        }

        std::string SubstVerb_() {
            static const char *verbs[] = {"OR", "AND", "PRESET", "PSET", "XOR"};
            int32_t v = FetchInt_(0);
            if (v < 0) {
                v = 0;
            }
            if (v > 4) {
                v = 4;
            }
            return verbs[v];
        }

        std::string SubstLock_() {
            const int32_t flags = FetchIntAsLong_(0);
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

        std::string SubstOpen_() {
            const int32_t flags = FetchIntAsLong_(0);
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
                lock = "SHARED";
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

        std::string SubstLine_() {
            const int32_t lineForm = pcode_ - 0xBB;
            const int32_t flags = FetchInt_(0) & 3;
            std::string bf;
            if (flags == 1) {
                bf = "B";
            } else if (flags == 2) {
                bf = "BF";
            }
            if (!bf.empty()) {
                if (lineForm == 0)
                    return "{0}, , " + bf;
                if (lineForm == 1)
                    return "{1}, {0}, " + bf;
                if (lineForm == 2)
                    return "{2}, {1}, " + bf + ", {0}";
                return "{1}, , " + bf + ", {0}";
            }
            if (lineForm == 0)
                return "{0}";
            if (lineForm == 1)
                return "{1}, {0}";
            if (lineForm == 2)
                return "{2}, {1}, , {0}";
            return "{1}, , , {0}";
        }

        bool TokenizeTag_(std::string tag, int32_t &tagType, int32_t &tagParam, std::string &tagName) {
            tagType = 4; // abs stack default
            tagParam = 0;
            const std::size_t colon = tag.find(':');
            if (colon != std::string::npos) {
                std::string param = tag.substr(colon + 1);
                tag = tag.substr(0, colon);
                if (!param.empty() && param[0] == '$') {
                    tagType = 3; // rel stack
                    int32_t v = 0;
                    if (ParseInt_(param.substr(1), v)) {
                        tagParam = v;
                    }
                } else {
                    int32_t v = 0;
                    if (ParseInt_(param, v)) {
                        tagParam = v;
                    }
                }
            }

            if (tag.rfind("##", 0) == 0) {
                tagType = 1;
                tag = tag.substr(2);
            } else if (tag.rfind('#', 0) == 0) {
                tagType = 2;
                tag = tag.substr(1);
            }
            tagName = tag;
            return true;
        }

        bool ValidateStackTag_(int32_t ruleId, const std::string &tagName, int32_t offset) {
            const std::size_t sp = stack_.size() - 1;
            if (offset < 0 || static_cast<std::size_t>(offset) >= sp) {
                return tagName.empty();
            }

            if (tagName.empty()) {
                return true;
            }

            std::vector<std::string> opts = SplitOutsideBraces_(tagName, '|');
            int32_t actual = StackPeekId_(offset);
            for (const std::string &optRaw : opts) {
                std::string opt = optRaw;
                opt.erase(std::remove_if(opt.begin(), opt.end(), [](unsigned char c) { return std::isspace(c) != 0; }), opt.end());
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
                if (!ParseInt_(opt, id)) {
                    id = GetSymbolId_(opt);
                }
                if (actual == id) {
                    return true;
                }
            }
            return false;
        }

        bool ExecuteRule_(int32_t ruleId, const std::string &ruleText) {
            std::string text = ruleText;
            std::size_t pos = 0;
            std::string out;
            std::size_t initialSp = stack_.size() - 1;
            std::size_t finalSp = stack_.size() - 1;

            if (!text.empty() && text[0] == '.') {
                FlushStack_();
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
                TokenizeTag_(tagExpr, tagType, tagParam, tagName);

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
                    if (!ValidateStackTag_(ruleId, tagName, tagParam)) {
                        while (stack_.size() > initialSp + 1) {
                            stack_.pop_back();
                        }
                        return false;
                    }
                    out += StackPeekText_(tagParam);
                    if (stack_.size() > static_cast<std::size_t>(tagParam + 1)) {
                        const std::size_t newFinal = stack_.size() - static_cast<std::size_t>(tagParam + 1) - 1;
                        finalSp = std::min(finalSp, newFinal);
                    }
                } else if (tagType == 2) {
                    out += GetTaggedItem_(tagName, tagParam);
                } else {
                    text = text.substr(0, b) + GetTaggedItem_(tagName, tagParam) + text.substr(e + 1);
                    pos = b;
                    continue;
                }

                pos = e + 1;
            }

            while (stack_.size() > finalSp + 1) {
                stack_.pop_back();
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
                if (!ValidateStackTag_(ruleId, relTag, relParam)) {
                    while (stack_.size() > initialSp + 1) {
                        stack_.pop_back();
                    }
                    return false;
                }

                const std::string repl = StackPeekText_(relParam);
                out.replace(mpos, static_cast<std::size_t>(8) + tagLen, repl);

                if (stack_.size() > static_cast<std::size_t>(relParam + 1)) {
                    const std::size_t newFinal = stack_.size() - static_cast<std::size_t>(relParam + 1) - 1;
                    finalSp = std::min(finalSp, newFinal);
                }
                mpos += repl.size();
            }

            while (stack_.size() > finalSp + 1) {
                stack_.pop_back();
            }
            stack_.push_back({ruleId, out});
            return true;
        }

        bool ReadToken_() {
            if (ip_ >= code_.size()) {
                return false;
            }

            const uint16_t w = static_cast<uint16_t>(code_[ip_]);
            pcode_ = static_cast<int32_t>(w & 0x03FF);
            hparam_ = static_cast<int32_t>((w >> 10) & 0x3F);

            auto it = parseRules_.find(pcode_);
            if (it == parseRules_.end()) {
                ++ip_;
                token_.clear();
                return true;
            }

            int32_t tokLen = it->second.tokenLen;
            std::size_t dataStartWord = ip_ + 1;
            if (tokLen < 0) {
                if (dataStartWord >= code_.size()) {
                    return false;
                }
                tokLen = static_cast<int32_t>(static_cast<uint16_t>(code_[dataStartWord]));
                ++dataStartWord;
            }

            token_.clear();
            token_.push_back(static_cast<char>(w & 0xFF));
            token_.push_back(static_cast<char>((w >> 8) & 0xFF));
            const std::size_t words = (static_cast<std::size_t>(tokLen) + 1) / 2;
            for (std::size_t i = 0; i < words && dataStartWord + i < code_.size(); ++i) {
                const uint16_t dw = static_cast<uint16_t>(code_[dataStartWord + i]);
                token_.push_back(static_cast<char>(dw & 0xFF));
                token_.push_back(static_cast<char>((dw >> 8) & 0xFF));
            }
            token_.resize(static_cast<std::size_t>(tokLen) + 2);

            ip_ = dataStartWord + words;
            return true;
        }

        void DefaultParseRule_() {
            auto it = parseRules_.find(pcode_);
            if (it == parseRules_.end()) {
                return;
            }
            for (const Rule &rule : it->second.rules) {
                std::string text = rule.text;
                std::size_t lhs = text.find("::=");
                if (lhs != std::string::npos) {
                    text = text.substr(lhs + 3);
                }
                if (ExecuteRule_(rule.id, text)) {
                    return;
                }
            }
        }

        void FlushStack_() {
            for (std::size_t i = 1; i < stack_.size(); ++i) {
                stack_[0].second += stack_[i].second;
            }
            stack_.resize(1);
        }

        bool PostProcessLine_(std::string &lineOut) {
            lineOut.clear();
            std::string &text = stack_[0].second;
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
                    if (n < 1) {
                        n = 1;
                    }
                    out.append(static_cast<std::size_t>(n), ' ');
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
                while (!lineOut.empty() && std::isspace(static_cast<unsigned char>(lineOut.back()))) {
                    lineOut.pop_back();
                }
            }
            return ready;
        }

        bool ReadLine_(std::string &lineOut) {
            if (eof_) {
                return false;
            }

            if (PostProcessLine_(lineOut)) {
                return true;
            }

            while (!eof_) {
                if (!ReadToken_()) {
                    eof_ = true;
                    break;
                }
                if (pcode_ == 8) {
                    if (moduleIndex_ + 1 < modules_.size()) {
                        ++moduleIndex_;
                        code_ = modules_[moduleIndex_];
                        ip_ = 0;
                        defType_.fill(3);
                        stack_[0].second += "\r\x01";
                        if (PostProcessLine_(lineOut)) {
                            return true;
                        }
                        continue;
                    }
                    eof_ = true;
                    break;
                }
                DefaultParseRule_();
                if (PostProcessLine_(lineOut)) {
                    return true;
                }
            }

            // Flush final buffered text.
            std::string tail = stack_[0].second;
            stack_[0].second.clear();
            while (!tail.empty() && std::isspace(static_cast<unsigned char>(tail.back()))) {
                tail.pop_back();
            }
            if (!tail.empty()) {
                lineOut = tail;
                return true;
            }
            return false;
        }
    };

} // namespace QBC
