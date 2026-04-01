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

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "token.hpp"
#include "diagnostics.hpp"

namespace qbx64 {

class Lexer {
public:
    // Construct a lexer over an in-memory source buffer.
    // 'filename' is used only for SourceLocation in emitted tokens.
    Lexer(std::string_view source, std::string filename, DiagnosticSink& sink);

    // Advance and return the next token. Returns TokenKind::Eof repeatedly
    // once the source is exhausted.
    Token NextToken();

    // Peek at the next token without consuming it.
    const Token& Peek();

    // Produce all remaining tokens (including the final Eof) in one call.
    // Useful for testing and for IDEs that need a full token stream upfront.
    std::vector<Token> TokenizeAll();

    // Current source position (useful for parser error recovery).
    SourceLocation CurrentLocation() const;

private:
    std::string_view source_;
    std::string      filename_;
    DiagnosticSink&  sink_;

    std::size_t pos_  = 0;   // Current read position in source_
    int32_t     line_ = 1;
    int32_t     col_  = 1;

    Token       peeked_;
    bool        hasPeeked_ = false;

    // ── Internal helpers ──────────────────────────────────────────────────────

    char  Peek_() const;      // Peek without advancing
    char  Peek2_() const;     // Peek two characters ahead
    char  Advance_();         // Return current char and advance pos_
    bool  IsAtEnd_() const;

    void  SkipWhitespaceAndContinuation_();  // spaces, tabs, line-continuation '_'
    void  SkipLineComment_();                // ' ... or REM ...
    Token ReadStringLiteral_();
    Token ReadNumberLiteral_();
    Token ReadIdentifierOrKeyword_();
    Token ReadOperator_();

    SourceLocation MakeLoc_() const;

    // Attempts to map an identifier text (already upper-cased) to a keyword
    // TokenKind. Returns TokenKind::Identifier if not a keyword.
    static TokenKind LookupKeyword_(std::string_view upper);
};

} // namespace qbx64
