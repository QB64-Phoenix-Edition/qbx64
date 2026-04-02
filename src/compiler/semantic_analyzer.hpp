#pragma once

// Semantic analyser — walks the AST, resolves symbols, type-checks, and
// annotates expression nodes with their resolved TypeRef.
//
// Design notes:
//  - A single pass over the AST. Does not mutate the tree structurally
//    (it only sets Expr::type on expression nodes and may inject CastExpr
//    wrappers for implicit conversions).
//  - Populates a SymbolTable with all declared symbols.
//  - All errors are routed through the DiagnosticSink; the analyzer continues
//    after non-fatal errors to collect as many diagnostics as possible.
//  - The DefaultTypeTable is updated in-place when DEFINT / DEFSNG / etc.
//    statements are encountered.

#include <memory>
#include <string>

#include "ast.hpp"
#include "diagnostics.hpp"
#include "symbol_table.hpp"
#include "type_system.hpp"

namespace qbx64 {

    class SemanticAnalyzer {
      public:
        // The analyser takes ownership of nothing; all objects are external.
        SemanticAnalyzer(DiagnosticSink &sink, SymbolTable &symbols, TypeSystem &types);

        // Run the analysis pass over a parsed translation unit.
        // Returns true if no errors were emitted.
        bool Analyze(TranslationUnit &tu);

      private:
        DiagnosticSink &sink_;
        SymbolTable &symbols_;
        TypeSystem &types_;
        DefaultTypeTable defaults_;

        // Current SUB/FUNCTION return type (nullptr at module level)
        std::shared_ptr<TypeRef> returnType_;
        bool inSub_ = false;
        bool inFunction_ = false;

        // First pass: hoist all top-level SUB/FUNCTION/TYPE declarations so they
        // can be called before their definition is encountered.
        void HoistDeclarations_(TranslationUnit &tu);

        // ── Statement visitors ────────────────────────────────────────────────────
        void AnalyzeStmt_(Stmt &stmt);
        void AnalyzeBlock_(BlockStmt &block);
        void AnalyzeDim_(DimStmt &dim);
        void AnalyzeConst_(ConstStmt &cst);
        void AnalyzeIf_(IfStmt &ifStmt);
        void AnalyzeSelect_(SelectStmt &sel);
        void AnalyzeFor_(ForStmt &forStmt);
        void AnalyzeDoLoop_(DoLoopStmt &doLoop);
        void AnalyzeWhile_(WhileStmt &whl);
        void AnalyzeSubDef_(SubDefStmt &sub);
        void AnalyzeFunctionDef_(FunctionDefStmt &fn);
        void AnalyzeDeclare_(DeclareStmt &decl);
        void AnalyzeTypeDef_(TypeDefStmt &td);
        void AnalyzePrint_(PrintStmt &print);
        void AnalyzeInput_(InputStmt &input);
        void AnalyzeOpen_(OpenStmt &open);
        void AnalyzeClose_(CloseStmt &close);
        void AnalyzeAssign_(AssignStmt &assign);
        void AnalyzeCallStmt_(CallStmt &call);
        void AnalyzeGetPut_(GetPutStmt &gp);
        void AnalyzeData_(DataStmt &data);
        void AnalyzeRead_(ReadStmt &read);
        void AnalyzeCommon_(CommonStmt &common);

        // ── Expression visitors ───────────────────────────────────────────────────
        void AnalyzeExpr_(Expr &expr);
        void AnalyzeIntLiteral_(IntLiteralExpr &lit);
        void AnalyzeFloatLiteral_(FloatLiteralExpr &lit);
        void AnalyzeStringLiteral_(StringLiteralExpr &lit);
        void AnalyzeVariable_(VariableExpr &var);
        void AnalyzeUnary_(UnaryExpr &unary);
        void AnalyzeBinary_(BinaryExpr &bin);
        void AnalyzeCall_(CallExpr &call);
        void AnalyzeIndex_(IndexExpr &idx);
        void AnalyzeMember_(MemberExpr &mem);

        // ── Helpers ───────────────────────────────────────────────────────────────

        // Coerce expr to targetType, wrapping in CastExpr if needed.
        ExprPtr Coerce_(ExprPtr expr, std::shared_ptr<TypeRef> targetType, const SourceLocation &loc);

        // Resolve the type of an identifier, applying DEF* defaults if needed.
        std::shared_ptr<TypeRef> ResolveDefaultType_(std::string_view name) const;

        // Ensure lvalue is assignable (variable, array element, or member).
        bool CheckLvalue_(const Expr &expr);
    };

} // namespace qbx64
