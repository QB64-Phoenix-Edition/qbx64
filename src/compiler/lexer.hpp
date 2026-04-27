// QBX64 Compiler
// Copyright (c) 2026 Samuel Gomes

#pragma once

// Lexer — hand-rolled, zero external dependencies (no re2c, no generated tables).
//
// Design notes:
//  - Operates on a std::string_view of the entire source in memory.
//  - Advances one character at a time; no regex or DFA tables.
//  - Keyword recognition is done via a sorted lookup table so that adding new
//    keywords only requires inserting into KeywordTable in lexer.hpp.
//  - Yields one Token per call to NextToken(). The caller drives the lexer
//    (pull model) rather than the lexer pushing into a callback.
//  - Line-continuation ("_" at end of line) is handled transparently.
//  - QB64-style comments (REM and ') are consumed entirely and returned as
//    Newline tokens so the parser never sees raw comment text.

#include "diagnostics.hpp"
#include "token.hpp"
#include "util.hpp"
#include <cctype>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace QBC {

    enum class KeywordClass : uint8_t {
        None = 0,
        Core = 1,
        Extended = 2,
        Meta = 3,
    };

    class Lexer {
      public:
        // Construct a lexer over an in-memory source buffer.
        // 'filename' is used only for SourceLocation in emitted tokens.
        Lexer(std::string_view source, std::string filename, DiagnosticSink &sink);

        // Advance and return the next token. Returns TokenKind::Eof repeatedly
        // once the source is exhausted.
        Token NextToken();

        // Peek at the next token without consuming it.
        const Token &Peek();

        // Produce all remaining tokens (including the final Eof) in one call.
        // Useful for testing and for IDEs that need a full token stream upfront.
        std::vector<Token> TokenizeAll();

        // Fast keyword classifier for IDE services and tooling.
        static KeywordClass ClassifyWord(std::string_view word);

        // Current source position (useful for parser error recovery).
        SourceLocation CurrentLocation() const;

      private:
        std::string_view source;
        std::string filename;
        DiagnosticSink &sink;

        std::size_t pos = 0; // Current read position in source
        int32_t line = 1;
        int32_t col = 1;

        Token peeked;
        bool hasPeeked = false;

        // ── Internal helpers ──────────────────────────────────────────────────────

        char PeekChar() const;     // Peek without advancing
        char PeekNextChar() const; // Peek two characters ahead
        char AdvanceChar();        // Return current char and advance pos
        bool IsAtEnd() const;

        void SkipWhitespaceAndContinuation(); // spaces, tabs, line-continuation '_'
        void SkipLineComment();               // ' ... or REM ...
        Token ReadStringLiteral();
        Token ReadNumberLiteral();
        Token ReadIdentifierOrKeyword();
        Token ReadOperator();

        SourceLocation MakeLoc() const;

        // Attempts to map an identifier text (already upper-cased) to a keyword
        // TokenKind. Returns TokenKind::Identifier if not a keyword.
        static TokenKind LookupKeyword(std::string_view upper);
    };

} // namespace QBC

namespace QBC {

    inline Lexer::Lexer(std::string_view source, std::string filename, DiagnosticSink &sink) : source(source), filename(std::move(filename)), sink(sink) {}

    inline Token Lexer::NextToken() {
        if (hasPeeked) {
            hasPeeked = false;
            return peeked;
        }

        SkipWhitespaceAndContinuation();

        if (IsAtEnd()) {
            return Token(TokenKind::Eof, "", MakeLoc());
        }

        SourceLocation start = MakeLoc();
        char c = PeekChar();

        if (c == '\r' || c == '\n') {
            if (c == '\r') {
                AdvanceChar();
                if (!IsAtEnd() && PeekChar() == '\n')
                    AdvanceChar();
            } else {
                AdvanceChar();
            }
            return Token(TokenKind::Newline, "\n", start);
        }

        if (c == '\'') {
            SkipLineComment();
            return Token(TokenKind::Newline, "\n", start);
        }

        if (c == '$') {
            std::string meta;
            meta.push_back(AdvanceChar());
            while (!IsAtEnd()) {
                char mc = PeekChar();
                if (std::isalnum(static_cast<unsigned char>(mc)) || mc == '_') {
                    meta.push_back(AdvanceChar());
                } else {
                    break;
                }
            }

            std::string upper = meta;
            for (char &ch : upper)
                ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));

