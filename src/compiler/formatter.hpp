// QBX64 Compiler
// Copyright (c) 2026, QB64 Phoenix Edition Team

#pragma once

// Formatter — source-preserving BASIC formatter.
//
// Preserves comments (' and REM), blank lines, $METACOMMAND directives,
// inactive $IF branches, $INCLUDE lines, and _ line continuations while
// applying configurable structural indentation, spacing layout, and
// keyword casing (UPPER, lower, or CamelCase).

#include "ast.hpp"
#include "builtin_constants.hpp"
#include "builtins.hpp"
#include "comparison_operator.hpp"
#include "diagnostics.hpp"
#include "keywords.hpp"
#include "preproc_presets.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace QBC {

    struct FormatterOptions {
        bool autoIndent = true;
        int32_t autoIndentSize = 4;
        bool indentSubs = true;
        bool autoLayout = true;
        KeywordCaseStyle keywordCase = KeywordCaseStyle::Upper;
    };

    class Formatter {
      public:
        Formatter(DiagnosticSink &sink, FormatterOptions opts = {}) : sink(sink), opts(opts) {}

        // Format raw BASIC source text and write the result to 'out'.
        bool FormatText(std::string_view source, std::ostream &out) {
            std::string formatted = FormatSource(source, "<stream>");
            out.write(formatted.data(), static_cast<std::streamsize>(formatted.size()));
            return !sink.HasErrors() && static_cast<bool>(out);
        }

        // Legacy AST entry point kept for interface compatibility.
        bool Format(const TranslationUnit &tu, std::ostream &out) {
            (void)tu;
            (void)out;
            return !sink.HasErrors();
        }

        // Format source text in memory, returning the formatted BASIC source.
        [[nodiscard]] std::string FormatSource(std::string_view source, std::string_view filename) {
            (void)filename;
            if (source.empty()) {
                return {};
            }

            const std::string lineEnding = DetectLineEnding(source);
            const std::vector<PhysicalLine> lines = SplitLines(source);
            const std::vector<LogicalGroup> groups = GroupLogicalLines(lines);

            std::vector<BlockEntry> blockStack;
            std::unordered_map<std::string, std::string> firstSeenIdentifiers;
            bool formattingEnabled = true;

            std::string output;
            output.reserve(source.size() + 128);

            for (std::size_t gIdx = 0; gIdx < groups.size(); ++gIdx) {
                const LogicalGroup &group = groups[gIdx];
                if (const auto formatToggle = DetectFormatToggle(group)) {
                    formattingEnabled = *formatToggle;
                    EmitUnchangedGroup(lines, group, lineEnding, output);
                    continue;
                }

                if (!formattingEnabled) {
                    EmitUnchangedGroup(lines, group, lineEnding, output);
                    continue;
                }

                if (group.tokens.empty() && group.lineTokens.size() == 1 && !HasAnyCommentOrCode(group.lineTokens[0])) {
                    // Blank line: strip stray whitespace, keep empty line
                    if (lines[group.startLine].hasEol) {
                        output.append(lineEnding);
                    }
                    continue;
                }

                const int32_t indentBefore = CountIndentedBlocks(blockStack);
                const LineIndentDelta delta = ApplyBlockTransitions(group.tokens, blockStack);
                const int32_t effectiveIndent = std::max<int32_t>(0, indentBefore - delta.preDedent);

                bool inData = false;
                for (std::size_t k = 0; k < group.lineTokens.size(); ++k) {
                    const PhysicalLine &phys = lines[group.startLine + k];
                    const std::vector<FmtToken> &toks = group.lineTokens[k];

                    if (toks.empty()) {
                        if (phys.hasEol) {
                            output.append(lineEnding);
                        }
                        continue;
                    }

                    const int32_t lineLevel = (k == 0) ? effectiveIndent : (effectiveIndent + 1);
                    FormatPhysicalLine(phys, toks, lineLevel, group.isColonPayloadMeta, lineEnding, firstSeenIdentifiers, inData, output);
                }
            }

            return output;
        }

      private:
        DiagnosticSink &sink;
        FormatterOptions opts;

        enum class FmtTokKind : uint8_t {
            Keyword,
            Builtin,
            GlBuiltin,
            BuiltinConstant,
            Identifier,
            Number,
            String,
            Metacommand,
            Operator,
            LParen,
            RParen,
            LBracket,
            RBracket,
            Comma,
            Semicolon,
            Colon,
            Dot,
            Hash,
            Question,
            Continuation,
            RemComment,
            Comment,
            Raw,
        };

        struct FmtToken {
            FmtTokKind kind = FmtTokKind::Raw;
            TokenKind kwKind = TokenKind::Identifier;
            std::string raw;
            std::string upper;
            std::string remTail; // Used for RemComment (text after REM)
            std::string wsBefore;
            bool afterDot = false;
            bool isValueBuiltin = false;
        };

        struct PhysicalLine {
            std::string text;
            bool hasEol = false;
        };

        struct LogicalGroup {
            std::size_t startLine = 0;
            std::vector<std::vector<FmtToken>> lineTokens;
            std::vector<FmtToken> tokens; // Flattened code tokens (without comments/continuations)
            bool isColonPayloadMeta = false;
        };

        enum class FmtBlockKind : uint8_t {
            Sub,
            Function,
            DeclareLibrary,
            If,
            Select,
            CaseClause,
            For,
            Do,
            While,
            Type,
            Enum,
            Def,
            MetaIf,
        };

        struct BlockEntry {
            FmtBlockKind kind;
            bool indented = true;
        };

        struct LineIndentDelta {
            int32_t preDedent = 0;
        };

        [[nodiscard]] static std::string DetectLineEnding(std::string_view source) {
            for (std::size_t i = 0; i + 1 < source.size(); ++i) {
                if (source[i] == '\r' && source[i + 1] == '\n') {
                    return "\r\n";
                }
            }
            return "\n";
        }

        [[nodiscard]] static std::vector<PhysicalLine> SplitLines(std::string_view source) {
            std::vector<PhysicalLine> lines;
            std::size_t i = 0;
            while (i < source.size()) {
                std::size_t start = i;
                while (i < source.size() && source[i] != '\r' && source[i] != '\n') {
                    ++i;
                }
                PhysicalLine line;
                line.text.assign(source.substr(start, i - start));
                if (i < source.size()) {
                    line.hasEol = true;
                    if (source[i] == '\r' && i + 1 < source.size() && source[i + 1] == '\n') {
                        i += 2;
                    } else {
                        ++i;
                    }
                }
                lines.push_back(std::move(line));
            }
            return lines;
        }

        [[nodiscard]] static bool IsTypeSuffixStart(std::string_view text, std::size_t pos) {
            if (pos >= text.size()) {
                return false;
            }
            const char c = text[pos];
            return c == '$' || c == '%' || c == '&' || c == '!' || c == '#' || c == '~' || c == '`';
        }

        static void ConsumeNumericOrNameSuffix(std::string_view text, std::size_t &pos, std::string &out) {
            auto match = [&](std::string_view suffix) -> bool {
                if (pos + suffix.size() > text.size() || text.compare(pos, suffix.size(), suffix) != 0) {
                    return false;
                }
                out.append(suffix);
                pos += suffix.size();
                return true;
            };

            if (pos < text.size() && text[pos] == '$') {
                out.push_back(text[pos++]);
                while (pos < text.size() && QBX::String::IsDecimalDigit(text[pos])) {
                    out.push_back(text[pos++]);
                }
                return;
            }

            if (match("~`") || match("`")) {
                while (pos < text.size() && QBX::String::IsDecimalDigit(text[pos])) {
                    out.push_back(text[pos++]);
                }
                return;
            }

            (void)(match("~%&") || match("~&&") || match("~%%") || match("~%") || match("~&") || match("%&") || match("&&") || match("%%") || match("##") ||
                   match("%") || match("&") || match("!") || match("#"));
        }

        [[nodiscard]] static bool IsColonPayloadMetacommand(TokenKind kwKind) {
            switch (kwKind) {
            case TokenKind::MetaInclude:
            case TokenKind::MetaIncludeOnce:
            case TokenKind::MetaStatic:
            case TokenKind::MetaDynamic:
            case TokenKind::MetaFormat:
            case TokenKind::MetaChecking:
            case TokenKind::MetaAsserts:
            case TokenKind::MetaConsole:
            case TokenKind::MetaScreenhide:
            case TokenKind::MetaScreenshow:
            case TokenKind::MetaResize:
            case TokenKind::MetaError:
            case TokenKind::MetaErrorLocation:
            case TokenKind::MetaColor:
            case TokenKind::MetaExeIcon:
            case TokenKind::MetaMidiSoundfont:
            case TokenKind::MetaNoPrefix:
            case TokenKind::MetaDebug:
            case TokenKind::MetaEmbed:
            case TokenKind::MetaUnstable:
            case TokenKind::MetaUseLibrary:
            case TokenKind::MetaVersionInfo:
            case TokenKind::MetaAlign:
                return true;
            default:
                return false;
            }
        }

        [[nodiscard]] static std::string MakeGlProperCase(std::string_view upperName, std::string_view cppStem) {
            if (QBX::String::BeginsWith(upperName, "_GLU")) {
                std::string res("_glu");
                if (cppStem.size() > 3) {
                    res.append(cppStem.substr(3));
                }
                return res;
            }
            std::string res("_gl");
            res.append(cppStem);
            return res;
        }

        [[nodiscard]] static std::string_view LookupGlCamelName(std::string_view upper) {
            static const std::unordered_map<std::string_view, std::string> table = [] {
                std::unordered_map<std::string_view, std::string> m;
                m.reserve(400);
#define QBC_GL_BUILTIN(id, name, cpp, min, max, ...) m.emplace(name, MakeGlProperCase(name, #cpp));
#define QBC_GL_FUNCTION(id, name, cpp, typeRef, min, max, ...) m.emplace(name, MakeGlProperCase(name, #cpp));
#include "gl_builtins.inc"
#undef QBC_GL_BUILTIN
#undef QBC_GL_FUNCTION
                m.emplace("_GLGETSTRING$", "_glGetString$");
                m.emplace("_GLUERRORSTRING$", "_gluErrorString$");
                m.emplace("_GLUGETSTRING$", "_gluGetString$");
                return m;
            }();
            auto it = table.find(upper);
            return it == table.end() ? std::string_view{} : std::string_view(it->second);
        }

        [[nodiscard]] static bool IsPolymorphicValueBuiltin(std::string_view upper) {
            return upper == Keyword::K__CAST || upper == Keyword::K__IIF || upper == Keyword::K__ROL || upper == Keyword::K__ROR || upper == Keyword::K__SHL ||
                   upper == Keyword::K__SHR;
        }

        static void ClassifyWordToken(FmtToken &tok, bool isPreprocExpressionLine) {
            if (tok.afterDot) {
                tok.kind = FmtTokKind::Identifier;
                return;
            }

            if (isPreprocExpressionLine) {
                const TokenKind kw = LookupKeyword(tok.upper);
                if (kw != TokenKind::Identifier) {
                    tok.kind = (kw == TokenKind::KwExtBuiltin) ? FmtTokKind::Builtin : FmtTokKind::Keyword;
                    tok.kwKind = kw;
                    return;
                }
                if (tok.upper == "DEFINED" || tok.upper == "UNDEFINED") {
                    tok.kind = FmtTokKind::Builtin;
                    tok.isValueBuiltin = true;
                    return;
                }
                if (FindPreprocPreset(tok.upper) || IsBuiltinConstantName(tok.upper)) {
                    tok.kind = FmtTokKind::BuiltinConstant;
                    return;
                }
                tok.kind = FmtTokKind::Identifier;
                return;
            }

            const TokenKind kw = LookupKeyword(tok.upper);
            if (kw != TokenKind::Identifier) {
                tok.kind = (kw == TokenKind::KwExtBuiltin) ? FmtTokKind::Builtin : FmtTokKind::Keyword;
                tok.kwKind = kw;
                if (const BuiltinInfo *bi = Builtins::Get().Lookup(tok.upper)) {
                    tok.isValueBuiltin = (bi->returnType != nullptr);
                }
                if (IsPolymorphicValueBuiltin(tok.upper)) {
                    tok.isValueBuiltin = true;
                }
                return;
            }

            if (tok.upper == Keyword::K__GL) {
                tok.kind = FmtTokKind::Keyword;
                return;
            }

            if (!LookupGlCamelName(tok.upper).empty()) {
                tok.kind = FmtTokKind::GlBuiltin;
                if (const BuiltinInfo *bi = Builtins::Get().Lookup(tok.upper)) {
                    tok.isValueBuiltin = (bi->returnType != nullptr);
                }
                return;
            }

            if (IsBuiltinConstantName(tok.upper)) {
                tok.kind = FmtTokKind::BuiltinConstant;
                return;
            }

            tok.kind = FmtTokKind::Identifier;
        }

        [[nodiscard]] static std::vector<FmtToken> TokenizePhysicalLine(std::string_view lineText, bool &outColonPayloadMeta) {
            outColonPayloadMeta = false;
            std::vector<FmtToken> tokens;
            std::size_t i = 0;

            auto isPreprocExpressionLine = [&]() {
                if (tokens.empty() || tokens.front().kind != FmtTokKind::Metacommand) {
                    return false;
                }
                switch (tokens.front().kwKind) {
                case TokenKind::MetaIf:
                case TokenKind::MetaElseIf:
                case TokenKind::MetaLet:
                case TokenKind::MetaPrint:
                case TokenKind::MetaWarning:
                    return true;
                default:
                    return false;
                }
            };

            auto readWs = [&]() -> std::string {
                const std::size_t start = i;
                while (i < lineText.size() && (lineText[i] == ' ' || lineText[i] == '\t')) {
                    ++i;
                }
                return std::string(lineText.substr(start, i - start));
            };

            while (i < lineText.size()) {
                std::string ws = readWs();
                if (i >= lineText.size()) {
                    break;
                }

                const char c = lineText[i];
                const bool afterDot = !tokens.empty() && tokens.back().kind == FmtTokKind::Dot;

                const bool isString = c == '"' || (c == '\'' && isPreprocExpressionLine());
                if (c == '\'' && !isString) {
                    FmtToken tok;
                    tok.kind = FmtTokKind::Comment;
                    tok.wsBefore = std::move(ws);
                    tok.raw.assign(lineText.substr(i));
                    tokens.push_back(std::move(tok));
                    break;
                }

                if (isString) {
                    const std::size_t start = i++;
                    while (i < lineText.size()) {
                        if (lineText[i] == c) {
                            ++i;
                            break;
                        }
                        ++i;
                    }
                    FmtToken tok;
                    tok.kind = FmtTokKind::String;
                    tok.wsBefore = std::move(ws);
                    tok.raw.assign(lineText.substr(start, i - start));
                    tokens.push_back(std::move(tok));
                    continue;
                }

                // Metacommand starting with $ (when first non-whitespace token on line)
                if (tokens.empty() && c == '$' && i + 1 < lineText.size() && QBX::String::IsAlphabetic(lineText[i + 1])) {
                    const std::size_t start = i++;
                    while (i < lineText.size() && (QBX::String::IsAlphanumeric(lineText[i]) || lineText[i] == '_')) {
                        ++i;
                    }
                    FmtToken tok;
                    tok.wsBefore = std::move(ws);
                    tok.raw.assign(lineText.substr(start, i - start));
                    tok.upper = QBX::String::ToUpper(tok.raw);
                    tok.kwKind = LookupKeyword(tok.upper);
                    tok.kind = (tok.kwKind != TokenKind::Identifier) ? FmtTokKind::Metacommand : FmtTokKind::Raw;
                    const bool colonPayload = (tok.kind == FmtTokKind::Metacommand && IsColonPayloadMetacommand(tok.kwKind));
                    tokens.push_back(std::move(tok));

                    if (colonPayload && i < lineText.size()) {
                        outColonPayloadMeta = true;
                        // Keep rest of metacommand arguments intact (e.g. :ONLY, :'qb.bi') before optional trailing ' comment
                        std::string tailWs = readWs();
                        if (i < lineText.size()) {
                            std::size_t tailEnd = i;
                            bool inSingle = false;
                            bool inDouble = false;
                            while (tailEnd < lineText.size()) {
                                const char tc = lineText[tailEnd];
                                if (tc == '"' && !inSingle) {
                                    inDouble = !inDouble;
                                } else if (tc == '\'' && !inDouble && tokens.back().kwKind != TokenKind::MetaInclude &&
                                           tokens.back().kwKind != TokenKind::MetaExeIcon && tokens.back().kwKind != TokenKind::MetaEmbed &&
                                           tokens.back().kwKind != TokenKind::MetaMidiSoundfont && tokens.back().kwKind != TokenKind::MetaUseLibrary) {
                                    // Unquoted comment after colon metacommand (e.g., $CONSOLE:ONLY 'comment)
                                    break;
                                } else if (tc == '\'' && !inDouble) {
                                    // For quoted path metacommands ($INCLUDE:'file'), stop at ' only after whitespace unless opening string
                                    if (inSingle) {
                                        inSingle = false;
                                    } else if (tailEnd > i && (lineText[tailEnd - 1] == ' ' || lineText[tailEnd - 1] == '\t')) {
                                        break;
                                    } else {
                                        inSingle = true;
                                    }
                                }
                                ++tailEnd;
                            }

                            std::size_t trimmedEnd = tailEnd;
                            while (trimmedEnd > i && (lineText[trimmedEnd - 1] == ' ' || lineText[trimmedEnd - 1] == '\t')) {
                                --trimmedEnd;
                            }
                            if (trimmedEnd > i) {
                                FmtToken payload;
                                payload.kind = FmtTokKind::Raw;
                                payload.wsBefore = std::move(tailWs);
                                payload.raw.assign(lineText.substr(i, trimmedEnd - i));
                                tokens.push_back(std::move(payload));
                            }
                            if (tailEnd < lineText.size()) {
                                FmtToken comment;
                                comment.kind = FmtTokKind::Comment;
                                comment.wsBefore = std::string(lineText.substr(trimmedEnd, tailEnd - trimmedEnd));
                                comment.raw.assign(lineText.substr(tailEnd));
                                tokens.push_back(std::move(comment));
                            }
                            break;
                        }
                    }
                    continue;
                }

                // Radix literals, including QuickBASIC's bare & octal spelling.
                if (c == '&' && i + 1 < lineText.size()) {
                    const char prefix = QBX::String::ToUpper(lineText[i + 1]);
                    const bool bareOctal = QBX::String::IsDecimalDigit(prefix);
                    if (bareOctal || prefix == 'H' || prefix == 'O' || prefix == 'B') {
                        const std::size_t start = i;
                        i += bareOctal ? 1 : 2;
                        while (i < lineText.size() && QBX::String::IsAlphanumeric(lineText[i])) {
                            ++i;
                        }
                        std::string numText(lineText.substr(start, i - start));
                        ConsumeNumericOrNameSuffix(lineText, i, numText);
                        FmtToken tok;
                        tok.kind = FmtTokKind::Number;
                        tok.wsBefore = std::move(ws);
                        tok.raw = std::move(numText);
                        tokens.push_back(std::move(tok));
                        continue;
                    }
                }

                // Preprocessor architecture defines beginning with digits (32BIT, 64BIT).
                if (isPreprocExpressionLine() && QBX::String::IsDecimalDigit(c)) {
                    std::size_t scan = i;
                    while (scan < lineText.size() && (QBX::String::IsAlphanumeric(lineText[scan]) || lineText[scan] == '_')) {
                        ++scan;
                    }
                    std::string candidate(lineText.substr(i, scan - i));
                    std::string candidateUpper = QBX::String::ToUpper(candidate);
                    if (candidateUpper == "32BIT" || candidateUpper == "64BIT") {
                        i = scan;
                        FmtToken tok;
                        tok.kind = FmtTokKind::BuiltinConstant;
                        tok.wsBefore = std::move(ws);
                        tok.raw = std::move(candidate);
                        tok.upper = std::move(candidateUpper);
                        tokens.push_back(std::move(tok));
                        continue;
                    }
                }

                // Decimal / floating-point literals (or .5 when dot isn't member access)
                if (QBX::String::IsDecimalDigit(c) ||
                    (c == '.' && !afterDot && i + 1 < lineText.size() && QBX::String::IsDecimalDigit(lineText[i + 1]) &&
                     (tokens.empty() || (tokens.back().kind != FmtTokKind::Identifier && tokens.back().kind != FmtTokKind::Keyword &&
                                         tokens.back().kind != FmtTokKind::Builtin && tokens.back().kind != FmtTokKind::GlBuiltin &&
                                         tokens.back().kind != FmtTokKind::BuiltinConstant && tokens.back().kind != FmtTokKind::RParen)))) {
                    const std::size_t start = i;
                    while (i < lineText.size() && QBX::String::IsDecimalDigit(lineText[i])) {
                        ++i;
                    }
                    if (i < lineText.size() && lineText[i] == '.') {
                        ++i;
                        while (i < lineText.size() && QBX::String::IsDecimalDigit(lineText[i])) {
                            ++i;
                        }
                        // Support semantic version literals (e.g. 4.7.0) in preprocessor expressions.
                        while (isPreprocExpressionLine() && i + 1 < lineText.size() && lineText[i] == '.' && QBX::String::IsDecimalDigit(lineText[i + 1])) {
                            ++i;
                            while (i < lineText.size() && QBX::String::IsDecimalDigit(lineText[i])) {
                                ++i;
                            }
                        }
                    }
                    if (i < lineText.size() &&
                        (lineText[i] == 'E' || lineText[i] == 'e' || lineText[i] == 'D' || lineText[i] == 'd' || lineText[i] == 'F' || lineText[i] == 'f')) {
                        const std::size_t expPos = i;
                        if (i + 1 < lineText.size() &&
                            (QBX::String::IsDecimalDigit(lineText[i + 1]) ||
                             ((lineText[i + 1] == '+' || lineText[i + 1] == '-') && i + 2 < lineText.size() && QBX::String::IsDecimalDigit(lineText[i + 2])))) {
                            ++i;
                            if (lineText[i] == '+' || lineText[i] == '-') {
                                ++i;
                            }
                            while (i < lineText.size() && QBX::String::IsDecimalDigit(lineText[i])) {
                                ++i;
                            }
                        } else {
                            i = expPos;
                        }
                    }
                    std::string numText(lineText.substr(start, i - start));
                    ConsumeNumericOrNameSuffix(lineText, i, numText);
                    FmtToken tok;
                    tok.kind = FmtTokKind::Number;
                    tok.wsBefore = std::move(ws);
                    tok.raw = std::move(numText);
                    tokens.push_back(std::move(tok));
                    continue;
                }

                // The lexer recognizes a continuation only after code and before a physical line break.
                if (c == '_' && !tokens.empty()) {
                    std::size_t look = i + 1;
                    while (look < lineText.size() && (lineText[look] == ' ' || lineText[look] == '\t')) {
                        ++look;
                    }
                    if (look == lineText.size()) {
                        FmtToken tok;
                        tok.kind = FmtTokKind::Continuation;
                        tok.wsBefore = std::move(ws);
                        tok.raw = "_";
                        ++i;
                        tokens.push_back(std::move(tok));
                        continue;
                    }
                }

                // Identifier, keyword, builtin, or constant (starting with alpha or _)
                // Wait: numeric/preproc tokens starting with digits like 32BIT/64BIT in $IF can also reach decimal rule unless handled;
                // handled below in ClassifyWordToken when needed. Here read alpha/_ identifiers and optional suffix.
                if (QBX::String::IsAlphabetic(c) || c == '_') {
                    const std::size_t start = i++;
                    while (i < lineText.size() && (QBX::String::IsAlphanumeric(lineText[i]) || lineText[i] == '_')) {
                        ++i;
                    }
                    std::string word(lineText.substr(start, i - start));
                    std::string wordUpper = QBX::String::ToUpper(word);

                    if (!afterDot) {
                        TokenKind baseKw = LookupKeyword(wordUpper);
                        if (baseKw == TokenKind::KwRem && !IsTypeSuffixStart(lineText, i)) {
                            FmtToken rem;
                            rem.kind = FmtTokKind::RemComment;
                            rem.kwKind = TokenKind::KwRem;
                            rem.wsBefore = std::move(ws);
                            rem.raw = word;
                            rem.upper = std::move(wordUpper);
                            rem.remTail.assign(lineText.substr(i));
                            tokens.push_back(std::move(rem));
                            break;
                        }
                    }

                    std::string fullWord = std::move(word);
                    if (IsTypeSuffixStart(lineText, i)) {
                        ConsumeNumericOrNameSuffix(lineText, i, fullWord);
                    }

                    FmtToken tok;
                    tok.wsBefore = std::move(ws);
                    tok.raw = std::move(fullWord);
                    tok.upper = QBX::String::ToUpper(tok.raw);
                    tok.afterDot = afterDot;
                    ClassifyWordToken(tok, isPreprocExpressionLine());
                    tokens.push_back(std::move(tok));
                    continue;
                }

                const auto comparison = MatchCompoundComparison(lineText, i);
                const bool compactShift = (c == '<' || c == '>') && i + 1 < lineText.size() && lineText[i + 1] == c;
                if (comparison || compactShift) {
                    const std::size_t end = comparison ? comparison->end : i + 2;
                    const std::string_view spelling = lineText.substr(i, end - i);
                    FmtToken tok;
                    tok.kind = FmtTokKind::Operator;
                    tok.wsBefore = std::move(ws);
                    tok.raw.assign(spelling);
                    tok.upper.assign(comparison ? comparison->spelling : spelling);
                    i = end;
                    tokens.push_back(std::move(tok));
                    continue;
                }

                // Single-char punctuation & operators
                FmtToken tok;
                tok.wsBefore = std::move(ws);
                tok.raw.assign(1, c);
                tok.upper = tok.raw;
                ++i;

                switch (c) {
                case '(':
                    tok.kind = FmtTokKind::LParen;
                    break;
                case ')':
                    tok.kind = FmtTokKind::RParen;
                    break;
                case '[':
                    tok.kind = FmtTokKind::LBracket;
                    break;
                case ']':
                    tok.kind = FmtTokKind::RBracket;
                    break;
                case ',':
                    tok.kind = FmtTokKind::Comma;
                    break;
                case ';':
                    tok.kind = FmtTokKind::Semicolon;
                    break;
                case ':':
                    tok.kind = FmtTokKind::Colon;
                    break;
                case '.':
                    tok.kind = FmtTokKind::Dot;
                    break;
                case '#':
                    tok.kind = FmtTokKind::Hash;
                    break;
                case '?':
                    tok.kind = FmtTokKind::Question;
                    break;
                case '+':
                case '-':
                case '*':
                case '/':
                case '\\':
                case '^':
                case '=':
                case '<':
                case '>':
                    tok.kind = FmtTokKind::Operator;
                    break;
                default:
                    tok.kind = FmtTokKind::Raw;
                    break;
                }
                tokens.push_back(std::move(tok));
            }

            return tokens;
        }

        [[nodiscard]] static bool EndsWithContinuation(const std::vector<FmtToken> &toks) {
            for (auto it = toks.rbegin(); it != toks.rend(); ++it) {
                if (it->kind == FmtTokKind::Comment || it->kind == FmtTokKind::RemComment) {
                    continue;
                }
                return it->kind == FmtTokKind::Continuation;
            }
            return false;
        }

        [[nodiscard]] static std::vector<LogicalGroup> GroupLogicalLines(const std::vector<PhysicalLine> &lines) {
            std::vector<LogicalGroup> groups;
            std::size_t i = 0;

            while (i < lines.size()) {
                LogicalGroup group;
                group.startLine = i;

                while (i < lines.size()) {
                    bool colonPayload = false;
                    std::vector<FmtToken> physTokens = TokenizePhysicalLine(lines[i].text, colonPayload);
                    if (group.lineTokens.empty()) {
                        group.isColonPayloadMeta = colonPayload;
                    }

                    const bool continued = EndsWithContinuation(physTokens);
                    for (const FmtToken &tok : physTokens) {
                        if (tok.kind != FmtTokKind::Comment && tok.kind != FmtTokKind::RemComment && tok.kind != FmtTokKind::Continuation) {
                            group.tokens.push_back(tok);
                        }
                    }
                    group.lineTokens.push_back(std::move(physTokens));
                    ++i;

                    if (!continued) {
                        break;
                    }
                }

                groups.push_back(std::move(group));
            }

            return groups;
        }

        [[nodiscard]] static bool HasAnyCommentOrCode(const std::vector<FmtToken> &toks) {
            return !toks.empty();
        }

        [[nodiscard]] static std::optional<bool> ParseFormatComment(std::string_view text) {
            constexpr std::string_view formatKeyword = "$FORMAT";
            const std::string comment = QBX::String::TrimCopy(text);
            const std::string upper = QBX::String::ToUpper(comment);
            if (!QBX::String::BeginsWith(upper, formatKeyword) || comment.size() <= formatKeyword.size() || comment[formatKeyword.size()] != ':') {
                return std::nullopt;
            }
            const std::string argument = QBX::String::ToUpper(QBX::String::TrimCopy(std::string_view(comment).substr(formatKeyword.size() + 1)));
            if (argument == "OFF") {
                return false;
            }
            if (argument == "ON") {
                return true;
            }
            return std::nullopt;
        }

        [[nodiscard]] static std::optional<bool> DetectFormatToggle(const LogicalGroup &group) {
            if (!group.tokens.empty() || group.lineTokens.size() != 1) {
                return std::nullopt;
            }

            for (const FmtToken &token : group.lineTokens.front()) {
                if (token.kind == FmtTokKind::Comment && !token.raw.empty() && token.raw.front() == '\'') {
                    return ParseFormatComment(std::string_view(token.raw).substr(1));
                }
                if (token.kind == FmtTokKind::RemComment) {
                    return ParseFormatComment(token.remTail);
                }
            }
            return std::nullopt;
        }

        static void EmitUnchangedGroup(const std::vector<PhysicalLine> &lines, const LogicalGroup &group, const std::string &lineEnding, std::string &out) {
            for (std::size_t k = 0; k < group.lineTokens.size(); ++k) {
                const PhysicalLine &phys = lines[group.startLine + k];
                out.append(phys.text);
                if (phys.hasEol) {
                    out.append(lineEnding);
                }
            }
        }

        [[nodiscard]] static int32_t CountIndentedBlocks(const std::vector<BlockEntry> &stack) {
            int32_t count = 0;
            for (const BlockEntry &entry : stack) {
                if (entry.indented) {
                    ++count;
                }
            }
            return count;
        }

        static int32_t PopBlockKind(std::vector<BlockEntry> &stack, FmtBlockKind kind) {
            for (std::size_t idx = stack.size(); idx > 0; --idx) {
                if (stack[idx - 1].kind == kind) {
                    int32_t dedent = 0;
                    for (std::size_t j = idx - 1; j < stack.size(); ++j) {
                        if (stack[j].indented) {
                            ++dedent;
                        }
                    }
                    stack.resize(idx - 1);
                    return dedent;
                }
            }
            return 0;
        }

        [[nodiscard]] static std::size_t SkipLeadingLineLabel(const std::vector<FmtToken> &toks) {
            if (toks.empty()) {
                return 0;
            }
            if (toks[0].kind == FmtTokKind::Number) {
                return 1;
            }
            if (toks.size() >= 2 && toks[0].kind == FmtTokKind::Identifier && toks[1].kind == FmtTokKind::Colon) {
                return 2;
            }
            return 0;
        }

        [[nodiscard]] static bool HasMatchingThenBlockStart(const std::vector<FmtToken> &toks, std::size_t ifIndex, std::size_t stmtEnd) {
            int32_t parenDepth = 0;
            for (std::size_t i = ifIndex + 1; i < stmtEnd; ++i) {
                if (toks[i].kind == FmtTokKind::LParen) {
                    ++parenDepth;
                } else if (toks[i].kind == FmtTokKind::RParen && parenDepth > 0) {
                    --parenDepth;
                } else if (parenDepth == 0 && toks[i].kind == FmtTokKind::Keyword && toks[i].kwKind == TokenKind::KwThen) {
                    // Multi-line IF iff nothing follows THEN on this logical statement
                    return (i + 1) >= stmtEnd;
                }
            }
            return false;
        }

        [[nodiscard]] LineIndentDelta ApplyBlockTransitions(const std::vector<FmtToken> &toks, std::vector<BlockEntry> &stack) const {
            LineIndentDelta delta;
            if (toks.empty()) {
                return delta;
            }

            // Handle preprocessor directives first ($IF / $ELSEIF / $ELSE / $END IF / $ENDIF)
            if (toks[0].kind == FmtTokKind::Metacommand) {
                switch (toks[0].kwKind) {
                case TokenKind::MetaIf:
                    stack.push_back(BlockEntry{FmtBlockKind::MetaIf, true});
                    return delta;
                case TokenKind::MetaElseIf:
                case TokenKind::MetaElse:
                    if (!stack.empty() && stack.back().kind == FmtBlockKind::MetaIf) {
                        delta.preDedent = 1;
                    }
                    return delta;
                case TokenKind::MetaEndIf:
                    // MetaEndIf covers both $ENDIF and $END (checked with IF)
                    if (toks[0].upper == Keyword::K__DOLLARENDIF ||
                        (toks.size() >= 2 && toks[1].kind == FmtTokKind::Keyword && toks[1].kwKind == TokenKind::KwIf)) {
                        delta.preDedent = PopBlockKind(stack, FmtBlockKind::MetaIf);
                    }
                    return delta;
                default:
                    return delta;
                }
            }

            std::size_t cursor = SkipLeadingLineLabel(toks);
            bool appliedPreDedent = false;
            auto addPreDedent = [&](int32_t n) {
                if (!appliedPreDedent) {
                    delta.preDedent += n;
                }
            };

            while (cursor < toks.size()) {
                if (toks[cursor].kind == FmtTokKind::Colon) {
                    ++cursor;
                    continue;
                }

                // Single-line IF ... THEN <stmt> consumes the rest of the logical line
                std::size_t segEnd = cursor;
                while (segEnd < toks.size() && toks[segEnd].kind != FmtTokKind::Colon) {
                    ++segEnd;
                }

                const FmtToken &head = toks[cursor];
                if (head.kind == FmtTokKind::Keyword) {
                    switch (head.kwKind) {
                    case TokenKind::KwElseIf:
                        if (!stack.empty() && stack.back().kind == FmtBlockKind::If) {
                            addPreDedent(1);
                        }
                        appliedPreDedent = true;
                        break;

                    case TokenKind::KwElse:
                        if (!stack.empty() && stack.back().kind == FmtBlockKind::If) {
                            addPreDedent(1);
                        }
                        appliedPreDedent = true;
                        // Support `ELSE IF cond THEN` (two keywords instead of ELSEIF)
                        if (cursor + 1 < toks.size() && toks[cursor + 1].kind == FmtTokKind::Keyword && toks[cursor + 1].kwKind == TokenKind::KwIf) {
                            cursor = cursor + 1;
                            continue;
                        }
                        break;

                    case TokenKind::KwIf:
                        if (HasMatchingThenBlockStart(toks, cursor, toks.size())) {
                            stack.push_back(BlockEntry{FmtBlockKind::If, true});
                        }
                        return delta;

                    case TokenKind::KwSub:
                        stack.push_back(BlockEntry{FmtBlockKind::Sub, opts.indentSubs});
                        return delta;

                    case TokenKind::KwFunction:
                        stack.push_back(BlockEntry{FmtBlockKind::Function, opts.indentSubs});
                        return delta;

                    case TokenKind::KwStatic:
                        if (cursor + 1 < segEnd && toks[cursor + 1].kind == FmtTokKind::Keyword) {
                            if (toks[cursor + 1].kwKind == TokenKind::KwSub) {
                                stack.push_back(BlockEntry{FmtBlockKind::Sub, opts.indentSubs});
                                return delta;
                            }
                            if (toks[cursor + 1].kwKind == TokenKind::KwFunction) {
                                stack.push_back(BlockEntry{FmtBlockKind::Function, opts.indentSubs});
                                return delta;
                            }
                        }
                        break;

                    case TokenKind::KwDeclare: {
                        // DECLARE [STATIC|DYNAMIC|CUSTOMTYPE] LIBRARY opens a block closed by END DECLARE;
                        // DECLARE SUB / DECLARE FUNCTION is single-line.
                        for (std::size_t k = cursor + 1; k < segEnd; ++k) {
                            if (toks[k].kind == FmtTokKind::Keyword && toks[k].kwKind == TokenKind::KwLibrary) {
                                stack.push_back(BlockEntry{FmtBlockKind::DeclareLibrary, true});
                                return delta;
                            }
                            if (toks[k].kind == FmtTokKind::Keyword && (toks[k].kwKind == TokenKind::KwSub || toks[k].kwKind == TokenKind::KwFunction)) {
                                break;
                            }
                        }
                        break;
                    }

                    case TokenKind::KwSelect:
                        stack.push_back(BlockEntry{FmtBlockKind::Select, true});
                        break;

                    case TokenKind::KwCase: {
                        if (!stack.empty() && stack.back().kind == FmtBlockKind::CaseClause) {
                            addPreDedent(PopBlockKind(stack, FmtBlockKind::CaseClause));
                        }
                        appliedPreDedent = true;
                        stack.push_back(BlockEntry{FmtBlockKind::CaseClause, true});
                        break;
                    }

                    case TokenKind::KwFor:
                        stack.push_back(BlockEntry{FmtBlockKind::For, true});
                        break;

                    case TokenKind::KwNext: {
                        int32_t count = 1;
                        for (std::size_t k = cursor + 1; k < segEnd; ++k) {
                            if (toks[k].kind == FmtTokKind::Comma) {
                                ++count;
                            }
                        }
                        int32_t dedent = 0;
                        for (int32_t n = 0; n < count; ++n) {
                            dedent += PopBlockKind(stack, FmtBlockKind::For);
                        }
                        addPreDedent(dedent);
                        appliedPreDedent = true;
                        break;
                    }

                    case TokenKind::KwDo:
                        stack.push_back(BlockEntry{FmtBlockKind::Do, true});
                        break;

                    case TokenKind::KwLoop:
                        addPreDedent(PopBlockKind(stack, FmtBlockKind::Do));
                        appliedPreDedent = true;
                        break;

                    case TokenKind::KwWhile:
                        stack.push_back(BlockEntry{FmtBlockKind::While, true});
                        break;

                    case TokenKind::KwWend:
                        addPreDedent(PopBlockKind(stack, FmtBlockKind::While));
                        appliedPreDedent = true;
                        break;

                    case TokenKind::KwExtAligned:
                    case TokenKind::KwExtPacked:
                        if (cursor + 1 < segEnd && toks[cursor + 1].kind == FmtTokKind::Keyword && toks[cursor + 1].kwKind == TokenKind::KwType) {
                            ++cursor;
                            continue;
                        }
                        break;

                    case TokenKind::KwType:
                        stack.push_back(BlockEntry{FmtBlockKind::Type, true});
                        break;

                    case TokenKind::KwExtEnum:
                        stack.push_back(BlockEntry{FmtBlockKind::Enum, true});
                        break;

                    case TokenKind::KwDef: {
                        // Single-line `DEF FNfoo(x) = expr` has '=' outside parameter parens before EOL; multi-line uses END DEF
                        bool hasEquals = false;
                        int32_t parenDepth = 0;
                        for (std::size_t k = cursor + 1; k < segEnd; ++k) {
                            if (toks[k].kind == FmtTokKind::LParen) {
                                ++parenDepth;
                            } else if (toks[k].kind == FmtTokKind::RParen && parenDepth > 0) {
                                --parenDepth;
                            } else if (parenDepth == 0 && toks[k].kind == FmtTokKind::Operator && toks[k].raw == "=") {
                                hasEquals = true;
                                break;
                            }
                        }
                        if (!hasEquals) {
                            stack.push_back(BlockEntry{FmtBlockKind::Def, true});
                        }
                        break;
                    }

                    case TokenKind::KwEnd:
                        if (cursor + 1 < segEnd && toks[cursor + 1].kind == FmtTokKind::Keyword) {
                            switch (toks[cursor + 1].kwKind) {
                            case TokenKind::KwIf:
                                addPreDedent(PopBlockKind(stack, FmtBlockKind::If));
                                break;
                            case TokenKind::KwSelect: {
                                int32_t dedent = 0;
                                if (!stack.empty() && stack.back().kind == FmtBlockKind::CaseClause) {
                                    dedent += PopBlockKind(stack, FmtBlockKind::CaseClause);
                                }
                                dedent += PopBlockKind(stack, FmtBlockKind::Select);
                                addPreDedent(dedent);
                                break;
                            }
                            case TokenKind::KwSub:
                                addPreDedent(PopBlockKind(stack, FmtBlockKind::Sub));
                                break;
                            case TokenKind::KwFunction:
                                addPreDedent(PopBlockKind(stack, FmtBlockKind::Function));
                                break;
                            case TokenKind::KwType:
                                addPreDedent(PopBlockKind(stack, FmtBlockKind::Type));
                                break;
                            case TokenKind::KwExtEnum:
                                addPreDedent(PopBlockKind(stack, FmtBlockKind::Enum));
                                break;
                            case TokenKind::KwDef:
                                addPreDedent(PopBlockKind(stack, FmtBlockKind::Def));
                                break;
                            case TokenKind::KwDeclare:
                                addPreDedent(PopBlockKind(stack, FmtBlockKind::DeclareLibrary));
                                break;
                            default:
                                break;
                            }
                            appliedPreDedent = true;
                        }
                        break;

                    default:
                        break;
                    }
                } else if (head.kind == FmtTokKind::Builtin && head.upper == Keyword::K_ENDIF) {
                    addPreDedent(PopBlockKind(stack, FmtBlockKind::If));
                    appliedPreDedent = true;
                }

                appliedPreDedent = true;
                cursor = segEnd;
            }

            return delta;
        }

        [[nodiscard]] bool IsProcDeclHeaderStart(const std::vector<FmtToken> &toks, std::size_t lparenIdx) const {
            if (lparenIdx < 2) {
                return false;
            }
            const FmtToken &procKw = toks[lparenIdx - 2];
            return procKw.kind == FmtTokKind::Keyword &&
                   (procKw.kwKind == TokenKind::KwSub || procKw.kwKind == TokenKind::KwFunction || procKw.kwKind == TokenKind::KwDef);
        }

        [[nodiscard]] static bool IsUnarySignContext(const std::vector<FmtToken> &toks, std::size_t idx) {
            const FmtToken &tok = toks[idx];
            if (tok.kind != FmtTokKind::Operator || (tok.raw != "+" && tok.raw != "-")) {
                return false;
            }
            if (idx == 0) {
                return true;
            }
            const FmtToken &prev = toks[idx - 1];
            switch (prev.kind) {
            case FmtTokKind::Number:
            case FmtTokKind::String:
            case FmtTokKind::BuiltinConstant:
            case FmtTokKind::Identifier:
            case FmtTokKind::RParen:
            case FmtTokKind::RBracket:
                return false;
            case FmtTokKind::GlBuiltin:
                return !prev.isValueBuiltin;
            case FmtTokKind::Builtin:
            case FmtTokKind::Keyword:
                if (prev.kwKind == TokenKind::Shl || prev.kwKind == TokenKind::Shr || prev.kwKind == TokenKind::Rol || prev.kwKind == TokenKind::Ror) {
                    return true;
                }
                return !prev.isValueBuiltin;
            default:
                return true;
            }
        }

        [[nodiscard]] static bool NeedsSpaceBetween(const std::vector<FmtToken> &toks, std::size_t prevIdx, std::size_t currIdx, bool isProcHeaderParen,
                                                    bool isColonPayloadMeta) {
            const FmtToken &prev = toks[prevIdx];
            const FmtToken &curr = toks[currIdx];

            if (isColonPayloadMeta && prev.kind == FmtTokKind::Metacommand && curr.kind != FmtTokKind::Comment) {
                return false;
            }

            if (curr.kind == FmtTokKind::Comment || curr.kind == FmtTokKind::RemComment) {
                return true;
            }
            if (curr.kind == FmtTokKind::Comma || curr.kind == FmtTokKind::Semicolon || curr.kind == FmtTokKind::RParen || curr.kind == FmtTokKind::RBracket ||
                curr.kind == FmtTokKind::Colon || curr.kind == FmtTokKind::Dot) {
                return false;
            }
            if (prev.kind == FmtTokKind::LParen || prev.kind == FmtTokKind::LBracket || prev.kind == FmtTokKind::Dot || prev.kind == FmtTokKind::Hash) {
                return false;
            }
            if (prev.kind == FmtTokKind::Operator && IsUnarySignContext(toks, prevIdx)) {
                return false;
            }
            if (curr.kind == FmtTokKind::Continuation) {
                return true;
            }
            if (curr.kind == FmtTokKind::LParen || curr.kind == FmtTokKind::LBracket) {
                if (isProcHeaderParen) {
                    return true;
                }
                if (prev.kind == FmtTokKind::Identifier || prev.kind == FmtTokKind::RParen || prev.kind == FmtTokKind::RBracket) {
                    return false;
                }
                if ((prev.kind == FmtTokKind::Builtin || prev.kind == FmtTokKind::GlBuiltin) && prev.isValueBuiltin) {
                    return false;
                }
                if (prev.kind == FmtTokKind::Keyword && prev.isValueBuiltin) {
                    return false;
                }
                if (prev.kind == FmtTokKind::Keyword && prev.upper == Keyword::K_SCREEN) {
                    // SCREEN(y, x) vs statement SCREEN ... : check if followed by more expressions or function call
                    return false;
                }
                return true;
            }

            return true;
        }

        [[nodiscard]] std::string RenderTokenText(const FmtToken &tok, const std::vector<FmtToken> &toks, std::size_t idx,
                                                  std::unordered_map<std::string, std::string> &firstSeenIdentifiers) const {
            switch (tok.kind) {
            case FmtTokKind::Keyword:
            case FmtTokKind::Builtin:
            case FmtTokKind::Metacommand:
                return FormatKeywordText(tok.upper, opts.keywordCase);
            case FmtTokKind::GlBuiltin:
                if (opts.keywordCase == KeywordCaseStyle::Upper) {
                    return tok.upper;
                }
                if (opts.keywordCase == KeywordCaseStyle::Lower) {
                    return QBX::String::ToLower(tok.upper);
                }
                return std::string(LookupGlCamelName(tok.upper));
            case FmtTokKind::BuiltinConstant:
                return tok.upper;
            case FmtTokKind::Operator:
                return opts.autoLayout ? tok.upper : tok.raw;
            case FmtTokKind::Identifier: {
                const auto [it, inserted] = firstSeenIdentifiers.emplace(tok.upper, tok.raw);
                (void)inserted;
                return it->second;
            }
            case FmtTokKind::RemComment: {
                std::string result = FormatKeywordText(Keyword::K_REM, opts.keywordCase);
                result.append(tok.remTail);
                return result;
            }
            case FmtTokKind::Question:
                if (opts.autoLayout && (idx == 0 || toks[idx - 1].kind == FmtTokKind::Colon)) {
                    return FormatKeywordText(Keyword::K_PRINT, opts.keywordCase);
                }
                return tok.raw;
            default:
                return tok.raw;
            }
        }

        void FormatPhysicalLine(const PhysicalLine &phys, const std::vector<FmtToken> &toks, int32_t indentLevel, bool isColonPayloadMeta,
                                const std::string &lineEnding, std::unordered_map<std::string, std::string> &firstSeenIdentifiers, bool &inData,
                                std::string &out) const {
            if (opts.autoIndent && !inData) {
                const int32_t width = std::max<int32_t>(0, opts.autoIndentSize);
                const std::size_t totalSpaces = static_cast<std::size_t>(std::max<int32_t>(0, indentLevel) * width);
                out.append(totalSpaces, ' ');
            } else {
                out.append(toks[0].wsBefore);
            }

            const bool basicLine = toks.front().kind != FmtTokKind::Metacommand;
            for (std::size_t idx = 0; idx < toks.size(); ++idx) {
                const FmtToken &tok = toks[idx];
                if (idx > 0) {
                    if (opts.autoLayout && !inData) {
                        const bool isProcParen = tok.kind == FmtTokKind::LParen && IsProcDeclHeaderStart(toks, idx);
                        if (NeedsSpaceBetween(toks, idx - 1, idx, isProcParen, isColonPayloadMeta)) {
                            out.push_back(' ');
                        }
                    } else {
                        out.append(tok.wsBefore);
                    }
                }
                if (inData) {
                    // READ uses the original characters of each DATA item, including whitespace.
                    out.append(tok.raw);
                    out.append(tok.remTail);
                    inData = tok.kind != FmtTokKind::Colon;
                } else {
                    out.append(RenderTokenText(tok, toks, idx, firstSeenIdentifiers));
                    inData = basicLine && tok.kind == FmtTokKind::Keyword && tok.kwKind == TokenKind::KwData;
                }
            }

            if (phys.hasEol) {
                out.append(lineEnding);
            }
        }
    };

} // namespace QBC
