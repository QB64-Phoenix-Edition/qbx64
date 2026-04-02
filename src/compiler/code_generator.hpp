#pragma once

// Code generator — traverses the type-annotated AST and emits C++20 source
// that, when compiled, links against libqbx64.a (our Raylib-based runtime).
//
// Design notes:
//  - Output is a single std::string (or streamed to a std::ostream).
//  - Generated identifiers follow the VAR_/FUNC_/SUB_/TYPE_ prefixing scheme
//    required for BASIC's colliding namespace rules (see copilot-instructions).
//  - Per-statement runtime "library pieces" are modelled on og/qbc/language/*.hh
//    but adapted to use our Raylib runtime in lib/src/.
//  - A #line directive is emitted before each statement so that C++ compiler
//    errors reference the original .bas source line, not the generated file.

#include <ostream>
#include <string>

#include "ast.hpp"
#include "diagnostics.hpp"
#include "symbol_table.hpp"
#include "type_system.hpp"

namespace qbx64 {

    // Options that control code generation.
    struct CodeGenOptions {
        bool emitLineDirectives = true; // #line N "file.bas" directives
        bool keepCppFile = false;       // Set by -fkeep-cpp CLI flag
        bool debugMode = false;         // Emit extra runtime checks
    };

    class CodeGenerator {
      public:
        CodeGenerator(DiagnosticSink &sink, SymbolTable &symbols, TypeSystem &types, CodeGenOptions opts = {});

        // Generate C++ source for a translation unit and write it to 'out'.
        // Returns false if any error was emitted.
        bool Generate(const TranslationUnit &tu, std::ostream &out);

      private:
        DiagnosticSink &sink_;
        SymbolTable &symbols_;
        TypeSystem &types_;
        CodeGenOptions opts_;

        int32_t indentLevel_ = 0;

        // ── Output helpers ────────────────────────────────────────────────────────
        std::ostream *out_ = nullptr;

        void Emit_(std::string_view text);
        void EmitLine_(std::string_view text = "");
        void EmitIndent_();
        void EmitLineDirective_(const SourceLocation &loc);

        struct IndentGuard {
            CodeGenerator &gen;

            IndentGuard(CodeGenerator &g) : gen(g) {
                ++gen.indentLevel_;
            }

            ~IndentGuard() {
                --gen.indentLevel_;
            }
        };

        // ── Header / preamble ─────────────────────────────────────────────────────
        void EmitPreamble_(const TranslationUnit &tu);
        void EmitMainWrapper_();
        void EmitEpilogue_();

        // ── Statement code gen ────────────────────────────────────────────────────
        void GenStmt_(const Stmt &stmt);
        void GenBlock_(const BlockStmt &block);
        void GenAssign_(const AssignStmt &assign);
        void GenDim_(const DimStmt &dim);
        void GenConst_(const ConstStmt &cst);
        void GenIf_(const IfStmt &ifStmt);
        void GenSelect_(const SelectStmt &sel);
        void GenFor_(const ForStmt &forStmt);
        void GenDoLoop_(const DoLoopStmt &doLoop);
        void GenWhile_(const WhileStmt &whl);
        void GenSubDef_(const SubDefStmt &sub);
        void GenFunctionDef_(const FunctionDefStmt &fn);
        void GenDeclare_(const DeclareStmt &decl);
        void GenPrint_(const PrintStmt &print);
        void GenInput_(const InputStmt &input);
        void GenOpen_(const OpenStmt &open);
        void GenClose_(const CloseStmt &close);
        void GenCallStmt_(const CallStmt &call);
        void GenGetPut_(const GetPutStmt &gp);
        void GenData_(const DataStmt &data);
        void GenRead_(const ReadStmt &read);
        void GenRestore_(const RestoreStmt &restore);
        void GenLabel_(const LabelStmt &label);
        void GenGoto_(const GotoStmt &gt);
        void GenGosub_(const GosubStmt &gs);
        void GenReturn_(const ReturnStmt &ret);
        void GenExit_(const ExitStmt &ex);
        void GenEnd_(const EndStmt &end);
        void GenSwap_(const SwapStmt &sw);
        void GenErase_(const EraseStmt &er);
        void GenOnError_(const OnErrorStmt &oe);
        void GenResume_(const ResumeStmt &res);
        void GenError_(const ErrorStmt &err);
        void GenRandomize_(const RandomizeStmt &rand);

        // ── Expression code gen ───────────────────────────────────────────────────
        // Returns the generated C++ expression as a string.
        std::string GenExpr_(const Expr &expr);
        std::string GenIntLiteral_(const IntLiteralExpr &lit);
        std::string GenFloatLiteral_(const FloatLiteralExpr &lit);
        std::string GenStringLiteral_(const StringLiteralExpr &lit);
        std::string GenVariable_(const VariableExpr &var);
        std::string GenUnary_(const UnaryExpr &unary);
        std::string GenBinary_(const BinaryExpr &bin);
        std::string GenCall_(const CallExpr &call);
        std::string GenIndex_(const IndexExpr &idx);
        std::string GenMember_(const MemberExpr &mem);
        std::string GenCast_(const CastExpr &cast);

        // ── Identifier mangling ────────────────────────────────────────────────────
        // Converts a BASIC identifier to a safe C++ identifier following the
        // VAR_<CPPTYPE>_name scheme.
        std::string MangleVar_(std::string_view name, const TypeRef &type) const;
        std::string MangleSub_(std::string_view name) const;
        std::string MangleFunction_(std::string_view name) const;
        std::string MangleType_(std::string_view name) const;
    };

} // namespace qbx64
