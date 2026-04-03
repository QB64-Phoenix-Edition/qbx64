// QBX64 Compiler
// Copyright (c) 2026 Samuel Gomes

#pragma once

// Formatter — pretty-prints BASIC source from the AST.
//
// Used for IDE "format on save". Reconstructs the source following a
// canonical style:
//  - Keywords in UPPER CASE
//  - Consistent indentation (4 spaces per level)
//  - Blank lines between SUB/FUNCTION definitions
//  - Spaces around binary operators
//  - No trailing whitespace

#include "ast.hpp"
#include "diagnostics.hpp"
#include <ostream>
#include <string>
#include <string_view>

namespace QBC {

    struct FormatterOptions {
        int32_t indentSize = 4;
        bool uppercaseKeys = true; // Emit keywords in UPPER CASE
    };

    class Formatter {
      public:
        Formatter(DiagnosticSink &sink, FormatterOptions opts = {});

        // Format a translation unit and write the result to 'out'.
        // Returns false if a fatal error was emitted.
        bool Format(const TranslationUnit &tu, std::ostream &out);

        // Convenience: format source text in memory, returning the result.
        // Parses the source internally; returns an empty string on parse error.
        std::string FormatSource(std::string_view source, std::string_view filename);

      private:
        DiagnosticSink &sink_;
        FormatterOptions opts_;
        std::ostream *out_ = nullptr;
        int32_t level_ = 0;

        // ── Output helpers ────────────────────────────────────────────────────────
        void Emit_(std::string_view text);
        void EmitLine_(std::string_view text = "");
        void EmitIndent_();
        std::string Kw_(std::string_view kw) const; // Apply uppercase if needed

        struct IndentGuard {
            Formatter &f;

            IndentGuard(Formatter &fmt) : f(fmt) {
                ++f.level_;
            }

            ~IndentGuard() {
                --f.level_;
            }
        };

        // ── Statement formatters ──────────────────────────────────────────────────
        void FmtStmt_(const Stmt &stmt);
        void FmtBlock_(const BlockStmt &block);
        void FmtDim_(const DimStmt &dim);
        void FmtConst_(const ConstStmt &cst);
        void FmtIf_(const IfStmt &ifStmt);
        void FmtSelect_(const SelectStmt &sel);
        void FmtFor_(const ForStmt &forStmt);
        void FmtDoLoop_(const DoLoopStmt &doLoop);
        void FmtWhile_(const WhileStmt &whl);
        void FmtSubDef_(const SubDefStmt &sub);
        void FmtFunctionDef_(const FunctionDefStmt &fn);
        void FmtDeclare_(const DeclareStmt &decl);
        void FmtTypeDef_(const TypeDefStmt &td);
        void FmtPrint_(const PrintStmt &print);
        void FmtInput_(const InputStmt &input);
        void FmtAssign_(const AssignStmt &assign);
        void FmtCallStmt_(const CallStmt &call);
        void FmtLabel_(const LabelStmt &label);
        void FmtGeneric_(std::string_view keyword, const Stmt &stmt);

        // ── Expression formatters ─────────────────────────────────────────────────
        std::string FmtExpr_(const Expr &expr);
        std::string FmtBinary_(const BinaryExpr &bin);
        std::string FmtUnary_(const UnaryExpr &unary);
        std::string FmtCall_(const CallExpr &call);
        std::string FmtIndex_(const IndexExpr &idx);

        // ── Type formatters ───────────────────────────────────────────────────────
        std::string FmtTypeRef_(const TypeRef &type) const;
    };

} // namespace QBC