            TokenKind kind = LookupKeyword(upper);
            if (kind == TokenKind::Identifier) {
                return Token(TokenKind::Identifier, std::move(meta), start);
            }
            return Token(kind, std::move(meta), start);
        }

        if (c == '"')
            return ReadStringLiteral();

        if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
            return ReadIdentifierOrKeyword();
        }

        if (std::isdigit(static_cast<unsigned char>(c))) {
            return ReadNumberLiteral();
        }

        if (c == '.' && std::isdigit(static_cast<unsigned char>(PeekNextChar()))) {
            return ReadNumberLiteral();
        }

        if (c == '&' && (PeekNextChar() == 'H' || PeekNextChar() == 'h' || PeekNextChar() == 'B' || PeekNextChar() == 'b' || PeekNextChar() == 'O' ||
                         PeekNextChar() == 'o')) {
            return ReadNumberLiteral();
        }

        return ReadOperator();
    }

    inline const Token &Lexer::Peek() {
        if (!hasPeeked) {
            peeked = NextToken();
            hasPeeked = true;
        }
        return peeked;
    }

    inline std::vector<Token> Lexer::TokenizeAll() {
        std::vector<Token> out;
        for (;;) {
            Token t = NextToken();
            out.push_back(t);
            if (t.kind == TokenKind::Eof)
                break;
        }
        return out;
    }

    inline KeywordClass Lexer::ClassifyWord(std::string_view word) {
        std::string_view trimmed = Util::Trim(word);
        if (trimmed.empty()) {
            return KeywordClass::None;
        }

        std::string upper = Util::ToUpper(trimmed);
        TokenKind kind = LookupKeyword(upper);
        if (kind >= TokenKind::KwAlias && kind <= TokenKind::KwXor) {
            return KeywordClass::Core;
        }
        if (kind >= TokenKind::KwExtAndAlso && kind <= TokenKind::KwExtBase64Dec) {
            return KeywordClass::Extended;
        }
        if (kind >= TokenKind::MetaIf && kind <= TokenKind::MetaVersionInfo) {
            return KeywordClass::Meta;
        }
        return KeywordClass::None;
    }

    inline SourceLocation Lexer::CurrentLocation() const {
        return MakeLoc();
    }

    inline char Lexer::PeekChar() const {
        if (pos >= source.size())
            return '\0';
        return source[pos];
    }

    inline char Lexer::PeekNextChar() const {
        if (pos + 1 >= source.size())
            return '\0';
        return source[pos + 1];
    }

    inline char Lexer::AdvanceChar() {
        if (pos >= source.size())
            return '\0';
        char c = source[pos++];
        if (c == '\n') {
            ++line;
            col = 1;
        } else {
            ++col;
        }
        return c;
    }

    inline bool Lexer::IsAtEnd() const {
        return pos >= source.size();
    }

    inline void Lexer::SkipWhitespaceAndContinuation() {
        for (;;) {
            if (IsAtEnd())
                return;

            char c = PeekChar();
            if (c == ' ' || c == '\t' || c == '\f' || c == '\v') {
                AdvanceChar();
                continue;
            }

            if (c == '_' && !IsAtEnd()) {
                bool hasCodeBeforeUnderscore = false;
                if (pos > 0) {
                    std::size_t b = pos;
                    while (b > 0) {
                        char prev = source[b - 1];
                        if (prev == '\n' || prev == '\r') {
                            break;
                        }
                        if (prev != ' ' && prev != '\t') {
                            hasCodeBeforeUnderscore = true;
                            break;
                        }
                        --b;
                    }
                }

                std::size_t p = pos + 1;
                while (p < source.size() && (source[p] == ' ' || source[p] == '\t'))
                    ++p;
                if (hasCodeBeforeUnderscore && p < source.size() && (source[p] == '\r' || source[p] == '\n')) {
                    AdvanceChar();
                    while (!IsAtEnd() && (PeekChar() == ' ' || PeekChar() == '\t'))
                        AdvanceChar();
                    if (!IsAtEnd() && PeekChar() == '\r') {
                        AdvanceChar();
                        if (!IsAtEnd() && PeekChar() == '\n')
                            AdvanceChar();
                    } else if (!IsAtEnd() && PeekChar() == '\n') {
                        AdvanceChar();
                    }
                    continue;
                }
            }

            return;
        }
    }

    inline void Lexer::SkipLineComment() {
        while (!IsAtEnd() && PeekChar() != '\r' && PeekChar() != '\n') {
            AdvanceChar();
        }
        if (!IsAtEnd()) {
            if (PeekChar() == '\r') {
                AdvanceChar();
                if (!IsAtEnd() && PeekChar() == '\n')
                    AdvanceChar();
            } else if (PeekChar() == '\n') {
                AdvanceChar();
            }
        }
    }

    inline Token Lexer::ReadStringLiteral() {
        SourceLocation start = MakeLoc();
        std::string text;

        AdvanceChar();
        while (!IsAtEnd()) {
            char c = AdvanceChar();
            if (c == '"') {
                Token t(TokenKind::StringLiteral, text, start);
                return t;
            }
            if (c == '\r' || c == '\n') {
                sink.Error("unterminated string literal", start);
                return Token(TokenKind::StringLiteral, text, start);
            }
            text.push_back(c);
        }

        sink.Error("unterminated string literal", start);
        return Token(TokenKind::StringLiteral, text, start);
    }

    inline Token Lexer::ReadNumberLiteral() {
        SourceLocation start = MakeLoc();
        std::string text;
        TokenKind kind = TokenKind::IntegerLiteral;

        if (PeekChar() == '&') {
            text.push_back(AdvanceChar());
            char base = static_cast<char>(std::toupper(static_cast<unsigned char>(PeekChar())));
            if (base == 'H' || base == 'B' || base == 'O') {
                text.push_back(AdvanceChar());
                while (!IsAtEnd()) {
                    char c = PeekChar();
                    if (std::isalnum(static_cast<unsigned char>(c))) {
                        text.push_back(AdvanceChar());
                    } else {
                        break;
                    }
                }
            }
        } else {
            while (!IsAtEnd() && std::isdigit(static_cast<unsigned char>(PeekChar()))) {
                text.push_back(AdvanceChar());
            }

            if (!IsAtEnd() && PeekChar() == '.') {
                kind = TokenKind::FloatLiteral;
                text.push_back(AdvanceChar());
                while (!IsAtEnd() && std::isdigit(static_cast<unsigned char>(PeekChar()))) {
                    text.push_back(AdvanceChar());
                }
            }

            if (!IsAtEnd() && (PeekChar() == 'E' || PeekChar() == 'e' || PeekChar() == 'D' || PeekChar() == 'd' || PeekChar() == 'F' || PeekChar() == 'f')) {
                kind = TokenKind::FloatLiteral;
                text.push_back(AdvanceChar());
                if (!IsAtEnd() && (PeekChar() == '+' || PeekChar() == '-')) {
                    text.push_back(AdvanceChar());
                }
                while (!IsAtEnd() && std::isdigit(static_cast<unsigned char>(PeekChar()))) {
                    text.push_back(AdvanceChar());
                }
            }
        }

        Token t(kind, text, start);
        auto tryConsumeSuffix = [&](std::string_view suffix) -> bool {
            if (pos + suffix.size() > source.size()) {
                return false;
            }
            if (source.compare(pos, suffix.size(), suffix) != 0) {
                return false;
            }
            for (char ch : suffix) {
                t.numericSuffix.push_back(ch);
            }
            pos += suffix.size();
            col += static_cast<int32_t>(suffix.size());
            return true;
        };

        auto consumeSuffixDigits = [&]() {
            while (!IsAtEnd() && std::isdigit(static_cast<unsigned char>(PeekChar()))) {
                t.numericSuffix.push_back(AdvanceChar());
            }
        };

        if (tryConsumeSuffix("~`") || tryConsumeSuffix("`")) {
            consumeSuffixDigits();
        } else {
            (void)(tryConsumeSuffix("~%&") || tryConsumeSuffix("~&&") || tryConsumeSuffix("~%%") || tryConsumeSuffix("~%") || tryConsumeSuffix("~&") ||
                   tryConsumeSuffix("%&") || tryConsumeSuffix("&&") || tryConsumeSuffix("%%") || tryConsumeSuffix("##") || tryConsumeSuffix("%") ||
                   tryConsumeSuffix("&") || tryConsumeSuffix("!") || tryConsumeSuffix("#"));
        }

        try {
            std::string normalized = text;
            if (kind == TokenKind::FloatLiteral) {
                for (char &ch : normalized) {
                    if (ch == 'D' || ch == 'd' || ch == 'F' || ch == 'f') {
                        ch = 'E';
                    }
                }
            }
            if (kind == TokenKind::IntegerLiteral && normalized.size() > 2 && normalized[0] == '&') {
                int base = 10;
                char prefix = static_cast<char>(std::toupper(static_cast<unsigned char>(normalized[1])));
                if (prefix == 'H') {
                    base = 16;
                } else if (prefix == 'O') {
                    base = 8;
                } else if (prefix == 'B') {
                    base = 2;
                }

                if (base != 10) {
                    uint64_t value = std::stoull(normalized.substr(2), nullptr, base);
                    t.numericValue = static_cast<long double>(value);
                } else {
                    t.numericValue = std::stold(normalized);
                }
            } else {
                t.numericValue = std::stold(normalized);
            }
        } catch (...) {
            t.numericValue = 0.0L;
        }

        return t;
    }

    inline Token Lexer::ReadIdentifierOrKeyword() {
        SourceLocation start = MakeLoc();
        std::string text;
        while (!IsAtEnd()) {
            char c = PeekChar();
            if (std::isalnum(static_cast<unsigned char>(c)) || c == '_') {
                text.push_back(AdvanceChar());
            } else {
                break;
            }
        }

        std::string upper = text;
        for (char &ch : upper)
            ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));

        TokenKind kind = LookupKeyword(upper);
        if (kind == TokenKind::KwRem) {
            SkipWhitespaceAndContinuation();
            SkipLineComment();
            return Token(TokenKind::Newline, "\n", start);
        }

        if (!IsAtEnd()) {
            std::string withSuffix = text;
            bool hasSuffix = false;

            auto tryConsumeNameSuffix = [&](std::string_view suffix) -> bool {
                if (pos + suffix.size() > source.size()) {
                    return false;
                }
                if (source.compare(pos, suffix.size(), suffix) != 0) {
                    return false;
                }
                withSuffix.append(suffix.begin(), suffix.end());
                pos += suffix.size();
                col += static_cast<int32_t>(suffix.size());
                hasSuffix = true;
                return true;
            };

            auto consumeNameSuffixDigits = [&]() {
                while (!IsAtEnd() && std::isdigit(static_cast<unsigned char>(PeekChar()))) {
                    withSuffix.push_back(AdvanceChar());
                    hasSuffix = true;
                }
            };

            if (PeekChar() == '$') {
                withSuffix.push_back(AdvanceChar());
                hasSuffix = true;
                consumeNameSuffixDigits();
            } else {
                if (tryConsumeNameSuffix("~`") || tryConsumeNameSuffix("`")) {
                    consumeNameSuffixDigits();
                } else {
                    (void)(tryConsumeNameSuffix("~%&") || tryConsumeNameSuffix("~&&") || tryConsumeNameSuffix("~%%") || tryConsumeNameSuffix("~%") ||
                           tryConsumeNameSuffix("~&") || tryConsumeNameSuffix("%&") || tryConsumeNameSuffix("&&") || tryConsumeNameSuffix("%%") ||
                           tryConsumeNameSuffix("##") || tryConsumeNameSuffix("%") || tryConsumeNameSuffix("&") || tryConsumeNameSuffix("!") ||
                           tryConsumeNameSuffix("#"));
                }
            }

            if (hasSuffix) {
                return Token(TokenKind::FunctionIdent, std::move(withSuffix), start);
            }
        }

        if (kind == TokenKind::Identifier) {
            return Token(TokenKind::Identifier, std::move(text), start);
        }
        return Token(kind, std::move(text), start);
    }

    inline Token Lexer::ReadOperator() {
        SourceLocation start = MakeLoc();
        char c = AdvanceChar();

        switch (c) {
        case ':':
            return Token(TokenKind::Colon, ":", start);
        case '#':
            return Token(TokenKind::Hash, "#", start);
        case '(':
            return Token(TokenKind::LParen, "(", start);
        case ')':
            return Token(TokenKind::RParen, ")", start);
        case '*':
            return Token(TokenKind::Star, "*", start);
        case '+':
            return Token(TokenKind::Plus, "+", start);
        case ',':
            return Token(TokenKind::Comma, ",", start);
        case '-':
            return Token(TokenKind::Minus, "-", start);
        case '.':
            return Token(TokenKind::Dot, ".", start);
        case '/':
            return Token(TokenKind::Slash, "/", start);
        case '?':
            // GW-BASIC/QB shorthand: ? expr == PRINT expr
            return Token(TokenKind::KwPrint, "?", start);
        case ';':
            return Token(TokenKind::Semicolon, ";", start);
        case '=':
            if (!IsAtEnd() && PeekChar() == '<') {
                AdvanceChar();
                // Legacy '=<' (same as '<=')
                return Token(TokenKind::LtEq, "=<", start);
            }
            if (!IsAtEnd() && PeekChar() == '>') {
                AdvanceChar();
                // Legacy '=>' (same as '>=')
                return Token(TokenKind::GtEq, "=>", start);
            }
            return Token(TokenKind::Eq, "=", start);
        case '\\':
            return Token(TokenKind::Backslash, "\\", start);
        case '^':
            return Token(TokenKind::Caret, "^", start);
        case '~':
            return Token(TokenKind::Tilde, "~", start);
        case '@':
            return Token(TokenKind::At, "@", start);
        case '&':
            return Token(TokenKind::Ampersand, "&", start);
        case '!':
            return Token(TokenKind::Bang, "!", start);
        case '%':
            return Token(TokenKind::Percent, "%", start);
        case '<':
            if (!IsAtEnd() && PeekChar() == '=') {
                AdvanceChar();
                return Token(TokenKind::LtEq, "<=", start);
            }
            if (!IsAtEnd() && PeekChar() == '>') {
                AdvanceChar();
                return Token(TokenKind::NotEq, "<>", start);
            }
            if (!IsAtEnd() && PeekChar() == '<') {
                AdvanceChar();
                return Token(TokenKind::Shl, "<<", start);
            }
            return Token(TokenKind::Lt, "<", start);
        case '>':
            if (!IsAtEnd() && PeekChar() == '=') {
                AdvanceChar();
                return Token(TokenKind::GtEq, ">=", start);
            }
            if (!IsAtEnd() && PeekChar() == '<') {
                AdvanceChar();
                // Legacy '>< ' (same as '<>')
                return Token(TokenKind::NotEq, "><", start);
            }
            if (!IsAtEnd() && PeekChar() == '>') {
                AdvanceChar();
                return Token(TokenKind::Shr, ">>", start);
            }
            return Token(TokenKind::Gt, ">", start);
        default:
            sink.Error("unexpected character", start);
            return Token(TokenKind::Identifier, std::string(1, c), start);
        }
    }

    inline SourceLocation Lexer::MakeLoc() const {
        return SourceLocation(filename, line, col);
    }

    inline TokenKind Lexer::LookupKeyword(std::string_view upper) {
        static const std::unordered_map<std::string, TokenKind> table = {
            {"ALIAS", TokenKind::KwAlias},
            {"AND", TokenKind::KwAnd},
            {"ANY", TokenKind::KwAny},
            {"AS", TokenKind::KwAs},
            {"CALL", TokenKind::KwCall},
            {"CASE", TokenKind::KwCase},
            {"CDECL", TokenKind::KwCdecl},
            {"CONST", TokenKind::KwConst},
            {"DATA", TokenKind::KwData},
            {"DECLARE", TokenKind::KwDeclare},
            {"DIM", TokenKind::KwDim},
            {"DO", TokenKind::KwDo},
            {"ELSE", TokenKind::KwElse},
            {"ELSEIF", TokenKind::KwElseIf},
            {"END", TokenKind::KwEnd},
            {"EQV", TokenKind::KwEqv},
            {"ERASE", TokenKind::KwErase},
            {"ERROR", TokenKind::KwError},
            {"EXIT", TokenKind::KwExit},
            {"FOR", TokenKind::KwFor},
            {"FUNCTION", TokenKind::KwFunction},
            {"GET", TokenKind::KwGet},
            {"GOSUB", TokenKind::KwGosub},
            {"GOTO", TokenKind::KwGoto},
            {"IF", TokenKind::KwIf},
            {"IMP", TokenKind::KwImp},
            {"INPUT", TokenKind::KwInput},
            {"INTEGER", TokenKind::KwInteger},
            {"IS", TokenKind::KwIs},
            {"LET", TokenKind::KwLet},
            {"LONG", TokenKind::KwLong},
            {"LOOP", TokenKind::KwLoop},
            {"MOD", TokenKind::KwMod},
            {"NEXT", TokenKind::KwNext},
            {"NOT", TokenKind::KwNot},
            {"ON", TokenKind::KwOn},
            {"OPEN", TokenKind::KwOpen},
            {"OPTION", TokenKind::KwOption},
            {"OR", TokenKind::KwOr},
            {"PRINT", TokenKind::KwPrint},
            {"PUT", TokenKind::KwPut},
            {"RANDOMIZE", TokenKind::KwRandomize},
            {"READ", TokenKind::KwRead},
            {"REDIM", TokenKind::KwRedim},
            {"REM", TokenKind::KwRem},
            {"RESTORE", TokenKind::KwRestore},
            {"RESUME", TokenKind::KwResume},
            {"RETURN", TokenKind::KwReturn},
            {"SELECT", TokenKind::KwSelect},
            {"SHARED", TokenKind::KwShared},
            {"SINGLE", TokenKind::KwSingle},
            {"STATIC", TokenKind::KwStatic},
            {"STEP", TokenKind::KwStep},
            {"STRING", TokenKind::KwString},
            {"SUB", TokenKind::KwSub},
            {"SWAP", TokenKind::KwSwap},
            {"SYSTEM", TokenKind::KwSystem},
            {"THEN", TokenKind::KwThen},
            {"TO", TokenKind::KwTo},
            {"TYPE", TokenKind::KwType},
            {"UNTIL", TokenKind::KwUntil},
            {"USING", TokenKind::KwUsing},
            {"WEND", TokenKind::KwWend},
            {"WHILE", TokenKind::KwWhile},
            {"XOR", TokenKind::KwXor},
            {"DOUBLE", TokenKind::KwDouble},
            {"_ANDALSO", TokenKind::KwExtAndAlso},
            {"_ORELSE", TokenKind::KwExtOrElse},
            {"_NEGATE", TokenKind::KwExtNegate},
            {"_BYTE", TokenKind::KwExtByte},
            {"_UNSIGNED", TokenKind::KwExtUnsigned},
            {"_OFFSET", TokenKind::KwExtOffset},
            {"_FLOAT", TokenKind::KwExtFloat},
            {"_DEFINE", TokenKind::KwExtDefine},
            {"_BIT", TokenKind::KwExtBit},
            {"_INTEGER64", TokenKind::KwExtInteger64},
            {"_MEM", TokenKind::KwExtMem},
            {"_NEWIMAGE", TokenKind::KwExtNewImage},
            {"_PUTIMAGE", TokenKind::KwExtPutImage},
            {"_SOURCE", TokenKind::KwExtSource},
            {"_DEST", TokenKind::KwExtDest},
            {"_FREEIMAGE", TokenKind::KwExtFreeImage},
            {"_PRESERVE", TokenKind::KwExtPreserve},
            {"_TITLE", TokenKind::KwExtTitle},
            {"_FILEEXISTS", TokenKind::KwExtFileExists},
            {"_DIREXISTS", TokenKind::KwExtDirExists},
            {"_KEYDOWN", TokenKind::KwExtKeyDown},
            {"_ECHO", TokenKind::KwExtEcho},
            {"_KEYHIT", TokenKind::KwExtKeyhit},
            {"$IF", TokenKind::MetaIf},
            {"$ELSEIF", TokenKind::MetaElseIf},
            {"$ELSE", TokenKind::MetaElse},
            {"$ENDIF", TokenKind::MetaEndIf},
            {"$INCLUDE", TokenKind::MetaInclude},
            {"$INCLUDEONCE", TokenKind::MetaIncludeOnce},
            {"$STATIC", TokenKind::MetaStatic},
            {"$DYNAMIC", TokenKind::MetaDynamic},
            {"$FORMAT", TokenKind::MetaFormat},
            {"$CHECKING", TokenKind::MetaChecking},
            {"$CONSOLE", TokenKind::MetaConsole},
            {"$SCREENHIDE", TokenKind::MetaScreenhide},
            {"$SCREENSHOW", TokenKind::MetaScreenshow},
            {"$RESIZE", TokenKind::MetaResize},
            {"$LET", TokenKind::MetaLet},
            {"$ERROR", TokenKind::MetaError},
            {"$COLOR", TokenKind::MetaColor},
            {"$EXEICON", TokenKind::MetaExeIcon},
            {"$MIDISOUNDFONT", TokenKind::MetaMidiSoundfont},
            {"$NOPREFIX", TokenKind::MetaNoPrefix},
            {"$DEBUG", TokenKind::MetaDebug},
            {"$EMBED", TokenKind::MetaEmbed},
            {"$UNSTABLE", TokenKind::MetaUnstable},
            {"$USELIBRARY", TokenKind::MetaUseLibrary},
            {"$VERSIONINFO", TokenKind::MetaVersionInfo},
        };

        auto it = table.find(std::string(upper));
        if (it == table.end())
            return TokenKind::Identifier;
        return it->second;
    }

} // namespace QBC
