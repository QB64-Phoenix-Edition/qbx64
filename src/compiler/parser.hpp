#pragma once

// Parser — recursive-descent, hand-written, zero external dependencies.
//
// Design notes:
//  - Driven by the Lexer pull interface; the parser owns one Lexer instance.
//  - No boost::spirit, no yacc/bison. All grammar rules are plain C++ methods.
//  - Precedence climbing is used for expression parsing, modelled on the QB64
//    operator table (same as BASIC: exponent > unary > mul > add > relational
//    > NOT > AND/OR/XOR/EQV/IMP).
//  - Error recovery: the parser skips to the next Newline on a syntax error
//    so that diagnostics are collected for the whole file in one pass.
//  - The parser produces a TranslationUnit (AST root) which is then handed to
//    the SemanticAnalyzer.

#include <memory>
#include <string>
#include <string_view>
#include <vector>
#include <optional>

#include "lexer.hpp"
#include "ast.hpp"
#include "diagnostics.hpp"

namespace qbx64 {

class Parser {
public:
    // Constructs a parser over an in-memory source buffer.
    // 'filename' is forwarded to the Lexer for SourceLocation.
    Parser(std::string_view source, std::string filename, DiagnosticSink& sink);

    // Parse the entire source and return the translation unit.
    // After this call, sink may contain errors/warnings.
    TranslationUnit Parse();

private:
    Lexer           lexer_;
    DiagnosticSink& sink_;

    Token current_;  // The current (most-recently-consumed) token
    Token peeked_;   // Look-ahead (filled on first Peek())
    bool  hasPeek_ = false;

    // ── Token management ──────────────────────────────────────────────────────
    Token  Peek_();
    Token  Advance_();
    bool   Check_(TokenKind kind) const;
    bool   Match_(TokenKind kind);
    Token  Expect_(TokenKind kind, std::string_view errorMsg);
    void   SkipNewlines_();
    void   SyncToNextStatement_();  // Error-recovery: skip to next Newline or Eof

    SourceLocation Loc_() const { return current_.location; }

    // ── Statement parsers ─────────────────────────────────────────────────────
    StmtPtr ParseStatement_();
    StmtPtr ParseBlock_(TokenKind terminator1,
                        TokenKind terminator2 = TokenKind::Eof);

    StmtPtr ParseDim_(bool isRedim);
    StmtPtr ParseConst_();
    StmtPtr ParseIf_();
    StmtPtr ParseSelect_();
    StmtPtr ParseFor_();
    StmtPtr ParseDo_();
    StmtPtr ParseWhile_();
    StmtPtr ParseSub_();
    StmtPtr ParseFunction_();
    StmtPtr ParseDeclare_();
    StmtPtr ParseTypeDef_();
    StmtPtr ParsePrint_();
    StmtPtr ParseInput_();
    StmtPtr ParseOpen_();
    StmtPtr ParseClose_();
    StmtPtr ParseLine_();       // LINE INPUT or LINE (graphics)
    StmtPtr ParseOn_();         // ON ERROR / ON event GOSUB
    StmtPtr ParseResume_();
    StmtPtr ParseCommon_();
    StmtPtr ParseData_();
    StmtPtr ParseRead_();
    StmtPtr ParseRestore_();
    StmtPtr ParseErase_();
    StmtPtr ParseSwap_();
    StmtPtr ParseExit_();
    StmtPtr ParseGetPut_(bool isGet);
    StmtPtr ParseCall_();
    StmtPtr ParseAssignOrCall_(); // Ambiguous: could be assignment or sub call

    // ── Expression parsers (precedence climbing) ──────────────────────────────
    ExprPtr ParseExpr_();
    ExprPtr ParseExprPrec_(int minPrec);
    ExprPtr ParseUnary_();
    ExprPtr ParsePostfix_(ExprPtr base);
    ExprPtr ParsePrimary_();
    ExprPtr ParseCallArgs_(std::string name, SourceLocation loc);

    // ── Type spec parsers ─────────────────────────────────────────────────────
    TypeRef ParseTypeRef_();
    std::optional<TypeRef> ParseOptionalAs_();

    // ── Helpers ───────────────────────────────────────────────────────────────
    DimDecl ParseOneDimDecl_(bool isRedim);
    ParamDecl ParseOneParam_();
    std::vector<ParamDecl> ParseParamList_();

    int OperatorPrecedence_(TokenKind op) const;
    bool IsBinaryOp_(TokenKind op) const;
};

} // namespace qbx64
