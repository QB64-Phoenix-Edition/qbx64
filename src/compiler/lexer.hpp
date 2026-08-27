// QBX64 Compiler
// Copyright (c) 2026 Samuel Gomes

#pragma once

// Lexer — hand-rolled, zero external dependencies (no re2c, no generated tables).
//
// Design notes:
//  - Operates on a std::string_view of the entire source in memory.
//  - Advances one character at a time; no regex or DFA tables.
//  - Keyword recognition is done via the table in keywords.hpp; adding new
//    keywords only requires inserting an entry there.
//  - Yields one Token per call to NextToken(). The caller drives the lexer
//    (pull model) rather than the lexer pushing into a callback.
//  - Line-continuation ("_" at end of line) is handled transparently.
//  - QB64-style comments (REM and ') are consumed entirely and returned as
//    Newline tokens so the parser never sees raw comment text.

#include "builtins.hpp"
#include "diagnostics.hpp"
#include "keywords.hpp"
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace QBC {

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

        // Returns a view into the original source buffer.
        [[nodiscard]] std::string_view SourceSlice(std::size_t offset, std::size_t length) const;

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
        return QBC::ClassifyWord(word);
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

        AdvanceChar(); // consume the initial '"'
        while (!IsAtEnd()) {
            char c = PeekChar();
            if (c == '"') {
                AdvanceChar();
                start.length = pos - start.offset;
                return Token(TokenKind::StringLiteral, text, start);
            }
            if (c == '\r' || c == '\n' || c == '\0') {
                // Implicitly closed at end of line or EOF (QBasic compatibility)
                start.length = pos - start.offset;
                return Token(TokenKind::StringLiteral, text, start);
            }
            text.push_back(AdvanceChar());
        }

        start.length = pos - start.offset;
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
                    t.intValue = std::stoull(normalized.substr(2), nullptr, base);
                    t.numericValue = static_cast<long double>(t.intValue);
                } else {
                    if (kind == TokenKind::IntegerLiteral) {
                        t.intValue = std::stoull(normalized);
                    }
                    t.numericValue = std::stold(normalized);
                }
            } else {
                if (kind == TokenKind::IntegerLiteral) {
                    t.intValue = std::stoull(normalized);
                }
                t.numericValue = std::stold(normalized);
            }
        } catch (...) {
            t.intValue = 0;
            t.numericValue = 0.0L;
        }

        t.location.length = pos - start.offset;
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
            start.length = pos - start.offset;
            return Token(TokenKind::Newline, "\n", start);
        }

        const auto classifyBuiltin = [&](const std::string &txt) { return Builtins::Get().Classify(QBX::String::ToUpper(txt)); };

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
                start.length = pos - start.offset;
                Token token(TokenKind::FunctionIdent, std::move(withSuffix), start);
                token.builtinId = classifyBuiltin(token.text);
                return token;
            }
        }

        start.length = pos - start.offset;
        Token token(kind == TokenKind::Identifier ? TokenKind::Identifier : kind, std::move(text), start);
        token.builtinId = classifyBuiltin(token.text);
        return token;
    }

    inline Token Lexer::ReadOperator() {
        SourceLocation start = MakeLoc();
        char c = AdvanceChar();

        auto makeToken = [&](TokenKind kind, std::string text) {
            start.length = pos - start.offset;
            return Token(kind, std::move(text), start);
        };

        switch (c) {
        case ':':
            return makeToken(TokenKind::Colon, ":");
        case '#':
            return makeToken(TokenKind::Hash, "#");
        case '(':
            return makeToken(TokenKind::LParen, "(");
        case ')':
            return makeToken(TokenKind::RParen, ")");
        case '{':
            return makeToken(TokenKind::LBrace, "{");
        case '}':
            return makeToken(TokenKind::RBrace, "}");
        case '*':
            return makeToken(TokenKind::Star, "*");
        case '+':
            return makeToken(TokenKind::Plus, "+");
        case ',':
            return makeToken(TokenKind::Comma, ",");
        case '-':
            return makeToken(TokenKind::Minus, "-");
        case '.':
            return makeToken(TokenKind::Dot, ".");
        case '/':
            return makeToken(TokenKind::Slash, "/");
        case '?':
            // GW-BASIC/QB shorthand: ? expr == PRINT expr
            return makeToken(TokenKind::KwPrint, "?");
        case ';':
            return makeToken(TokenKind::Semicolon, ";");
        case '=':
            if (!IsAtEnd() && PeekChar() == '<') {
                AdvanceChar();
                // Legacy '=<' (same as '<=')
                return makeToken(TokenKind::LtEq, "=<");
            }
            if (!IsAtEnd() && PeekChar() == '>') {
                AdvanceChar();
                // Legacy '=>' (same as '>=')
                return makeToken(TokenKind::GtEq, "=>");
            }
            return makeToken(TokenKind::Eq, "=");
        case '\\':
            return makeToken(TokenKind::Backslash, "\\");
        case '^':
            return makeToken(TokenKind::Caret, "^");
        case '~':
            return makeToken(TokenKind::Tilde, "~");
        case '@':
            return makeToken(TokenKind::At, "@");
        case '&':
            return makeToken(TokenKind::Ampersand, "&");
        case '!':
            return makeToken(TokenKind::Bang, "!");
        case '%':
            return makeToken(TokenKind::Percent, "%");
        case '<':
            if (!IsAtEnd() && PeekChar() == '=') {
                AdvanceChar();
                return makeToken(TokenKind::LtEq, "<=");
            }
            if (!IsAtEnd() && PeekChar() == '>') {
                AdvanceChar();
                return makeToken(TokenKind::NotEq, "<>");
            }
            if (!IsAtEnd() && PeekChar() == '<') {
                AdvanceChar();
                return makeToken(TokenKind::Shl, "<<");
            }
            return makeToken(TokenKind::Lt, "<");
        case '>':
            if (!IsAtEnd() && PeekChar() == '=') {
                AdvanceChar();
                return makeToken(TokenKind::GtEq, ">=");
            }
            if (!IsAtEnd() && PeekChar() == '<') {
                AdvanceChar();
                // Legacy '>< ' (same as '<>')
                return makeToken(TokenKind::NotEq, "><");
            }
            if (!IsAtEnd() && PeekChar() == '>') {
                AdvanceChar();
                return makeToken(TokenKind::Shr, ">>");
            }
            return makeToken(TokenKind::Gt, ">");
        default:
            sink.Error("unexpected character", start);
            return makeToken(TokenKind::Identifier, std::string(1, c));
        }
    }

    inline SourceLocation Lexer::MakeLoc() const {
        return SourceLocation(filename, line, col, pos);
    }

    inline std::string_view Lexer::SourceSlice(std::size_t offset, std::size_t length) const {
        if (offset >= source.size()) {
            return {};
        }
        return source.substr(offset, length);
    }

    // Keyword table and helpers moved to keywords.hpp.

} // namespace QBC
