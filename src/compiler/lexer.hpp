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
#include <array>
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
            while (!IsAtEnd() && QBX::String::IsDecimalDigit(PeekChar()))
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
                if (QBX::String::IsAlphanumeric(mc) || mc == '_') {
                    meta.push_back(AdvanceChar());
                } else {
                    break;
                }
            }

            std::string upper = QBX::String::ToUpper(meta);

            TokenKind kind = LookupKeyword(upper);
            if (kind == TokenKind::Identifier) {
                return Token(TokenKind::Identifier, std::move(meta), start);
            }
            return Token(kind, std::move(meta), start);
        }

        if (c == '"')
            return ReadStringLiteral();

        if (QBX::String::IsAlphabetic(c) || c == '_') {
            return ReadIdentifierOrKeyword();
        }

        if (QBX::String::IsDecimalDigit(c)) {
            return ReadNumberLiteral();
        }

        if (c == '.' && QBX::String::IsDecimalDigit(PeekNextChar())) {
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
        std::string_view trimmed = QBX::String::Trim(word);
        if (trimmed.empty()) {
            return KeywordClass::None;
        }

        std::string upper = QBX::String::ToUpper(trimmed);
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
            char base = QBX::String::ToUpper(PeekChar());
            if (base == 'H' || base == 'B' || base == 'O') {
                text.push_back(AdvanceChar());
                while (!IsAtEnd()) {
                    char c = PeekChar();
                    if (QBX::String::IsAlphanumeric(c)) {
                        text.push_back(AdvanceChar());
                    } else {
                        break;
                    }
                }
            }
        } else {
            while (!IsAtEnd() && QBX::String::IsDecimalDigit(PeekChar())) {
                text.push_back(AdvanceChar());
            }

            if (!IsAtEnd() && PeekChar() == '.') {
                kind = TokenKind::FloatLiteral;
                text.push_back(AdvanceChar());
                while (!IsAtEnd() && QBX::String::IsDecimalDigit(PeekChar())) {
                    text.push_back(AdvanceChar());
                }
            }

            if (!IsAtEnd() && (PeekChar() == 'E' || PeekChar() == 'e' || PeekChar() == 'D' || PeekChar() == 'd' || PeekChar() == 'F' || PeekChar() == 'f')) {
                kind = TokenKind::FloatLiteral;
                text.push_back(AdvanceChar());
                if (!IsAtEnd() && (PeekChar() == '+' || PeekChar() == '-')) {
                    text.push_back(AdvanceChar());
                }
                while (!IsAtEnd() && QBX::String::IsDecimalDigit(PeekChar())) {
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
            while (!IsAtEnd() && QBX::String::IsDecimalDigit(PeekChar())) {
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
                char prefix = QBX::String::ToUpper(normalized[1]);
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
            if (QBX::String::IsAlphanumeric(c) || c == '_') {
                text.push_back(AdvanceChar());
            } else {
                break;
            }
        }

        std::string upper = QBX::String::ToUpper(text);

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
                while (!IsAtEnd() && QBX::String::IsDecimalDigit(PeekChar())) {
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

    // Centralized keyword table. All keyword strings live here and here only.
    inline constexpr std::array<std::pair<std::string_view, TokenKind>, 570> KeywordEntries = {
        std::pair<std::string_view, TokenKind>{"ALIAS", TokenKind::KwAlias},
        std::pair<std::string_view, TokenKind>{"AND", TokenKind::KwAnd},
        std::pair<std::string_view, TokenKind>{"ANY", TokenKind::KwAny},
        std::pair<std::string_view, TokenKind>{"AS", TokenKind::KwAs},
        std::pair<std::string_view, TokenKind>{"BEEP", TokenKind::KwBeep},
        std::pair<std::string_view, TokenKind>{"CALL", TokenKind::KwCall},
        std::pair<std::string_view, TokenKind>{"CASE", TokenKind::KwCase},
        std::pair<std::string_view, TokenKind>{"CDECL", TokenKind::KwCdecl},
        std::pair<std::string_view, TokenKind>{"CONST", TokenKind::KwConst},
        std::pair<std::string_view, TokenKind>{"DATA", TokenKind::KwData},
        std::pair<std::string_view, TokenKind>{"DECLARE", TokenKind::KwDeclare},
        std::pair<std::string_view, TokenKind>{"DIM", TokenKind::KwDim},
        std::pair<std::string_view, TokenKind>{"DO", TokenKind::KwDo},
        std::pair<std::string_view, TokenKind>{"CLS", TokenKind::KwCls},
        std::pair<std::string_view, TokenKind>{"ELSE", TokenKind::KwElse},
        std::pair<std::string_view, TokenKind>{"ELSEIF", TokenKind::KwElseIf},
        std::pair<std::string_view, TokenKind>{"END", TokenKind::KwEnd},
        std::pair<std::string_view, TokenKind>{"EQV", TokenKind::KwEqv},
        std::pair<std::string_view, TokenKind>{"ERASE", TokenKind::KwErase},
        std::pair<std::string_view, TokenKind>{"ERROR", TokenKind::KwError},
        std::pair<std::string_view, TokenKind>{"EXIT", TokenKind::KwExit},
        std::pair<std::string_view, TokenKind>{"FOR", TokenKind::KwFor},
        std::pair<std::string_view, TokenKind>{"FUNCTION", TokenKind::KwFunction},
        std::pair<std::string_view, TokenKind>{"GET", TokenKind::KwGet},
        std::pair<std::string_view, TokenKind>{"GOSUB", TokenKind::KwGosub},
        std::pair<std::string_view, TokenKind>{"GOTO", TokenKind::KwGoto},
        std::pair<std::string_view, TokenKind>{"IF", TokenKind::KwIf},
        std::pair<std::string_view, TokenKind>{"IMP", TokenKind::KwImp},
        std::pair<std::string_view, TokenKind>{"INPUT", TokenKind::KwInput},
        std::pair<std::string_view, TokenKind>{"INTEGER", TokenKind::KwInteger},
        std::pair<std::string_view, TokenKind>{"IS", TokenKind::KwIs},
        std::pair<std::string_view, TokenKind>{"LET", TokenKind::KwLet},
        std::pair<std::string_view, TokenKind>{"LINE", TokenKind::KwLine},
        std::pair<std::string_view, TokenKind>{"LONG", TokenKind::KwLong},
        std::pair<std::string_view, TokenKind>{"LOOP", TokenKind::KwLoop},
        std::pair<std::string_view, TokenKind>{"MOD", TokenKind::KwMod},
        std::pair<std::string_view, TokenKind>{"NEXT", TokenKind::KwNext},
        std::pair<std::string_view, TokenKind>{"NOT", TokenKind::KwNot},
        std::pair<std::string_view, TokenKind>{"ON", TokenKind::KwOn},
        std::pair<std::string_view, TokenKind>{"OPEN", TokenKind::KwOpen},
        std::pair<std::string_view, TokenKind>{"OPTION", TokenKind::KwOption},
        std::pair<std::string_view, TokenKind>{"OR", TokenKind::KwOr},
        std::pair<std::string_view, TokenKind>{"PRINT", TokenKind::KwPrint},
        std::pair<std::string_view, TokenKind>{"PUT", TokenKind::KwPut},
        std::pair<std::string_view, TokenKind>{"RANDOMIZE", TokenKind::KwRandomize},
        std::pair<std::string_view, TokenKind>{"READ", TokenKind::KwRead},
        std::pair<std::string_view, TokenKind>{"REDIM", TokenKind::KwRedim},
        std::pair<std::string_view, TokenKind>{"REM", TokenKind::KwRem},
        std::pair<std::string_view, TokenKind>{"RESTORE", TokenKind::KwRestore},
        std::pair<std::string_view, TokenKind>{"RESUME", TokenKind::KwResume},
        std::pair<std::string_view, TokenKind>{"RETURN", TokenKind::KwReturn},
        std::pair<std::string_view, TokenKind>{"SELECT", TokenKind::KwSelect},
        std::pair<std::string_view, TokenKind>{"SHARED", TokenKind::KwShared},
        std::pair<std::string_view, TokenKind>{"SINGLE", TokenKind::KwSingle},
        std::pair<std::string_view, TokenKind>{"SOUND", TokenKind::KwSound},
        std::pair<std::string_view, TokenKind>{"STATIC", TokenKind::KwStatic},
        std::pair<std::string_view, TokenKind>{"STEP", TokenKind::KwStep},
        std::pair<std::string_view, TokenKind>{"STRING", TokenKind::KwString},
        std::pair<std::string_view, TokenKind>{"SUB", TokenKind::KwSub},
        std::pair<std::string_view, TokenKind>{"SWAP", TokenKind::KwSwap},
        std::pair<std::string_view, TokenKind>{"SYSTEM", TokenKind::KwSystem},
        std::pair<std::string_view, TokenKind>{"THEN", TokenKind::KwThen},
        std::pair<std::string_view, TokenKind>{"TO", TokenKind::KwTo},
        std::pair<std::string_view, TokenKind>{"TYPE", TokenKind::KwType},
        std::pair<std::string_view, TokenKind>{"UNTIL", TokenKind::KwUntil},
        std::pair<std::string_view, TokenKind>{"USING", TokenKind::KwUsing},
        std::pair<std::string_view, TokenKind>{"WEND", TokenKind::KwWend},
        std::pair<std::string_view, TokenKind>{"WHILE", TokenKind::KwWhile},
        std::pair<std::string_view, TokenKind>{"XOR", TokenKind::KwXor},
        std::pair<std::string_view, TokenKind>{"DOUBLE", TokenKind::KwDouble},
        std::pair<std::string_view, TokenKind>{"_ANDALSO", TokenKind::KwExtAndAlso},
        std::pair<std::string_view, TokenKind>{"_ORELSE", TokenKind::KwExtOrElse},
        std::pair<std::string_view, TokenKind>{"_NEGATE", TokenKind::KwExtNegate},
        std::pair<std::string_view, TokenKind>{"_BYTE", TokenKind::KwExtByte},
        std::pair<std::string_view, TokenKind>{"_UNSIGNED", TokenKind::KwExtUnsigned},
        std::pair<std::string_view, TokenKind>{"_OFFSET", TokenKind::KwExtOffset},
        std::pair<std::string_view, TokenKind>{"_FLOAT", TokenKind::KwExtFloat},
        std::pair<std::string_view, TokenKind>{"_DEFINE", TokenKind::KwExtDefine},
        std::pair<std::string_view, TokenKind>{"_BIT", TokenKind::KwExtBit},
        std::pair<std::string_view, TokenKind>{"_INTEGER64", TokenKind::KwExtInteger64},
        std::pair<std::string_view, TokenKind>{"_MEM", TokenKind::KwExtMem},
        std::pair<std::string_view, TokenKind>{"_NEWIMAGE", TokenKind::KwExtNewImage},
        std::pair<std::string_view, TokenKind>{"_PUTIMAGE", TokenKind::KwExtPutImage},
        std::pair<std::string_view, TokenKind>{"_SOURCE", TokenKind::KwExtSource},
        std::pair<std::string_view, TokenKind>{"_DEST", TokenKind::KwExtDest},
        std::pair<std::string_view, TokenKind>{"_FREEIMAGE", TokenKind::KwExtFreeImage},
        std::pair<std::string_view, TokenKind>{"_PRESERVE", TokenKind::KwExtPreserve},
        std::pair<std::string_view, TokenKind>{"_TITLE", TokenKind::KwExtTitle},
        std::pair<std::string_view, TokenKind>{"_FILEEXISTS", TokenKind::KwExtFileExists},
        std::pair<std::string_view, TokenKind>{"_DIREXISTS", TokenKind::KwExtDirExists},
        std::pair<std::string_view, TokenKind>{"_KEYDOWN", TokenKind::KwExtKeyDown},
        std::pair<std::string_view, TokenKind>{"_ECHO", TokenKind::KwExtEcho},
        std::pair<std::string_view, TokenKind>{"_KEYHIT", TokenKind::KwExtKeyhit},
        std::pair<std::string_view, TokenKind>{"$IF", TokenKind::MetaIf},
        std::pair<std::string_view, TokenKind>{"$ELSEIF", TokenKind::MetaElseIf},
        std::pair<std::string_view, TokenKind>{"$ELSE", TokenKind::MetaElse},
        std::pair<std::string_view, TokenKind>{"$ENDIF", TokenKind::MetaEndIf},
        std::pair<std::string_view, TokenKind>{"$INCLUDE", TokenKind::MetaInclude},
        std::pair<std::string_view, TokenKind>{"$INCLUDEONCE", TokenKind::MetaIncludeOnce},
        std::pair<std::string_view, TokenKind>{"$STATIC", TokenKind::MetaStatic},
        std::pair<std::string_view, TokenKind>{"$DYNAMIC", TokenKind::MetaDynamic},
        std::pair<std::string_view, TokenKind>{"$FORMAT", TokenKind::MetaFormat},
        std::pair<std::string_view, TokenKind>{"$CHECKING", TokenKind::MetaChecking},
        std::pair<std::string_view, TokenKind>{"$CONSOLE", TokenKind::MetaConsole},
        std::pair<std::string_view, TokenKind>{"$SCREENHIDE", TokenKind::MetaScreenhide},
        std::pair<std::string_view, TokenKind>{"$SCREENSHOW", TokenKind::MetaScreenshow},
        std::pair<std::string_view, TokenKind>{"$RESIZE", TokenKind::MetaResize},
        std::pair<std::string_view, TokenKind>{"$LET", TokenKind::MetaLet},
        std::pair<std::string_view, TokenKind>{"$ERROR", TokenKind::MetaError},
        std::pair<std::string_view, TokenKind>{"$COLOR", TokenKind::MetaColor},
        std::pair<std::string_view, TokenKind>{"$EXEICON", TokenKind::MetaExeIcon},
        std::pair<std::string_view, TokenKind>{"$MIDISOUNDFONT", TokenKind::MetaMidiSoundfont},
        std::pair<std::string_view, TokenKind>{"$NOPREFIX", TokenKind::MetaNoPrefix},
        std::pair<std::string_view, TokenKind>{"$DEBUG", TokenKind::MetaDebug},
        std::pair<std::string_view, TokenKind>{"$EMBED", TokenKind::MetaEmbed},
        std::pair<std::string_view, TokenKind>{"$UNSTABLE", TokenKind::MetaUnstable},
        std::pair<std::string_view, TokenKind>{"$USELIBRARY", TokenKind::MetaUseLibrary},
        std::pair<std::string_view, TokenKind>{"$VERSIONINFO", TokenKind::MetaVersionInfo},
        std::pair<std::string_view, TokenKind>{"$ASSERTS", TokenKind::MetaAsserts},
        std::pair<std::string_view, TokenKind>{"$END", TokenKind::MetaEndIf},
        std::pair<std::string_view, TokenKind>{"ABS", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"ABSOLUTE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"ACCESS", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"APPEND", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"ASC", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"ATN", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"BASE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"BINARY", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"BLOAD", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"BSAVE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"BYVAL", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"CALLS", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"CDBL", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"CHAIN", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"CHDIR", TokenKind::KwChdir},
        std::pair<std::string_view, TokenKind>{"CHR$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"CINT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"CIRCLE", TokenKind::KwCircle},
        std::pair<std::string_view, TokenKind>{"CLEAR", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"CLNG", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"CLOSE", TokenKind::KwClose},
        std::pair<std::string_view, TokenKind>{"COLOR", TokenKind::KwColor},
        std::pair<std::string_view, TokenKind>{"COM", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"COMMAND$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"COMMON", TokenKind::KwCommon},
        std::pair<std::string_view, TokenKind>{"CONSOLE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"COS", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"CSNG", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"CSRLIN", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"CUSTOMTYPE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"CVD", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"CVDMBF", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"CVI", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"CVL", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"CVS", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"CVSMBF", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"DATE$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"DEF", TokenKind::KwDef},
        std::pair<std::string_view, TokenKind>{"DEFDBL", TokenKind::KwDefDbl},
        std::pair<std::string_view, TokenKind>{"DEFINT", TokenKind::KwDefInt},
        std::pair<std::string_view, TokenKind>{"DEFLNG", TokenKind::KwDefLng},
        std::pair<std::string_view, TokenKind>{"DEFSNG", TokenKind::KwDefSng},
        std::pair<std::string_view, TokenKind>{"DEFSTR", TokenKind::KwDefStr},
        std::pair<std::string_view, TokenKind>{"DRAW", TokenKind::KwDraw},
        std::pair<std::string_view, TokenKind>{"DYNAMIC", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"ENDIF", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"ENVIRON", TokenKind::KwEnviron},
        std::pair<std::string_view, TokenKind>{"ENVIRON$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"EOF", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"ERDEV", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"ERDEV$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"ERL", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"ERR", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"EVERYCASE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"EXP", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"FIELD", TokenKind::KwField},
        std::pair<std::string_view, TokenKind>{"FILEATTR", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"FILES", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"FIX", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"FN", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"FRE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"FREE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"FREEFILE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"HEX$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"INKEY$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"INP", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"INPUT$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"INSTR", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"INT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"INTERRUPT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"INTERRUPTX", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"IOCTL", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"IOCTL$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"KEY", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"KILL", TokenKind::KwKill},
        std::pair<std::string_view, TokenKind>{"LBOUND", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"LCASE$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"LEFT$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"LEN", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"LIBRARY", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"LIST", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"LOC", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"LOCATE", TokenKind::KwLocate},
        std::pair<std::string_view, TokenKind>{"LOCK", TokenKind::KwLock},
        std::pair<std::string_view, TokenKind>{"LOF", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"LOG", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"LPOS", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"LPRINT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"LSET", TokenKind::KwLset},
        std::pair<std::string_view, TokenKind>{"LTRIM$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"MID$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"MKD$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"MKDIR", TokenKind::KwMkdir},
        std::pair<std::string_view, TokenKind>{"MKDMBF$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"MKI$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"MKL$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"MKS$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"MKSMBF$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"NAME", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"OCT$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"OFF", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"ONLY", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"OUT", TokenKind::KwOut},
        std::pair<std::string_view, TokenKind>{"OUTPUT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"PAINT", TokenKind::KwPaint},
        std::pair<std::string_view, TokenKind>{"PALETTE", TokenKind::KwPalette},
        std::pair<std::string_view, TokenKind>{"PCOPY", TokenKind::KwPcopy},
        std::pair<std::string_view, TokenKind>{"PEEK", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"PEN", TokenKind::KwPen},
        std::pair<std::string_view, TokenKind>{"PLAY", TokenKind::KwPlay},
        std::pair<std::string_view, TokenKind>{"PMAP", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"POINT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"POKE", TokenKind::KwPoke},
        std::pair<std::string_view, TokenKind>{"POS", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"PRESET", TokenKind::KwPreset},
        std::pair<std::string_view, TokenKind>{"PSET", TokenKind::KwPset},
        std::pair<std::string_view, TokenKind>{"RANDOM", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"RESET", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"RIGHT$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"RMDIR", TokenKind::KwRmdir},
        std::pair<std::string_view, TokenKind>{"RND", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"RSET", TokenKind::KwRset},
        std::pair<std::string_view, TokenKind>{"RTRIM$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"RUN", TokenKind::KwRun},
        std::pair<std::string_view, TokenKind>{"SADD", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"SCREEN", TokenKind::KwScreen},
        std::pair<std::string_view, TokenKind>{"SEEK", TokenKind::KwSeek},
        std::pair<std::string_view, TokenKind>{"SEG", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"SETMEM", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"SGN", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"SHELL", TokenKind::KwShell},
        std::pair<std::string_view, TokenKind>{"SIGNAL", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"SIN", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"SLEEP", TokenKind::KwSleep},
        std::pair<std::string_view, TokenKind>{"SMOOTH", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"SPACE$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"SPC", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"SQR", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"STICK", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"STOP", TokenKind::KwStop},
        std::pair<std::string_view, TokenKind>{"STR$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"STRETCH", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"STRIG", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"STRING$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"TAB", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"TAN", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"TIME$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"TIMER", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"TROFF", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"TRON", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"UBOUND", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"UCASE$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"UEVENT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"UNLOCK", TokenKind::KwUnlock},
        std::pair<std::string_view, TokenKind>{"VAL", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"VARPTR", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"VARPTR$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"VARSEG", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"VIEW", TokenKind::KwView},
        std::pair<std::string_view, TokenKind>{"WAIT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"WIDTH", TokenKind::KwWidth},
        std::pair<std::string_view, TokenKind>{"WINDOW", TokenKind::KwWindow},
        std::pair<std::string_view, TokenKind>{"WRITE", TokenKind::KwWrite},
        std::pair<std::string_view, TokenKind>{"_ACCEPTFILEDROP", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_ACOS", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_ACOSH", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_ADLER32", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_ALL", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_ALLOWFULLSCREEN", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_ALPHA", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_ALPHA32", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_ANTICLOCKWISE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_ARCCOT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_ARCCSC", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_ARCSEC", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_ASIN", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_ASINH", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_ASSERT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_ATAN2", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_ATANH", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_AUTO", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_AUTODISPLAY", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_AXIS", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_BACKGROUNDCOLOR", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_BASE64DECODE$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_BASE64ENCODE$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_BEHIND", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_BIN$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_BLEND", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_BLINK", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_BLUE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_BLUE32", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_BRIGHTNESS32", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_BUTTON", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_BUTTONCHANGE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_CAPSLOCK", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_CAST", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_CEIL", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_CINP", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_CLAMP", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_CLEAR", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_CLEARCOLOR", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_CLIP", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_CLIPBOARD$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_CLIPBOARDIMAGE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_CLOCKWISE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_COLORCHOOSERDIALOG", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_COMMANDCOUNT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_COMPILEDATE$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_COMPILERVERSION$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_COMPILETIME$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_CONNECTED", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_CONNECTIONADDRESS", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_CONNECTIONADDRESS$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_CONSOLE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_CONSOLECURSOR", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_CONSOLEFONT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_CONSOLEINPUT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_CONSOLETITLE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_CONTINUE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_CONTROLCHR", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_COPYIMAGE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_COPYPALETTE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_COSH", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_COT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_COTH", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_CRC32", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_CSC", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_CSCH", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_CV", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_CWD$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_D2G", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_D2R", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_DECODEURL$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_DEFAULTCOLOR", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_DEFLATE$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_DELAY", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_DEPTHBUFFER", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_DESKTOPHEIGHT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_DESKTOPWIDTH", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_DEVICE$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_DEVICEINPUT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_DEVICES", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_DIR$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_DISPLAY", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_DISPLAYORDER", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_DONTBLEND", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_DONTWAIT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_DROPPEDFILE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_DROPPEDFILE$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_EMBEDDED$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_ENCODEURL$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_ENVIRONCOUNT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_ERRORLINE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_ERRORMESSAGE$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_EXIT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_EXPLICIT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_EXPLICITARRAY", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_FILES$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_FILLBACKGROUND", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_FINISHDROP", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_FONT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_FONTHEIGHT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_FONTWIDTH", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_FPS", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_FREEFONT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_FREETIMER", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_FULLPATH$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_FULLSCREEN", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_G2D", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_G2R", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_GREEN", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_GREEN32", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_HARDWARE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_HARDWARE1", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_HEIGHT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_HIDE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_HSB32", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_HSBA32", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_HUE32", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_HYPOT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_ICON", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_IIF", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_INCLERRORFILE$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_INCLERRORLINE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_INFLATE$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_INPUTBOX$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_INSTRREV", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_KEEPBACKGROUND", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_KEYCLEAR", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_LASTAXIS", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_LASTBUTTON", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_LASTHANDLER", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_LASTWHEEL", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_LIMIT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_LOADFONT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_LOADIMAGE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_LOGERROR", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_LOGINFO", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_LOGMINLEVEL", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_LOGTRACE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_LOGWARN", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_LOCAL", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MAPTRIANGLE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MAPUNICODE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MAX", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MD5$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MEMCOPY", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MEMELEMENT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MEMEXISTS", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MEMFILL", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MEMFREE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MEMGET", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MEMIMAGE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MEMNEW", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MEMPUT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MEMSOUND", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MESSAGEBOX", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MIDDLE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MIDISOUNDBANK", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MIN", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MK$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MOUSEBUTTON", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MOUSEHIDDEN", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MOUSEHIDE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MOUSEINPUT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MOUSEMOVE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MOUSEMOVEMENTX", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MOUSEMOVEMENTY", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MOUSESHOW", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MOUSEWHEEL", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MOUSEX", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_MOUSEY", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_NEWHANDLER", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_NONE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_NOTIFYPOPUP", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_NUMLOCK", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_OFF", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_ONLY", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_ONLYBACKGROUND", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_ONTOP", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_OPENCLIENT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_OPENCONNECTION", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_OPENFILEDIALOG$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_OPENHOST", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_OS$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_PALETTECOLOR", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_PI", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_PIXELSIZE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_PRINTIMAGE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_PRINTMODE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_PRINTSTRING", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_PRINTWIDTH", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_R2D", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_R2G", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_READBIT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_READFILE$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_RED", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_RED32", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_RESETBIT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_RESIZE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_RESIZEHEIGHT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_RESIZEWIDTH", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_RETAIN", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_RGB", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_RGB32", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_RGBA", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_RGBA32", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_ROL", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_ROR", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_ROUND", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SATURATION32", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SAVEFILEDIALOG$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SAVEIMAGE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SCALEDHEIGHT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SCALEDWIDTH", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SCREENCLICK", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SCREENEXISTS", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SCREENHIDE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SCREENICON", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SCREENIMAGE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SCREENMOVE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SCREENPRINT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SCREENSHOW", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SCREENX", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SCREENY", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SCROLLLOCK", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SEAMLESS", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SEC", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SECH", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SELECTFOLDERDIALOG$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SETALPHA", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SETBIT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SHELLHIDE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SHL", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SHOW", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SHR", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SINH", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SMOOTH", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SMOOTHSHRUNK", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SMOOTHSTRETCHED", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SNDBAL", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SNDCLOSE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SNDCOPY", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SNDGETPOS", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SNDLEN", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SNDLIMIT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SNDLOOP", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SNDNEW", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SNDOPEN", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SNDOPENRAW", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SNDPAUSE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SNDPAUSED", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SNDPLAY", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SNDPLAYCOPY", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SNDPLAYFILE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SNDPLAYING", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SNDRATE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SNDRAW", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SNDRAWBATCH", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SNDRAWDONE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SNDRAWLEN", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SNDSETPOS", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SNDSTOP", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SNDVOL", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SOFTWARE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_SQUAREPIXELS", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_STARTDIR$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_STATUSCODE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_STRCMP", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_STRETCH", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_STRICMP", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_TANH", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_TITLE$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_TOGGLE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_TOGGLEBIT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_TOSTR$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_TOTALDROPPEDFILES", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_TRIM$", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_UCHARPOS", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_UFONTHEIGHT", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_ULINESPACING", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_UPRINTSTRING", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_UPRINTWIDTH", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_WAVE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_WHEEL", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_WIDTH", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_WINDOWHANDLE", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_WINDOWHASFOCUS", TokenKind::KwExtReserved},
        std::pair<std::string_view, TokenKind>{"_WRITEFILE", TokenKind::KwExtReserved}};

    [[nodiscard]] constexpr const char *KeywordName(TokenKind kind) {
        switch (kind) {
        case TokenKind::KwAlias:
            return "ALIAS";
        case TokenKind::KwAnd:
            return "AND";
        case TokenKind::KwAny:
            return "ANY";
        case TokenKind::KwAs:
            return "AS";
        case TokenKind::KwBeep:
            return "BEEP";
        case TokenKind::KwCall:
            return "CALL";
        case TokenKind::KwCase:
            return "CASE";
        case TokenKind::KwCdecl:
            return "CDECL";
        case TokenKind::KwChdir:
            return "CHDIR";
        case TokenKind::KwCircle:
            return "CIRCLE";
        case TokenKind::KwClose:
            return "CLOSE";
        case TokenKind::KwCls:
            return "CLS";
        case TokenKind::KwColor:
            return "COLOR";
        case TokenKind::KwCommon:
            return "COMMON";
        case TokenKind::KwConst:
            return "CONST";
        case TokenKind::KwData:
            return "DATA";
        case TokenKind::KwDeclare:
            return "DECLARE";
        case TokenKind::KwDef:
            return "DEF";
        case TokenKind::KwDefDbl:
            return "DEFDBL";
        case TokenKind::KwDefInt:
            return "DEFINT";
        case TokenKind::KwDefLng:
            return "DEFLNG";
        case TokenKind::KwDefSng:
            return "DEFSNG";
        case TokenKind::KwDefStr:
            return "DEFSTR";
        case TokenKind::KwDim:
            return "DIM";
        case TokenKind::KwDo:
            return "DO";
        case TokenKind::KwDouble:
            return "DOUBLE";
        case TokenKind::KwDraw:
            return "DRAW";
        case TokenKind::KwElse:
            return "ELSE";
        case TokenKind::KwElseIf:
            return "ELSEIF";
        case TokenKind::KwEnd:
            return "END";
        case TokenKind::KwEnviron:
            return "ENVIRON";
        case TokenKind::KwEqv:
            return "EQV";
        case TokenKind::KwErase:
            return "ERASE";
        case TokenKind::KwError:
            return "ERROR";
        case TokenKind::KwExit:
            return "EXIT";
        case TokenKind::KwExtAndAlso:
            return "_ANDALSO";
        case TokenKind::KwExtBit:
            return "_BIT";
        case TokenKind::KwExtByte:
            return "_BYTE";
        case TokenKind::KwExtDefine:
            return "_DEFINE";
        case TokenKind::KwExtDest:
            return "_DEST";
        case TokenKind::KwExtDirExists:
            return "_DIREXISTS";
        case TokenKind::KwExtEcho:
            return "_ECHO";
        case TokenKind::KwExtFileExists:
            return "_FILEEXISTS";
        case TokenKind::KwExtFloat:
            return "_FLOAT";
        case TokenKind::KwExtFreeImage:
            return "_FREEIMAGE";
        case TokenKind::KwExtInteger64:
            return "_INTEGER64";
        case TokenKind::KwExtKeyDown:
            return "_KEYDOWN";
        case TokenKind::KwExtKeyhit:
            return "_KEYHIT";
        case TokenKind::KwExtMem:
            return "_MEM";
        case TokenKind::KwExtNegate:
            return "_NEGATE";
        case TokenKind::KwExtNewImage:
            return "_NEWIMAGE";
        case TokenKind::KwExtOffset:
            return "_OFFSET";
        case TokenKind::KwExtOrElse:
            return "_ORELSE";
        case TokenKind::KwExtPreserve:
            return "_PRESERVE";
        case TokenKind::KwExtPutImage:
            return "_PUTIMAGE";
        case TokenKind::KwExtSource:
            return "_SOURCE";
        case TokenKind::KwExtTitle:
            return "_TITLE";
        case TokenKind::KwExtUnsigned:
            return "_UNSIGNED";
        case TokenKind::KwField:
            return "FIELD";
        case TokenKind::KwFor:
            return "FOR";
        case TokenKind::KwFunction:
            return "FUNCTION";
        case TokenKind::KwGet:
            return "GET";
        case TokenKind::KwGosub:
            return "GOSUB";
        case TokenKind::KwGoto:
            return "GOTO";
        case TokenKind::KwIf:
            return "IF";
        case TokenKind::KwImp:
            return "IMP";
        case TokenKind::KwInput:
            return "INPUT";
        case TokenKind::KwInteger:
            return "INTEGER";
        case TokenKind::KwIs:
            return "IS";
        case TokenKind::KwKill:
            return "KILL";
        case TokenKind::KwLet:
            return "LET";
        case TokenKind::KwLine:
            return "LINE";
        case TokenKind::KwLocate:
            return "LOCATE";
        case TokenKind::KwLock:
            return "LOCK";
        case TokenKind::KwLong:
            return "LONG";
        case TokenKind::KwLoop:
            return "LOOP";
        case TokenKind::KwLset:
            return "LSET";
        case TokenKind::KwMkdir:
            return "MKDIR";
        case TokenKind::KwMod:
            return "MOD";
        case TokenKind::KwNext:
            return "NEXT";
        case TokenKind::KwNot:
            return "NOT";
        case TokenKind::KwOn:
            return "ON";
        case TokenKind::KwOpen:
            return "OPEN";
        case TokenKind::KwOption:
            return "OPTION";
        case TokenKind::KwOr:
            return "OR";
        case TokenKind::KwOut:
            return "OUT";
        case TokenKind::KwPaint:
            return "PAINT";
        case TokenKind::KwPalette:
            return "PALETTE";
        case TokenKind::KwPcopy:
            return "PCOPY";
        case TokenKind::KwPen:
            return "PEN";
        case TokenKind::KwPlay:
            return "PLAY";
        case TokenKind::KwPoke:
            return "POKE";
        case TokenKind::KwPreset:
            return "PRESET";
        case TokenKind::KwPrint:
            return "PRINT";
        case TokenKind::KwPset:
            return "PSET";
        case TokenKind::KwPut:
            return "PUT";
        case TokenKind::KwRandomize:
            return "RANDOMIZE";
        case TokenKind::KwRead:
            return "READ";
        case TokenKind::KwRedim:
            return "REDIM";
        case TokenKind::KwRem:
            return "REM";
        case TokenKind::KwRestore:
            return "RESTORE";
        case TokenKind::KwResume:
            return "RESUME";
        case TokenKind::KwReturn:
            return "RETURN";
        case TokenKind::KwRmdir:
            return "RMDIR";
        case TokenKind::KwRset:
            return "RSET";
        case TokenKind::KwRun:
            return "RUN";
        case TokenKind::KwScreen:
            return "SCREEN";
        case TokenKind::KwSeek:
            return "SEEK";
        case TokenKind::KwSelect:
            return "SELECT";
        case TokenKind::KwShared:
            return "SHARED";
        case TokenKind::KwShell:
            return "SHELL";
        case TokenKind::KwSingle:
            return "SINGLE";
        case TokenKind::KwSleep:
            return "SLEEP";
        case TokenKind::KwSound:
            return "SOUND";
        case TokenKind::KwStatic:
            return "STATIC";
        case TokenKind::KwStep:
            return "STEP";
        case TokenKind::KwStop:
            return "STOP";
        case TokenKind::KwString:
            return "STRING";
        case TokenKind::KwSub:
            return "SUB";
        case TokenKind::KwSwap:
            return "SWAP";
        case TokenKind::KwSystem:
            return "SYSTEM";
        case TokenKind::KwThen:
            return "THEN";
        case TokenKind::KwTo:
            return "TO";
        case TokenKind::KwType:
            return "TYPE";
        case TokenKind::KwUnlock:
            return "UNLOCK";
        case TokenKind::KwUntil:
            return "UNTIL";
        case TokenKind::KwUsing:
            return "USING";
        case TokenKind::KwView:
            return "VIEW";
        case TokenKind::KwWend:
            return "WEND";
        case TokenKind::KwWhile:
            return "WHILE";
        case TokenKind::KwWidth:
            return "WIDTH";
        case TokenKind::KwWindow:
            return "WINDOW";
        case TokenKind::KwWrite:
            return "WRITE";
        case TokenKind::KwXor:
            return "XOR";
        case TokenKind::MetaAsserts:
            return "$ASSERTS";
        case TokenKind::MetaChecking:
            return "$CHECKING";
        case TokenKind::MetaColor:
            return "$COLOR";
        case TokenKind::MetaConsole:
            return "$CONSOLE";
        case TokenKind::MetaDebug:
            return "$DEBUG";
        case TokenKind::MetaDynamic:
            return "$DYNAMIC";
        case TokenKind::MetaElse:
            return "$ELSE";
        case TokenKind::MetaElseIf:
            return "$ELSEIF";
        case TokenKind::MetaEmbed:
            return "$EMBED";
        case TokenKind::MetaError:
            return "$ERROR";
        case TokenKind::MetaExeIcon:
            return "$EXEICON";
        case TokenKind::MetaFormat:
            return "$FORMAT";
        case TokenKind::MetaIf:
            return "$IF";
        case TokenKind::MetaInclude:
            return "$INCLUDE";
        case TokenKind::MetaIncludeOnce:
            return "$INCLUDEONCE";
        case TokenKind::MetaLet:
            return "$LET";
        case TokenKind::MetaMidiSoundfont:
            return "$MIDISOUNDFONT";
        case TokenKind::MetaNoPrefix:
            return "$NOPREFIX";
        case TokenKind::MetaResize:
            return "$RESIZE";
        case TokenKind::MetaScreenhide:
            return "$SCREENHIDE";
        case TokenKind::MetaScreenshow:
            return "$SCREENSHOW";
        case TokenKind::MetaStatic:
            return "$STATIC";
        case TokenKind::MetaUnstable:
            return "$UNSTABLE";
        case TokenKind::MetaUseLibrary:
            return "$USELIBRARY";
        case TokenKind::MetaVersionInfo:
            return "$VERSIONINFO";
        case TokenKind::MetaEndIf:
            return "$ENDIF";
        default:
            return nullptr;
        }
    }

    // Returns the canonical keyword text with a leading '$' stripped (used for
    // metacommands that are parsed after the '$' prefix is removed).
    [[nodiscard]] constexpr const char *KeywordNameNoDollar(TokenKind kind) {
        const char *name = KeywordName(kind);
        if (name && name[0] == '$') {
            return name + 1;
        }
        return name;
    }

    [[nodiscard]] inline TokenKind KeywordFromName(std::string_view upper) {
        static const std::unordered_map<std::string_view, TokenKind> table = [] {
            std::unordered_map<std::string_view, TokenKind> m;
            m.reserve(KeywordEntries.size());
            for (const auto &[text, kind] : KeywordEntries) {
                m.emplace(text, kind);
            }
            return m;
        }();

        auto it = table.find(upper);
        if (it == table.end()) {
            return TokenKind::Identifier;
        }
        return it->second;
    }

    inline TokenKind Lexer::LookupKeyword(std::string_view upper) {
        return KeywordFromName(upper);
    }

} // namespace QBC
