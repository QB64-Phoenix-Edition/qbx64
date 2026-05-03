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
        [[nodiscard]] SourceLocation CurrentLocation() const;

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

        [[nodiscard]] char PeekChar() const;     // Peek without advancing
        [[nodiscard]] char PeekNextChar() const; // Peek two characters ahead
        char AdvanceChar();                      // Return current char and advance pos
        [[nodiscard]] bool IsAtEnd() const;

        void SkipWhitespaceAndContinuation(); // spaces, tabs, line-continuation '_'
        void SkipLineComment();               // ' ... or REM ...
        Token ReadStringLiteral();
        Token ReadNumberLiteral();
        Token ReadIdentifierOrKeyword();
        Token ReadOperator();

        [[nodiscard]] SourceLocation MakeLoc() const;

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

        if (c == '\x01') {
            // Location marker emitted by the preprocessor: \x01{lineNum} "filename"
            // Resets the lexer's file/line tracking without producing a visible token.
            AdvanceChar(); // consume '\x01'
            while (!IsAtEnd() && (PeekChar() == ' ' || PeekChar() == '\t'))
                AdvanceChar();
            int32_t newLine = 0;
            while (!IsAtEnd() && Util::IsDecimalDigit(PeekChar()))
                newLine = newLine * 10 + static_cast<int32_t>(AdvanceChar() - '0');
            while (!IsAtEnd() && (PeekChar() == ' ' || PeekChar() == '\t'))
                AdvanceChar();
            std::string newFile;
            if (!IsAtEnd() && PeekChar() == '"') {
                AdvanceChar(); // opening quote
                while (!IsAtEnd() && PeekChar() != '"' && PeekChar() != '\n')
                    newFile.push_back(AdvanceChar());
                if (!IsAtEnd() && PeekChar() == '"')
                    AdvanceChar(); // closing quote
            }
            while (!IsAtEnd() && PeekChar() != '\n')
                AdvanceChar(); // skip any trailing content
            // Set line = newLine - 1 so that consuming the trailing '\n' lands on newLine.
            if (newLine > 0)
                line = newLine - 1;
            if (!newFile.empty())
                filename = newFile;
            if (!IsAtEnd() && PeekChar() == '\n')
                AdvanceChar(); // consume marker's '\n', increments line to newLine
            col = 1;
            return NextToken();
        }

        if (c == '$') {
            std::string meta;
            meta.push_back(AdvanceChar());
            while (!IsAtEnd()) {
                char mc = PeekChar();
                if (Util::IsAlphanumeric(mc) || mc == '_') {
                    meta.push_back(AdvanceChar());
                } else {
                    break;
                }
            }

            std::string upper = meta;
            for (char &ch : upper)
                ch = Util::ToUpper(ch);

            TokenKind kind = LookupKeyword(upper);
            if (kind == TokenKind::Identifier) {
                return Token(TokenKind::Identifier, std::move(meta), start);
            }
            return Token(kind, std::move(meta), start);
        }

        if (c == '"')
            return ReadStringLiteral();

        if (Util::IsAlphabetic(c) || c == '_') {
            return ReadIdentifierOrKeyword();
        }

        if (Util::IsDecimalDigit(c)) {
            return ReadNumberLiteral();
        }

        if (c == '.' && Util::IsDecimalDigit(PeekNextChar())) {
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
        if (kind >= TokenKind::KwExtAndAlso && kind <= TokenKind::KwExtReserved) {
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
            char base = Util::ToUpper(PeekChar());
            if (base == 'H' || base == 'B' || base == 'O') {
                text.push_back(AdvanceChar());
                while (!IsAtEnd()) {
                    char c = PeekChar();
                    if (Util::IsAlphanumeric(c)) {
                        text.push_back(AdvanceChar());
                    } else {
                        break;
                    }
                }
            }
        } else {
            while (!IsAtEnd() && Util::IsDecimalDigit(PeekChar())) {
                text.push_back(AdvanceChar());
            }

            if (!IsAtEnd() && PeekChar() == '.') {
                kind = TokenKind::FloatLiteral;
                text.push_back(AdvanceChar());
                while (!IsAtEnd() && Util::IsDecimalDigit(PeekChar())) {
                    text.push_back(AdvanceChar());
                }
            }

            if (!IsAtEnd() && (PeekChar() == 'E' || PeekChar() == 'e' || PeekChar() == 'D' || PeekChar() == 'd' || PeekChar() == 'F' || PeekChar() == 'f')) {
                kind = TokenKind::FloatLiteral;
                text.push_back(AdvanceChar());
                if (!IsAtEnd() && (PeekChar() == '+' || PeekChar() == '-')) {
                    text.push_back(AdvanceChar());
                }
                while (!IsAtEnd() && Util::IsDecimalDigit(PeekChar())) {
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
            while (!IsAtEnd() && Util::IsDecimalDigit(PeekChar())) {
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
                char prefix = Util::ToUpper(normalized[1]);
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
            if (Util::IsAlphanumeric(c) || c == '_') {
                text.push_back(AdvanceChar());
            } else {
                break;
            }
        }

        std::string upper = text;
        for (char &ch : upper)
            ch = Util::ToUpper(ch);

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
                while (!IsAtEnd() && Util::IsDecimalDigit(PeekChar())) {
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
            {"BEEP", TokenKind::KwBeep},
            {"CALL", TokenKind::KwCall},
            {"CASE", TokenKind::KwCase},
            {"CDECL", TokenKind::KwCdecl},
            {"CONST", TokenKind::KwConst},
            {"DATA", TokenKind::KwData},
            {"DECLARE", TokenKind::KwDeclare},
            {"DIM", TokenKind::KwDim},
            {"DO", TokenKind::KwDo},
            {"CLS", TokenKind::KwCls},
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
            {"LINE", TokenKind::KwLine},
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
            {"SOUND", TokenKind::KwSound},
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
            {"$ASSERTS", TokenKind::MetaAsserts},
            {"$END", TokenKind::MetaEndIf},
            {"ABS", TokenKind::KwExtReserved},
            {"ABSOLUTE", TokenKind::KwExtReserved},
            {"ACCESS", TokenKind::KwExtReserved},
            {"APPEND", TokenKind::KwExtReserved},
            {"ASC", TokenKind::KwExtReserved},
            {"ATN", TokenKind::KwExtReserved},
            {"BASE", TokenKind::KwExtReserved},
            {"BINARY", TokenKind::KwExtReserved},
            {"BLOAD", TokenKind::KwExtReserved},
            {"BSAVE", TokenKind::KwExtReserved},
            {"BYVAL", TokenKind::KwExtReserved},
            {"CALLS", TokenKind::KwExtReserved},
            {"CDBL", TokenKind::KwExtReserved},
            {"CHAIN", TokenKind::KwExtReserved},
            {"CHDIR", TokenKind::KwChdir},
            {"CHR$", TokenKind::KwExtReserved},
            {"CINT", TokenKind::KwExtReserved},
            {"CIRCLE", TokenKind::KwCircle},
            {"CLEAR", TokenKind::KwExtReserved},
            {"CLNG", TokenKind::KwExtReserved},
            {"CLOSE", TokenKind::KwExtReserved},
            {"COLOR", TokenKind::KwExtReserved},
            {"COM", TokenKind::KwExtReserved},
            {"COMMAND$", TokenKind::KwExtReserved},
            {"COMMON", TokenKind::KwExtReserved},
            {"CONSOLE", TokenKind::KwExtReserved},
            {"COS", TokenKind::KwExtReserved},
            {"CSNG", TokenKind::KwExtReserved},
            {"CSRLIN", TokenKind::KwExtReserved},
            {"CUSTOMTYPE", TokenKind::KwExtReserved},
            {"CVD", TokenKind::KwExtReserved},
            {"CVDMBF", TokenKind::KwExtReserved},
            {"CVI", TokenKind::KwExtReserved},
            {"CVL", TokenKind::KwExtReserved},
            {"CVS", TokenKind::KwExtReserved},
            {"CVSMBF", TokenKind::KwExtReserved},
            {"DATE$", TokenKind::KwExtReserved},
            {"DEF", TokenKind::KwExtReserved},
            {"DEFDBL", TokenKind::KwExtReserved},
            {"DEFINT", TokenKind::KwExtReserved},
            {"DEFLNG", TokenKind::KwExtReserved},
            {"DEFSNG", TokenKind::KwExtReserved},
            {"DEFSTR", TokenKind::KwExtReserved},
            {"DRAW", TokenKind::KwDraw},
            {"DYNAMIC", TokenKind::KwExtReserved},
            {"ENDIF", TokenKind::KwExtReserved},
            {"ENVIRON", TokenKind::KwEnviron},
            {"ENVIRON$", TokenKind::KwExtReserved},
            {"EOF", TokenKind::KwExtReserved},
            {"ERDEV", TokenKind::KwExtReserved},
            {"ERDEV$", TokenKind::KwExtReserved},
            {"ERL", TokenKind::KwExtReserved},
            {"ERR", TokenKind::KwExtReserved},
            {"EVERYCASE", TokenKind::KwExtReserved},
            {"EXP", TokenKind::KwExtReserved},
            {"FIELD", TokenKind::KwField},
            {"FILEATTR", TokenKind::KwExtReserved},
            {"FILES", TokenKind::KwExtReserved},
            {"FIX", TokenKind::KwExtReserved},
            {"FN", TokenKind::KwExtReserved},
            {"FRE", TokenKind::KwExtReserved},
            {"FREE", TokenKind::KwExtReserved},
            {"FREEFILE", TokenKind::KwExtReserved},
            {"HEX$", TokenKind::KwExtReserved},
            {"INKEY$", TokenKind::KwExtReserved},
            {"INP", TokenKind::KwExtReserved},
            {"INPUT$", TokenKind::KwExtReserved},
            {"INSTR", TokenKind::KwExtReserved},
            {"INT", TokenKind::KwExtReserved},
            {"INTERRUPT", TokenKind::KwExtReserved},
            {"INTERRUPTX", TokenKind::KwExtReserved},
            {"IOCTL", TokenKind::KwExtReserved},
            {"IOCTL$", TokenKind::KwExtReserved},
            {"KEY", TokenKind::KwExtReserved},
            {"KILL", TokenKind::KwKill},
            {"LBOUND", TokenKind::KwExtReserved},
            {"LCASE$", TokenKind::KwExtReserved},
            {"LEFT$", TokenKind::KwExtReserved},
            {"LEN", TokenKind::KwExtReserved},
            {"LIBRARY", TokenKind::KwExtReserved},
            {"LIST", TokenKind::KwExtReserved},
            {"LOC", TokenKind::KwExtReserved},
            {"LOCATE", TokenKind::KwLocate},
            {"LOCK", TokenKind::KwExtReserved},
            {"LOF", TokenKind::KwExtReserved},
            {"LOG", TokenKind::KwExtReserved},
            {"LPOS", TokenKind::KwExtReserved},
            {"LPRINT", TokenKind::KwExtReserved},
            {"LSET", TokenKind::KwLset},
            {"LTRIM$", TokenKind::KwExtReserved},
            {"MID$", TokenKind::KwExtReserved},
            {"MKD$", TokenKind::KwExtReserved},
            {"MKDIR", TokenKind::KwMkdir},
            {"MKDMBF$", TokenKind::KwExtReserved},
            {"MKI$", TokenKind::KwExtReserved},
            {"MKL$", TokenKind::KwExtReserved},
            {"MKS$", TokenKind::KwExtReserved},
            {"MKSMBF$", TokenKind::KwExtReserved},
            {"NAME", TokenKind::KwExtReserved},
            {"OCT$", TokenKind::KwExtReserved},
            {"OFF", TokenKind::KwExtReserved},
            {"ONLY", TokenKind::KwExtReserved},
            {"OUT", TokenKind::KwOut},
            {"OUTPUT", TokenKind::KwExtReserved},
            {"PAINT", TokenKind::KwPaint},
            {"PALETTE", TokenKind::KwPalette},
            {"PCOPY", TokenKind::KwPcopy},
            {"PEEK", TokenKind::KwExtReserved},
            {"PEN", TokenKind::KwPen},
            {"PLAY", TokenKind::KwPlay},
            {"PMAP", TokenKind::KwExtReserved},
            {"POINT", TokenKind::KwExtReserved},
            {"POKE", TokenKind::KwPoke},
            {"POS", TokenKind::KwExtReserved},
            {"PRESET", TokenKind::KwPreset},
            {"PSET", TokenKind::KwPset},
            {"RANDOM", TokenKind::KwExtReserved},
            {"RESET", TokenKind::KwExtReserved},
            {"RIGHT$", TokenKind::KwExtReserved},
            {"RMDIR", TokenKind::KwRmdir},
            {"RND", TokenKind::KwExtReserved},
            {"RSET", TokenKind::KwRset},
            {"RTRIM$", TokenKind::KwExtReserved},
            {"RUN", TokenKind::KwRun},
            {"SADD", TokenKind::KwExtReserved},
            {"SCREEN", TokenKind::KwExtReserved},
            {"SEEK", TokenKind::KwExtReserved},
            {"SEG", TokenKind::KwExtReserved},
            {"SETMEM", TokenKind::KwExtReserved},
            {"SGN", TokenKind::KwExtReserved},
            {"SHELL", TokenKind::KwShell},
            {"SIGNAL", TokenKind::KwExtReserved},
            {"SIN", TokenKind::KwExtReserved},
            {"SLEEP", TokenKind::KwSleep},
            {"SMOOTH", TokenKind::KwExtReserved},
            {"SPACE$", TokenKind::KwExtReserved},
            {"SPC", TokenKind::KwExtReserved},
            {"SQR", TokenKind::KwExtReserved},
            {"STICK", TokenKind::KwExtReserved},
            {"STOP", TokenKind::KwStop},
            {"STR$", TokenKind::KwExtReserved},
            {"STRETCH", TokenKind::KwExtReserved},
            {"STRIG", TokenKind::KwExtReserved},
            {"STRING$", TokenKind::KwExtReserved},
            {"TAB", TokenKind::KwExtReserved},
            {"TAN", TokenKind::KwExtReserved},
            {"TIME$", TokenKind::KwExtReserved},
            {"TIMER", TokenKind::KwExtReserved},
            {"TROFF", TokenKind::KwExtReserved},
            {"TRON", TokenKind::KwExtReserved},
            {"UBOUND", TokenKind::KwExtReserved},
            {"UCASE$", TokenKind::KwExtReserved},
            {"UEVENT", TokenKind::KwExtReserved},
            {"UNLOCK", TokenKind::KwExtReserved},
            {"VAL", TokenKind::KwExtReserved},
            {"VARPTR", TokenKind::KwExtReserved},
            {"VARPTR$", TokenKind::KwExtReserved},
            {"VARSEG", TokenKind::KwExtReserved},
            {"VIEW", TokenKind::KwView},
            {"WAIT", TokenKind::KwExtReserved},
            {"WIDTH", TokenKind::KwWidth},
            {"WINDOW", TokenKind::KwWindow},
            {"WRITE", TokenKind::KwWrite},
            {"_ACCEPTFILEDROP", TokenKind::KwExtReserved},
            {"_ACOS", TokenKind::KwExtReserved},
            {"_ACOSH", TokenKind::KwExtReserved},
            {"_ADLER32", TokenKind::KwExtReserved},
            {"_ALL", TokenKind::KwExtReserved},
            {"_ALLOWFULLSCREEN", TokenKind::KwExtReserved},
            {"_ALPHA", TokenKind::KwExtReserved},
            {"_ALPHA32", TokenKind::KwExtReserved},
            {"_ANTICLOCKWISE", TokenKind::KwExtReserved},
            {"_ARCCOT", TokenKind::KwExtReserved},
            {"_ARCCSC", TokenKind::KwExtReserved},
            {"_ARCSEC", TokenKind::KwExtReserved},
            {"_ASIN", TokenKind::KwExtReserved},
            {"_ASINH", TokenKind::KwExtReserved},
            {"_ASSERT", TokenKind::KwExtReserved},
            {"_ATAN2", TokenKind::KwExtReserved},
            {"_ATANH", TokenKind::KwExtReserved},
            {"_AUTO", TokenKind::KwExtReserved},
            {"_AUTODISPLAY", TokenKind::KwExtReserved},
            {"_AXIS", TokenKind::KwExtReserved},
            {"_BACKGROUNDCOLOR", TokenKind::KwExtReserved},
            {"_BASE64DECODE$", TokenKind::KwExtReserved},
            {"_BASE64ENCODE$", TokenKind::KwExtReserved},
            {"_BEHIND", TokenKind::KwExtReserved},
            {"_BIN$", TokenKind::KwExtReserved},
            {"_BLEND", TokenKind::KwExtReserved},
            {"_BLINK", TokenKind::KwExtReserved},
            {"_BLUE", TokenKind::KwExtReserved},
            {"_BLUE32", TokenKind::KwExtReserved},
            {"_BRIGHTNESS32", TokenKind::KwExtReserved},
            {"_BUTTON", TokenKind::KwExtReserved},
            {"_BUTTONCHANGE", TokenKind::KwExtReserved},
            {"_CAPSLOCK", TokenKind::KwExtReserved},
            {"_CAST", TokenKind::KwExtReserved},
            {"_CEIL", TokenKind::KwExtReserved},
            {"_CINP", TokenKind::KwExtReserved},
            {"_CLAMP", TokenKind::KwExtReserved},
            {"_CLEAR", TokenKind::KwExtReserved},
            {"_CLEARCOLOR", TokenKind::KwExtReserved},
            {"_CLIP", TokenKind::KwExtReserved},
            {"_CLIPBOARD$", TokenKind::KwExtReserved},
            {"_CLIPBOARDIMAGE", TokenKind::KwExtReserved},
            {"_CLOCKWISE", TokenKind::KwExtReserved},
            {"_COLORCHOOSERDIALOG", TokenKind::KwExtReserved},
            {"_COMMANDCOUNT", TokenKind::KwExtReserved},
            {"_COMPILEDATE$", TokenKind::KwExtReserved},
            {"_COMPILERVERSION$", TokenKind::KwExtReserved},
            {"_COMPILETIME$", TokenKind::KwExtReserved},
            {"_CONNECTED", TokenKind::KwExtReserved},
            {"_CONNECTIONADDRESS", TokenKind::KwExtReserved},
            {"_CONNECTIONADDRESS$", TokenKind::KwExtReserved},
            {"_CONSOLE", TokenKind::KwExtReserved},
            {"_CONSOLECURSOR", TokenKind::KwExtReserved},
            {"_CONSOLEFONT", TokenKind::KwExtReserved},
            {"_CONSOLEINPUT", TokenKind::KwExtReserved},
            {"_CONSOLETITLE", TokenKind::KwExtReserved},
            {"_CONTINUE", TokenKind::KwExtReserved},
            {"_CONTROLCHR", TokenKind::KwExtReserved},
            {"_COPYIMAGE", TokenKind::KwExtReserved},
            {"_COPYPALETTE", TokenKind::KwExtReserved},
            {"_COSH", TokenKind::KwExtReserved},
            {"_COT", TokenKind::KwExtReserved},
            {"_COTH", TokenKind::KwExtReserved},
            {"_CRC32", TokenKind::KwExtReserved},
            {"_CSC", TokenKind::KwExtReserved},
            {"_CSCH", TokenKind::KwExtReserved},
            {"_CV", TokenKind::KwExtReserved},
            {"_CWD$", TokenKind::KwExtReserved},
            {"_D2G", TokenKind::KwExtReserved},
            {"_D2R", TokenKind::KwExtReserved},
            {"_DECODEURL$", TokenKind::KwExtReserved},
            {"_DEFAULTCOLOR", TokenKind::KwExtReserved},
            {"_DEFLATE$", TokenKind::KwExtReserved},
            {"_DELAY", TokenKind::KwExtReserved},
            {"_DEPTHBUFFER", TokenKind::KwExtReserved},
            {"_DESKTOPHEIGHT", TokenKind::KwExtReserved},
            {"_DESKTOPWIDTH", TokenKind::KwExtReserved},
            {"_DEVICE$", TokenKind::KwExtReserved},
            {"_DEVICEINPUT", TokenKind::KwExtReserved},
            {"_DEVICES", TokenKind::KwExtReserved},
            {"_DIR$", TokenKind::KwExtReserved},
            {"_DISPLAY", TokenKind::KwExtReserved},
            {"_DISPLAYORDER", TokenKind::KwExtReserved},
            {"_DONTBLEND", TokenKind::KwExtReserved},
            {"_DONTWAIT", TokenKind::KwExtReserved},
            {"_DROPPEDFILE", TokenKind::KwExtReserved},
            {"_DROPPEDFILE$", TokenKind::KwExtReserved},
            {"_EMBEDDED$", TokenKind::KwExtReserved},
            {"_ENCODEURL$", TokenKind::KwExtReserved},
            {"_ENVIRONCOUNT", TokenKind::KwExtReserved},
            {"_ERRORLINE", TokenKind::KwExtReserved},
            {"_ERRORMESSAGE$", TokenKind::KwExtReserved},
            {"_EXIT", TokenKind::KwExtReserved},
            {"_EXPLICIT", TokenKind::KwExtReserved},
            {"_EXPLICITARRAY", TokenKind::KwExtReserved},
            {"_FILES$", TokenKind::KwExtReserved},
            {"_FILLBACKGROUND", TokenKind::KwExtReserved},
            {"_FINISHDROP", TokenKind::KwExtReserved},
            {"_FONT", TokenKind::KwExtReserved},
            {"_FONTHEIGHT", TokenKind::KwExtReserved},
            {"_FONTWIDTH", TokenKind::KwExtReserved},
            {"_FPS", TokenKind::KwExtReserved},
            {"_FREEFONT", TokenKind::KwExtReserved},
            {"_FREETIMER", TokenKind::KwExtReserved},
            {"_FULLPATH$", TokenKind::KwExtReserved},
            {"_FULLSCREEN", TokenKind::KwExtReserved},
            {"_G2D", TokenKind::KwExtReserved},
            {"_G2R", TokenKind::KwExtReserved},
            {"_GREEN", TokenKind::KwExtReserved},
            {"_GREEN32", TokenKind::KwExtReserved},
            {"_HARDWARE", TokenKind::KwExtReserved},
            {"_HARDWARE1", TokenKind::KwExtReserved},
            {"_HEIGHT", TokenKind::KwExtReserved},
            {"_HIDE", TokenKind::KwExtReserved},
            {"_HSB32", TokenKind::KwExtReserved},
            {"_HSBA32", TokenKind::KwExtReserved},
            {"_HUE32", TokenKind::KwExtReserved},
            {"_HYPOT", TokenKind::KwExtReserved},
            {"_ICON", TokenKind::KwExtReserved},
            {"_IIF", TokenKind::KwExtReserved},
            {"_INCLERRORFILE$", TokenKind::KwExtReserved},
            {"_INCLERRORLINE", TokenKind::KwExtReserved},
            {"_INFLATE$", TokenKind::KwExtReserved},
            {"_INPUTBOX$", TokenKind::KwExtReserved},
            {"_INSTRREV", TokenKind::KwExtReserved},
            {"_KEEPBACKGROUND", TokenKind::KwExtReserved},
            {"_KEYCLEAR", TokenKind::KwExtReserved},
            {"_LASTAXIS", TokenKind::KwExtReserved},
            {"_LASTBUTTON", TokenKind::KwExtReserved},
            {"_LASTHANDLER", TokenKind::KwExtReserved},
            {"_LASTWHEEL", TokenKind::KwExtReserved},
            {"_LIMIT", TokenKind::KwExtReserved},
            {"_LOADFONT", TokenKind::KwExtReserved},
            {"_LOADIMAGE", TokenKind::KwExtReserved},
            {"_LOGERROR", TokenKind::KwExtReserved},
            {"_LOGINFO", TokenKind::KwExtReserved},
            {"_LOGMINLEVEL", TokenKind::KwExtReserved},
            {"_LOGTRACE", TokenKind::KwExtReserved},
            {"_LOGWARN", TokenKind::KwExtReserved},
            {"_LOCAL", TokenKind::KwExtReserved},
            {"_MAPTRIANGLE", TokenKind::KwExtReserved},
            {"_MAPUNICODE", TokenKind::KwExtReserved},
            {"_MAX", TokenKind::KwExtReserved},
            {"_MD5$", TokenKind::KwExtReserved},
            {"_MEMCOPY", TokenKind::KwExtReserved},
            {"_MEMELEMENT", TokenKind::KwExtReserved},
            {"_MEMEXISTS", TokenKind::KwExtReserved},
            {"_MEMFILL", TokenKind::KwExtReserved},
            {"_MEMFREE", TokenKind::KwExtReserved},
            {"_MEMGET", TokenKind::KwExtReserved},
            {"_MEMIMAGE", TokenKind::KwExtReserved},
            {"_MEMNEW", TokenKind::KwExtReserved},
            {"_MEMPUT", TokenKind::KwExtReserved},
            {"_MEMSOUND", TokenKind::KwExtReserved},
            {"_MESSAGEBOX", TokenKind::KwExtReserved},
            {"_MIDDLE", TokenKind::KwExtReserved},
            {"_MIDISOUNDBANK", TokenKind::KwExtReserved},
            {"_MIN", TokenKind::KwExtReserved},
            {"_MK$", TokenKind::KwExtReserved},
            {"_MOUSEBUTTON", TokenKind::KwExtReserved},
            {"_MOUSEHIDDEN", TokenKind::KwExtReserved},
            {"_MOUSEHIDE", TokenKind::KwExtReserved},
            {"_MOUSEINPUT", TokenKind::KwExtReserved},
            {"_MOUSEMOVE", TokenKind::KwExtReserved},
            {"_MOUSEMOVEMENTX", TokenKind::KwExtReserved},
            {"_MOUSEMOVEMENTY", TokenKind::KwExtReserved},
            {"_MOUSESHOW", TokenKind::KwExtReserved},
            {"_MOUSEWHEEL", TokenKind::KwExtReserved},
            {"_MOUSEX", TokenKind::KwExtReserved},
            {"_MOUSEY", TokenKind::KwExtReserved},
            {"_NEWHANDLER", TokenKind::KwExtReserved},
            {"_NONE", TokenKind::KwExtReserved},
            {"_NOTIFYPOPUP", TokenKind::KwExtReserved},
            {"_NUMLOCK", TokenKind::KwExtReserved},
            {"_OFF", TokenKind::KwExtReserved},
            {"_ONLY", TokenKind::KwExtReserved},
            {"_ONLYBACKGROUND", TokenKind::KwExtReserved},
            {"_ONTOP", TokenKind::KwExtReserved},
            {"_OPENCLIENT", TokenKind::KwExtReserved},
            {"_OPENCONNECTION", TokenKind::KwExtReserved},
            {"_OPENFILEDIALOG$", TokenKind::KwExtReserved},
            {"_OPENHOST", TokenKind::KwExtReserved},
            {"_OS$", TokenKind::KwExtReserved},
            {"_PALETTECOLOR", TokenKind::KwExtReserved},
            {"_PI", TokenKind::KwExtReserved},
            {"_PIXELSIZE", TokenKind::KwExtReserved},
            {"_PRINTIMAGE", TokenKind::KwExtReserved},
            {"_PRINTMODE", TokenKind::KwExtReserved},
            {"_PRINTSTRING", TokenKind::KwExtReserved},
            {"_PRINTWIDTH", TokenKind::KwExtReserved},
            {"_R2D", TokenKind::KwExtReserved},
            {"_R2G", TokenKind::KwExtReserved},
            {"_READBIT", TokenKind::KwExtReserved},
            {"_READFILE$", TokenKind::KwExtReserved},
            {"_RED", TokenKind::KwExtReserved},
            {"_RED32", TokenKind::KwExtReserved},
            {"_RESETBIT", TokenKind::KwExtReserved},
            {"_RESIZE", TokenKind::KwExtReserved},
            {"_RESIZEHEIGHT", TokenKind::KwExtReserved},
            {"_RESIZEWIDTH", TokenKind::KwExtReserved},
            {"_RETAIN", TokenKind::KwExtReserved},
            {"_RGB", TokenKind::KwExtReserved},
            {"_RGB32", TokenKind::KwExtReserved},
            {"_RGBA", TokenKind::KwExtReserved},
            {"_RGBA32", TokenKind::KwExtReserved},
            {"_ROL", TokenKind::KwExtReserved},
            {"_ROR", TokenKind::KwExtReserved},
            {"_ROUND", TokenKind::KwExtReserved},
            {"_SATURATION32", TokenKind::KwExtReserved},
            {"_SAVEFILEDIALOG$", TokenKind::KwExtReserved},
            {"_SAVEIMAGE", TokenKind::KwExtReserved},
            {"_SCALEDHEIGHT", TokenKind::KwExtReserved},
            {"_SCALEDWIDTH", TokenKind::KwExtReserved},
            {"_SCREENCLICK", TokenKind::KwExtReserved},
            {"_SCREENEXISTS", TokenKind::KwExtReserved},
            {"_SCREENHIDE", TokenKind::KwExtReserved},
            {"_SCREENICON", TokenKind::KwExtReserved},
            {"_SCREENIMAGE", TokenKind::KwExtReserved},
            {"_SCREENMOVE", TokenKind::KwExtReserved},
            {"_SCREENPRINT", TokenKind::KwExtReserved},
            {"_SCREENSHOW", TokenKind::KwExtReserved},
            {"_SCREENX", TokenKind::KwExtReserved},
            {"_SCREENY", TokenKind::KwExtReserved},
            {"_SCROLLLOCK", TokenKind::KwExtReserved},
            {"_SEAMLESS", TokenKind::KwExtReserved},
            {"_SEC", TokenKind::KwExtReserved},
            {"_SECH", TokenKind::KwExtReserved},
            {"_SELECTFOLDERDIALOG$", TokenKind::KwExtReserved},
            {"_SETALPHA", TokenKind::KwExtReserved},
            {"_SETBIT", TokenKind::KwExtReserved},
            {"_SHELLHIDE", TokenKind::KwExtReserved},
            {"_SHL", TokenKind::KwExtReserved},
            {"_SHOW", TokenKind::KwExtReserved},
            {"_SHR", TokenKind::KwExtReserved},
            {"_SINH", TokenKind::KwExtReserved},
            {"_SMOOTH", TokenKind::KwExtReserved},
            {"_SMOOTHSHRUNK", TokenKind::KwExtReserved},
            {"_SMOOTHSTRETCHED", TokenKind::KwExtReserved},
            {"_SNDBAL", TokenKind::KwExtReserved},
            {"_SNDCLOSE", TokenKind::KwExtReserved},
            {"_SNDCOPY", TokenKind::KwExtReserved},
            {"_SNDGETPOS", TokenKind::KwExtReserved},
            {"_SNDLEN", TokenKind::KwExtReserved},
            {"_SNDLIMIT", TokenKind::KwExtReserved},
            {"_SNDLOOP", TokenKind::KwExtReserved},
            {"_SNDNEW", TokenKind::KwExtReserved},
            {"_SNDOPEN", TokenKind::KwExtReserved},
            {"_SNDOPENRAW", TokenKind::KwExtReserved},
            {"_SNDPAUSE", TokenKind::KwExtReserved},
            {"_SNDPAUSED", TokenKind::KwExtReserved},
            {"_SNDPLAY", TokenKind::KwExtReserved},
            {"_SNDPLAYCOPY", TokenKind::KwExtReserved},
            {"_SNDPLAYFILE", TokenKind::KwExtReserved},
            {"_SNDPLAYING", TokenKind::KwExtReserved},
            {"_SNDRATE", TokenKind::KwExtReserved},
            {"_SNDRAW", TokenKind::KwExtReserved},
            {"_SNDRAWBATCH", TokenKind::KwExtReserved},
            {"_SNDRAWDONE", TokenKind::KwExtReserved},
            {"_SNDRAWLEN", TokenKind::KwExtReserved},
            {"_SNDSETPOS", TokenKind::KwExtReserved},
            {"_SNDSTOP", TokenKind::KwExtReserved},
            {"_SNDVOL", TokenKind::KwExtReserved},
            {"_SOFTWARE", TokenKind::KwExtReserved},
            {"_SQUAREPIXELS", TokenKind::KwExtReserved},
            {"_STARTDIR$", TokenKind::KwExtReserved},
            {"_STATUSCODE", TokenKind::KwExtReserved},
            {"_STRCMP", TokenKind::KwExtReserved},
            {"_STRETCH", TokenKind::KwExtReserved},
            {"_STRICMP", TokenKind::KwExtReserved},
            {"_TANH", TokenKind::KwExtReserved},
            {"_TITLE$", TokenKind::KwExtReserved},
            {"_TOGGLE", TokenKind::KwExtReserved},
            {"_TOGGLEBIT", TokenKind::KwExtReserved},
            {"_TOSTR$", TokenKind::KwExtReserved},
            {"_TOTALDROPPEDFILES", TokenKind::KwExtReserved},
            {"_TRIM$", TokenKind::KwExtReserved},
            {"_UCHARPOS", TokenKind::KwExtReserved},
            {"_UFONTHEIGHT", TokenKind::KwExtReserved},
            {"_ULINESPACING", TokenKind::KwExtReserved},
            {"_UPRINTSTRING", TokenKind::KwExtReserved},
            {"_UPRINTWIDTH", TokenKind::KwExtReserved},
            {"_WAVE", TokenKind::KwExtReserved},
            {"_WHEEL", TokenKind::KwExtReserved},
            {"_WIDTH", TokenKind::KwExtReserved},
            {"_WINDOWHANDLE", TokenKind::KwExtReserved},
            {"_WINDOWHASFOCUS", TokenKind::KwExtReserved},
            {"_WRITEFILE", TokenKind::KwExtReserved},
        };

        auto it = table.find(std::string(upper));
        if (it == table.end())
            return TokenKind::Identifier;
        return it->second;
    }

} // namespace QBC
