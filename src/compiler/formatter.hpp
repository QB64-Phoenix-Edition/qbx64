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
        DiagnosticSink &sink;
        FormatterOptions opts;
        std::ostream *out = nullptr;
        int32_t level = 0;

        // ── Output helpers ────────────────────────────────────────────────────────
        void Emit(std::string_view text);
        void EmitLine(std::string_view text = "");
        void EmitIndent();
        [[nodiscard]] std::string Kw(std::string_view kw) const; // Apply uppercase if needed

        struct IndentGuard {
            Formatter &f;

            IndentGuard(Formatter &fmt) : f(fmt) {
                ++f.level;
            }

            ~IndentGuard() {
                --f.level;
            }
        };

        // ── Statement formatters ──────────────────────────────────────────────────
        void FmtStmt(const Stmt &stmt);
        void FmtBlock(const BlockStmt &block);
        void FmtDim(const DimStmt &dim);
        void FmtConst(const ConstStmt &cst);
        void FmtIf(const IfStmt &ifStmt);
        void FmtSelect(const SelectStmt &sel);
        void FmtFor(const ForStmt &forStmt);
        void FmtDoLoop(const DoLoopStmt &doLoop);
        void FmtWhile(const WhileStmt &whl);
        void FmtSubDef(const SubDefStmt &sub);
        void FmtFunctionDef(const FunctionDefStmt &fn);
        void FmtDeclare(const DeclareStmt &decl);
        void FmtTypeDef(const TypeDefStmt &td);
        void FmtPrint(const PrintStmt &print);
        void FmtInput(const InputStmt &input);
        void FmtAssign(const AssignStmt &assign);
        void FmtCallStmt(const CallStmt &call);
        void FmtLabel(const LabelStmt &label);
        void FmtGeneric(std::string_view keyword, const Stmt &stmt);

        // ── Expression formatters ─────────────────────────────────────────────────
        std::string FmtExpr(const Expr &expr);
        std::string FmtBinary(const BinaryExpr &bin);
        std::string FmtUnary(const UnaryExpr &unary);
        std::string FmtCall(const CallExpr &call);
        std::string FmtIndex(const IndexExpr &idx);

        // ── Type formatters ───────────────────────────────────────────────────────
        [[nodiscard]] std::string FmtTypeRef(const TypeRef &type) const;
    };

} // namespace QBC
