// QBX64 Compiler
// Copyright (c) 2026 Samuel Gomes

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

#include "ast.hpp"
#include "diagnostics.hpp"
#include "lexer.hpp"
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace QBC {

    class Parser {
      public:
        // Constructs a parser over an in-memory source buffer.
        // 'filename' is forwarded to the Lexer for SourceLocation.
        Parser(std::string_view source, std::string filename, DiagnosticSink &sink);

        // Parse the entire source and return the translation unit.
        // After this call, sink may contain errors/warnings.
        TranslationUnit Parse();

      private:
        Lexer lexer_;
        DiagnosticSink &sink_;

        Token current_; // The current (most-recently-consumed) token
        Token peeked_;  // Look-ahead (filled on first Peek())
        bool hasPeek_ = false;

        // ── Token management ──────────────────────────────────────────────────────
        Token Peek_();
        Token Advance_();
        bool Check_(TokenKind kind);
        bool Match_(TokenKind kind);
        Token Expect_(TokenKind kind, std::string_view errorMsg);
        void SkipNewlines_();
        void SyncToNextStatement_(); // Error-recovery: skip to next Newline or Eof

        SourceLocation Loc_() const {
            return current_.location;
        }

        // ── Statement parsers ─────────────────────────────────────────────────────
        StmtPtr ParseStatement_();
        StmtPtr ParseBlock_(TokenKind terminator1, TokenKind terminator2 = TokenKind::Eof);

        StmtPtr ParseDim_(bool isRedim);
        StmtPtr ParseOption_();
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
        StmtPtr ParseEcho_();
        StmtPtr ParseInput_();
        StmtPtr ParseOpen_();
        StmtPtr ParseClose_();
        StmtPtr ParseLine_(); // LINE INPUT or LINE (graphics)
        StmtPtr ParseOn_();   // ON ERROR / ON event GOSUB
        StmtPtr ParseResume_();
        StmtPtr ParseError_();
        StmtPtr ParseCommon_();
        StmtPtr ParseData_();
        StmtPtr ParseRead_();
        StmtPtr ParseRestore_();
        StmtPtr ParseErase_();
        StmtPtr ParseSwap_();
        StmtPtr ParseExit_();
        StmtPtr ParseGetPut_(bool isGet);
        StmtPtr ParseCall_();
        StmtPtr ParseGoto_();           // GOTO label|number
        StmtPtr ParseLabel_();          // label: statement
        StmtPtr ParseLineNumberStmt_(); // [lineNumber] [statement]
        StmtPtr ParseAssignOrCall_();   // Ambiguous: could be assignment or sub call
        StmtPtr ParseSystemLike_();
        StmtPtr ParseMetaDefine_();
        StmtPtr ParseKeywordCallStmt_(std::string name);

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

} // namespace QBC

namespace QBC {

    inline Parser::Parser(std::string_view source, std::string filename, DiagnosticSink &sink) : lexer_(source, std::move(filename), sink), sink_(sink) {}

    inline TranslationUnit Parser::Parse() {
        TranslationUnit tu;
        current_ = Token();
        hasPeek_ = false;

        SkipNewlines_();
        while (!Check_(TokenKind::Eof)) {
            if (Peek_().IsMeta()) {
                SyncToNextStatement_();
                SkipNewlines_();
                continue;
            }
            StmtPtr stmt = ParseStatement_();
            if (stmt) {
                tu.statements.push_back(std::move(stmt));
            } else {
                SyncToNextStatement_();
            }
            SkipNewlines_();
        }
        return tu;
    }

    inline Token Parser::Peek_() {
        if (!hasPeek_) {
            peeked_ = lexer_.NextToken();
            hasPeek_ = true;
        }
        return peeked_;
    }

    inline Token Parser::Advance_() {
        if (hasPeek_) {
            current_ = peeked_;
            hasPeek_ = false;
        } else {
            current_ = lexer_.NextToken();
        }
        return current_;
    }

    inline bool Parser::Check_(TokenKind kind) {
        return Peek_().kind == kind;
    }

    inline bool Parser::Match_(TokenKind kind) {
        if (Check_(kind)) {
            Advance_();
            return true;
        }
        return false;
    }

    inline Token Parser::Expect_(TokenKind kind, std::string_view errorMsg) {
        Token t = Peek_();
        if (t.kind != kind) {
            sink_.Error(std::string(errorMsg), t.location);
            return t;
        }
        return Advance_();
    }

    inline void Parser::SkipNewlines_() {
        while (Match_(TokenKind::Newline) || Match_(TokenKind::Colon)) {
        }
    }

    inline void Parser::SyncToNextStatement_() {
        while (!Check_(TokenKind::Eof) && !Check_(TokenKind::Newline)) {
            Advance_();
        }
        SkipNewlines_();
    }

    inline StmtPtr Parser::ParseStatement_() {
        Token t = Peek_();
        if (t.kind == TokenKind::IntegerLiteral) {
            return ParseLineNumberStmt_();
        }

        switch (t.kind) {
        case TokenKind::KwDim:
            return ParseDim_(false);
        case TokenKind::KwStatic:
            return ParseDim_(false);
        case TokenKind::KwRedim:
            return ParseDim_(true);
        case TokenKind::KwConst:
            return ParseConst_();
        case TokenKind::KwOption:
            return ParseOption_();
        case TokenKind::KwPrint:
            return ParsePrint_();
        case TokenKind::KwExtEcho:
            return ParseEcho_();
        case TokenKind::KwInput:
            return ParseInput_();
        case TokenKind::KwIf:
            return ParseIf_();
        case TokenKind::KwSelect:
            return ParseSelect_();
        case TokenKind::KwFor:
            return ParseFor_();
        case TokenKind::KwDo:
            return ParseDo_();
        case TokenKind::KwWhile:
            return ParseWhile_();
        case TokenKind::KwSub:
            return ParseSub_();
        case TokenKind::KwFunction:
            return ParseFunction_();
        case TokenKind::KwDeclare:
            return ParseDeclare_();
        case TokenKind::KwType:
            return ParseTypeDef_();
        case TokenKind::KwOpen:
            return ParseOpen_();
        case TokenKind::KwClose:
            return ParseClose_();
        case TokenKind::KwGoto:
            return ParseGoto_();
        case TokenKind::KwOn:
            return ParseOn_();
        case TokenKind::KwResume:
            return ParseResume_();
        case TokenKind::KwError:
            return ParseError_();
        case TokenKind::KwRead:
            return ParseRead_();
        case TokenKind::KwRestore:
            return ParseRestore_();
        case TokenKind::KwData:
            return ParseData_();
        case TokenKind::KwErase:
            return ParseErase_();
        case TokenKind::KwSwap:
            return ParseSwap_();
        case TokenKind::KwExit:
            return ParseExit_();
        case TokenKind::KwGet:
            return ParseGetPut_(true);
        case TokenKind::KwPut:
            return ParseGetPut_(false);
        case TokenKind::KwCall:
            return ParseCall_();
        case TokenKind::KwScreen:
            return ParseKeywordCallStmt_("SCREEN");
        case TokenKind::KwColor:
            return ParseKeywordCallStmt_("COLOR");
        case TokenKind::KwExtDest:
            return ParseKeywordCallStmt_("_DEST");
        case TokenKind::KwExtSource:
            return ParseKeywordCallStmt_("_SOURCE");
        case TokenKind::KwExtFreeImage:
            return ParseKeywordCallStmt_("_FREEIMAGE");
        case TokenKind::KwExtDefine:
            return ParseMetaDefine_();
        case TokenKind::KwSystem:
        case TokenKind::KwEnd:
            return ParseSystemLike_();
        default:
            return ParseAssignOrCall_();
        }
    }

    inline StmtPtr Parser::ParseBlock_(TokenKind terminator1, TokenKind terminator2) {
        auto block = std::make_unique<BlockStmt>();
        block->location = Peek_().location;

        SkipNewlines_();
        while (!Check_(TokenKind::Eof) && !Check_(terminator1) && !Check_(terminator2)) {
            StmtPtr stmt = ParseStatement_();
            if (stmt)
                block->body.push_back(std::move(stmt));
            else
                SyncToNextStatement_();
            SkipNewlines_();
        }
        return block;
    }

    inline DimDecl Parser::ParseOneDimDecl_(bool isRedim) {
        (void)isRedim;
        DimDecl decl;
        Token nameTok = Peek_();
        if (nameTok.kind == TokenKind::Identifier || nameTok.kind == TokenKind::FunctionIdent) {
            decl.name = Advance_().text;
        } else {
            sink_.Error("expected variable name in DIM/REDIM", nameTok.location);
            return decl;
        }

        // Helper: parse a comma-separated list of (optional lower TO) upper expressions.
        auto parseDimSpecs = [&](std::vector<DimDecl::DimSpec> &specs) {
            do {
                DimDecl::DimSpec spec;
                ExprPtr first = ParseExpr_();
                if (Match_(TokenKind::KwTo)) {
                    spec.lower = std::move(first);
                    spec.upper = ParseExpr_();
                } else {
                    spec.upper = std::move(first);
                }
                specs.push_back(std::move(spec));
            } while (Match_(TokenKind::Comma));
        };

        // For REDIM, handle multi-level member chain: name(idx1).m1(idx2).m2(newdims)
        // Strategy: build an ExprPtr chain incrementally.  After each (args) block, if the
        // next token is '.', the args were subscripts (chain continues); otherwise they are
        // the new dimension specs (end of chain).
        if (isRedim) {
            ExprPtr chain;

            if (Check_(TokenKind::Dot)) {
                // Scalar.member case: no subscript for the base.
                auto v = std::make_unique<VariableExpr>();
                v->location = nameTok.location;
                v->name = decl.name;
                chain = std::move(v);
            } else if (Match_(TokenKind::LParen)) {
                // Parse (args) for the base.
                std::vector<DimDecl::DimSpec> parsedArgs;
                if (!Check_(TokenKind::RParen)) {
                    parseDimSpecs(parsedArgs);
                }
                Expect_(TokenKind::RParen, "expected ')' after DIM/REDIM bounds");

                if (Check_(TokenKind::Dot)) {
                    // args were subscripts; start chain as IndexExpr(name, args)
                    auto idxExpr = std::make_unique<IndexExpr>();
                    idxExpr->location = nameTok.location;
                    idxExpr->name = decl.name;
                    for (DimDecl::DimSpec &spec : parsedArgs) {
                        idxExpr->indices.push_back(std::move(spec.upper));
                    }
                    chain = std::move(idxExpr);
                } else {
                    // No '.' follows: parsedArgs are the new dimension specs (plain REDIM).
                    decl.dimensions = std::move(parsedArgs);
                    // Fall through to type parsing (no member chain).
                    chain = nullptr; // signal: not a chain
                }
            }

            // If chain is non-null, we're in member chain mode.
            if (chain) {
                // Loop: consume .memberName(args) until args are final bounds (no '.' after).
                while (Check_(TokenKind::Dot)) {
                    Advance_(); // consume '.'
                    Token memberTok = Peek_();
                    if (memberTok.kind != TokenKind::Identifier && memberTok.kind != TokenKind::FunctionIdent) {
                        sink_.Error("expected member name after '.' in REDIM", memberTok.location);
                        return decl;
                    }
                    std::string memberName = Advance_().text;

                    Expect_(TokenKind::LParen, "expected '(' after member name in REDIM");
                    std::vector<DimDecl::DimSpec> parsedArgs;
                    if (!Check_(TokenKind::RParen)) {
                        parseDimSpecs(parsedArgs);
                    }
                    Expect_(TokenKind::RParen, "expected ')' after REDIM member bounds/subscript");

                    if (Check_(TokenKind::Dot)) {
                        // Chain continues: these were subscripts for memberName.
                        auto memExpr = std::make_unique<MemberExpr>();
                        memExpr->object = std::move(chain);
                        memExpr->member = memberName;
                        auto idxExpr = std::make_unique<IndexExpr>();
                        idxExpr->object = std::move(memExpr);
                        for (DimDecl::DimSpec &spec : parsedArgs) {
                            idxExpr->indices.push_back(std::move(spec.upper));
                        }
                        chain = std::move(idxExpr);
                    } else {
                        // End of chain: parsedArgs are the new dimension specs.
                        decl.memberObject = std::move(chain);
                        decl.name = memberName;
                        decl.dimensions = std::move(parsedArgs);
                        // Type is inferred from the member — leave as Unknown; semantic pass fills in.
                        return decl;
                    }
                }
                // Loop exited without finding final bounds — error.
                sink_.Error("expected member access in REDIM chain", Peek_().location);
                return decl;
            }
            // chain == null: plain REDIM (dimensions already set), fall through to type parsing.
        } else {
            // DIM (not REDIM): parse standard array bounds.
            if (Match_(TokenKind::LParen)) {
                if (Check_(TokenKind::RParen)) {
                    DimDecl::DimSpec spec;
                    auto zero = std::make_unique<IntLiteralExpr>();
                    zero->location = Peek_().location;
                    zero->value = 0;
                    spec.upper = std::move(zero);
                    decl.dimensions.push_back(std::move(spec));
                } else {
                    do {
                        DimDecl::DimSpec spec;
                        ExprPtr first = ParseExpr_();
                        if (Match_(TokenKind::KwTo)) {
                            spec.lower = std::move(first);
                            spec.upper = ParseExpr_();
                        } else {
                            spec.upper = std::move(first);
                        }
                        decl.dimensions.push_back(std::move(spec));
                    } while (Match_(TokenKind::Comma));
                }
                Expect_(TokenKind::RParen, "expected ')' after DIM bounds");
            }
        }

        auto inferTypeFromName = [](std::string_view name) -> TypeRef {
            TypeRef t;
            auto endsWith = [&](std::string_view suffix) { return name.size() >= suffix.size() && name.substr(name.size() - suffix.size()) == suffix; };

            if (endsWith("~&&")) {
                t.kind = TypeRef::Kind::UnsignedInteger64;
            } else if (endsWith("&&")) {
                t.kind = TypeRef::Kind::Integer64;
            } else if (endsWith("~%%")) {
                t.kind = TypeRef::Kind::UnsignedByte;
            } else if (endsWith("%%")) {
                t.kind = TypeRef::Kind::Byte;
            } else if (endsWith("~%")) {
                t.kind = TypeRef::Kind::UnsignedInteger;
            } else if (endsWith("%")) {
                t.kind = TypeRef::Kind::Integer;
            } else if (endsWith("~&")) {
                t.kind = TypeRef::Kind::UnsignedLong;
            } else if (endsWith("&")) {
                t.kind = TypeRef::Kind::Long;
            } else if (endsWith("##")) {
                t.kind = TypeRef::Kind::Float;
            } else if (endsWith("#")) {
                t.kind = TypeRef::Kind::Double;
            } else if (endsWith("!")) {
                t.kind = TypeRef::Kind::Single;
            } else if (endsWith("$")) {
                t.kind = TypeRef::Kind::String;
            } else if (endsWith("~`")) {
                t.kind = TypeRef::Kind::UnsignedBit;
            } else if (endsWith("`")) {
                t.kind = TypeRef::Kind::Bit;
            } else {
                t.kind = TypeRef::Kind::Unknown;
            }

            return t;
        };

        std::optional<TypeRef> asType = ParseOptionalAs_();
        if (asType.has_value()) {
            decl.type = asType.value();
        } else {
            decl.type = inferTypeFromName(decl.name);
        }

        if (!decl.dimensions.empty() && Match_(TokenKind::Eq)) {
            sink_.Error("REDIM/DIM array initializer is not supported in parser yet", Loc_());
            (void)ParseExpr_();
        } else if (Match_(TokenKind::Eq)) {
            decl.initializer = ParseExpr_();
        }

        return decl;
    }

    inline StmtPtr Parser::ParseDim_(bool isRedim) {
        Token start = Advance_();
        auto stmt = std::make_unique<DimStmt>();
        stmt->location = start.location;
        stmt->isRedim = isRedim;

        bool stmtShared = false;
        bool stmtStatic = (start.kind == TokenKind::KwStatic);
        bool parsingModifiers = true;
        auto matchDimModifier = [this](std::string_view expectedUpper) {
            if (!Check_(TokenKind::Identifier) && !Check_(TokenKind::FunctionIdent)) {
                return false;
            }
            std::string upper = Peek_().text;
            for (char &ch : upper) {
                ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            }
            if (upper == expectedUpper) {
                Advance_();
                return true;
            }
            return false;
        };
        while (parsingModifiers) {
            if (Match_(TokenKind::KwShared) || matchDimModifier("SHARED")) {
                stmtShared = true;
                continue;
            }
            if (Match_(TokenKind::KwStatic) || matchDimModifier("STATIC")) {
                stmtStatic = true;
                continue;
            }
            parsingModifiers = false;
        }

        if (isRedim) {
            if (Match_(TokenKind::KwExtPreserve)) {
                stmt->isPreserve = true;
            } else if (Check_(TokenKind::Identifier) || Check_(TokenKind::FunctionIdent)) {
                std::string upper = Peek_().text;
                for (char &ch : upper) {
                    ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
                }
                if (upper == "_PRESERVE") {
                    Advance_();
                    stmt->isPreserve = true;
                } else if (upper == "_RETAIN") {
                    Advance_();
                    stmt->isPreserve = true;
                    stmt->isRetain = true;
                }
            }
        }

        std::optional<TypeRef> sharedType;
        if (Match_(TokenKind::KwAs)) {
            sharedType = ParseTypeRef_();
        }

        do {
            DimDecl decl = ParseOneDimDecl_(isRedim);
            if (decl.type.kind == TypeRef::Kind::Unknown && sharedType.has_value()) {
                decl.type = sharedType.value();
            }
            decl.isShared = stmtShared;
            decl.isStatic = stmtStatic;
            stmt->decls.push_back(std::move(decl));
        } while (Match_(TokenKind::Comma));

        return stmt;
    }

    inline StmtPtr Parser::ParseMetaDefine_() {
        Token start = Advance_();
        auto stmt = std::make_unique<MetaStmt>();
        stmt->location = start.location;

        // _DEFINE is compile-time metadata; parse acceptance only for now.
        while (!Check_(TokenKind::Eof) && !Check_(TokenKind::Newline) && !Check_(TokenKind::Colon)) {
            Advance_();
        }

        return stmt;
    }

    inline StmtPtr Parser::ParseOption_() {
        Token start = Advance_();

        if (!Check_(TokenKind::Identifier) && !Check_(TokenKind::FunctionIdent)) {
            sink_.Error("expected OPTION setting", Peek_().location);
            return nullptr;
        }

        std::string setting = Advance_().text;
        for (char &ch : setting) {
            ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        }

        if (setting != "BASE") {
            sink_.Error("only OPTION BASE is currently supported", start.location);
            return nullptr;
        }

        auto stmt = std::make_unique<OptionBaseStmt>();
        stmt->location = start.location;

        Token valueTok = Peek_();
        if (!Match_(TokenKind::IntegerLiteral)) {
            sink_.Error("expected 0 or 1 after OPTION BASE", valueTok.location);
            return stmt;
        }

        int64_t baseValue = static_cast<int64_t>(current_.numericValue);
        if (baseValue != 0 && baseValue != 1) {
            sink_.Error("OPTION BASE value must be 0 or 1", current_.location);
            baseValue = 0;
        }
        stmt->base = static_cast<int32_t>(baseValue);
        return stmt;
    }

    inline StmtPtr Parser::ParseConst_() {
        Token start = Advance_();
        std::optional<TypeRef> sharedConstType;
        if (Match_(TokenKind::KwAs)) {
            sharedConstType = ParseTypeRef_();
        }

        auto parseOneConst = [this, &start, &sharedConstType]() -> std::unique_ptr<ConstStmt> {
            auto stmt = std::make_unique<ConstStmt>();
            stmt->location = start.location;
            Token nameTok = Peek_();
            if (nameTok.kind != TokenKind::Identifier && nameTok.kind != TokenKind::FunctionIdent) {
                sink_.Error("expected constant name", nameTok.location);
                nameTok = Token{TokenKind::Identifier, "", nameTok.location};
            } else {
                Advance_();
            }
            stmt->name = nameTok.text;

            if (Match_(TokenKind::Percent)) {
                stmt->name += "%";
            } else if (Match_(TokenKind::Bang)) {
                stmt->name += "!";
            } else if (Match_(TokenKind::Ampersand)) {
                stmt->name += "&";
            } else if (Match_(TokenKind::At)) {
                stmt->name += "@";
            }

            if (Match_(TokenKind::KwAs)) {
                stmt->declaredType = ParseTypeRef_();
            } else if (sharedConstType.has_value()) {
                stmt->declaredType = sharedConstType.value();
            }

            Expect_(TokenKind::Eq, "expected '=' in CONST");
            stmt->value = ParseExpr_();

            // CONST initializers must end at statement boundary or comma-separated CONST list.
            if (!Check_(TokenKind::Comma) && !Check_(TokenKind::Colon) && !Check_(TokenKind::Newline) && !Check_(TokenKind::Eof)) {
                sink_.Error("unexpected token after CONST expression", Peek_().location);
                while (!Check_(TokenKind::Comma) && !Check_(TokenKind::Colon) && !Check_(TokenKind::Newline) && !Check_(TokenKind::Eof)) {
                    Advance_();
                }
            }
            return stmt;
        };

        std::unique_ptr<ConstStmt> first = parseOneConst();
        if (!Match_(TokenKind::Comma)) {
            return first;
        }

        auto block = std::make_unique<BlockStmt>();
        block->location = start.location;
        block->body.push_back(std::move(first));

        do {
            block->body.push_back(parseOneConst());
        } while (Match_(TokenKind::Comma));

        return block;
    }

    inline StmtPtr Parser::ParseIf_() {
        Token start = Advance_();
        auto stmt = std::make_unique<IfStmt>();
        stmt->location = start.location;

        auto parseIfBlockUntilBoundary = [this]() -> StmtPtr {
            auto block = std::make_unique<BlockStmt>();
            block->location = Peek_().location;
            SkipNewlines_();
            while (!Check_(TokenKind::Eof) && !Check_(TokenKind::KwElseIf) && !Check_(TokenKind::KwElse) && !Check_(TokenKind::KwEnd)) {
                StmtPtr s = ParseStatement_();
                if (s) {
                    block->body.push_back(std::move(s));
                } else {
                    SyncToNextStatement_();
                }
                SkipNewlines_();
            }
            return block;
        };

        IfBranch branch;
        branch.condition = ParseExpr_();
        if (Check_(TokenKind::KwThen))
            Advance_();

        if (Check_(TokenKind::Newline) || Check_(TokenKind::Colon)) {
            SkipNewlines_();
            branch.body = parseIfBlockUntilBoundary();
            stmt->branches.push_back(std::move(branch));

            while (Match_(TokenKind::KwElseIf)) {
                IfBranch elseifBranch;
                elseifBranch.condition = ParseExpr_();
                if (Match_(TokenKind::KwThen)) {
                    // Accept optional THEN for multiline ELSEIF, matching IF parser behavior.
                }
                SkipNewlines_();
                elseifBranch.body = parseIfBlockUntilBoundary();
                stmt->branches.push_back(std::move(elseifBranch));
            }

            if (Match_(TokenKind::KwElse)) {
                IfBranch elseBranch;
                SkipNewlines_();
                elseBranch.body = ParseBlock_(TokenKind::KwEnd, TokenKind::Eof);
                stmt->branches.push_back(std::move(elseBranch));
            }

            if (Match_(TokenKind::KwEnd)) {
                Expect_(TokenKind::KwIf, "expected IF after END");
            }
        } else {
            auto oneLine = std::make_unique<BlockStmt>();
            oneLine->location = start.location;
            StmtPtr s = ParseStatement_();
            if (s)
                oneLine->body.push_back(std::move(s));
            branch.body = std::move(oneLine);
            stmt->branches.push_back(std::move(branch));
            stmt->hasSingleLineForm = true;
            // Single-line ELSE clause: IF cond THEN stmt1 ELSE stmt2
            if (Match_(TokenKind::KwElse)) {
                IfBranch elseBranch;
                auto elseBody = std::make_unique<BlockStmt>();
                elseBody->location = Peek_().location;
                StmtPtr es = ParseStatement_();
                if (es) {
                    elseBody->body.push_back(std::move(es));
                }
                elseBranch.body = std::move(elseBody);
                stmt->branches.push_back(std::move(elseBranch));
            }
        }

        return stmt;
    }

    inline StmtPtr Parser::ParseSelect_() {
        Token start = Advance_();
        auto stmt = std::make_unique<SelectStmt>();
        stmt->location = start.location;

        Expect_(TokenKind::KwCase, "expected CASE after SELECT");
        stmt->testExpr = ParseExpr_();
        SkipNewlines_();

        while (!Check_(TokenKind::Eof) && !Check_(TokenKind::KwEnd)) {
            if (!Match_(TokenKind::KwCase)) {
                sink_.Error("expected CASE or END SELECT in SELECT block", Peek_().location);
                SyncToNextStatement_();
                continue;
            }

            CaseClause clause;
            if (!Match_(TokenKind::KwElse)) {
                do {
                    CaseClause::Range range;

                    if (Match_(TokenKind::KwIs)) {
                        range.isIs = true;
                        Token op = Peek_();
                        if (Check_(TokenKind::Eq) || Check_(TokenKind::NotEq) || Check_(TokenKind::Lt) || Check_(TokenKind::LtEq) || Check_(TokenKind::Gt) ||
                            Check_(TokenKind::GtEq)) {
                            range.isOp = Advance_().kind;
                        } else {
                            sink_.Error("expected relational operator after CASE IS", op.location);
                        }
                        range.low = ParseExpr_();
                    } else {
                        range.low = ParseExpr_();
                        if (Match_(TokenKind::KwTo)) {
                            range.high = ParseExpr_();
                        }
                    }

                    clause.ranges.push_back(std::move(range));
                } while (Match_(TokenKind::Comma));
            }

            SkipNewlines_();
            auto body = std::make_unique<BlockStmt>();
            body->location = Peek_().location;

            while (!Check_(TokenKind::Eof) && !Check_(TokenKind::KwCase) && !Check_(TokenKind::KwEnd)) {
                StmtPtr s = ParseStatement_();
                if (s) {
                    body->body.push_back(std::move(s));
                } else {
                    SyncToNextStatement_();
                }
                SkipNewlines_();
            }

            clause.body = std::move(body);
            stmt->cases.push_back(std::move(clause));
        }

        if (!Match_(TokenKind::KwEnd)) {
            sink_.Error("expected END SELECT", Peek_().location);
            return stmt;
        }
        Expect_(TokenKind::KwSelect, "expected SELECT after END");
        return stmt;
    }

    inline StmtPtr Parser::ParseFor_() {
        Token start = Advance_();
        auto stmt = std::make_unique<ForStmt>();
        stmt->location = start.location;
        if (Check_(TokenKind::Identifier) || Check_(TokenKind::FunctionIdent)) {
            stmt->var = Advance_().text;
        } else {
            sink_.Error("expected loop variable", Peek_().location);
        }
        Expect_(TokenKind::Eq, "expected '=' in FOR");
        stmt->start = ParseExpr_();
        Expect_(TokenKind::KwTo, "expected TO in FOR");
        stmt->limit = ParseExpr_();
        if (Match_(TokenKind::KwStep))
            stmt->step = ParseExpr_();
        SkipNewlines_();
        stmt->body = ParseBlock_(TokenKind::KwNext, TokenKind::Eof);
        if (Match_(TokenKind::KwNext) && (Check_(TokenKind::Identifier) || Check_(TokenKind::FunctionIdent))) {
            stmt->nextVar = Advance_().text;
        }
        return stmt;
    }

    inline StmtPtr Parser::ParseDo_() {
        Token start = Advance_();
        auto stmt = std::make_unique<DoLoopStmt>();
        stmt->location = start.location;
        if (Match_(TokenKind::KwWhile)) {
            stmt->preCondition = ParseExpr_();
            stmt->preIsWhile = true;
        } else if (Match_(TokenKind::KwUntil)) {
            stmt->preCondition = ParseExpr_();
            stmt->preIsWhile = false;
        }
        SkipNewlines_();
        stmt->body = ParseBlock_(TokenKind::KwLoop, TokenKind::Eof);
        Match_(TokenKind::KwLoop);
        if (Match_(TokenKind::KwWhile)) {
            stmt->postCondition = ParseExpr_();
            stmt->postIsWhile = true;
        } else if (Match_(TokenKind::KwUntil)) {
            stmt->postCondition = ParseExpr_();
            stmt->postIsWhile = false;
        }
        return stmt;
    }

    inline StmtPtr Parser::ParseWhile_() {
        Token start = Advance_();
        auto stmt = std::make_unique<WhileStmt>();
        stmt->location = start.location;
        stmt->condition = ParseExpr_();
        SkipNewlines_();
        stmt->body = ParseBlock_(TokenKind::KwWend, TokenKind::Eof);
        Match_(TokenKind::KwWend);
        return stmt;
    }

    inline StmtPtr Parser::ParseSub_() {
        Token start = Advance_();
        auto stmt = std::make_unique<SubDefStmt>();
        stmt->location = start.location;

        Token nameTok = Peek_();
        if (nameTok.kind == TokenKind::Identifier || nameTok.kind == TokenKind::FunctionIdent) {
            stmt->name = Advance_().text;
        } else {
            sink_.Error("expected SUB name", nameTok.location);
        }

        if (Match_(TokenKind::LParen)) {
            stmt->params = ParseParamList_();
            Expect_(TokenKind::RParen, "expected ')' after SUB params");
        }

        auto matchStaticKeyword = [this]() -> bool {
            if (Match_(TokenKind::KwStatic)) {
                return true;
            }
            if (Check_(TokenKind::Identifier) || Check_(TokenKind::FunctionIdent)) {
                std::string upper = Peek_().text;
                for (char &ch : upper) {
                    ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
                }
                if (upper == "STATIC") {
                    Advance_();
                    return true;
                }
            }
            return false;
        };

        if (matchStaticKeyword()) {
            stmt->isStatic = true;
        }

        SkipNewlines_();
        stmt->body = ParseBlock_(TokenKind::KwEnd, TokenKind::Eof);
        if (Match_(TokenKind::KwEnd))
            Expect_(TokenKind::KwSub, "expected SUB after END");
        return stmt;
    }

    inline StmtPtr Parser::ParseFunction_() {
        Token start = Advance_();
        auto stmt = std::make_unique<FunctionDefStmt>();
        stmt->location = start.location;

        Token nameTok = Peek_();
        if (nameTok.kind == TokenKind::Identifier || nameTok.kind == TokenKind::FunctionIdent) {
            stmt->name = Advance_().text;
        } else {
            sink_.Error("expected FUNCTION name", nameTok.location);
        }

        if (Match_(TokenKind::LParen)) {
            stmt->params = ParseParamList_();
            Expect_(TokenKind::RParen, "expected ')' after FUNCTION params");
        }

        auto maybeConsumeByRefByVal = [this](bool &byRefOut, bool &byValOut) {
            if (!Check_(TokenKind::Identifier) && !Check_(TokenKind::FunctionIdent)) {
                return;
            }
            std::string upper = Peek_().text;
            for (char &ch : upper) {
                ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            }
            if (upper == "BYREF") {
                Advance_();
                byRefOut = true;
            } else if (upper == "BYVAL") {
                Advance_();
                byValOut = true;
            }
        };

        bool ignoredByValReturn = false;
        maybeConsumeByRefByVal(stmt->returnByRef, ignoredByValReturn);
        (void)ignoredByValReturn;

        auto inferTypeFromName = [](std::string_view name) -> TypeRef {
            TypeRef t;
            auto endsWith = [&](std::string_view suffix) { return name.size() >= suffix.size() && name.substr(name.size() - suffix.size()) == suffix; };

            if (endsWith("~&&")) {
                t.kind = TypeRef::Kind::UnsignedInteger64;
            } else if (endsWith("&&")) {
                t.kind = TypeRef::Kind::Integer64;
            } else if (endsWith("~%%") || endsWith("~%")) {
                t.kind = TypeRef::Kind::UnsignedInteger;
            } else if (endsWith("%%") || endsWith("%")) {
                t.kind = TypeRef::Kind::Integer;
            } else if (endsWith("~&")) {
                t.kind = TypeRef::Kind::UnsignedLong;
            } else if (endsWith("&")) {
                t.kind = TypeRef::Kind::Long;
            } else if (endsWith("##")) {
                t.kind = TypeRef::Kind::Float;
            } else if (endsWith("#")) {
                t.kind = TypeRef::Kind::Double;
            } else if (endsWith("!")) {
                t.kind = TypeRef::Kind::Single;
            } else if (endsWith("$")) {
                t.kind = TypeRef::Kind::String;
            } else {
                t.kind = TypeRef::Kind::Single;
            }
            return t;
        };

        std::optional<TypeRef> rt = ParseOptionalAs_();
        if (rt.has_value()) {
            stmt->returnType = rt.value();
        } else {
            stmt->returnType = inferTypeFromName(stmt->name);
        }

        auto matchStaticKeyword = [this]() -> bool {
            if (Match_(TokenKind::KwStatic)) {
                return true;
            }
            if (Check_(TokenKind::Identifier) || Check_(TokenKind::FunctionIdent)) {
                std::string upper = Peek_().text;
                for (char &ch : upper) {
                    ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
                }
                if (upper == "STATIC") {
                    Advance_();
                    return true;
                }
            }
            return false;
        };

        if (matchStaticKeyword()) {
            stmt->isStatic = true;
        }

        SkipNewlines_();
        stmt->body = ParseBlock_(TokenKind::KwEnd, TokenKind::Eof);
        if (Match_(TokenKind::KwEnd))
            Expect_(TokenKind::KwFunction, "expected FUNCTION after END");
        return stmt;
    }

    inline StmtPtr Parser::ParseDeclare_() {
        Token start = Advance_();
        auto isIdentText = [&](std::string_view expectedUpper) -> bool {
            if (!Check_(TokenKind::Identifier) && !Check_(TokenKind::FunctionIdent))
                return false;
            std::string upper = Peek_().text;
            for (char &ch : upper)
                ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            return upper == expectedUpper;
        };

        auto parseOneDeclareProc = [&](bool isSub, const std::string &libraryName) -> StmtPtr {
            auto proc = std::make_unique<DeclareStmt>();
            proc->location = Peek_().location;
            proc->isSub = isSub;
            proc->lib = libraryName;

            if (Check_(TokenKind::Identifier) || Check_(TokenKind::FunctionIdent)) {
                proc->name = Advance_().text;
            } else {
                sink_.Error("expected declared procedure name", Peek_().location);
                return nullptr;
            }

            if (Match_(TokenKind::KwCdecl)) {
                proc->isCdecl = true;
            }

            bool parsingAttrs = true;
            while (parsingAttrs) {
                if (Match_(TokenKind::KwAlias) || isIdentText("ALIAS")) {
                    if (Check_(TokenKind::Identifier) || Check_(TokenKind::FunctionIdent))
                        Advance_();
                    Token aliasTok = Expect_(TokenKind::StringLiteral, "expected string literal after ALIAS");
                    proc->alias = aliasTok.text;
                    continue;
                }

                if (isIdentText("LIBRARY")) {
                    Advance_();
                    Token libTok = Expect_(TokenKind::StringLiteral, "expected string literal after LIBRARY");
                    proc->lib = libTok.text;
                    continue;
                }

                parsingAttrs = false;
            }

            if (Match_(TokenKind::LParen)) {
                proc->params = ParseParamList_();
                Expect_(TokenKind::RParen, "expected ')' after DECLARE params");
            }

            if (!proc->isSub) {
                std::optional<TypeRef> rt = ParseOptionalAs_();
                if (rt.has_value()) {
                    proc->returnType = rt.value();
                }
            }

            return proc;
        };

        // DECLARE LIBRARY ["name"] ... END DECLARE block
        if (Match_(TokenKind::KwStatic) || isIdentText("DYNAMIC") || isIdentText("CUSTOMTYPE") || isIdentText("LIBRARY")) {
            if (!Check_(TokenKind::KwStatic) && (isIdentText("DYNAMIC") || isIdentText("CUSTOMTYPE"))) {
                Advance_();
            }

            if (!isIdentText("LIBRARY")) {
                sink_.Error("expected LIBRARY after DECLARE", Peek_().location);
                return nullptr;
            }
            Advance_();

            std::string libraryName;
            if (Check_(TokenKind::StringLiteral)) {
                libraryName = Advance_().text;
                while (Match_(TokenKind::Comma)) {
                    // Multi-library headers are allowed; we keep the first for now.
                    (void)Expect_(TokenKind::StringLiteral, "expected string literal in library list");
                }
            }

            auto block = std::make_unique<BlockStmt>();
            block->location = start.location;
            SkipNewlines_();

            while (!Check_(TokenKind::Eof)) {
                if (Match_(TokenKind::KwEnd)) {
                    Expect_(TokenKind::KwDeclare, "expected DECLARE after END");
                    return block;
                }

                bool isSub = false;
                if (Match_(TokenKind::KwSub)) {
                    isSub = true;
                } else if (Match_(TokenKind::KwFunction)) {
                    isSub = false;
                } else {
                    sink_.Error("expected SUB or FUNCTION inside DECLARE LIBRARY", Peek_().location);
                    SyncToNextStatement_();
                    SkipNewlines_();
                    continue;
                }

                StmtPtr procStmt = parseOneDeclareProc(isSub, libraryName);
                if (procStmt) {
                    block->body.push_back(std::move(procStmt));
                }

                while (!Check_(TokenKind::Eof) && !Check_(TokenKind::Newline) && !Check_(TokenKind::Colon)) {
                    Advance_();
                }
                SkipNewlines_();
            }

            sink_.Error("expected END DECLARE", Peek_().location);
            return block;
        }

        // Single-line DECLARE SUB/FUNCTION ...
        bool isSub = false;
        if (Match_(TokenKind::KwSub)) {
            isSub = true;
        } else if (Match_(TokenKind::KwFunction)) {
            isSub = false;
        } else {
            sink_.Error("expected SUB or FUNCTION after DECLARE", Peek_().location);
            return nullptr;
        }

        return parseOneDeclareProc(isSub, "");
    }

    inline StmtPtr Parser::ParseTypeDef_() {
        Token start = Advance_();
        auto stmt = std::make_unique<TypeDefStmt>();
        stmt->location = start.location;

        Token nameTok = Expect_(TokenKind::Identifier, "expected TYPE name");
        stmt->name = nameTok.text;

        // Helper: parse one array subscript list into a TypeField's dimensions.
        // Helper: extract integer constant from an expression (handles negative literals).
        auto extractIntConst = [this](const ExprPtr &expr, const char *errMsg) -> int64_t {
            if (auto *lit = dynamic_cast<IntLiteralExpr *>(expr.get())) {
                return lit->value;
            }
            if (auto *un = dynamic_cast<UnaryExpr *>(expr.get())) {
                if (un->op == TokenKind::Minus) {
                    if (auto *lit = dynamic_cast<IntLiteralExpr *>(un->operand.get())) {
                        return -lit->value;
                    }
                }
            }
            sink_.Error(errMsg, expr ? expr->location : Peek_().location);
            return 0;
        };

        auto parseFieldDims = [this, &extractIntConst](TypeField &fld) {
            if (Match_(TokenKind::LParen)) {
                do {
                    TypeField::DimensionSpec dim{};
                    ExprPtr firstExpr = ParseExpr_();
                    int64_t firstVal = extractIntConst(firstExpr, "TYPE array bounds must be integer literals");

                    if (Match_(TokenKind::KwTo)) {
                        dim.lower = firstVal;
                        dim.lowerExplicit = true;
                        ExprPtr upperExpr = ParseExpr_();
                        dim.upper = extractIntConst(upperExpr, "TYPE array upper bound must be integer literal");
                    } else {
                        dim.lower = 0;
                        dim.lowerExplicit = false;
                        dim.upper = firstVal;
                    }

                    fld.dimensions.push_back(dim);
                } while (Match_(TokenKind::Comma));
                Expect_(TokenKind::RParen, "expected ')' in TYPE field array declarator");
            }
        };

        SkipNewlines_();
        while (!Check_(TokenKind::Eof) && !Check_(TokenKind::KwEnd)) {
            // Support "AS type field1(dims), field2(dims)" AS-list form (QB64-PE 4.5+)
            if (Match_(TokenKind::KwAs)) {
                std::optional<TypeRef> sharedType = ParseTypeRef_();
                do {
                    if (!Check_(TokenKind::Identifier) && !Check_(TokenKind::FunctionIdent)) {
                        sink_.Error("expected TYPE field name after AS type", Peek_().location);
                        break;
                    }
                    TypeField field;
                    field.name = Advance_().text;
                    parseFieldDims(field);
                    if (sharedType.has_value()) {
                        field.type = sharedType.value();
                    }
                    stmt->fields.push_back(std::move(field));
                } while (Match_(TokenKind::Comma));
                while (!Check_(TokenKind::Eof) && !Check_(TokenKind::Newline) && !Check_(TokenKind::Colon) && !Check_(TokenKind::KwEnd)) {
                    Advance_();
                }
                SkipNewlines_();
                continue;
            }

            if (!Check_(TokenKind::Identifier) && !Check_(TokenKind::FunctionIdent)) {
                sink_.Error("expected TYPE field name", Peek_().location);
                SyncToNextStatement_();
                continue;
            }

            TypeField field;
            field.name = Advance_().text;
            parseFieldDims(field);

            std::optional<TypeRef> ft = ParseOptionalAs_();
            if (ft.has_value()) {
                field.type = ft.value();
            } else {
                sink_.Error("expected AS type in TYPE field declaration", Peek_().location);
            }

            stmt->fields.push_back(std::move(field));

            while (!Check_(TokenKind::Eof) && !Check_(TokenKind::Newline) && !Check_(TokenKind::Colon) && !Check_(TokenKind::KwEnd)) {
                Advance_();
            }
            SkipNewlines_();
        }

        if (!Match_(TokenKind::KwEnd)) {
            sink_.Error("expected END TYPE", Peek_().location);
            return stmt;
        }
        Expect_(TokenKind::KwType, "expected TYPE after END");
        return stmt;
    }

    inline StmtPtr Parser::ParsePrint_() {
        Token start = Advance_();
        auto stmt = std::make_unique<PrintStmt>();
        stmt->location = start.location;

        auto isPrintExprStart = [&](TokenKind kind) {
            if (kind == TokenKind::IntegerLiteral || kind == TokenKind::FloatLiteral || kind == TokenKind::StringLiteral || kind == TokenKind::Identifier ||
                kind == TokenKind::FunctionIdent || kind == TokenKind::LParen || kind == TokenKind::Plus || kind == TokenKind::Minus ||
                kind == TokenKind::KwNot) {
                return true;
            }
            return kind >= TokenKind::KwExtAndAlso && kind <= TokenKind::KwExtBase64Dec;
        };

        if (Match_(TokenKind::Hash)) {
            stmt->fileNum = ParseExpr_();
            if (!Match_(TokenKind::Comma) && !Match_(TokenKind::Semicolon)) {
                sink_.Error("expected ',' or ';' after PRINT file number", Peek_().location);
            }
        }

        if (Match_(TokenKind::KwUsing)) {
            stmt->isUsing = true;
            stmt->usingFmt = ParseExpr_();
            if (!Match_(TokenKind::Semicolon)) {
                sink_.Error("expected ';' after PRINT USING format", Peek_().location);
            }
        }

        while (!Check_(TokenKind::Eof) && !Check_(TokenKind::Newline) && !Check_(TokenKind::Colon)) {
            PrintItem item;

            if (Match_(TokenKind::Comma)) {
                item.sep = PrintItem::Separator::Comma;
                stmt->items.push_back(std::move(item));
                continue;
            }

            if (Match_(TokenKind::Semicolon)) {
                item.sep = PrintItem::Separator::Semicolon;
                stmt->items.push_back(std::move(item));
                continue;
            }

            item.expr = ParseExpr_();

            if (Match_(TokenKind::Comma)) {
                item.sep = PrintItem::Separator::Comma;
            } else if (Match_(TokenKind::Semicolon)) {
                item.sep = PrintItem::Separator::Semicolon;
            } else if (isPrintExprStart(Peek_().kind)) {
                // QB64 auto-inserts ';' between adjacent printable expressions.
                item.sep = PrintItem::Separator::Semicolon;
            }

            stmt->items.push_back(std::move(item));
            if (stmt->items.back().sep == PrintItem::Separator::None)
                break;
        }
        return stmt;
    }

    inline StmtPtr Parser::ParseEcho_() {
        Token start = Advance_();
        auto stmt = std::make_unique<EchoStmt>();
        stmt->location = start.location;
        if (!Check_(TokenKind::Eof) && !Check_(TokenKind::Newline) && !Check_(TokenKind::Colon)) {
            stmt->value = ParseExpr_();
        }
        return stmt;
    }

    inline StmtPtr Parser::ParseInput_() {
        Token start = Advance_();
        auto stmt = std::make_unique<InputStmt>();
        stmt->location = start.location;
        do {
            stmt->targets.push_back(ParseExpr_());
        } while (Match_(TokenKind::Comma));
        return stmt;
    }

    inline StmtPtr Parser::ParseOpen_() {
        Token start = Advance_();
        auto stmt = std::make_unique<OpenStmt>();
        stmt->location = start.location;

        auto matchLenKeyword = [this]() {
            if (!Check_(TokenKind::Identifier) && !Check_(TokenKind::FunctionIdent)) {
                return false;
            }
            std::string upper = Peek_().text;
            for (char &ch : upper) {
                ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            }
            if (upper == "LEN") {
                Advance_();
                return true;
            }
            return false;
        };

        auto isAsToken = [this]() {
            if (Check_(TokenKind::KwAs)) {
                return true;
            }
            if (Check_(TokenKind::Identifier) || Check_(TokenKind::FunctionIdent)) {
                std::string upper = Peek_().text;
                for (char &ch : upper) {
                    ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
                }
                return upper == "AS";
            }
            return false;
        };

        if (Check_(TokenKind::Newline) || Check_(TokenKind::Colon) || Check_(TokenKind::Eof)) {
            sink_.Error("expected file name expression in OPEN", Peek_().location);
            return stmt;
        }

        stmt->fileName = ParseExpr_();

        if (Match_(TokenKind::KwFor)) {
            if (Check_(TokenKind::Identifier) || Check_(TokenKind::FunctionIdent)) {
                stmt->mode = Advance_().text;
            }
        }

        while (!Check_(TokenKind::Eof) && !Check_(TokenKind::Newline) && !Check_(TokenKind::Colon) && !isAsToken()) {
            Advance_();
        }

        bool hasAs = Match_(TokenKind::KwAs);
        if (!hasAs && (Check_(TokenKind::Identifier) || Check_(TokenKind::FunctionIdent))) {
            std::string maybeAs = Peek_().text;
            for (char &ch : maybeAs) {
                ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            }
            if (maybeAs == "AS") {
                Advance_();
                hasAs = true;
            }
        }

        if (hasAs) {
            Match_(TokenKind::Hash);
            if (!Check_(TokenKind::Newline) && !Check_(TokenKind::Colon) && !Check_(TokenKind::Eof)) {
                stmt->fileNum = ParseExpr_();
            }
        } else {
            sink_.Error("expected AS in OPEN", Peek_().location);
        }

        if (matchLenKeyword()) {
            Match_(TokenKind::Eq);
            if (!Check_(TokenKind::Newline) && !Check_(TokenKind::Colon) && !Check_(TokenKind::Eof)) {
                stmt->recLen = ParseExpr_();
            }
        }

        return stmt;
    }

    inline StmtPtr Parser::ParseClose_() {
        Token start = Advance_();
        auto stmt = std::make_unique<CloseStmt>();
        stmt->location = start.location;

        if (Check_(TokenKind::Newline) || Check_(TokenKind::Colon) || Check_(TokenKind::Eof)) {
            return stmt;
        }

        do {
            Match_(TokenKind::Hash);
            if (Check_(TokenKind::Newline) || Check_(TokenKind::Colon) || Check_(TokenKind::Eof)) {
                break;
            }
            stmt->fileNums.push_back(ParseExpr_());
        } while (Match_(TokenKind::Comma));

        return stmt;
    }

    inline StmtPtr Parser::ParseLine_() {
        Token start = Advance_();

        auto matchInputKeyword = [this]() {
            if (Match_(TokenKind::KwInput)) {
                return true;
            }
            if (Check_(TokenKind::Identifier) || Check_(TokenKind::FunctionIdent)) {
                std::string upper = Peek_().text;
                for (char &ch : upper) {
                    ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
                }
                if (upper == "INPUT") {
                    Advance_();
                    return true;
                }
            }
            return false;
        };

        if (matchInputKeyword()) {
            auto stmt = std::make_unique<InputStmt>();
            stmt->location = start.location;
            stmt->isLineInput = true;

            if (Match_(TokenKind::Hash)) {
                stmt->fileNum = ParseExpr_();
                Expect_(TokenKind::Comma, "expected ',' after LINE INPUT file number");
            }

            if (Check_(TokenKind::Eof) || Check_(TokenKind::Newline) || Check_(TokenKind::Colon)) {
                sink_.Error("expected LINE INPUT target", Peek_().location);
                return stmt;
            }
            stmt->targets.push_back(ParseExpr_());
            return stmt;
        }

        auto stmt = std::make_unique<CallStmt>();
        stmt->location = start.location;
        stmt->name = "LINE";
        while (!Check_(TokenKind::Eof) && !Check_(TokenKind::Newline) && !Check_(TokenKind::Colon)) {
            stmt->args.push_back(ParseExpr_());
            if (!Match_(TokenKind::Comma)) {
                break;
            }
        }
        return stmt;
    }

    inline StmtPtr Parser::ParseOn_() {
        Token start = Advance_(); // consume ON

        auto matchKeywordToken = [this](std::string_view word) {
            if (Check_(TokenKind::Identifier) || Check_(TokenKind::FunctionIdent)) {
                std::string upper = Peek_().text;
                for (char &ch : upper) {
                    ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
                }
                if (upper == word) {
                    Advance_();
                    return true;
                }
            }
            return false;
        };

        // ON ERROR ...
        if (Match_(TokenKind::KwError) || matchKeywordToken("ERROR")) {
            auto stmt = std::make_unique<OnErrorStmt>();
            stmt->location = start.location;

            if (Match_(TokenKind::KwGoto)) {
                if (Check_(TokenKind::IntegerLiteral) && Peek_().text == "0") {
                    Advance_();
                    stmt->mode = OnErrorStmt::Mode::Disable;
                    return stmt;
                }

                if (Check_(TokenKind::Identifier) || Check_(TokenKind::FunctionIdent) || Peek_().IsExt()) {
                    std::string headUpper = Peek_().text;
                    for (char &ch : headUpper) {
                        ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
                    }

                    if (headUpper == "_LASTHANDLER") {
                        Advance_();
                        stmt->mode = OnErrorStmt::Mode::LastHandler;
                        return stmt;
                    }

                    if (headUpper == "_NEWHANDLER") {
                        Advance_();
                        stmt->mode = OnErrorStmt::Mode::NewHandler;
                        if (Check_(TokenKind::IntegerLiteral) || Check_(TokenKind::Identifier) || Check_(TokenKind::FunctionIdent) || Peek_().IsExt()) {
                            stmt->label = Advance_().text;
                            return stmt;
                        }
                        sink_.Error("expected label or line number after ON ERROR GOTO _NEWHANDLER", Peek_().location);
                        return stmt;
                    }
                }

                if (Check_(TokenKind::IntegerLiteral) || Check_(TokenKind::Identifier) || Check_(TokenKind::FunctionIdent)) {
                    stmt->mode = OnErrorStmt::Mode::GotoLabel;
                    stmt->label = Advance_().text;
                    return stmt;
                }
                sink_.Error("expected label or line number after ON ERROR GOTO", Peek_().location);
                return stmt;
            }

            if (Match_(TokenKind::KwResume) || matchKeywordToken("RESUME")) {
                if (Match_(TokenKind::KwNext) || matchKeywordToken("NEXT")) {
                    stmt->mode = OnErrorStmt::Mode::ResumeNext;
                    return stmt;
                }
                sink_.Error("expected NEXT after ON ERROR RESUME", Peek_().location);
                return stmt;
            }

            sink_.Error("expected GOTO or RESUME after ON ERROR", Peek_().location);
            return stmt;
        }

        // Parse the selector expression
        ExprPtr selector = ParseExpr_();

        if (Match_(TokenKind::KwGoto)) {
            // ON expression GOTO label1, label2, ...
            auto stmt = std::make_unique<OnGotoStmt>();
            stmt->location = start.location;
            stmt->selector = std::move(selector);

            // Parse list of target labels (numbers or identifiers)
            do {
                Token targetTok = Peek_();
                std::string target;

                if (targetTok.kind == TokenKind::IntegerLiteral) {
                    // Line number: e.g., 100, 200
                    target = Advance_().text;
                } else if (targetTok.kind == TokenKind::Identifier || targetTok.kind == TokenKind::FunctionIdent) {
                    // Label identifier: e.g., start, loop_end
                    target = Advance_().text;
                } else {
                    sink_.Error("expected label or line number in ON...GOTO", targetTok.location);
                    return nullptr;
                }

                stmt->targets.push_back(target);
            } while (Match_(TokenKind::Comma));

            return stmt;
        } else if (Match_(TokenKind::KwGosub)) {
            // ON expression GOSUB label1, label2, ...
            // Similar to ON...GOTO but for GOSUB
            sink_.Error("ON...GOSUB parsing not implemented yet", start.location);
            return nullptr;
        } else {
            // Keep parser forward progress for unsupported ON variants.
            auto stmt = std::make_unique<OnErrorStmt>();
            stmt->location = start.location;
            while (!Check_(TokenKind::Eof) && !Check_(TokenKind::Newline) && !Check_(TokenKind::Colon)) {
                Advance_();
            }
            return stmt;
        }
    }

    inline StmtPtr Parser::ParseGoto_() {
        Token start = Advance_(); // consume GOTO
        Token targetTok = Peek_();
        std::string target;

        if (targetTok.kind == TokenKind::IntegerLiteral) {
            // Line number: e.g., 100, 200
            target = Advance_().text;
        } else if (targetTok.kind == TokenKind::Identifier || targetTok.kind == TokenKind::FunctionIdent) {
            // Label identifier: e.g., start, loop_end
            target = Advance_().text;
        } else {
            sink_.Error("expected label name or line number in GOTO", targetTok.location);
            return nullptr;
        }

        auto stmt = std::make_unique<GotoStmt>();
        stmt->location = start.location;
        stmt->label = target;

        return stmt;
    }

    inline StmtPtr Parser::ParseLabel_() {
        // This is called when we encounter identifier: at statement level
        // or from other contexts that know a label is coming
        Token labelTok = Peek_();

        if (labelTok.kind == TokenKind::IntegerLiteral) {
            // Line number label: 100
            Advance_();
            Expect_(TokenKind::Colon, "expected ':' after line number label");
        } else if (labelTok.kind == TokenKind::Identifier || labelTok.kind == TokenKind::FunctionIdent) {
            // Named label: start:
            Advance_();
            if (!Match_(TokenKind::Colon)) {
                sink_.Error("expected ':' after label", labelTok.location);
                return nullptr;
            }
        } else {
            sink_.Error("expected label name or line number", labelTok.location);
            return nullptr;
        }

        auto stmt = std::make_unique<LabelStmt>();
        stmt->location = labelTok.location;
        stmt->label = labelTok.text;

        return stmt;
    }

    inline StmtPtr Parser::ParseLineNumberStmt_() {
        Token lineTok = Expect_(TokenKind::IntegerLiteral, "expected line number");

        auto label = std::make_unique<LabelStmt>();
        label->location = lineTok.location;
        label->label = lineTok.text;

        // Accept both modern "100:" and classic "100 PRINT ..." forms.
        if (Match_(TokenKind::Colon) || Check_(TokenKind::Newline) || Check_(TokenKind::Eof)) {
            return label;
        }

        auto block = std::make_unique<BlockStmt>();
        block->location = lineTok.location;
        block->body.push_back(std::move(label));

        StmtPtr trailing = ParseStatement_();
        if (trailing) {
            block->body.push_back(std::move(trailing));
        } else {
            sink_.Error("expected statement after line number", lineTok.location);
        }
        return block;
    }

    inline StmtPtr Parser::ParseResume_() {
        Token start = Advance_(); // consume RESUME
        auto stmt = std::make_unique<ResumeStmt>();
        stmt->location = start.location;

        auto matchKeywordToken = [this](std::string_view word) {
            if (Check_(TokenKind::Identifier) || Check_(TokenKind::FunctionIdent)) {
                std::string upper = Peek_().text;
                for (char &ch : upper) {
                    ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
                }
                if (upper == word) {
                    Advance_();
                    return true;
                }
            }
            return false;
        };

        if (Match_(TokenKind::KwNext) || matchKeywordToken("NEXT")) {
            stmt->resumeNext = true;
            return stmt;
        }

        if (Check_(TokenKind::IntegerLiteral) || Check_(TokenKind::Identifier) || Check_(TokenKind::FunctionIdent)) {
            stmt->label = Advance_().text;
        }

        return stmt;
    }

    inline StmtPtr Parser::ParseError_() {
        Token start = Advance_(); // consume ERROR
        auto stmt = std::make_unique<ErrorStmt>();
        stmt->location = start.location;

        if (!Check_(TokenKind::Eof) && !Check_(TokenKind::Newline) && !Check_(TokenKind::Colon)) {
            stmt->code = ParseExpr_();
        }

        return stmt;
    }

    inline StmtPtr Parser::ParseCommon_() {
        sink_.Error("COMMON parsing not implemented yet", Peek_().location);
        return nullptr;
    }

    inline StmtPtr Parser::ParseData_() {
        sink_.Error("DATA parsing not implemented yet", Peek_().location);
        return nullptr;
    }

    inline StmtPtr Parser::ParseRead_() {
        sink_.Error("READ parsing not implemented yet", Peek_().location);
        return nullptr;
    }

    inline StmtPtr Parser::ParseRestore_() {
        sink_.Error("RESTORE parsing not implemented yet", Peek_().location);
        return nullptr;
    }

    inline StmtPtr Parser::ParseErase_() {
        Token start = Advance_();
        auto stmt = std::make_unique<EraseStmt>();
        stmt->location = start.location;

        do {
            Token nameTok = Peek_();
            if (nameTok.kind != TokenKind::Identifier && nameTok.kind != TokenKind::FunctionIdent) {
                sink_.Error("expected array name in ERASE", nameTok.location);
                break;
            }
            EraseStmt::Item item;
            item.name = Advance_().text;

            // Build an expression chain: name(idx1).member1(idx2).member2 ...
            // Start with a VariableExpr for the base name.
            ExprPtr chain;
            {
                auto v = std::make_unique<VariableExpr>();
                v->location = nameTok.location;
                v->name = item.name;
                chain = std::move(v);
            }

            // Handle optional subscript for the base: a(idx)
            if (Match_(TokenKind::LParen)) {
                auto idx = std::make_unique<IndexExpr>();
                idx->location = nameTok.location;
                idx->name = item.name;
                idx->indices.push_back(ParseExpr_());
                while (Match_(TokenKind::Comma)) {
                    idx->indices.push_back(ParseExpr_());
                }
                Expect_(TokenKind::RParen, "expected ')' in ERASE subscript");
                chain = std::move(idx);
            }

            // Handle chain of .member(idx)... following, building nested expressions.
            // When we reach a .memberLeaf with no further '.' after it, that is the target array.
            bool inChain = false;
            while (Check_(TokenKind::Dot)) {
                Advance_(); // consume '.'
                Token memberTok = Peek_();
                if (memberTok.kind != TokenKind::Identifier && memberTok.kind != TokenKind::FunctionIdent) {
                    break; // unexpected, stop
                }
                std::string memberName = Advance_().text;

                // Check for subscript after member name.
                if (Match_(TokenKind::LParen)) {
                    auto idx2 = ParseExpr_();
                    std::vector<ExprPtr> moreIndices;
                    while (Match_(TokenKind::Comma)) {
                        moreIndices.push_back(ParseExpr_());
                    }
                    Expect_(TokenKind::RParen, "expected ')' in ERASE member subscript");

                    if (Check_(TokenKind::Dot)) {
                        // Chain continues: build IndexExpr(MemberExpr(chain, memberName), [idx2, ...])
                        auto memExpr = std::make_unique<MemberExpr>();
                        memExpr->object = std::move(chain);
                        memExpr->member = memberName;
                        auto idxExpr = std::make_unique<IndexExpr>();
                        idxExpr->object = std::move(memExpr);
                        idxExpr->indices.push_back(std::move(idx2));
                        for (auto &mi : moreIndices) {
                            idxExpr->indices.push_back(std::move(mi));
                        }
                        chain = std::move(idxExpr);
                        inChain = true;
                    } else {
                        // This memberName(idx) is the leaf: ERASE arr(0).member(idx) is unusual
                        // but treat memberName as the field to erase, and its subscript is part
                        // of the chain (erase that single element's sub-member). For now ignore idx.
                        item.memberObject = std::move(chain);
                        item.member = memberName;
                        inChain = true;
                        break;
                    }
                } else {
                    // No subscript: this memberName is the leaf array to erase.
                    item.memberObject = std::move(chain);
                    item.member = memberName;
                    inChain = true;
                    break;
                }
            }

            if (!inChain) {
                // Simple case: ERASE arr or ERASE arr(idx) — no member access.
                // Keep legacy item.name (already set) and item.index (not set here).
                // The chain is either VariableExpr or IndexExpr; for backward compat,
                // don't set memberObject when there's no member involved.
            }

            stmt->arrays.push_back(std::move(item));
        } while (Match_(TokenKind::Comma));

        return stmt;
    }

    inline StmtPtr Parser::ParseSwap_() {
        sink_.Error("SWAP parsing not implemented yet", Peek_().location);
        return nullptr;
    }

    inline StmtPtr Parser::ParseExit_() {
        Token start = Advance_();
        auto stmt = std::make_unique<ExitStmt>();
        stmt->location = start.location;

        if (Match_(TokenKind::KwSub)) {
            stmt->target = ExitStmt::Target::Sub;
        } else if (Match_(TokenKind::KwFunction)) {
            stmt->target = ExitStmt::Target::Function;
        } else if (Match_(TokenKind::KwFor)) {
            stmt->target = ExitStmt::Target::For;
        } else if (Match_(TokenKind::KwDo)) {
            stmt->target = ExitStmt::Target::Do;
        } else if (Match_(TokenKind::KwWhile)) {
            stmt->target = ExitStmt::Target::While;
        } else if (Match_(TokenKind::KwSelect)) {
            stmt->target = ExitStmt::Target::Select;
        } else {
            sink_.Error("expected EXIT target (SUB/FUNCTION/FOR/DO/WHILE/SELECT)", Peek_().location);
        }

        return stmt;
    }

    inline StmtPtr Parser::ParseGetPut_(bool isGet) {
        Token start = Advance_();
        auto stmt = std::make_unique<GetPutStmt>();
        stmt->location = start.location;
        stmt->isGet = isGet;

        Match_(TokenKind::Hash);
        if (Check_(TokenKind::Newline) || Check_(TokenKind::Colon) || Check_(TokenKind::Eof)) {
            sink_.Error("expected file number in GET/PUT", Peek_().location);
            return stmt;
        }
        stmt->fileNum = ParseExpr_();

        if (Match_(TokenKind::Comma)) {
            if (!Check_(TokenKind::Comma) && !Check_(TokenKind::Newline) && !Check_(TokenKind::Colon) && !Check_(TokenKind::Eof)) {
                stmt->recNum = ParseExpr_();
            }
            if (!Match_(TokenKind::Comma)) {
                sink_.Error("expected ',' before GET/PUT target", Peek_().location);
            }
        }

        if (!Check_(TokenKind::Newline) && !Check_(TokenKind::Colon) && !Check_(TokenKind::Eof)) {
            stmt->variable = ParseExpr_();
        } else {
            sink_.Error("expected GET/PUT target", Peek_().location);
        }

        return stmt;
    }

    inline StmtPtr Parser::ParseCall_() {
        Token start = Advance_();
        auto stmt = std::make_unique<CallStmt>();
        stmt->location = start.location;
        stmt->name = Expect_(TokenKind::Identifier, "expected CALL target").text;
        if (Match_(TokenKind::LParen)) {
            if (!Check_(TokenKind::RParen)) {
                do {
                    stmt->args.push_back(ParseExpr_());
                } while (Match_(TokenKind::Comma));
            }
            Expect_(TokenKind::RParen, "expected ')' after CALL args");
        }
        return stmt;
    }

    inline StmtPtr Parser::ParseSystemLike_() {
        Token start = Advance_();
        if (start.kind == TokenKind::KwSystem) {
            auto stmt = std::make_unique<SystemStmt>();
            stmt->location = start.location;
            if (!Check_(TokenKind::Eof) && !Check_(TokenKind::Newline) && !Check_(TokenKind::Colon)) {
                (void)ParseExpr_();
            }
            return stmt;
        }

        auto stmt = std::make_unique<EndStmt>();
        stmt->location = start.location;
        if (!Check_(TokenKind::Eof) && !Check_(TokenKind::Newline) && !Check_(TokenKind::Colon)) {
            stmt->exitCode = ParseExpr_();
        }
        return stmt;
    }

    inline StmtPtr Parser::ParseAssignOrCall_() {
        if (!Check_(TokenKind::Identifier) && !Check_(TokenKind::FunctionIdent) && !Peek_().IsExt()) {
            sink_.Error("expected statement", Peek_().location);
            return nullptr;
        }

        Token id = Advance_();
        std::string idUpper = id.text;
        for (char &ch : idUpper) {
            ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        }

        // Check for a label declaration (identifier followed by colon)
        if (Check_(TokenKind::Colon)) {
            Advance_(); // consume the colon
            auto stmt = std::make_unique<LabelStmt>();
            stmt->location = id.location;
            stmt->label = id.text;
            return stmt;
        }

        if (idUpper == "LINE") {
            auto matchInputKeyword = [this]() {
                if (Match_(TokenKind::KwInput)) {
                    return true;
                }
                if (Check_(TokenKind::Identifier) || Check_(TokenKind::FunctionIdent)) {
                    std::string upper = Peek_().text;
                    for (char &ch : upper) {
                        ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
                    }
                    if (upper == "INPUT") {
                        Advance_();
                        return true;
                    }
                }
                return false;
            };

            if (matchInputKeyword()) {
                auto stmt = std::make_unique<InputStmt>();
                stmt->location = id.location;
                stmt->isLineInput = true;

                if (Match_(TokenKind::Hash)) {
                    stmt->fileNum = ParseExpr_();
                    Expect_(TokenKind::Comma, "expected ',' after LINE INPUT file number");
                }

                if (Check_(TokenKind::Eof) || Check_(TokenKind::Newline) || Check_(TokenKind::Colon)) {
                    sink_.Error("expected LINE INPUT target", Peek_().location);
                    return stmt;
                }
                stmt->targets.push_back(ParseExpr_());
                return stmt;
            }
        }

        if (idUpper == "CLOSE") {
            auto stmt = std::make_unique<CloseStmt>();
            stmt->location = id.location;

            if (Check_(TokenKind::Newline) || Check_(TokenKind::Colon) || Check_(TokenKind::Eof)) {
                return stmt;
            }

            do {
                Match_(TokenKind::Hash);
                if (Check_(TokenKind::Newline) || Check_(TokenKind::Colon) || Check_(TokenKind::Eof)) {
                    break;
                }
                stmt->fileNums.push_back(ParseExpr_());
            } while (Match_(TokenKind::Comma));

            return stmt;
        }

        // _MEMCOPY src, srcOffset, size TO dst, dstOffset
        if (idUpper == "_MEMCOPY") {
            auto stmt = std::make_unique<CallStmt>();
            stmt->location = id.location;
            stmt->name = "_MEMCOPY";
            stmt->args.push_back(ParseExpr_()); // src mem block
            if (Match_(TokenKind::Comma)) {
                stmt->args.push_back(ParseExpr_());
            } // srcOffset
            if (Match_(TokenKind::Comma)) {
                stmt->args.push_back(ParseExpr_());
            }                                   // size
            Match_(TokenKind::KwTo);            // TO
            stmt->args.push_back(ParseExpr_()); // dst mem block
            if (Match_(TokenKind::Comma)) {
                stmt->args.push_back(ParseExpr_());
            } // dstOffset
            return stmt;
        }

        if (idUpper == "NAME") {
            auto stmt = std::make_unique<CallStmt>();
            stmt->location = id.location;
            stmt->name = "NAME";

            if (Check_(TokenKind::Eof) || Check_(TokenKind::Newline) || Check_(TokenKind::Colon)) {
                sink_.Error("expected source path in NAME", Peek_().location);
                return stmt;
            }
            stmt->args.push_back(ParseExpr_());

            bool hasAs = Match_(TokenKind::KwAs);
            if (!hasAs && (Check_(TokenKind::Identifier) || Check_(TokenKind::FunctionIdent))) {
                std::string maybeAs = Peek_().text;
                for (char &ch : maybeAs) {
                    ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
                }
                if (maybeAs == "AS") {
                    Advance_();
                    hasAs = true;
                }
            }

            if (!hasAs) {
                sink_.Error("expected AS in NAME statement", Peek_().location);
                return stmt;
            }

            if (Check_(TokenKind::Eof) || Check_(TokenKind::Newline) || Check_(TokenKind::Colon)) {
                sink_.Error("expected destination path in NAME", Peek_().location);
                return stmt;
            }
            stmt->args.push_back(ParseExpr_());
            return stmt;
        }

        ExprPtr head;
        auto var = std::make_unique<VariableExpr>();
        var->location = id.location;
        var->name = id.text;
        head = ParsePostfix_(std::move(var));

        if (Match_(TokenKind::Eq)) {
            auto stmt = std::make_unique<AssignStmt>();
            stmt->location = id.location;
            stmt->lvalue = std::move(head);
            stmt->rvalue = ParseExpr_();
            return stmt;
        }

        auto stmt = std::make_unique<CallStmt>();
        stmt->location = id.location;
        stmt->name = id.text;
        auto isExprStart = [this](TokenKind kind) {
            if (kind == TokenKind::IntegerLiteral || kind == TokenKind::FloatLiteral || kind == TokenKind::StringLiteral || kind == TokenKind::Identifier ||
                kind == TokenKind::FunctionIdent || kind == TokenKind::LParen || kind == TokenKind::Plus || kind == TokenKind::Minus ||
                kind == TokenKind::KwNot) {
                return true;
            }
            return Peek_().IsExt();
        };
        if (auto *call = dynamic_cast<CallExpr *>(head.get())) {
            stmt->name = call->name;
            if (!call->args.empty() && IsBinaryOp_(Peek_().kind)) {
                ExprPtr mergedArg = std::move(call->args.back());
                while (IsBinaryOp_(Peek_().kind)) {
                    Token opTok = Advance_();
                    auto bin = std::make_unique<BinaryExpr>();
                    bin->location = opTok.location;
                    bin->op = opTok.kind;
                    bin->left = std::move(mergedArg);
                    bin->right = ParseExprPrec_(OperatorPrecedence_(opTok.kind) + 1);
                    mergedArg = std::move(bin);
                }
                call->args.back() = std::move(mergedArg);
            }
            for (ExprPtr &arg : call->args) {
                stmt->args.push_back(std::move(arg));
            }
            while (Match_(TokenKind::Comma)) {
                stmt->args.push_back(ParseExpr_());
            }
        } else if (Match_(TokenKind::LParen)) {
            if (!Check_(TokenKind::RParen)) {
                do {
                    stmt->args.push_back(ParseExpr_());
                } while (Match_(TokenKind::Comma));
            }
            Expect_(TokenKind::RParen, "expected ')' after call args");
            while (Match_(TokenKind::Comma)) {
                stmt->args.push_back(ParseExpr_());
            }
        } else if (Check_(TokenKind::Comma)) {
            while (Match_(TokenKind::Comma)) {
                auto zero = std::make_unique<IntLiteralExpr>();
                zero->location = id.location;
                zero->value = 0;
                stmt->args.push_back(std::move(zero));
                if (!Check_(TokenKind::Comma) && !Check_(TokenKind::Newline) && !Check_(TokenKind::Colon) && !Check_(TokenKind::Eof)) {
                    stmt->args.push_back(ParseExpr_());
                }
            }
        } else if (isExprStart(Peek_().kind)) {
            do {
                stmt->args.push_back(ParseExpr_());
            } while (Match_(TokenKind::Comma));
        }
        return stmt;
    }

    inline StmtPtr Parser::ParseKeywordCallStmt_(std::string name) {
        Token start = Advance_();
        auto stmt = std::make_unique<CallStmt>();
        stmt->location = start.location;
        stmt->name = std::move(name);

        while (!Check_(TokenKind::Eof) && !Check_(TokenKind::Newline) && !Check_(TokenKind::Colon)) {
            if (Match_(TokenKind::Comma)) {
                auto zero = std::make_unique<IntLiteralExpr>();
                zero->location = start.location;
                zero->value = 0;
                stmt->args.push_back(std::move(zero));
                continue;
            }
            stmt->args.push_back(ParseExpr_());
            if (!Match_(TokenKind::Comma)) {
                break;
            }
        }

        return stmt;
    }

    inline ExprPtr Parser::ParseExpr_() {
        ExprPtr result = ParseExprPrec_(1);
        // Handle `expr AS type` — a type annotation / cast used in contexts like
        // `_MEMFILL m, offset, size, 0 AS INTEGER` or DATA items.
        if (result && Check_(TokenKind::KwAs)) {
            Advance_(); // consume AS
            TypeRef castType = ParseTypeRef_();
            auto cast = std::make_unique<CastExpr>();
            cast->location = result->location;
            cast->targetType = std::move(castType);
            cast->inner = std::move(result);
            return cast;
        }
        return result;
    }

    inline ExprPtr Parser::ParseExprPrec_(int minPrec) {
        ExprPtr left = ParseUnary_();
        if (!left)
            return nullptr;

        while (true) {
            Token op = Peek_();
            std::string upperOp = op.text;
            for (char &ch : upperOp) {
                ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            }
            if ((op.kind == TokenKind::Identifier || op.kind == TokenKind::FunctionIdent) && upperOp == "ROOT") {
                int prec = 6;
                if (prec < minPrec) {
                    break;
                }
                Advance_();
                ExprPtr right = ParseExprPrec_(prec + 1);
                auto call = std::make_unique<CallExpr>();
                call->location = op.location;
                call->name = "_ROOTOP";
                call->args.push_back(std::move(left));
                call->args.push_back(std::move(right));
                left = std::move(call);
                continue;
            }
            if (!IsBinaryOp_(op.kind))
                break;
            int prec = OperatorPrecedence_(op.kind);
            if (prec < minPrec)
                break;
            Advance_();
            ExprPtr right = ParseExprPrec_(prec + 1);
            auto bin = std::make_unique<BinaryExpr>();
            bin->location = op.location;
            bin->op = op.kind;
            bin->left = std::move(left);
            bin->right = std::move(right);
            left = std::move(bin);
        }
        return left;
    }

    inline ExprPtr Parser::ParseUnary_() {
        if (Check_(TokenKind::KwNot) || Check_(TokenKind::KwExtNegate)) {
            Token op = Advance_();
            auto un = std::make_unique<UnaryExpr>();
            un->location = op.location;
            un->op = op.kind;
            // QB precedence: NOT/_NEGATE bind lower than arithmetic/comparison,
            // but higher than AND/OR family.
            un->operand = ParseExprPrec_(OperatorPrecedence_(TokenKind::Eq));
            return un;
        }
        if (Check_(TokenKind::Plus) || Check_(TokenKind::Minus)) {
            Token op = Advance_();
            auto un = std::make_unique<UnaryExpr>();
            un->location = op.location;
            un->op = op.kind;
            // QB precedence: exponentiation binds tighter than unary operators.
            un->operand = ParseExprPrec_(OperatorPrecedence_(TokenKind::Caret));
            return un;
        }
        return ParsePrimary_();
    }

    inline ExprPtr Parser::ParsePostfix_(ExprPtr base) {
        while (base) {
            if (Match_(TokenKind::LParen)) {
                std::vector<ExprPtr> args;
                if (!Check_(TokenKind::RParen)) {
                    do {
                        args.push_back(ParseExpr_());
                    } while (Match_(TokenKind::Comma));
                }
                Expect_(TokenKind::RParen, "expected ')' after arguments");

                if (auto *member = dynamic_cast<MemberExpr *>(base.get())) {
                    auto index = std::make_unique<IndexExpr>();
                    index->location = member->location;
                    index->object = std::move(base);
                    index->indices = std::move(args);
                    base = std::move(index);
                    continue;
                }

                if (auto *var = dynamic_cast<VariableExpr *>(base.get())) {
                    if (!args.empty() && Match_(TokenKind::Dot)) {
                        auto index = std::make_unique<IndexExpr>();
                        index->location = var->location;
                        index->name = var->name;
                        index->indices = std::move(args);

                        Token memberTok = Expect_(TokenKind::Identifier, "expected member name after '.'");
                        auto member = std::make_unique<MemberExpr>();
                        member->location = memberTok.location;
                        member->object = std::move(index);
                        member->member = memberTok.text;
                        base = std::move(member);
                        continue;
                    }

                    auto call = std::make_unique<CallExpr>();
                    call->location = var->location;
                    call->name = var->name;
                    call->args = std::move(args);
                    base = std::move(call);
                    continue;
                }
                sink_.Error("unexpected postfix arguments", Peek_().location);
                return base;
            }

            if (Match_(TokenKind::Dot)) {
                Token memberTok = Expect_(TokenKind::Identifier, "expected member name after '.'");
                auto member = std::make_unique<MemberExpr>();
                member->location = memberTok.location;
                member->object = std::move(base);
                member->member = memberTok.text;
                base = std::move(member);
                continue;
            }

            break;
        }
        return base;
    }

    inline ExprPtr Parser::ParsePrimary_() {
        Token t = Peek_();
        if (Match_(TokenKind::IntegerLiteral)) {
            auto e = std::make_unique<IntLiteralExpr>();
            e->location = t.location;
            e->value = static_cast<int64_t>(t.numericValue);
            e->numericSuffix = t.numericSuffix;
            e->rawText = t.text;
            return e;
        }
        if (Match_(TokenKind::FloatLiteral)) {
            auto e = std::make_unique<FloatLiteralExpr>();
            e->location = t.location;
            e->value = t.numericValue;
            for (char ch : t.text) {
                char up = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
                if (up == 'E' || up == 'D' || up == 'F') {
                    e->exponentMarker = up;
                    break;
                }
            }
            return e;
        }
        if (Match_(TokenKind::StringLiteral)) {
            auto e = std::make_unique<StringLiteralExpr>();
            e->location = t.location;
            e->value = t.text;
            return e;
        }
        // Don't consume binary operators (AND, OR, XOR, EQV, IMP, etc.) in primary position.
        // Let ParseExprPrec_() handle operator precedence.
        if (!IsBinaryOp_(t.kind) && (Match_(TokenKind::Identifier) || Match_(TokenKind::FunctionIdent) || (t.IsExt() && (Advance_(), true)))) {
            auto v = std::make_unique<VariableExpr>();
            v->location = t.location;
            v->name = t.text;
            return ParsePostfix_(std::move(v));
        }
        if (Match_(TokenKind::LParen)) {
            ExprPtr e = ParseExpr_();
            Expect_(TokenKind::RParen, "expected ')' after expression");
            return e;
        }

        sink_.Error("expected expression", t.location);
        return nullptr;
    }

    inline ExprPtr Parser::ParseCallArgs_(std::string name, SourceLocation loc) {
        auto call = std::make_unique<CallExpr>();
        call->location = std::move(loc);
        call->name = std::move(name);
        if (!Check_(TokenKind::RParen)) {
            do {
                call->args.push_back(ParseExpr_());
            } while (Match_(TokenKind::Comma));
        }
        Expect_(TokenKind::RParen, "expected ')' after function args");
        return call;
    }

    inline TypeRef Parser::ParseTypeRef_() {
        TypeRef t;
        Token k = Peek_();
        bool isUnsigned = Match_(TokenKind::KwExtUnsigned);

        if (Match_(TokenKind::KwInteger)) {
            t.kind = isUnsigned ? TypeRef::Kind::UnsignedInteger : TypeRef::Kind::Integer;
        } else if (Match_(TokenKind::KwLong)) {
            t.kind = isUnsigned ? TypeRef::Kind::UnsignedLong : TypeRef::Kind::Long;
        } else if (Match_(TokenKind::KwSingle)) {
            t.kind = TypeRef::Kind::Single;
        } else if (Match_(TokenKind::KwDouble)) {
            t.kind = TypeRef::Kind::Double;
        } else if (Match_(TokenKind::KwString)) {
            t.kind = TypeRef::Kind::String;
            if (Match_(TokenKind::Star)) {
                t.kind = TypeRef::Kind::FixedString;
                if (Match_(TokenKind::IntegerLiteral)) {
                    t.fixedLength = static_cast<uint32_t>(current_.numericValue);
                } else if (Match_(TokenKind::Identifier) || Match_(TokenKind::FunctionIdent)) {
                    t.fixedLengthName = current_.text;
                } else {
                    sink_.Error("Expected STRING * number/constant", Peek_().location);
                }
            }
        } else if (Match_(TokenKind::KwExtByte)) {
            t.kind = isUnsigned ? TypeRef::Kind::UnsignedByte : TypeRef::Kind::Byte;
        } else if (Match_(TokenKind::KwExtInteger64)) {
            t.kind = isUnsigned ? TypeRef::Kind::UnsignedInteger64 : TypeRef::Kind::Integer64;
        } else if (Match_(TokenKind::KwExtOffset)) {
            t.kind = isUnsigned ? TypeRef::Kind::UnsignedOffset : TypeRef::Kind::Offset;
        } else if (Match_(TokenKind::KwExtFloat)) {
            t.kind = TypeRef::Kind::Float;
        } else if (Match_(TokenKind::KwExtBit)) {
            t.kind = isUnsigned ? TypeRef::Kind::UnsignedBit : TypeRef::Kind::Bit;
            if (Match_(TokenKind::Star)) {
                if (Match_(TokenKind::IntegerLiteral)) {
                    t.fixedLength = static_cast<uint32_t>(current_.numericValue);
                } else if (Match_(TokenKind::Identifier) || Match_(TokenKind::FunctionIdent)) {
                    t.fixedLengthName = current_.text;
                } else {
                    sink_.Error("Expected _BIT * number", Peek_().location);
                }
            }
        } else if (Match_(TokenKind::KwExtMem)) {
            t.kind = TypeRef::Kind::Mem;
        } else if (Match_(TokenKind::KwAny)) {
            t.kind = TypeRef::Kind::UserType;
            t.userTypeName = "ANY";
        } else {
            t.kind = TypeRef::Kind::UserType;
            t.userTypeName = k.text;
            Advance_();
        }
        return t;
    }

    inline std::optional<TypeRef> Parser::ParseOptionalAs_() {
        if (!Match_(TokenKind::KwAs))
            return std::nullopt;
        return ParseTypeRef_();
    }

    inline ParamDecl Parser::ParseOneParam_() {
        ParamDecl p;
        if (Check_(TokenKind::Identifier) || Check_(TokenKind::FunctionIdent)) {
            Token modeTok = Peek_();
            std::string upper = modeTok.text;
            for (char &ch : upper)
                ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            if (upper == "BYVAL") {
                Advance_();
                p.byRef = false;
                p.byVal = true;
            } else if (upper == "BYREF") {
                Advance_();
                p.byRef = true;
                p.byVal = false;
            }
        }

        if (Check_(TokenKind::Identifier) || Check_(TokenKind::FunctionIdent)) {
            p.name = Advance_().text;
        } else {
            p.name = Expect_(TokenKind::Identifier, "expected parameter name").text;
        }

        if (Match_(TokenKind::LParen)) {
            p.isArray = true;
            Expect_(TokenKind::RParen, "expected ')' in parameter array declarator");
        }

        auto inferTypeFromName = [](std::string_view name) -> TypeRef {
            TypeRef t;
            auto endsWith = [&](std::string_view suffix) { return name.size() >= suffix.size() && name.substr(name.size() - suffix.size()) == suffix; };

            if (endsWith("~&&")) {
                t.kind = TypeRef::Kind::UnsignedInteger64;
            } else if (endsWith("&&")) {
                t.kind = TypeRef::Kind::Integer64;
            } else if (endsWith("~%%") || endsWith("~%")) {
                t.kind = TypeRef::Kind::UnsignedInteger;
            } else if (endsWith("%%") || endsWith("%")) {
                t.kind = TypeRef::Kind::Integer;
            } else if (endsWith("~&")) {
                t.kind = TypeRef::Kind::UnsignedLong;
            } else if (endsWith("&")) {
                t.kind = TypeRef::Kind::Long;
            } else if (endsWith("##")) {
                t.kind = TypeRef::Kind::Float;
            } else if (endsWith("#")) {
                t.kind = TypeRef::Kind::Double;
            } else if (endsWith("!")) {
                t.kind = TypeRef::Kind::Single;
            } else if (endsWith("$")) {
                t.kind = TypeRef::Kind::String;
            } else {
                t.kind = TypeRef::Kind::Single;
            }
            return t;
        };

        std::optional<TypeRef> t = ParseOptionalAs_();
        if (t.has_value()) {
            p.type = t.value();
        } else {
            p.type = inferTypeFromName(p.name);
        }

        if (Match_(TokenKind::Eq)) {
            p.defaultValue = ParseExpr_();
        }

        return p;
    }

    inline std::vector<ParamDecl> Parser::ParseParamList_() {
        std::vector<ParamDecl> params;
        if (Check_(TokenKind::RParen))
            return params;
        do {
            params.push_back(ParseOneParam_());
        } while (Match_(TokenKind::Comma));
        return params;
    }

    inline int Parser::OperatorPrecedence_(TokenKind op) const {
        switch (op) {
        case TokenKind::Caret:
            return 7;
        case TokenKind::Star:
        case TokenKind::Slash:
        case TokenKind::Backslash:
        case TokenKind::KwMod:
            return 6;
        case TokenKind::Plus:
        case TokenKind::Minus:
            return 5;
        case TokenKind::Eq:
        case TokenKind::NotEq:
        case TokenKind::Lt:
        case TokenKind::LtEq:
        case TokenKind::Gt:
        case TokenKind::GtEq:
            return 4;
        case TokenKind::KwAnd:
        case TokenKind::KwOr:
        case TokenKind::KwXor:
        case TokenKind::KwEqv:
        case TokenKind::KwImp:
        case TokenKind::KwExtAndAlso:
        case TokenKind::KwExtOrElse:
            return 3;
        default:
            return 0;
        }
    }

    inline bool Parser::IsBinaryOp_(TokenKind op) const {
        return OperatorPrecedence_(op) > 0;
    }

} // namespace QBC
