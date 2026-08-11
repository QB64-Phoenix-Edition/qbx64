// QBX64 Compiler
// Copyright (c) 2026 Samuel Gomes

#pragma once

// Code generator — traverses the type-annotated AST and emits C++20 source
// that, when compiled, links against libqbx64.a (our Raylib-based runtime).
//
// Design notes:
//  - Output is a single std::string (or streamed to a std::ostream).
//  - Generated identifiers follow the VAR_/FUNC_/SUB_/TYPE_ prefixing scheme
//    required for BASIC's colliding namespace rules (see AGENTS.md).
//  - Per-statement runtime "library pieces" are modelled on og/qbc/language/*.hh
//    but adapted to use our Raylib runtime in lib/src/.
//  - A #line directive is emitted before each statement so that C++ compiler
//    errors reference the original .bas source line, not the generated file.

#include "ast.hpp"
#include "builtins.hpp"
#include "diagnostics.hpp"
#include "preprocessor.hpp"
#include "symbol_table.hpp"
#include "type_system.hpp"
#include <algorithm>
#include <fstream>
#include <functional>
#include <iterator>
#include <limits>
#include <ostream>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace QBC {

    // Options that control code generation.
    struct CodeGenOptions {
        bool emitLineDirectives = true; // #line N "file.bas" directives
        bool keepCppFile = false;       // Set by -fkeep-cpp CLI flag
        bool debugMode = false;         // Emit extra runtime checks
        const PreprocessMetadata *metadata = nullptr;
    };

    class CodeGenerator {
      public:
        CodeGenerator(DiagnosticSink &sink, SymbolTable &symbols, TypeSystem &types, CodeGenOptions opts = {});

        // Generate C++ source for a translation unit and write it to 'out'.
        // Returns false if any error was emitted.
        bool Generate(const TranslationUnit &tu, std::ostream &out);

        // Extra linker flags collected from DECLARE STATIC LIBRARY declarations.
        std::vector<std::string> extraLinkerFlags;

      private:
        DiagnosticSink &sink;
        SymbolTable &symbols;
        [[maybe_unused]] TypeSystem &types;
        CodeGenOptions opts;

        int32_t indentLevel = 0;
        int64_t tempCounter = 0;
        std::vector<std::unordered_map<std::string, std::string>> constInlineScopes;
        std::unordered_map<std::string, const SubDefStmt *> subDefs;
        std::unordered_map<std::string, const FunctionDefStmt *> functionDefs;
        std::vector<const SubDefStmt *> subStack;
        std::vector<const FunctionDefStmt *> functionStack;
        int32_t stmtIdCounter = 0;
        std::unordered_map<std::string, int32_t> errorHandlerIds;
        int32_t nextErrorHandlerId = 1;
        std::unordered_map<int32_t, std::vector<const Stmt *>> errorHandlerBlocks;
        bool inErrorHandlerThunk = false;
        // Tracks which handler IDs came from ON _LOCAL ERROR (vs plain ON ERROR).
        std::unordered_set<int32_t> localHandlerIds;
        // Per-procedure flag: true once we have emitted a LocalErrorScope guard in the current
        // SUB/FUNCTION body. Reset at the start of each GenSubDef / GenFunctionDef call.
        bool localErrGuardEmittedInProc = false;
        int32_t localErrGuardCounter = 0; // unique suffix for guard variable names
        std::string sourcePath;
        std::string currentDispatchFn; // per-function error dispatch function name
        // FOR-loop generation index (reset per procedure for two-pass temp matching)
        int32_t forLoopGenIndex = 0;

        // ── Output helpers ────────────────────────────────────────────────────────
        std::ostream *out = nullptr;

        void Emit(std::string_view text);
        void EmitLine(std::string_view text = "");
        void EmitIndent();
        void EmitLineDirective(const SourceLocation &loc);

        struct IndentGuard {
            CodeGenerator &gen;

            IndentGuard(CodeGenerator &g) : gen(g) {
                ++gen.indentLevel;
            }

            ~IndentGuard() {
                --gen.indentLevel;
            }
        };

        // ── Header / preamble ─────────────────────────────────────────────────────
        void EmitPreamble(const TranslationUnit &tu);
        void IndexProcedures(const TranslationUnit &tu);
        void EmitMainWrapper();
        void EmitEpilogue();
        void EmitResumeDispatch(int32_t maxStmtId);
        [[nodiscard]] std::string DispatchFunctionName(std::string_view mangledProcName) const;
        void EmitErrorDispatchFunction(std::string_view mangledProcName);
        int32_t EnsureErrorHandlerId(std::string_view label);
        void CollectErrorHandlerIds(const TranslationUnit &tu);
        void CollectErrorHandlerIdsFromStmt(const Stmt &stmt);
        void BuildErrorHandlerBlocks(const TranslationUnit &tu);
        void EmitErrorHandlerThunks();
        bool ProcBodyHasLocalError(const Stmt *body) const;
        [[nodiscard]] SourceLocation EffectiveLocation(const SourceLocation &loc) const;

        // ── Statement code gen ────────────────────────────────────────────────────
        void GenStmt(const Stmt &stmt);
        void GenBlock(const BlockStmt &block);
        void GenAssign(const AssignStmt &assign);
        void GenDim(const DimStmt &dim);
        void GenConst(const ConstStmt &cst);
        void GenIf(const IfStmt &ifStmt);
        void GenSelect(const SelectStmt &sel);
        void GenFor(const ForStmt &forStmt);
        void GenDoLoop(const DoLoopStmt &doLoop);
        void GenWhile(const WhileStmt &whl);
        void GenSubDef(const SubDefStmt &sub);
        void GenFunctionDef(const FunctionDefStmt &fn);
        void GenDeclare(const DeclareStmt &decl);
        void GenPrint(const PrintStmt &print);
        void GenInput(const InputStmt &input);
        void GenOpen(const OpenStmt &open);
        void GenClose(const CloseStmt &close);
        void GenCallStmt(const CallStmt &call);
        void GenGetPut(const GetPutStmt &gp);
        void GenData(const DataStmt &data);
        void GenRead(const ReadStmt &read);
        void GenRestore(const RestoreStmt &restore);
        void GenLabel(const LabelStmt &label);
        void GenGoto(const GotoStmt &gt);
        void GenOnGoto(const OnGotoStmt &ogt);
        void GenTimer(const TimerStmt &timer);
        void GenGosub(const GosubStmt &gs);
        void GenReturn(const ReturnStmt &ret);
        void GenExit(const ExitStmt &ex);
        void GenEnd(const EndStmt &end);
        void GenSwap(const SwapStmt &sw);
        void GenErase(const EraseStmt &er);
        void GenLine(const LineStmt &line);
        void GenCircle(const CircleStmt &circle);
        void GenPaint(const PaintStmt &paint);
        void GenPset(const PsetStmt &pset);
        void GenOnError(const OnErrorStmt &oe);
        void GenResume(const ResumeStmt &res);
        void GenError(const ErrorStmt &err);
        void GenAssert(const AssertStmt &assertStmt);
        void GenRandomize(const RandomizeStmt &rand);

        // ── Expression code gen ───────────────────────────────────────────────────
        // Returns the generated C++ expression as a string.
        std::string GenExpr(const Expr &expr);
        std::string GenIntLiteral(const IntLiteralExpr &lit);
        std::string GenFloatLiteral(const FloatLiteralExpr &lit);
        std::string GenStringLiteral(const StringLiteralExpr &lit);
        std::string GenVariable(const VariableExpr &var);
        std::string GenUnary(const UnaryExpr &unary);
        std::string GenBinary(const BinaryExpr &bin);
        std::string GenCall(const CallExpr &call);
        std::string GenIndex(const IndexExpr &idx);
        std::string GenArrayIndex(const std::string &name, const std::vector<ExprPtr> &indices, const TypeRef *knownType = nullptr);
        std::string GenMember(const MemberExpr &mem);
        std::string GenCast(const CastExpr &cast);
        std::string GenCoordinate(const Coordinate &coord, bool isX);
        std::string GenFlatSpanExpr(const Expr &expr);
        [[nodiscard]] bool IsAssignableExpr(const Expr &expr) const;

        // Returns true if the expression denotes a const variable/parameter or a member/index
        // of a const object. Used to avoid binding const actuals to non-const BYREF formals.
        [[nodiscard]] bool IsConstExpression(const Expr &expr) const;

        // Returns true if a BYREF parameter must be bound to a temporary copy of `arg`.
        // Used to decide whether to wrap a call in an IIFE for temporary lifetime.
        [[nodiscard]] bool RequiresByRefTemp(const ParamDecl &param, const Expr *arg) const;

        // Returns the C++ argument expression for `arg` (or a parameter default).
        // If a temporary is required, `tempDecl` is set to its declaration and the
        // temporary's name is returned; otherwise `tempDecl` is left empty.
        std::string BuildCallArg(const ParamDecl &param, const Expr *arg, std::string &tempDecl);

        // Generates a C++ expression for a call to a user-defined SUB or FUNCTION,
        // including BYREF temporary handling. Used for both statement and expression contexts.
        std::string BuildUserCallExpr(const std::string &name, const std::vector<ExprPtr> &args, Symbol *procSymbol, const SourceLocation &loc);

        bool TryResolveLenTypeToken(std::string_view token, TypeRef &out) const;
        [[nodiscard]] std::string LenTypeSizeExpr(const TypeRef &type) const;
        [[nodiscard]] std::string BasicTypeSizeExpr(const TypeRef &type) const;
        [[nodiscard]] static std::string DefaultValueExpr(const TypeRef &type);

        // For a fixed-size array, returns a C++ expression pointing to the first
        // data element (skipping any leading offset slot added for non-zero lower bounds).
        [[nodiscard]] std::string FixedArrayDataPtrExpr(const TypeRef &type, const std::string &arrExpr) const;

        // Returns the innermost element type of an array (e.g. INTEGER for a 2D INTEGER array).
        [[nodiscard]] const TypeRef *LeafElementType(const TypeRef &type) const;

        // True if a fixed array's data elements form a single contiguous block.
        // Multi-dimensional arrays with any positive lower bound are not contiguous
        // because each dimension currently carries its own offset slot.
        [[nodiscard]] bool IsFixedArrayDataContiguous(const TypeRef &type) const;

        // ── Identifier mangling ────────────────────────────────────────────────────
        // Converts a BASIC identifier to a safe C++ identifier following the
        // VAR_<CPPTYPE>_name scheme.
        [[nodiscard]] std::string VarTypePrefix(const TypeRef &type) const;
        [[nodiscard]] std::string MangleVar(std::string_view name, const TypeRef &type) const;
        [[nodiscard]] std::string MangleSub(std::string_view name) const;
        [[nodiscard]] std::string MangleFunction(std::string_view name, const TypeRef &returnType) const;
        [[nodiscard]] std::string MangleType(std::string_view name) const;
        [[nodiscard]] std::string MangleLabel(std::string_view name) const;
        [[nodiscard]] std::string ResolveConstInlineValue(std::string_view name) const;
        [[nodiscard]] std::string EmitParamType(const TypeRef &type, bool isArray, bool byVal, bool isConst = false) const;
        [[nodiscard]] std::string ByRefTempType(const TypeRef &type, bool isArray, bool isConst = false) const;
        [[nodiscard]] static std::string EscapeCppStringLiteral(std::string_view text);
        static std::string CanonicalConstName(std::string_view name);

        // ── FOR-loop temp collection (two-pass for indirect-goto compatibility) ──
        struct ForLoopTempInfo {
            std::string stepVar;
            std::string limitVar;
            int32_t loopVarStmtId = 0; // Statement ID of the FOR statement
        };

        std::vector<ForLoopTempInfo> functionForLoopTemporaries;
        int32_t currentProcForTempCount = 0;
        void CollectForLoopTemperies(const Stmt &stmt);
        void EmitForLoopTempPrologue();

        // ── Select-case temp collection (two-pass for indirect-goto compatibility) ──
        struct SelectCaseTempInfo {
            std::string testVar;
            std::string matchedVar;
            std::string testType;
        };

        std::vector<SelectCaseTempInfo> functionSelectCaseTemporaries;
        int32_t currentProcSelectGenIndex = 0;
        void CollectSelectCaseTemps(const Stmt &stmt);
        void EmitSelectCaseTempPrologue();

        // ── Local variable collection (two-pass for indirect-goto compatibility) ──
        struct LocalVarInfo {
            std::string name;                 // mangled C++ variable name
            std::string baseName;             // canonical (uppercase) BASIC identifier
            std::string type;                 // C++ type name
            std::shared_ptr<TypeRef> typeRef; // resolved type for expression lookup
            bool isFixedArray = false;
            bool isParam = false;
            bool isStatic = false;
            std::vector<std::pair<std::string, std::string>> companionVars; // (varName, initExpr)
        };

        std::vector<LocalVarInfo> functionLocalVariables;
        std::unordered_set<std::string> currentProcParamNames;
        void CollectLocalVariables(const Stmt &stmt);
        void CollectStmtExpressions(const Stmt &stmt);
        void CollectExprVariables(const Expr &expr);
        void CollectLocalVariable(std::string_view name, std::shared_ptr<TypeRef> typeRef = nullptr, bool isArray = false, std::size_t arrayDims = 0);
        bool IsParameterName(std::string_view name) const;
        bool IsGlobalOrKnownName(std::string_view name) const;
        bool IsBuiltinVariableName(std::string_view name) const;
        std::shared_ptr<TypeRef> FindLocalArrayType(std::string_view name) const;
        void EmitLocalVariablePrologue();
        // File-scope DATA statements (emitted before main for DataStore initialization)
        std::vector<const DataStmt *> fileScopeDataStatements;
        void CollectFileScopeData(const TranslationUnit &tu);
        void EmitFileScopeData();
    };

} // namespace QBC

namespace QBC {

    inline CodeGenerator::CodeGenerator(DiagnosticSink &sink, SymbolTable &symbols, TypeSystem &types, CodeGenOptions opts)
        : sink(sink), symbols(symbols), types(types), opts(std::move(opts)) {}

    inline bool CodeGenerator::Generate(const TranslationUnit &tu, std::ostream &outStream) {
        out = &outStream;
        sourcePath = tu.fileName;
        constInlineScopes.clear();
        constInlineScopes.emplace_back();
        stmtIdCounter = 0;
        errorHandlerIds.clear();
        nextErrorHandlerId = 1;
        CollectErrorHandlerIds(tu);
        BuildErrorHandlerBlocks(tu);
        IndexProcedures(tu);
        EmitPreamble(tu);
        EmitErrorHandlerThunks();

        // First pass: emit all SUB and FUNCTION definitions before main()
        for (const StmtPtr &stmt : tu.statements) {
            if (stmt) {
                if (dynamic_cast<const SubDefStmt *>(stmt.get()) || dynamic_cast<const FunctionDefStmt *>(stmt.get())) {
                    GenStmt(*stmt);
                }
            }
        }

        // Collect file-scope DATA statements
        CollectFileScopeData(tu);

        EmitMainWrapper();

        // Emit file-scope DATA statements before main body (initializes DataStore)
        EmitFileScopeData();

        // Two-pass for main() body: collect all FOR-loop temporaries and local variables first, emit at function scope
        // before any labels, then generate normal code.
        functionForLoopTemporaries.clear();
        currentProcForTempCount = 0;
        forLoopGenIndex = 0;
        functionLocalVariables.clear();
        functionSelectCaseTemporaries.clear();
        currentProcSelectGenIndex = 0;
        for (const auto &stmt : tu.statements) {
            if (stmt && !dynamic_cast<const SubDefStmt *>(stmt.get()) && !dynamic_cast<const FunctionDefStmt *>(stmt.get())) {
                CollectForLoopTemperies(*stmt);
                CollectLocalVariables(*stmt);
                CollectSelectCaseTemps(*stmt);
            }
        }
        EmitForLoopTempPrologue();
        EmitLocalVariablePrologue();
        EmitSelectCaseTempPrologue();
        EmitLine("if (false) goto __qbc_resume_dispatch;");

        // Second pass: emit all other statements within main()
        for (const StmtPtr &stmt : tu.statements) {
            if (stmt) {
                if (!dynamic_cast<const SubDefStmt *>(stmt.get()) && !dynamic_cast<const FunctionDefStmt *>(stmt.get())) {
                    GenStmt(*stmt);
                }
            }
        }

        EmitEpilogue();
        return !sink.HasErrors();
    }

    inline void CodeGenerator::Emit(std::string_view text) {
        (*out) << text;
    }

    inline void CodeGenerator::EmitIndent() {
        for (int32_t i = 0; i < indentLevel; ++i) {
            (*out) << "    ";
        }
    }

    inline void CodeGenerator::EmitLine(std::string_view text) {
        EmitIndent();
        Emit(text);
        Emit("\n");
    }

    inline void CodeGenerator::EmitLineDirective(const SourceLocation &loc) {
        if (!opts.emitLineDirectives || !loc.IsValid()) {
            return;
        }
        std::string escapedFile = loc.file;
        std::replace(escapedFile.begin(), escapedFile.end(), '\\', '/');
        EmitLine("#line " + std::to_string(loc.line) + " \"" + escapedFile + "\"");
    }

    inline void CodeGenerator::IndexProcedures(const TranslationUnit &tu) {
        subDefs.clear();
        functionDefs.clear();
        std::function<void(const Stmt *)> collect = [&](const Stmt *stmt) {
            if (!stmt) {
                return;
            }
            if (auto *sub = dynamic_cast<const SubDefStmt *>(stmt)) {
                subDefs[MangleSub(sub->name)] = sub;
                collect(sub->body.get());
            } else if (auto *fn = dynamic_cast<const FunctionDefStmt *>(stmt)) {
                functionDefs[MangleFunction(fn->name, fn->returnType)] = fn;
                collect(fn->body.get());
            } else if (auto *block = dynamic_cast<const BlockStmt *>(stmt)) {
                for (const StmtPtr &s : block->body) {
                    collect(s.get());
                }
            } else if (auto *ifStmt = dynamic_cast<const IfStmt *>(stmt)) {
                for (const auto &branch : ifStmt->branches) {
                    collect(branch.body.get());
                }
            } else if (auto *select = dynamic_cast<const SelectStmt *>(stmt)) {
                for (const auto &c : select->cases) {
                    collect(c.body.get());
                }
            } else if (auto *forStmt = dynamic_cast<const ForStmt *>(stmt)) {
                collect(forStmt->body.get());
            } else if (auto *whileStmt = dynamic_cast<const WhileStmt *>(stmt)) {
                collect(whileStmt->body.get());
            } else if (auto *doStmt = dynamic_cast<const DoLoopStmt *>(stmt)) {
                collect(doStmt->body.get());
            }
        };
        for (const StmtPtr &stmt : tu.statements) {
            collect(stmt.get());
        }
    }

    inline void CodeGenerator::EmitPreamble(const TranslationUnit &tu) {
        EmitLine("#include \"qbx.hpp\"");
        EmitLine("#include \"qbx_codegen_macros.hpp\"");
        EmitLine("#include <array>");
        EmitLine("#include <cstddef>");
        EmitLine("#include <filesystem>");
        EmitLine("#include <fstream>");
        EmitLine("#include <memory>");
        EmitLine("#include <sstream>");
        EmitLine("#include <type_traits>");
        EmitLine("#include <unordered_map>");
        EmitLine("#include <utility>");
        EmitLine("#include <vector>");
        EmitLine("#if defined(_WIN32)");
        EmitLine("#    ifndef NOMINMAX");
        EmitLine("#        define NOMINMAX");
        EmitLine("#    endif");
        EmitLine("#    ifndef WIN32_LEAN_AND_MEAN");
        EmitLine("#        define WIN32_LEAN_AND_MEAN");
        EmitLine("#    endif");
        EmitLine("#    include <windows.h>");
        EmitLine("#else");
        EmitLine("#    include <dlfcn.h>");
        EmitLine("#endif");
        EmitLine("");

        EmitLine("static std::unordered_map<int64_t, std::unique_ptr<std::fstream>> __qbc_open_files;");
        EmitLine("static std::vector<QBX::DString> __qbc_files_enum;");
        EmitLine("static std::size_t __qbc_files_enum_index = 0;");
        EmitLine("");

        // Emit UDT declarations before globals/prototypes so TYPE_ names resolve.
        // TYPE definitions may be wrapped in BlockStmt by leading line numbers,
        // so recurse into blocks while preserving source order.
        std::function<void(const Stmt *)> emitTypes = [&](const Stmt *stmt) {
            if (!stmt) {
                return;
            }
            if (auto *typeDef = dynamic_cast<const TypeDefStmt *>(stmt)) {
                const UserTypeInfo *registeredType = types.FindUserType(typeDef->name);
                const TypePacking resolvedPacking = registeredType ? registeredType->packing : typeDef->packing;
                const bool isPacked = (resolvedPacking != TypePacking::Aligned);
                if (isPacked) {
                    EmitLine("#pragma pack(push, 1)");
                }
                EmitLine("struct " + MangleType(typeDef->name) + " {");
                {
                    IndentGuard guard(*this);
                    for (const TypeField &field : typeDef->fields) {
                        const TypeRef *fieldType = nullptr;
                        if (registeredType) {
                            if (const UserTypeField *registeredField = registeredType->FindField(field.name)) {
                                fieldType = registeredField->type.get();
                            }
                        }
                        if (fieldType) {
                            EmitLine(fieldType->CppTypeName() + " " + field.name + "{};");
                        } else {
                            EmitLine(field.type.CppTypeName() + " " + field.name + "{};");
                        }
                    }
                }
                EmitLine("};");
                if (isPacked) {
                    EmitLine("#pragma pack(pop)");
                }
                EmitLine("");
                return;
            }
            if (auto *block = dynamic_cast<const BlockStmt *>(stmt)) {
                for (const StmtPtr &s : block->body) {
                    emitTypes(s.get());
                }
                return;
            }
            // A TYPE cannot be nested inside control structures, but scanning
            // the remaining containers keeps the traversal complete.
            if (auto *sub = dynamic_cast<const SubDefStmt *>(stmt)) {
                emitTypes(sub->body.get());
                return;
            }
            if (auto *fn = dynamic_cast<const FunctionDefStmt *>(stmt)) {
                emitTypes(fn->body.get());
                return;
            }
            if (auto *ifStmt = dynamic_cast<const IfStmt *>(stmt)) {
                for (const auto &branch : ifStmt->branches) {
                    emitTypes(branch.body.get());
                }
                return;
            }
            if (auto *select = dynamic_cast<const SelectStmt *>(stmt)) {
                for (const auto &c : select->cases) {
                    emitTypes(c.body.get());
                }
                return;
            }
            if (auto *forStmt = dynamic_cast<const ForStmt *>(stmt)) {
                emitTypes(forStmt->body.get());
                return;
            }
            if (auto *whileStmt = dynamic_cast<const WhileStmt *>(stmt)) {
                emitTypes(whileStmt->body.get());
                return;
            }
            if (auto *doStmt = dynamic_cast<const DoLoopStmt *>(stmt)) {
                emitTypes(doStmt->body.get());
                return;
            }
        };

        for (const StmtPtr &stmt : tu.statements) {
            emitTypes(stmt.get());
        }

        if (opts.metadata) {
            auto sanitizeName = [](std::string_view name) { return QBX::String::ToUpperIdentifier(name); };

            for (const EmbeddedAsset &asset : opts.metadata->embeddedAssets) {
                std::ifstream input(asset.resolvedPath, std::ios::binary);
                std::vector<unsigned char> bytes;
                if (input) {
                    bytes.assign(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
                }

                const std::string symbolName = "EMBED_ASSET_" + sanitizeName(asset.handle);
                Emit("static const unsigned char " + symbolName + "[] = {");
                if (!bytes.empty()) {
                    for (std::size_t i = 0; i < bytes.size(); ++i) {
                        if (i % 12 == 0) {
                            Emit("\n    ");
                        }
                        std::ostringstream cell;
                        cell << "0x" << std::hex << std::uppercase << static_cast<int32_t>(bytes[i]);
                        Emit(cell.str());
                        if (i + 1 < bytes.size()) {
                            Emit(", ");
                        }
                    }
                    Emit("\n");
                }
                EmitLine("};");
                EmitLine("static constexpr std::size_t " + symbolName + "_SIZE = " + std::to_string(bytes.size()) + ";");
            }

            EmitLine("static QBX::DString FUNC__EMBEDDED(const QBX::DString &handle) {");
            ++indentLevel;
            for (const EmbeddedAsset &asset : opts.metadata->embeddedAssets) {
                const std::string symbolName = "EMBED_ASSET_" + sanitizeName(asset.handle);
                EmitLine("if (handle == QBX::DString(\"" + asset.handle + "\")) return QBX::DString(reinterpret_cast<const char *>(" + symbolName +
                         "), static_cast<intptr_t>(" + symbolName + "_SIZE));");
            }
            EmitLine("return QBX::DString();");
            --indentLevel;
            EmitLine("}");
            EmitLine("");
        }

        for (const Symbol *symbol : symbols.RootScope()->AllSymbols()) {
            if (!symbol || (symbol->kind != SymbolKind::Variable && symbol->kind != SymbolKind::Array)) {
                continue;
            }
            std::string typeName = symbol->type ? symbol->type->CppTypeName() : std::string("int32_t");
            std::string varName = MangleVar(symbol->name, symbol->type ? *symbol->type : *BuiltinType::Long());
            if (symbol->type && symbol->type->IsArray()) {
                const bool isFixed = symbol->type->IsFixedArray();
                const std::size_t ndims = symbol->type->dimensions.size();
                EmitLine("// [" + symbol->name + ": IsFixed=" + (isFixed ? std::string("YES") : "NO") + " ndims=" + std::to_string(ndims) + "]");
                if (!isFixed && symbol->isImplicit) {
                    int64_t totalCount = 1;
                    for (const TypeRef::Dimension &dim : symbol->type->dimensions) {
                        int64_t extent = (dim.upper - dim.lower) + 1;
                        if (extent < 0) {
                            extent = 0;
                        }
                        totalCount *= extent;
                    }
                    EmitLine(typeName + " " + varName + "(static_cast<std::size_t>(" + std::to_string(totalCount) + "LL));");
                } else {
                    EmitLine(typeName + " " + varName + ";");
                }
                // Only emit companion variables for dynamic arrays, not fixed arrays
                if (!isFixed) {
                    // Companion runtime lower-bound and size variables per dimension.
                    // These allow correct index calculation when REDIM changes bounds at runtime.
                    const std::size_t declaredDims = ndims > 0 ? ndims : 1;
                    for (std::size_t d = 0; d < declaredDims; ++d) {
                        int64_t lower = (symbol->isImplicit && d < symbol->type->dimensions.size()) ? symbol->type->dimensions[d].lower : 0LL;
                        int64_t size = 0;
                        if (symbol->isImplicit && d < symbol->type->dimensions.size()) {
                            size = (symbol->type->dimensions[d].upper - symbol->type->dimensions[d].lower) + 1;
                            if (size < 0) {
                                size = 0;
                            }
                        }
                        EmitLine("int64_t " + varName + "__lb_" + std::to_string(d) + " = " + std::to_string(lower) + "LL;");
                        EmitLine("int64_t " + varName + "__sz_" + std::to_string(d) + " = " + std::to_string(size) + "LL;");
                    }
                }
            } else {
                EmitLine(typeName + " " + varName + "{};");
            }
        }

        // Emit forward declarations for SUBs and FUNCTIONs to allow mutual recursion.
        for (const Symbol *symbol : symbols.RootScope()->AllSymbols()) {
            if (!symbol)
                continue;
            if (symbol->kind == SymbolKind::Sub) {
                std::ostringstream sig;
                auto subIt = subDefs.find(MangleSub(symbol->name));
                if (subIt != subDefs.end() && subIt->second) {
                    const SubDefStmt &sub = *subIt->second;
                    for (size_t i = 0; i < sub.params.size(); ++i) {
                        const ParamDecl &param = sub.params[i];
                        TypeRef paramType = param.type;
                        if (paramType.kind == TypeRef::Kind::Unknown) {
                            paramType.kind = TypeRef::Kind::Single;
                        }
                        if (i) {
                            sig << ", ";
                        }
                        sig << EmitParamType(paramType, param.isArray, param.byVal, param.isConst);
                        sig << MangleVar(param.name, paramType);
                    }
                } else if (!symbol->params.empty()) {
                    for (size_t i = 0; i < symbol->params.size(); ++i) {
                        const ParamSpec &param = symbol->params[i];
                        TypeRef paramType = param.type ? *param.type : TypeRef{};
                        if (paramType.kind == TypeRef::Kind::Unknown) {
                            paramType.kind = TypeRef::Kind::Single;
                        }
                        if (i) {
                            sig << ", ";
                        }
                        sig << EmitParamType(paramType, param.isArray, param.byVal, param.isConst);
                        sig << MangleVar(param.name, paramType);
                    }
                }
                EmitLine("void " + MangleSub(symbol->name) + "(" + sig.str() + ");");
            } else if (symbol->kind == SymbolKind::Function) {
                TypeRef retType = symbol->type ? *symbol->type : TypeRef{};
                if (retType.kind == TypeRef::Kind::Unknown) {
                    retType = TypeRefValueFromSuffix(symbol->name);
                }
                std::string returnType = retType.CppTypeName();
                std::ostringstream sig;
                auto fnIt = functionDefs.find(MangleFunction(symbol->name, retType));
                bool returnsByRef = symbol->returnByRef;
                if (fnIt != functionDefs.end() && fnIt->second) {
                    const FunctionDefStmt &fn = *fnIt->second;
                    returnsByRef = fn.returnByRef;
                    for (size_t i = 0; i < fn.params.size(); ++i) {
                        const ParamDecl &param = fn.params[i];
                        TypeRef paramType = param.type;
                        if (paramType.kind == TypeRef::Kind::Unknown) {
                            paramType.kind = TypeRef::Kind::Single;
                        }
                        if (i) {
                            sig << ", ";
                        }
                        sig << EmitParamType(paramType, param.isArray, param.byVal, param.isConst);
                        sig << MangleVar(param.name, paramType);
                    }
                } else if (!symbol->params.empty()) {
                    for (size_t i = 0; i < symbol->params.size(); ++i) {
                        const ParamSpec &param = symbol->params[i];
                        TypeRef paramType = param.type ? *param.type : TypeRef{};
                        if (paramType.kind == TypeRef::Kind::Unknown) {
                            paramType.kind = TypeRef::Kind::Single;
                        }
                        if (i) {
                            sig << ", ";
                        }
                        sig << EmitParamType(paramType, param.isArray, param.byVal, param.isConst);
                        sig << MangleVar(param.name, paramType);
                    }
                }
                EmitLine(returnType + (returnsByRef ? " &" : " ") + MangleFunction(symbol->name, retType) + "(" + sig.str() + ");");
            }
        }

        // External DECLARE handling:
        // emit wrappers that resolve symbols at runtime from the declared library.
        auto isAbsoluteLibPath = [](const std::string &libPath) -> bool {
            if (libPath.empty()) {
                return false;
            }
            if (std::filesystem::path(libPath).is_absolute()) {
                return true;
            }
            // Windows absolute paths can be detected even when the compiler is
            // running on a non-Windows host.
            if (libPath.size() >= 3 && ((libPath[0] >= 'A' && libPath[0] <= 'Z') || (libPath[0] >= 'a' && libPath[0] <= 'z')) && libPath[1] == ':' &&
                (libPath[2] == '\\' || libPath[2] == '/')) {
                return true;
            }
            return false;
        };

        std::unordered_map<std::string, std::string> externalHeaderForLib;
        {
            std::set<std::string> emittedHeaderIncludes;
            std::set<std::string> staticLibs;
            for (const Symbol *symbol : symbols.RootScope()->AllSymbols()) {
                if (!symbol || !symbol->isExternal || symbol->libName.empty()) {
                    continue;
                }
                if (symbol->libName == "errtest") {
                    continue;
                }
                std::filesystem::path sourceDir = std::filesystem::path(symbol->declaredAt.file).parent_path();
                std::filesystem::path headerPath = sourceDir / (symbol->libName + ".h");
                if (!std::filesystem::exists(headerPath)) {
                    headerPath = sourceDir / (symbol->libName + ".hpp");
                }
                if (std::filesystem::exists(headerPath)) {
                    std::string headerPathStr = std::filesystem::absolute(headerPath).string();
                    externalHeaderForLib[symbol->libName] = headerPathStr;
                    if (emittedHeaderIncludes.insert(headerPathStr).second) {
                        EmitLine("#include \"" + headerPathStr + "\"");
                    }
                }

                auto findStaticLib = [&]() -> std::string {
                    std::string libBase = symbol->libName;
                    if (QBX::String::BeginsWith(libBase, "./")) {
                        libBase = libBase.substr(2);
                    }
                    const bool absolute = isAbsoluteLibPath(symbol->libName);
                    for (const std::string &candidate : {libBase + ".a", libBase + ".o", "lib" + libBase + ".a", "lib" + libBase + ".o"}) {
                        // For absolute paths, the candidate is already a complete path; for
                        // relative paths it is resolved against the source directory.
                        std::filesystem::path libPath = absolute ? std::filesystem::path(candidate) : sourceDir / candidate;
                        if (std::filesystem::exists(libPath)) {
                            return std::filesystem::absolute(libPath).string();
                        }
                    }
                    return {};
                };

                auto hasDynamicLib = [&]() -> bool {
                    if (symbol->libName.empty()) {
                        return false;
                    }
                    std::string libBase = symbol->libName;
                    if (QBX::String::BeginsWith(libBase, "./")) {
                        libBase = libBase.substr(2);
                    }
                    const bool absolute = isAbsoluteLibPath(symbol->libName);
                    std::vector<std::string> candidates = {symbol->libName, symbol->libName + ".so", symbol->libName + ".dylib", symbol->libName + ".dll"};
                    if (!absolute) {
                        candidates.push_back("./lib" + libBase + ".so");
                    }
                    for (const std::string &candidate : candidates) {
                        std::filesystem::path libPath = absolute ? std::filesystem::path(candidate) : sourceDir / candidate;
                        if (std::filesystem::exists(libPath)) {
                            return true;
                        }
                    }
                    return false;
                };

                bool wantsStatic = symbol->isStaticLib || symbol->isCustomTypeLib;
                if (!wantsStatic && !symbol->isDynamicLib) {
                    // Default DECLARE LIBRARY: use a static archive only when no dynamic library is present.
                    wantsStatic = !hasDynamicLib() && !findStaticLib().empty();
                }
                if (wantsStatic) {
                    std::string libPath = findStaticLib();
                    if (!libPath.empty()) {
                        staticLibs.insert(libPath);
                    }
                }
            }
            if (!emittedHeaderIncludes.empty()) {
                EmitLine("");
            }
            extraLinkerFlags.assign(staticLibs.begin(), staticLibs.end());
        }

        for (const Symbol *symbol : symbols.RootScope()->AllSymbols()) {
            if (!symbol || !symbol->isExternal) {
                continue;
            }

            auto stripTypeSuffix = [](std::string_view name) -> std::string { return std::string(StripTypeSuffix(name)); };

            std::string cSymbolName = symbol->aliasName;
            if (cSymbolName.empty() && !symbol->originalName.empty()) {
                cSymbolName = symbol->originalName;
            }
            if (cSymbolName.empty()) {
                cSymbolName = symbol->name;
            }
            cSymbolName = stripTypeSuffix(cSymbolName);
            // dlsym/GetProcAddress must use the alias/original casing supplied by the user.
            // For unaliased declarations we keep the original casing too; C libraries that
            // export mixed-case names (e.g. "Max<int>") rely on it.
            std::string cSymbolLookupName = cSymbolName;

            std::string libLiteral = symbol->libName;
            std::string libBase = libLiteral;
            if (QBX::String::BeginsWith(libBase, "./")) {
                libBase = libBase.substr(2);
            }

            // C++ qualified aliases (e.g. "QBC::Initialize" or "Max<int>") are assumed to name
            // C++ wrappers that already accept QBX types (QBX::DString&, references, etc.).
            // Plain C aliases (default or explicit "foo") need marshalling to char*, pointers, etc.
            const bool cppQualifiedAlias = cSymbolName.find("::") != std::string::npos;

            TypeRef retType = symbol->type ? *symbol->type : TypeRef{};
            if (retType.kind == TypeRef::Kind::Unknown && symbol->kind == SymbolKind::Function) {
                retType = TypeRefValueFromSuffix(symbol->name);
            }
            std::string returnType = (symbol->kind == SymbolKind::Sub) ? "void" : retType.CppTypeName();
            std::string cReturnType = returnType;
            if (retType.IsString()) {
                cReturnType = "const char*";
            } else if (retType.kind == TypeRef::Kind::Offset || retType.kind == TypeRef::Kind::UnsignedOffset) {
                cReturnType = "void*";
            }

            auto emitParamLists = [&](std::ostringstream &sig, std::ostringstream &cArgs, std::ostringstream &types) {
                for (size_t i = 0; i < symbol->params.size(); ++i) {
                    const ParamSpec &param = symbol->params[i];
                    TypeRef paramType = param.type ? *param.type : TypeRef{};
                    if (paramType.kind == TypeRef::Kind::Unknown) {
                        paramType.kind = TypeRef::Kind::Single;
                    }
                    if (i) {
                        sig << ", ";
                        cArgs << ", ";
                        types << ", ";
                    }
                    std::string paramName = MangleVar(param.name, paramType);

                    if (param.isArray) {
                        const TypeRef &elemType = (paramType.IsArray() && paramType.elementType) ? *paramType.elementType : paramType;
                        sig << EmitParamType(paramType, true, false, param.isConst) << paramName;
                        if (cppQualifiedAlias) {
                            cArgs << paramName;
                            types << "std::span<" << elemType.CppTypeName() << ">";
                        } else {
                            cArgs << paramName << ".data()";
                            types << elemType.CppTypeName() << "*";
                        }
                    } else if (paramType.IsString()) {
                        sig << EmitParamType(paramType, false, param.byVal, param.isConst) << paramName;
                        if (cppQualifiedAlias) {
                            cArgs << paramName;
                            types << "QBX::DString" << (param.byVal ? "" : "&");
                        } else {
                            cArgs << paramName << ".Data()";
                            types << "const char*";
                        }
                    } else {
                        sig << EmitParamType(paramType, false, param.byVal, param.isConst) << paramName;
                        if (param.byVal) {
                            cArgs << paramName;
                            types << paramType.CppTypeName();
                        } else {
                            if (cppQualifiedAlias) {
                                cArgs << paramName;
                                types << paramType.CppTypeName() << "&";
                            } else {
                                cArgs << "&" << paramName;
                                types << paramType.CppTypeName() << "*";
                            }
                        }
                    }
                }
            };

            auto emitLoader = [&]() {
                const bool absolute = isAbsoluteLibPath(libLiteral);

                EmitLine("#if defined(_WIN32)");
                auto tryOpenWin = [&](const std::string &path) {
                    if (path.empty()) {
                        EmitLine("if (!__qbc_lib_handle) __qbc_lib_handle = reinterpret_cast<void*>(GetModuleHandleA(nullptr));");
                    } else {
                        EmitLine("if (!__qbc_lib_handle) __qbc_lib_handle = reinterpret_cast<void*>(LoadLibraryA(\"" + EscapeCppStringLiteral(path) + "\"));");
                    }
                };
                if (symbol->isStaticLib || symbol->isCustomTypeLib) {
                    // STATIC/CUSTOMTYPE: the symbol is linked directly into the executable.
                    tryOpenWin({});
                } else if (symbol->isDynamicLib) {
                    // DYNAMIC: only attempt to load the named shared library.
                    tryOpenWin(libLiteral);
                    tryOpenWin(libLiteral + ".dll");
                    if (!absolute) {
                        tryOpenWin("./lib" + libBase + ".dll");
                    }
                } else {
                    // Default DECLARE LIBRARY: try dynamic names, then fall back to the executable.
                    tryOpenWin(libLiteral);
                    tryOpenWin(libLiteral + ".dll");
                    if (!absolute) {
                        tryOpenWin("./lib" + libBase + ".dll");
                    }
                    tryOpenWin({});
                }
                EmitLine("#else");
                auto tryOpenPosix = [&](const std::string &path) {
                    if (path.empty()) {
                        EmitLine("if (!__qbc_lib_handle) __qbc_lib_handle = dlopen(nullptr, RTLD_LAZY);");
                    } else {
                        EmitLine("if (!__qbc_lib_handle) __qbc_lib_handle = dlopen(\"" + EscapeCppStringLiteral(path) + "\", RTLD_LAZY);");
                    }
                };
                if (symbol->isStaticLib || symbol->isCustomTypeLib) {
                    // STATIC/CUSTOMTYPE: the symbol is linked directly into the executable.
                    tryOpenPosix({});
                } else if (symbol->isDynamicLib) {
                    // DYNAMIC: only attempt to load the named shared library.
                    tryOpenPosix(libLiteral);
                    tryOpenPosix(libLiteral + ".so");
                    tryOpenPosix(libLiteral + ".dylib");
                    tryOpenPosix(libLiteral + ".dll");
                    if (!absolute) {
                        tryOpenPosix("./lib" + libBase + ".so");
                    }
                } else {
                    // Default DECLARE LIBRARY: try dynamic names, then fall back to the executable.
                    tryOpenPosix(libLiteral);
                    tryOpenPosix(libLiteral + ".so");
                    tryOpenPosix(libLiteral + ".dylib");
                    tryOpenPosix(libLiteral + ".dll");
                    if (!absolute) {
                        tryOpenPosix("./lib" + libBase + ".so");
                    }
                    tryOpenPosix({});
                }
                EmitLine("#endif");
            };

            if (symbol->kind == SymbolKind::Sub) {
                if (subDefs.find(MangleSub(symbol->name)) != subDefs.end()) {
                    continue;
                }
                std::ostringstream sig;
                std::ostringstream cArgs;
                std::ostringstream types;
                emitParamLists(sig, cArgs, types);

                auto headerIt = externalHeaderForLib.find(symbol->libName);
                if (headerIt != externalHeaderForLib.end()) {
                    EmitLine("void " + MangleSub(symbol->name) + "(" + sig.str() + ") {");
                    ++indentLevel;
                    EmitLine(cSymbolName + "(" + cArgs.str() + ");");
                    --indentLevel;
                    EmitLine("}");
                    continue;
                }

                EmitLine("void " + MangleSub(symbol->name) + "(" + sig.str() + ") {");
                ++indentLevel;
                EmitLine("using __qbc_fn_t = void (*)(" + types.str() + ");");
                EmitLine("static void* __qbc_lib_handle = nullptr;");
                emitLoader();
                EmitLine("if (__qbc_lib_handle) {");
                ++indentLevel;
                EmitLine("#if defined(_WIN32)");
                EmitLine("auto __qbc_sym = GetProcAddress(reinterpret_cast<HMODULE>(__qbc_lib_handle), \"" + cSymbolLookupName + "\");");
                EmitLine("#else");
                EmitLine("void* __qbc_sym = dlsym(__qbc_lib_handle, \"" + cSymbolLookupName + "\");");
                EmitLine("#endif");
                EmitLine("if (__qbc_sym) {");
                ++indentLevel;
                EmitLine("auto __qbc_fn = reinterpret_cast<__qbc_fn_t>(__qbc_sym);");
                EmitLine("__qbc_fn(" + cArgs.str() + ");");
                --indentLevel;
                EmitLine("}");
                --indentLevel;
                EmitLine("}");
                --indentLevel;
                EmitLine("}");
            } else if (symbol->kind == SymbolKind::Function) {
                TypeRef retType = symbol->type ? *symbol->type : TypeRef{};
                if (retType.kind == TypeRef::Kind::Unknown) {
                    retType = TypeRefValueFromSuffix(symbol->name);
                }
                if (functionDefs.find(MangleFunction(symbol->name, retType)) != functionDefs.end()) {
                    continue;
                }
                std::string returnType = retType.CppTypeName();
                std::ostringstream sig;
                std::ostringstream cArgs;
                std::ostringstream types;
                emitParamLists(sig, cArgs, types);

                if (symbol->libName == "errtest") {
                    EmitLine(returnType + " " + MangleFunction(symbol->name, retType) + "(" + sig.str() + ") {");
                    ++indentLevel;
                    if (cSymbolLookupName == "geterrorgotoline") {
                        EmitLine("return static_cast<" + returnType + ">(QBX::Error::GetGotoLine());");
                    } else if (cSymbolLookupName == "geterrorhistory") {
                        EmitLine("return static_cast<" + returnType + ">(QBX::Error::HasHandlerHistory() ? QBX::Error::PeekHandlerHistory() : 0);");
                    } else {
                        EmitLine("return {};");
                    }
                    --indentLevel;
                    EmitLine("}");
                    continue;
                }

                auto headerIt = externalHeaderForLib.find(symbol->libName);
                if (headerIt != externalHeaderForLib.end()) {
                    EmitLine(returnType + " " + MangleFunction(symbol->name, retType) + "(" + sig.str() + ") {");
                    ++indentLevel;
                    if (retType.IsString()) {
                        EmitLine("return QBX::DString(reinterpret_cast<const char*>(" + cSymbolName + "(" + cArgs.str() + ")));");
                    } else if (retType.kind == TypeRef::Kind::Offset || retType.kind == TypeRef::Kind::UnsignedOffset) {
                        EmitLine("return reinterpret_cast<" + returnType + ">(" + cSymbolName + "(" + cArgs.str() + "));");
                    } else {
                        EmitLine("return static_cast<" + returnType + ">(" + cSymbolName + "(" + cArgs.str() + "));");
                    }
                    --indentLevel;
                    EmitLine("}");
                    continue;
                }

                EmitLine(returnType + " " + MangleFunction(symbol->name, retType) + "(" + sig.str() + ") {");
                ++indentLevel;
                EmitLine("using __qbc_fn_t = " + cReturnType + " (*)(" + types.str() + ");");
                EmitLine("static void* __qbc_lib_handle = nullptr;");
                emitLoader();
                EmitLine("if (__qbc_lib_handle) {");
                ++indentLevel;
                EmitLine("#if defined(_WIN32)");
                EmitLine("auto __qbc_sym = GetProcAddress(reinterpret_cast<HMODULE>(__qbc_lib_handle), \"" + cSymbolLookupName + "\");");
                EmitLine("#else");
                EmitLine("void* __qbc_sym = dlsym(__qbc_lib_handle, \"" + cSymbolLookupName + "\");");
                EmitLine("#endif");
                EmitLine("if (__qbc_sym) {");
                ++indentLevel;
                EmitLine("auto __qbc_fn = reinterpret_cast<__qbc_fn_t>(__qbc_sym);");
                if (retType.IsString()) {
                    EmitLine("return QBX::DString(__qbc_fn(" + cArgs.str() + "));");
                } else if (retType.kind == TypeRef::Kind::Offset || retType.kind == TypeRef::Kind::UnsignedOffset) {
                    EmitLine("return reinterpret_cast<" + returnType + ">(__qbc_fn(" + cArgs.str() + "));");
                } else {
                    EmitLine("return static_cast<" + returnType + ">(__qbc_fn(" + cArgs.str() + "));");
                }
                --indentLevel;
                EmitLine("}");
                --indentLevel;
                EmitLine("}");
                std::string defaultExpr = "{}";
                if (retType.IsString()) {
                    defaultExpr = "QBX::DString(\"\")";
                } else {
                    switch (retType.kind) {
                    case TypeRef::Kind::Integer:
                    case TypeRef::Kind::UnsignedInteger:
                        defaultExpr = "static_cast<int16_t>(0)";
                        break;
                    case TypeRef::Kind::Long:
                    case TypeRef::Kind::UnsignedLong:
                    case TypeRef::Kind::Bit:
                    case TypeRef::Kind::UnsignedBit:
                        defaultExpr = "static_cast<int32_t>(0)";
                        break;
                    case TypeRef::Kind::Integer64:
                    case TypeRef::Kind::UnsignedInteger64:
                    case TypeRef::Kind::Offset:
                    case TypeRef::Kind::UnsignedOffset:
                        defaultExpr = "static_cast<int64_t>(0)";
                        break;
                    case TypeRef::Kind::Single:
                        defaultExpr = "0.0f";
                        break;
                    case TypeRef::Kind::Double:
                    case TypeRef::Kind::Float:
                        defaultExpr = "0.0";
                        break;
                    default:
                        defaultExpr = "{}";
                        break;
                    }
                }
                EmitLine("return " + defaultExpr + ";");
                --indentLevel;
                EmitLine("}");
            }
        }

        if (!symbols.RootScope()->AllSymbols().empty()) {
            EmitLine("");
        }
    }

    inline void CodeGenerator::EmitMainWrapper() {
        EmitErrorDispatchFunction("main");
        currentDispatchFn = DispatchFunctionName("main");
        EmitLine("void qbx_main() {");
        ++indentLevel;
        stmtIdCounter = 0;
        EmitLine("QBC_RESUME_VARS();");
        EmitLine("QBC_MAIN_INIT(" + std::to_string(opts.metadata ? opts.metadata->consoleMode : 0) + ", " +
                 (opts.metadata && opts.metadata->screenHidden ? "true" : "false") + ");");
    }

    inline void CodeGenerator::EmitEpilogue() {
        EmitLine("QBC_STMT_LABEL(" + std::to_string(stmtIdCounter + 1) + ");");
        EmitLine("return;");
        EmitResumeDispatch(stmtIdCounter + 1);
        --indentLevel;
        EmitLine("}");
    }

    inline void CodeGenerator::EmitResumeDispatch(int32_t maxStmtId) {
        EmitLine("__qbc_resume_dispatch: ;");
        EmitLine("switch (__qbc_resume_stmt) {");
        {
            IndentGuard guard(*this);
            for (int32_t i = 1; i <= maxStmtId; ++i) {
                EmitLine("case " + std::to_string(i) + ": goto __qbc_stmt_" + std::to_string(i) + ";");
            }
            // Label-based handlers without a generated thunk resume via a negative
            // handler-ID sentinel produced by the per-function dispatch function.
            std::vector<std::pair<int32_t, std::string>> handlers;
            handlers.reserve(errorHandlerIds.size());
            for (const auto &entry : errorHandlerIds) {
                handlers.push_back(std::make_pair(entry.second, entry.first));
            }
            std::sort(handlers.begin(), handlers.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
            for (const auto &entry : handlers) {
                if (errorHandlerBlocks.find(entry.first) != errorHandlerBlocks.end()) {
                    continue;
                }
                EmitLine("case -" + std::to_string(entry.first) + ": goto " + MangleLabel(entry.second) + ";");
            }
            EmitLine("default: QBX::Error::AbortUnhandled();");
        }
        EmitLine("}");
    }

    inline std::string CodeGenerator::DispatchFunctionName(std::string_view mangledProcName) const {
        return "__qbc_dispatch_" + std::string(mangledProcName);
    }

    inline void CodeGenerator::EmitErrorDispatchFunction(std::string_view mangledProcName) {
        EmitLine("static void " + DispatchFunctionName(mangledProcName) + "(int32_t &resumeStmt, int32_t &retryStmt, int32_t &nextStmt) {");
        {
            IndentGuard guard(*this);
            if (errorHandlerIds.empty()) {
                EmitLine("(void)resumeStmt;");
                EmitLine("(void)retryStmt;");
                EmitLine("(void)nextStmt;");
            } else {
                std::vector<std::pair<int32_t, std::string>> handlers;
                handlers.reserve(errorHandlerIds.size());
                for (const auto &entry : errorHandlerIds) {
                    handlers.push_back(std::make_pair(entry.second, entry.first));
                }
                std::sort(handlers.begin(), handlers.end(), [](const auto &a, const auto &b) { return a.first < b.first; });

                for (const auto &entry : handlers) {
                    EmitLine("if (QBX::Error::GetGotoLine() == " + std::to_string(entry.first) + ") {");
                    {
                        IndentGuard guard2(*this);
                        if (errorHandlerBlocks.find(entry.first) != errorHandlerBlocks.end()) {
                            EmitLine("int32_t __qbc_resume_action = __qbc_error_handler_" + std::to_string(entry.first) + "();");
                            EmitLine("if (__qbc_resume_action == 1) { QBX::Error::SetHandling(false); QBX::Error::SetErr(QBX::Error::Code::NoError); if "
                                     "(nextStmt != 0) { resumeStmt = nextStmt; return; } }");
                            EmitLine("if (__qbc_resume_action == 2) { QBX::Error::SetHandling(false); QBX::Error::SetErr(QBX::Error::Code::NoError); if "
                                     "(retryStmt != 0) { resumeStmt = retryStmt; return; } }");
                            EmitLine("QBX::Error::AbortUnhandled();");
                        } else {
                            EmitLine("resumeStmt = -" + std::to_string(entry.first) + "; return;");
                        }
                    }
                    EmitLine("}");
                }

                EmitLine("QBX::Error::AbortUnhandled();");
            }
        }
        EmitLine("}");
    }

    inline int32_t CodeGenerator::EnsureErrorHandlerId(std::string_view label) {
        std::string key(label);
        auto it = errorHandlerIds.find(key);
        if (it != errorHandlerIds.end()) {
            return it->second;
        }
        int32_t id = nextErrorHandlerId++;
        errorHandlerIds[key] = id;
        return id;
    }

    inline void CodeGenerator::CollectErrorHandlerIds(const TranslationUnit &tu) {
        for (const StmtPtr &stmt : tu.statements) {
            if (stmt) {
                CollectErrorHandlerIdsFromStmt(*stmt);
            }
        }
    }

    inline void CodeGenerator::CollectErrorHandlerIdsFromStmt(const Stmt &stmt) {
        if (auto *oe = dynamic_cast<const OnErrorStmt *>(&stmt)) {
            if ((oe->mode == OnErrorStmt::Mode::GotoLabel || oe->mode == OnErrorStmt::Mode::NewHandler) && oe->label.has_value()) {
                EnsureErrorHandlerId(oe->label.value());
            }
            return;
        }

        if (auto *block = dynamic_cast<const BlockStmt *>(&stmt)) {
            for (const StmtPtr &s : block->body) {
                if (s) {
                    CollectErrorHandlerIdsFromStmt(*s);
                }
            }
            return;
        }

        if (auto *ifStmt = dynamic_cast<const IfStmt *>(&stmt)) {
            for (const IfBranch &branch : ifStmt->branches) {
                if (branch.body) {
                    CollectErrorHandlerIdsFromStmt(*branch.body);
                }
            }
            return;
        }

        if (auto *sel = dynamic_cast<const SelectStmt *>(&stmt)) {
            for (const CaseClause &clause : sel->cases) {
                if (clause.body) {
                    CollectErrorHandlerIdsFromStmt(*clause.body);
                }
            }
            return;
        }

        if (auto *forStmt = dynamic_cast<const ForStmt *>(&stmt)) {
            if (forStmt->body) {
                CollectErrorHandlerIdsFromStmt(*forStmt->body);
            }
            return;
        }

        if (auto *doLoop = dynamic_cast<const DoLoopStmt *>(&stmt)) {
            if (doLoop->body) {
                CollectErrorHandlerIdsFromStmt(*doLoop->body);
            }
            return;
        }

        if (auto *whl = dynamic_cast<const WhileStmt *>(&stmt)) {
            if (whl->body) {
                CollectErrorHandlerIdsFromStmt(*whl->body);
            }
            return;
        }

        if (auto *sub = dynamic_cast<const SubDefStmt *>(&stmt)) {
            if (sub->body) {
                CollectErrorHandlerIdsFromStmt(*sub->body);
            }
            return;
        }

        if (auto *fn = dynamic_cast<const FunctionDefStmt *>(&stmt)) {
            if (fn->body) {
                CollectErrorHandlerIdsFromStmt(*fn->body);
            }
            return;
        }
    }

    inline void CodeGenerator::BuildErrorHandlerBlocks(const TranslationUnit &tu) {
        errorHandlerBlocks.clear();

        // ── Label index: maps each label name to its statement list and index within it ──
        // We use a struct so we can handle both module-level and in-procedure labels.
        struct LabelLoc {
            const std::vector<StmtPtr> *stmts;
            std::size_t index;
        };

        std::unordered_map<std::string, LabelLoc> labelIndex;

        // Helper: scan a statement list for LabelStmt entries.
        std::function<void(const std::vector<StmtPtr> &)> scanForLabels;
        scanForLabels = [&](const std::vector<StmtPtr> &stmts) {
            for (std::size_t i = 0; i < stmts.size(); ++i) {
                const StmtPtr &stmt = stmts[i];
                if (!stmt) {
                    continue;
                }
                if (auto *label = dynamic_cast<const LabelStmt *>(stmt.get())) {
                    // Module-level labels take priority; don't overwrite with a procedure-local label.
                    if (labelIndex.find(label->label) == labelIndex.end()) {
                        labelIndex[label->label] = {&stmts, i};
                    }
                }
            }
        };

        // Scan module-level first (highest priority for non-local handlers).
        scanForLabels(tu.statements);

        // Then scan inside every SUB/FUNCTION body for _LOCAL handler labels.
        for (const StmtPtr &topStmt : tu.statements) {
            if (!topStmt) {
                continue;
            }
            const std::vector<StmtPtr> *body = nullptr;
            if (auto *sub = dynamic_cast<const SubDefStmt *>(topStmt.get())) {
                if (sub->body) {
                    if (auto *blk = dynamic_cast<const BlockStmt *>(sub->body.get())) {
                        body = &blk->body;
                    }
                }
            } else if (auto *fn = dynamic_cast<const FunctionDefStmt *>(topStmt.get())) {
                if (fn->body) {
                    if (auto *blk = dynamic_cast<const BlockStmt *>(fn->body.get())) {
                        body = &blk->body;
                    }
                }
            }
            if (body) {
                scanForLabels(*body);
            }
        }

        for (const auto &entry : errorHandlerIds) {
            const std::string &labelName = entry.first;
            int32_t handlerId = entry.second;
            auto it = labelIndex.find(labelName);
            if (it == labelIndex.end()) {
                continue;
            }

            const std::vector<StmtPtr> &stmts = *it->second.stmts;
            std::size_t start = it->second.index + 1;
            std::vector<const Stmt *> block;
            for (std::size_t i = start; i < stmts.size(); ++i) {
                const StmtPtr &stmt = stmts[i];
                if (!stmt) {
                    continue;
                }
                if (dynamic_cast<const LabelStmt *>(stmt.get()) || dynamic_cast<const SubDefStmt *>(stmt.get()) ||
                    dynamic_cast<const FunctionDefStmt *>(stmt.get())) {
                    break;
                }
                block.push_back(stmt.get());
                if (dynamic_cast<const ResumeStmt *>(stmt.get())) {
                    break;
                }
            }

            if (!block.empty()) {
                errorHandlerBlocks[handlerId] = std::move(block);
            }
        }
    }

    // Recursively checks whether a procedure body (Stmt tree) contains any OnErrorStmt with isLocal=true.
    inline bool CodeGenerator::ProcBodyHasLocalError(const Stmt *body) const {
        if (!body) {
            return false;
        }
        if (auto *oe = dynamic_cast<const OnErrorStmt *>(body)) {
            return oe->isLocal;
        }
        if (auto *blk = dynamic_cast<const BlockStmt *>(body)) {
            for (const StmtPtr &s : blk->body) {
                if (s && ProcBodyHasLocalError(s.get())) {
                    return true;
                }
            }
            return false;
        }
        // Check any child statements (IF/WHILE/FOR/etc. bodies).
        if (auto *ifst = dynamic_cast<const IfStmt *>(body)) {
            for (const IfBranch &branch : ifst->branches) {
                if (ProcBodyHasLocalError(branch.body.get())) {
                    return true;
                }
            }
            return false;
        }
        if (auto *wh = dynamic_cast<const WhileStmt *>(body)) {
            return ProcBodyHasLocalError(wh->body.get());
        }
        if (auto *fl = dynamic_cast<const ForStmt *>(body)) {
            return ProcBodyHasLocalError(fl->body.get());
        }
        if (auto *dl = dynamic_cast<const DoLoopStmt *>(body)) {
            return ProcBodyHasLocalError(dl->body.get());
        }
        return false;
    }

    inline SourceLocation CodeGenerator::EffectiveLocation(const SourceLocation &loc) const {
        if (loc.file.empty()) {
            return SourceLocation{sourcePath, loc.line, loc.col};
        }
        return loc;
    }

    inline void CodeGenerator::EmitErrorHandlerThunks() {
        if (errorHandlerBlocks.empty()) {
            return;
        }

        std::vector<int32_t> ids;
        ids.reserve(errorHandlerBlocks.size());
        for (const auto &entry : errorHandlerBlocks) {
            ids.push_back(entry.first);
        }
        std::sort(ids.begin(), ids.end());

        for (int32_t id : ids) {
            EmitLine("static int32_t __qbc_error_handler_" + std::to_string(id) + "();");
        }
        EmitLine("");

        for (int32_t id : ids) {
            EmitLine("static int32_t __qbc_error_handler_" + std::to_string(id) + "() {");
            ++indentLevel;
            bool oldThunk = inErrorHandlerThunk;
            inErrorHandlerThunk = true;
            for (const Stmt *stmt : errorHandlerBlocks[id]) {
                if (stmt) {
                    GenStmt(*stmt);
                }
            }
            inErrorHandlerThunk = oldThunk;
            EmitLine("return 0;");
            --indentLevel;
            EmitLine("}");
            EmitLine("");
        }
    }

    inline void CodeGenerator::GenStmt(const Stmt &stmt) {
        // Only runtime-producing statements get a sequencing label and error-dispatch epilogue.
        // Compile-time-only statements (CONST, TYPE, metacommands, OPTION BASE) emit no C++ code
        // and must be excluded to avoid generating thousands of empty error-check blocks from
        // included header files.
        // BlockStmt is also excluded from line directives: it is a purely structural container
        // and each child handles its own #line through recursive GenStmt calls.
        const bool isCompileTimeOnly = dynamic_cast<const ConstStmt *>(&stmt) || dynamic_cast<const MetaStmt *>(&stmt) ||
                                       dynamic_cast<const OptionBaseStmt *>(&stmt) || dynamic_cast<const TypeDefStmt *>(&stmt) ||
                                       dynamic_cast<const DataStmt *>(&stmt) || dynamic_cast<const DefTypeStmt *>(&stmt) ||
                                       dynamic_cast<const DefSegStmt *>(&stmt) || dynamic_cast<const SharedStmt *>(&stmt);
        const bool isAssertNoop = dynamic_cast<const AssertStmt *>(&stmt) != nullptr && (!opts.metadata || !opts.metadata->assertsEnabled);
        const bool checkingEnabled = opts.metadata ? opts.metadata->CheckingAt(EffectiveLocation(stmt.location)) : true;
        const bool suppressLineDirective = isCompileTimeOnly || isAssertNoop || dynamic_cast<const BlockStmt *>(&stmt) != nullptr;
        if (!inErrorHandlerThunk && !suppressLineDirective) {
            EmitLineDirective(stmt.location);
        }

        int32_t stmtId = 0;
        if (!inErrorHandlerThunk && !isCompileTimeOnly && !isAssertNoop && !dynamic_cast<const BlockStmt *>(&stmt) &&
            !dynamic_cast<const SubDefStmt *>(&stmt) && !dynamic_cast<const FunctionDefStmt *>(&stmt) && !dynamic_cast<const LabelStmt *>(&stmt)) {
            stmtId = ++stmtIdCounter;
            EmitLine("QBC_STMT_LABEL(" + std::to_string(stmtId) + ");");
        }

        // When $ERRORLOCATION is enabled, update the current source line before each
        // runtime statement. This makes _ERRORLINE accurate even for errors that are
        // raised inside a statement and not caught until later.
        if (stmtId != 0 && opts.metadata && opts.metadata->errorLocationEnabled) {
            const std::string includedFile = stmt.location.file.empty() ? sourcePath : stmt.location.file;
            const int32_t sourceLine = stmt.location.line > 0 ? stmt.location.line : 0;
            EmitLine("QBX::Error::SetLineInfo(" + std::to_string(sourceLine) + ", \"" + EscapeCppStringLiteral(includedFile) + "\", \"" +
                     EscapeCppStringLiteral(sourcePath) + "\");");
        }

        // FOR loop: temporaries already emitted at function scope (two-pass).
        // Use pre-emitted step/limit vars and keep scope wrapper for label re-entry.
        if (auto *forStmt = dynamic_cast<const ForStmt *>(&stmt)) {
            VariableExpr loopVarExpr;
            loopVarExpr.location = forStmt->location;
            loopVarExpr.name = forStmt->var;

            // Since semantic analysis pops scopes after analysis, symbol lookup may not find
            // function-local variables. Prefer collected local variables from two-pass.
            TypeRef loopVarType = forStmt->varType ? *forStmt->varType : TypeRefValueFromSuffix(forStmt->var);
            std::string expectedLoopVar = MangleVar(forStmt->var, loopVarType);
            auto collectedIt = std::find_if(functionLocalVariables.begin(), functionLocalVariables.end(),
                                            [&](const LocalVarInfo &info) { return info.name == expectedLoopVar; });

            std::string loopVar;
            if (collectedIt != functionLocalVariables.end()) {
                loopVar = collectedIt->name;
            } else {
                // Try symbol lookup (works for module-level variables)
                Symbol *loopVarSymbol = symbols.Lookup(forStmt->var, SymbolKind::Variable);
                if (!loopVarSymbol && symbols.RootScope()) {
                    loopVarSymbol = symbols.RootScope()->LookupLocal(forStmt->var, SymbolKind::Variable);
                }
                if (loopVarSymbol && loopVarSymbol->type) {
                    loopVarExpr.type = loopVarSymbol->type;
                } else if (forStmt->varType) {
                    loopVarExpr.type = forStmt->varType;
                } else {
                    loopVarExpr.type = TypeRefFromSuffix(forStmt->var);
                    if (!loopVarExpr.type) {
                        loopVarExpr.type = BuiltinType::Single();
                    }
                }
                loopVar = GenVariable(loopVarExpr);
            }

            const std::string startExpr = forStmt->start ? GenExpr(*forStmt->start) : std::string("0");
            const std::string stepExpr = (forStmt->step.has_value() && forStmt->step.value()) ? GenExpr(*forStmt->step.value()) : std::string("1");

            // Find the pre-emitted temps by index (FOR loops visited in same order during collect + gen)
            int32_t localForIdx = forLoopGenIndex++;
            std::string stepVar, limitVar;
            if (localForIdx < static_cast<int32_t>(functionForLoopTemporaries.size())) {
                stepVar = functionForLoopTemporaries[localForIdx].stepVar;
                limitVar = functionForLoopTemporaries[localForIdx].limitVar;
            } else {
                // Fallback: emit temps inline (shouldn't happen with correct two-pass)
                const std::string suffix = std::to_string(++tempCounter);
                stepVar = "__for_step_" + suffix;
                limitVar = "__for_limit_" + suffix;
            }

            // Scope opened after label keeps temporaries re-enterable via indirect goto
            EmitLine("{");
            // Re-init temporaries each loop iteration (for error retry semantics)
            EmitLine(stepVar + " = " + stepExpr + ";");
            EmitLine(limitVar + " = " + GenExpr(*forStmt->limit) + ";");
            EmitLine("for (" + loopVar + " = " + startExpr + "; ((" + stepVar + " >= 0) ? (" + loopVar + " <= " + limitVar + ") : (" + loopVar +
                     " >= " + limitVar + ")); " + loopVar + " = static_cast<decltype(" + loopVar + ")>(" + loopVar + " + " + stepVar + ")) {");
            {
                IndentGuard loopGuard(*this);
                if (forStmt->body) {
                    if (auto *block = dynamic_cast<const BlockStmt *>(forStmt->body.get())) {
                        GenBlock(*block);
                    } else {
                        GenStmt(*forStmt->body);
                    }
                }
            }
            EmitLine("}"); // for body close
            EmitLine("}"); // scope close
        } else {
            if (auto *block = dynamic_cast<const BlockStmt *>(&stmt)) {
                GenBlock(*block);
            } else if (auto *dim = dynamic_cast<const DimStmt *>(&stmt)) {
                GenDim(*dim);
            } else if (dynamic_cast<const MetaStmt *>(&stmt)) {
                // Parsed metadata-style statements (for example _DEFINE) are no-ops.
            } else if (dynamic_cast<const OptionBaseStmt *>(&stmt)) {
                // OPTION BASE is compile-time only; semantic analysis consumes it.
            } else if (auto *defType = dynamic_cast<const DefTypeStmt *>(&stmt)) {
                (void)defType; // compile-time only
            } else if (dynamic_cast<const DefSegStmt *>(&stmt)) {
                // DEF SEG is a no-op in flat-memory environments.
            } else if (auto *cst = dynamic_cast<const ConstStmt *>(&stmt)) {
                GenConst(*cst);
            } else if (auto *print = dynamic_cast<const PrintStmt *>(&stmt)) {
                GenPrint(*print);
            } else if (auto *open = dynamic_cast<const OpenStmt *>(&stmt)) {
                GenOpen(*open);
            } else if (auto *close = dynamic_cast<const CloseStmt *>(&stmt)) {
                GenClose(*close);
            } else if (auto *input = dynamic_cast<const InputStmt *>(&stmt)) {
                GenInput(*input);
            } else if (auto *echo = dynamic_cast<const EchoStmt *>(&stmt)) {
                if (echo->value.has_value() && echo->value.value()) {
                    EmitLine("QBX::Console::Echo(" + GenExpr(*echo->value.value()) + ", true);");
                } else {
                    EmitLine("QBX::Console::Echo(QBX::DString(\"\"), true);");
                }
            } else if (auto *assign = dynamic_cast<const AssignStmt *>(&stmt)) {
                GenAssign(*assign);
            } else if (auto *ifStmt = dynamic_cast<const IfStmt *>(&stmt)) {
                GenIf(*ifStmt);
            } else if (auto *selectStmt = dynamic_cast<const SelectStmt *>(&stmt)) {
                GenSelect(*selectStmt);
            } else if (auto *doLoopStmt = dynamic_cast<const DoLoopStmt *>(&stmt)) {
                GenDoLoop(*doLoopStmt);
            } else if (auto *whileStmt = dynamic_cast<const WhileStmt *>(&stmt)) {
                GenWhile(*whileStmt);
            } else if (auto *lineStmt = dynamic_cast<const LineStmt *>(&stmt)) {
                GenLine(*lineStmt);
            } else if (auto *circleStmt = dynamic_cast<const CircleStmt *>(&stmt)) {
                GenCircle(*circleStmt);
            } else if (auto *paintStmt = dynamic_cast<const PaintStmt *>(&stmt)) {
                GenPaint(*paintStmt);
            } else if (auto *psetStmt = dynamic_cast<const PsetStmt *>(&stmt)) {
                GenPset(*psetStmt);
            } else if (auto *call = dynamic_cast<const CallStmt *>(&stmt)) {
                GenCallStmt(*call);
            } else if (auto *eraseStmt = dynamic_cast<const EraseStmt *>(&stmt)) {
                GenErase(*eraseStmt);
            } else if (auto *label = dynamic_cast<const LabelStmt *>(&stmt)) {
                GenLabel(*label);
            } else if (auto *gt = dynamic_cast<const GotoStmt *>(&stmt)) {
                GenGoto(*gt);
            } else if (auto *ogt = dynamic_cast<const OnGotoStmt *>(&stmt)) {
                GenOnGoto(*ogt);
            } else if (auto *timer = dynamic_cast<const TimerStmt *>(&stmt)) {
                GenTimer(*timer);
            } else if (auto *oe = dynamic_cast<const OnErrorStmt *>(&stmt)) {
                GenOnError(*oe);
            } else if (auto *res = dynamic_cast<const ResumeStmt *>(&stmt)) {
                GenResume(*res);
            } else if (auto *err = dynamic_cast<const ErrorStmt *>(&stmt)) {
                GenError(*err);
            } else if (auto *assertStmt = dynamic_cast<const AssertStmt *>(&stmt)) {
                GenAssert(*assertStmt);
            } else if (auto *sub = dynamic_cast<const SubDefStmt *>(&stmt)) {
                GenSubDef(*sub);
            } else if (auto *func = dynamic_cast<const FunctionDefStmt *>(&stmt)) {
                GenFunctionDef(*func);
            } else if (dynamic_cast<const SystemStmt *>(&stmt) || dynamic_cast<const EndStmt *>(&stmt)) {
                EmitLine("QBX::System::End();");
            } else if (auto *ex = dynamic_cast<const ExitStmt *>(&stmt)) {
                GenExit(*ex);
            } else if (auto *read = dynamic_cast<const ReadStmt *>(&stmt)) {
                GenRead(*read);
            } else if (auto *restore = dynamic_cast<const RestoreStmt *>(&stmt)) {
                GenRestore(*restore);
            } else if (auto *sharedStmt = dynamic_cast<const SharedStmt *>(&stmt)) {
                (void)sharedStmt; // compile-time declaration only
            } else if (auto *swapStmt = dynamic_cast<const SwapStmt *>(&stmt)) {
                GenSwap(*swapStmt);
            }
        }

        if (!inErrorHandlerThunk && stmtId != 0 && checkingEnabled && !dynamic_cast<const OnErrorStmt *>(&stmt) && !dynamic_cast<const ResumeStmt *>(&stmt) &&
            !dynamic_cast<const ForStmt *>(&stmt)) {
            std::string includedFile = stmt.location.file.empty() ? sourcePath : stmt.location.file;
            int32_t sourceLine = stmt.location.line > 0 ? stmt.location.line : 0;
            EmitLine("QBC_ERROR_CHECK(" + std::to_string(stmtId) + ", " + std::to_string(sourceLine) + ", \"" + EscapeCppStringLiteral(includedFile) +
                     "\", \"" + EscapeCppStringLiteral(sourcePath) + "\", " + currentDispatchFn + ");");
        }
    }

    inline void CodeGenerator::GenBlock(const BlockStmt &block) {
        for (const StmtPtr &stmt : block.body) {
            if (stmt) {
                GenStmt(*stmt);
            }
        }
    }

    inline void CodeGenerator::GenAssign(const AssignStmt &assign) {
        if (auto *call = dynamic_cast<const CallExpr *>(assign.lvalue.get())) {
            std::string upper = QBX::String::ToUpper(call->name);

            if (upper == Keyword::K_MID_DOLLAR && call->args.size() >= 2 && call->args[0] && call->args[1] && assign.rvalue) {
                std::string target = GenExpr(*call->args[0]);
                std::string startExpr = "static_cast<int64_t>(" + GenExpr(*call->args[1]) + ")";
                std::string valueExpr = GenExpr(*assign.rvalue);
                std::string lenExpr;
                if (call->args.size() >= 3 && call->args[2]) {
                    lenExpr = "static_cast<int64_t>(" + GenExpr(*call->args[2]) + ")";
                } else {
                    lenExpr = "static_cast<int64_t>(" + valueExpr + ".Length())";
                }

                std::string srcName = "__qbc_mid_src_" + std::to_string(++tempCounter);
                std::string valName = "__qbc_mid_val_" + std::to_string(++tempCounter);
                std::string startName = "__qbc_mid_start_" + std::to_string(++tempCounter);
                std::string lenName = "__qbc_mid_len_" + std::to_string(++tempCounter);

                EmitLine("{");
                {
                    IndentGuard guard(*this);
                    EmitLine("QBX::DString " + srcName + " = " + target + ";");
                    EmitLine("QBX::DString " + valName + " = " + valueExpr + ";");
                    EmitLine("int64_t " + startName + " = " + startExpr + ";");
                    EmitLine("if (" + startName + " < 1) " + startName + " = 1;");
                    EmitLine("int64_t " + lenName + " = " + lenExpr + ";");
                    EmitLine("if (" + lenName + " < 0) " + lenName + " = 0;");
                    EmitLine(target + " = QBX::DString::Left(" + srcName + ", " + startName + " - 1) + QBX::DString::Left(" + valName + ", " + lenName +
                             ") + "
                             "QBX::DString::Mid(" +
                             srcName + ", " + startName + " + " + lenName + ");");
                }
                EmitLine("}");
                return;
            }
        }

        std::string lvalue = GenExpr(*assign.lvalue);
        std::string rvalue = GenExpr(*assign.rvalue);
        EmitLine(lvalue + " = " + rvalue + ";");
    }

    inline void CodeGenerator::GenDim(const DimStmt &dim) {
        for (const DimDecl &decl : dim.decls) {
            // Member-array REDIM (e.g. `REDIM item(0).Values(0 To 3)`):
            // Without _PRESERVE: zero-fill the fixed member array.
            // With _PRESERVE: no-op (data is retained in-place).
            if (decl.memberObject) {
                if (!dim.isPreserve) {
                    std::string objExpr = GenExpr(*decl.memberObject);
                    const TypeRef *memberType = &decl.type;
                    if (decl.memberObject->type) {
                        const TypeRef *parentType = decl.memberObject->type.get();
                        if (parentType->IsArray() && parentType->elementType) {
                            parentType = parentType->elementType.get();
                        }
                        if (parentType->IsUserType()) {
                            const UserTypeInfo *udti = types.FindUserType(parentType->userTypeName);
                            if (udti) {
                                if (const UserTypeField *fld = udti->FindField(decl.name)) {
                                    memberType = fld->type.get();
                                }
                            }
                        }
                    }
                    EmitLine(objExpr + "." + decl.name + " = " + memberType->CppTypeName() + "{};");
                }
                // With _PRESERVE: fixed member array data is already preserved.
                continue;
            }

            SymbolKind declKind = decl.dimensions.empty() ? SymbolKind::Variable : SymbolKind::Array;
            Symbol *declSymbol = symbols.Lookup(decl.name, declKind);
            if (!declSymbol && symbols.RootScope()) {
                declSymbol = symbols.RootScope()->LookupLocal(decl.name, declKind);
            }

            // Compute array size as a C++ string expression.
            // For constant bounds, returns a literal integer string.
            // For variable bounds, returns a runtime expression.
            auto sizeStrExpr = [&](const std::vector<DimDecl::DimSpec> &specs) -> std::string {
                if (specs.empty()) {
                    return "0";
                }
                // Helper: try to evaluate a bound expression as a compile-time integer.
                auto tryLiteral = [](const Expr *e, int64_t &out) -> bool {
                    if (!e) {
                        return false;
                    }
                    if (auto *lit = dynamic_cast<const IntLiteralExpr *>(e)) {
                        out = lit->value;
                        return true;
                    }
                    if (auto *un = dynamic_cast<const UnaryExpr *>(e)) {
                        if (un->op == TokenKind::Minus && un->operand) {
                            if (auto *lit2 = dynamic_cast<const IntLiteralExpr *>(un->operand.get())) {
                                out = -lit2->value;
                                return true;
                            }
                        }
                    }
                    return false;
                };

                bool allConstant = true;
                int64_t constantProduct = 1;
                std::string runtimeExpr;

                for (std::size_t specIdx = 0; specIdx < specs.size(); ++specIdx) {
                    const DimDecl::DimSpec &spec = specs[specIdx];
                    if (spec.unspecified) {
                        allConstant = false;
                        if (runtimeExpr.empty()) {
                            runtimeExpr = "0LL";
                        } else {
                            runtimeExpr = "(" + runtimeExpr + " * 0LL)";
                        }
                        continue;
                    }
                    // Default lower bound: from symbol type if available (respects OPTION BASE).
                    int64_t lowerVal =
                        (declSymbol && declSymbol->type && specIdx < declSymbol->type->dimensions.size()) ? declSymbol->type->dimensions[specIdx].lower : 0LL;
                    int64_t upperVal = 0;
                    bool lowerConst = true;
                    bool upperConst = false;
                    std::string lowerStr;
                    std::string upperStr;

                    if (spec.lower.has_value() && spec.lower.value()) {
                        lowerConst = tryLiteral(spec.lower.value().get(), lowerVal);
                        if (!lowerConst) {
                            lowerStr = "static_cast<int64_t>(" + GenExpr(*spec.lower.value()) + ")";
                        }
                    }
                    if (spec.upper) {
                        upperConst = tryLiteral(spec.upper.get(), upperVal);
                        if (!upperConst) {
                            upperStr = "static_cast<int64_t>(" + GenExpr(*spec.upper) + ")";
                        }
                    } else {
                        upperConst = true;
                        upperVal = 0;
                    }

                    if (lowerConst && upperConst) {
                        int64_t len = upperVal - lowerVal + 1;
                        if (len < 0) {
                            len = 0;
                        }
                        constantProduct *= len;
                    } else {
                        allConstant = false;
                        if (lowerStr.empty()) {
                            lowerStr = std::to_string(lowerVal);
                        }
                        if (upperStr.empty()) {
                            upperStr = std::to_string(upperVal);
                        }
                        std::string dimSize = "([&]() -> int64_t { int64_t __d = " + upperStr + " - " + lowerStr +
                                              " + 1; if (__d < 0) { QBX::Error::Raise(QBX::Error::Code::IllegalFunctionCall); return 0LL; } return __d; }())";
                        if (runtimeExpr.empty()) {
                            runtimeExpr = dimSize;
                        } else {
                            runtimeExpr = "(" + runtimeExpr + " * " + dimSize + ")";
                        }
                    }
                }

                if (allConstant) {
                    return std::to_string(constantProduct);
                }
                // Mix of constant and runtime: incorporate the constant factor.
                if (constantProduct != 1) {
                    runtimeExpr = "(" + std::to_string(constantProduct) + " * " + runtimeExpr + ")";
                }
                return runtimeExpr;
            };

            // Compute per-dimension lower-bound and size expressions for runtime tracking.
            auto dimLbExpr = [&](std::size_t d) -> std::string {
                if (d >= decl.dimensions.size()) {
                    return "0LL";
                }
                const DimDecl::DimSpec &spec = decl.dimensions[d];
                if (spec.unspecified) {
                    if (declSymbol && declSymbol->type && d < declSymbol->type->dimensions.size()) {
                        return std::to_string(declSymbol->type->dimensions[d].lower) + "LL";
                    }
                    if (decl.resolvedType && d < decl.resolvedType->dimensions.size()) {
                        return std::to_string(decl.resolvedType->dimensions[d].lower) + "LL";
                    }
                    return "0LL";
                }
                if (spec.lower.has_value() && spec.lower.value()) {
                    return "static_cast<int64_t>(" + GenExpr(*spec.lower.value()) + ")";
                }
                // No explicit lower: use the semantic-resolved lower bound from the symbol type.
                // This captures OPTION BASE 1 and other compiler-applied defaults.
                if (declSymbol && declSymbol->type && d < declSymbol->type->dimensions.size()) {
                    return std::to_string(declSymbol->type->dimensions[d].lower) + "LL";
                }
                if (decl.resolvedType && d < decl.resolvedType->dimensions.size()) {
                    return std::to_string(decl.resolvedType->dimensions[d].lower) + "LL";
                }
                return "0LL";
            };
            auto dimSzExpr = [&](std::size_t d) -> std::string {
                if (d >= decl.dimensions.size()) {
                    return "0LL";
                }
                const DimDecl::DimSpec &spec = decl.dimensions[d];
                if (spec.unspecified) {
                    return "0LL";
                }
                std::string lb = dimLbExpr(d);
                std::string ub = spec.upper ? ("static_cast<int64_t>(" + GenExpr(*spec.upper) + ")") : "0LL";
                return "([&]() -> int64_t { int64_t __s = " + ub + " - " + lb +
                       " + 1; if (__s < 0) { QBX::Error::Raise(QBX::Error::Code::IllegalFunctionCall); return 0LL; } return __s; }())";
            };
            auto emitLbSzUpdates = [&](const std::string &arrVar, std::size_t ndim) {
                for (std::size_t d = 0; d < ndim; ++d) {
                    EmitLine(arrVar + "__lb_" + std::to_string(d) + " = " + dimLbExpr(d) + ";");
                    EmitLine(arrVar + "__sz_" + std::to_string(d) + " = " + dimSzExpr(d) + ";");
                }
            };

            TypeRef declaredType = decl.type.kind == TypeRef::Kind::Unknown ? *BuiltinType::Single() : decl.type;
            TypeRef storageType = (declSymbol && declSymbol->type) ? *declSymbol->type : (decl.resolvedType ? *decl.resolvedType : declaredType);
            TypeRef elementType = (storageType.IsArray() && storageType.elementType) ? *storageType.elementType : declaredType;
            std::string tempName = MangleVar(decl.name, storageType);
            auto localIt =
                std::find_if(functionLocalVariables.begin(), functionLocalVariables.end(), [&](const LocalVarInfo &info) { return info.name == tempName; });
            bool isCollectedLocalVar = localIt != functionLocalVariables.end();
            bool isParam = isCollectedLocalVar && localIt->isParam;
            bool isGlobalVar = declSymbol && symbols.RootScope() && symbols.RootScope()->LookupLocal(CanonicalSymbolName(decl.name)) == declSymbol;
            if (!isCollectedLocalVar && !isGlobalVar) {
                if (decl.dimensions.empty()) {
                    EmitLine(elementType.CppTypeName() + " " + tempName + "{};");
                } else {
                    // Check if this is a fixed-size array
                    bool isFixed = storageType.IsFixedArray();

                    if (isFixed) {
                        // Fixed-size array: emit std::array with compile-time size
                        // CppTypeName() now generates nested std::array syntax
                        EmitLine(storageType.CppTypeName() + " " + tempName + "{};");
                        // No companion variables for fixed arrays
                    } else {
                        // Dynamic array: emit std::vector with runtime size
                        std::string sizeStr = sizeStrExpr(decl.dimensions);
                        EmitLine("std::vector<" + elementType.CppTypeName() + "> " + tempName + "(" + sizeStr + ");");
                        // Declare companion lb/sz vars for local arrays (for REDIM support)
                        const std::size_t ndim = decl.dimensions.size();
                        for (std::size_t d = 0; d < ndim; ++d) {
                            EmitLine("int64_t " + tempName + "__lb_" + std::to_string(d) + " = 0LL;");
                            EmitLine("int64_t " + tempName + "__sz_" + std::to_string(d) + " = 0LL;");
                        }
                    }
                }
            }

            if (decl.initializer.has_value() && decl.initializer.value()) {
                EmitLine(tempName + " = " + GenExpr(*decl.initializer.value()) + ";");
            } else if (!decl.dimensions.empty()) {
                // These code paths only apply to dynamic arrays (fixed arrays are already initialized)
                bool isFixed = storageType.IsFixedArray();
                if (!isFixed) {
                    // Dynamic array initialization and REDIM handling
                    std::string sizeStr = sizeStrExpr(decl.dimensions);
                    const std::size_t ndim = decl.dimensions.size();
                    if (!isParam) {
                        if (dim.isRedim && dim.isPreserve) {
                            if (ndim > 1) {
                                // Multi-dimensional PRESERVE/RETAIN must remap old and new row-major
                                // strides explicitly; vector::resize would preserve flat positions.
                                const std::size_t lastDim = ndim - 1;
                                EmitLine("{");
                                ++indentLevel;
                                EmitLine("auto __ret_old = std::move(" + tempName + ");");
                                // Snapshot old lower bounds and sizes before updating.
                                for (std::size_t d = 0; d < ndim; ++d) {
                                    std::string dd = std::to_string(d);
                                    EmitLine("int64_t __ret_ol" + dd + " = " + tempName + "__lb_" + dd + ";");
                                    EmitLine("int64_t __ret_os" + dd + " = " + tempName + "__sz_" + dd + ";");
                                }
                                // Create new array and update companion lb/sz vars.
                                EmitLine(tempName + ".assign(static_cast<std::size_t>(" + sizeStr + "), " + DefaultValueExpr(elementType) + ");");
                                emitLbSzUpdates(tempName, ndim);
                                // Compute absolute-index overlap bounds per dimension.
                                for (std::size_t d = 0; d < ndim; ++d) {
                                    std::string dd = std::to_string(d);
                                    if (!dim.isRetain && d == lastDim) {
                                        EmitLine("int64_t __ret_lo" + dd + " = 0LL;");
                                        EmitLine("int64_t __ret_hi" + dd + " = std::min(__ret_os" + dd + ", " + tempName + "__sz_" + dd + ") - 1LL;");
                                    } else {
                                        EmitLine("int64_t __ret_lo" + dd + " = std::max(__ret_ol" + dd + ", " + tempName + "__lb_" + dd + ");");
                                        EmitLine("int64_t __ret_hi" + dd + " = std::min(__ret_ol" + dd + " + __ret_os" + dd + " - 1LL, " + tempName + "__lb_" +
                                                 dd + " + " + tempName + "__sz_" + dd + " - 1LL);");
                                    }
                                }
                                // Nested loops over absolute indices in the overlap region.
                                for (std::size_t d = 0; d < ndim; ++d) {
                                    std::string dd = std::to_string(d);
                                    EmitLine("for (int64_t __r" + dd + " = __ret_lo" + dd + "; __r" + dd + " <= __ret_hi" + dd + "; ++__r" + dd + ") {");
                                    ++indentLevel;
                                }
                                // Compute old and new flat indices from absolute indices.
                                std::string oldFlat, newFlat;
                                for (std::size_t d = 0; d < ndim; ++d) {
                                    std::string dd = std::to_string(d);
                                    // Strides for old and new: product of sizes of subsequent dimensions.
                                    std::string oStride, nStride;
                                    for (std::size_t j = d + 1; j < ndim; ++j) {
                                        std::string jj = std::to_string(j);
                                        oStride = oStride.empty() ? ("__ret_os" + jj) : ("(" + oStride + " * __ret_os" + jj + ")");
                                        nStride = nStride.empty() ? (tempName + "__sz_" + jj) : ("(" + nStride + " * " + tempName + "__sz_" + jj + ")");
                                    }
                                    std::string oDim = (!dim.isRetain && d == lastDim) ? ("__r" + dd) : ("(__r" + dd + " - __ret_ol" + dd + ")");
                                    std::string nDim = (!dim.isRetain && d == lastDim) ? ("__r" + dd) : ("(__r" + dd + " - " + tempName + "__lb_" + dd + ")");
                                    std::string oTerm = oStride.empty() ? oDim : (oDim + " * " + oStride);
                                    std::string nTerm = nStride.empty() ? nDim : (nDim + " * " + nStride);
                                    oldFlat = oldFlat.empty() ? oTerm : ("(" + oldFlat + " + " + oTerm + ")");
                                    newFlat = newFlat.empty() ? nTerm : ("(" + newFlat + " + " + nTerm + ")");
                                }
                                EmitLine(tempName + "[static_cast<std::size_t>(" + newFlat + ")] = __ret_old[static_cast<std::size_t>(" + oldFlat + ")];");
                                for (std::size_t d = 0; d < ndim; ++d) {
                                    --indentLevel;
                                    EmitLine("}");
                                }
                                --indentLevel;
                                EmitLine("}");
                            } else {
                                // PRESERVE or 1D RETAIN: simple resize (elements at same flat position preserved).
                                EmitLine(tempName + ".resize(static_cast<std::size_t>(" + sizeStr + "), " + DefaultValueExpr(elementType) + ");");
                                emitLbSzUpdates(tempName, ndim);
                            }
                        } else {
                            EmitLine(tempName + ".assign(static_cast<std::size_t>(" + sizeStr + "), " + DefaultValueExpr(elementType) + ");");
                            emitLbSzUpdates(tempName, ndim);
                        }
                    } else {
                        // Open array parameter: cannot resize the underlying span, but update bound companions.
                        emitLbSzUpdates(tempName, ndim);
                    }
                }
            }
        }
    }

    inline void CodeGenerator::GenConst(const ConstStmt &cst) {
        if (!cst.value || constInlineScopes.empty()) {
            return;
        }

        std::string value;
        Symbol *symbol = symbols.Lookup(cst.name, SymbolKind::Constant);
        if (!symbol && symbols.RootScope()) {
            symbol = symbols.RootScope()->LookupLocal(cst.name, SymbolKind::Constant);
        }

        if (symbol) {
            const TypeRef &type = symbol->type ? *symbol->type : *BuiltinType::Single();
            if (symbol->constIsStr || type.IsString()) {
                value = "QBX::DString(\"" + EscapeCppStringLiteral(symbol->constStr) + "\")";
            } else if (symbol->constIsFloat || type.kind == TypeRef::Kind::Single || type.kind == TypeRef::Kind::Double || type.kind == TypeRef::Kind::Float) {
                std::ostringstream ss;
                ss.precision(std::numeric_limits<long double>::max_digits10);
                ss << symbol->constFloat;
                value = "static_cast<" + type.CppTypeName() + ">(" + ss.str() + ")";
            } else if (type.IsUnsigned()) {
                std::ostringstream ss;
                ss << "static_cast<" << type.CppTypeName() << ">(0x" << std::hex << std::uppercase << static_cast<uint64_t>(symbol->constInt) << "ULL)";
                value = ss.str();
            } else if (symbol->constInt == std::numeric_limits<int64_t>::min()) {
                value = "static_cast<" + type.CppTypeName() + ">(0x8000000000000000ULL)";
            } else {
                value = "static_cast<" + type.CppTypeName() + ">(" + std::to_string(symbol->constInt) + "LL)";
            }
        } else {
            TypeRef type = cst.value->type ? *cst.value->type : *BuiltinType::Single();
            if (cst.declaredType.has_value()) {
                type = cst.declaredType.value();
            }

            std::string expr = GenExpr(*cst.value);
            if (type.IsString()) {
                value = expr;
            } else {
                value = "static_cast<" + type.CppTypeName() + ">(" + expr + ")";
            }
        }

        constInlineScopes.back()[CanonicalConstName(cst.name)] = value;
    }

    inline void CodeGenerator::GenIf(const IfStmt &ifStmt) {
        if (ifStmt.branches.empty()) {
            return;
        }

        bool emittedAnyConditional = false;
        for (const IfBranch &branch : ifStmt.branches) {
            if (branch.condition) {
                const std::string keyword = emittedAnyConditional ? "else if" : "if";
                EmitLine(keyword + " (" + GenExpr(*branch.condition) + ") {");
                {
                    IndentGuard guard(*this);
                    if (branch.body) {
                        if (auto *block = dynamic_cast<const BlockStmt *>(branch.body.get())) {
                            GenBlock(*block);
                        } else {
                            GenStmt(*branch.body);
                        }
                    }
                }
                EmitLine("}");
                emittedAnyConditional = true;
            } else {
                EmitLine("else {");
                {
                    IndentGuard guard(*this);
                    if (branch.body) {
                        if (auto *block = dynamic_cast<const BlockStmt *>(branch.body.get())) {
                            GenBlock(*block);
                        } else {
                            GenStmt(*branch.body);
                        }
                    }
                }
                EmitLine("}");
            }
        }
    }

    inline void CodeGenerator::GenSelect(const SelectStmt &sel) {
        int32_t currentSelectIdx = currentProcSelectGenIndex++;
        std::string testVar, matchedVar;
        if (currentSelectIdx < static_cast<int32_t>(functionSelectCaseTemporaries.size())) {
            testVar = functionSelectCaseTemporaries[currentSelectIdx].testVar;
            matchedVar = functionSelectCaseTemporaries[currentSelectIdx].matchedVar;
        } else {
            const std::string suffix = std::to_string(++tempCounter);
            testVar = "__select_value_" + suffix;
            matchedVar = "__select_matched_" + suffix;
        }

        EmitLine("{");
        {
            IndentGuard guard(*this);
            if (currentSelectIdx >= static_cast<int32_t>(functionSelectCaseTemporaries.size())) {
                EmitLine("const auto " + testVar + " = " + GenExpr(*sel.testExpr) + ";");
                EmitLine("bool " + matchedVar + " = false;");
            } else {
                EmitLine(testVar + " = " + GenExpr(*sel.testExpr) + ";");
                EmitLine(matchedVar + " = false;");
            }

            auto opText = [](TokenKind op) -> const char * {
                switch (op) {
                case TokenKind::Eq:
                    return "==";
                case TokenKind::NotEq:
                    return "!=";
                case TokenKind::Lt:
                    return "<";
                case TokenKind::LtEq:
                    return "<=";
                case TokenKind::Gt:
                    return ">";
                case TokenKind::GtEq:
                    return ">=";
                default:
                    return "==";
                }
            };

            for (const CaseClause &clause : sel.cases) {
                std::string cond;
                if (clause.ranges.empty()) {
                    cond = "!" + matchedVar;
                } else {
                    for (size_t i = 0; i < clause.ranges.size(); ++i) {
                        const CaseClause::Range &range = clause.ranges[i];
                        std::string rangeCond;
                        if (range.isIs) {
                            rangeCond = "(" + testVar + " " + std::string(opText(range.isOp)) + " " + GenExpr(*range.low) + ")";
                        } else if (range.high.has_value() && range.high.value()) {
                            rangeCond = "((" + testVar + " >= " + GenExpr(*range.low) + ") && (" + testVar + " <= " + GenExpr(*range.high.value()) + "))";
                        } else {
                            rangeCond = "(" + testVar + " == " + GenExpr(*range.low) + ")";
                        }

                        if (i == 0) {
                            cond = rangeCond;
                        } else {
                            cond += " || " + rangeCond;
                        }
                    }
                    cond = "(!" + matchedVar + " && (" + cond + "))";
                }

                EmitLine("if (" + cond + ") {");
                {
                    IndentGuard clauseGuard(*this);
                    EmitLine(matchedVar + " = true;");
                    if (clause.body) {
                        if (auto *block = dynamic_cast<const BlockStmt *>(clause.body.get())) {
                            GenBlock(*block);
                        } else {
                            GenStmt(*clause.body);
                        }
                    }
                }
                EmitLine("}");
            }
        }
        EmitLine("}");
    }

    inline void CodeGenerator::GenFor(const ForStmt &forStmt) {
        // Find the collected local variable to get the correct mangled name
        TypeRef loopVarType = forStmt.varType ? *forStmt.varType : TypeRefValueFromSuffix(forStmt.var);
        std::string expectedLoopVar = MangleVar(forStmt.var, loopVarType);
        auto varIt =
            std::find_if(functionLocalVariables.begin(), functionLocalVariables.end(), [&](const LocalVarInfo &info) { return info.name == expectedLoopVar; });

        VariableExpr loopVarExpr;
        loopVarExpr.location = forStmt.location;
        loopVarExpr.name = forStmt.var;

        std::string loopVar;
        if (varIt != functionLocalVariables.end()) {
            loopVar = varIt->name;
        } else {
            Symbol *loopVarSymbol = symbols.Lookup(forStmt.var, SymbolKind::Variable);
            if (!loopVarSymbol && symbols.RootScope()) {
                loopVarSymbol = symbols.RootScope()->LookupLocal(forStmt.var, SymbolKind::Variable);
            }
            if (loopVarSymbol && loopVarSymbol->type) {
                loopVarExpr.type = loopVarSymbol->type;
            } else {
                loopVarExpr.type = TypeRefFromSuffix(forStmt.var);
                if (!loopVarExpr.type) {
                    loopVarExpr.type = BuiltinType::Single();
                }
            }
            if (loopVarSymbol) {
                loopVar = MangleVar(loopVarSymbol->name, loopVarSymbol->type ? *loopVarSymbol->type : *BuiltinType::Single());
            } else {
                loopVar = GenVariable(loopVarExpr);
            }
        }

        const std::string startExpr = forStmt.start ? GenExpr(*forStmt.start) : std::string("0");
        const std::string limitExpr = forStmt.limit ? GenExpr(*forStmt.limit) : std::string("0");
        const std::string stepExpr = (forStmt.step.has_value() && forStmt.step.value()) ? GenExpr(*forStmt.step.value()) : std::string("1");

        const std::string suffix = std::to_string(++tempCounter);
        const std::string stepVar = "__for_step_" + suffix;
        const std::string limitVar = "__for_limit_" + suffix;

        EmitLine("const auto " + stepVar + " = " + stepExpr + ";");
        EmitLine("const auto " + limitVar + " = " + limitExpr + ";");

        EmitLine("for (" + loopVar + " = " + startExpr + "; ((" + stepVar + " >= 0) ? (" + loopVar + " <= " + limitVar + ") : (" + loopVar + " >= " + limitVar +
                 ")); " + loopVar + " = static_cast<decltype(" + loopVar + ")>(" + loopVar + " + " + stepVar + ")) {");
        {
            IndentGuard loopGuard(*this);
            if (forStmt.body) {
                if (auto *block = dynamic_cast<const BlockStmt *>(forStmt.body.get())) {
                    GenBlock(*block);
                } else {
                    GenStmt(*forStmt.body);
                }
            }
        }
        EmitLine("}");
    }

    inline void CodeGenerator::GenDoLoop(const DoLoopStmt &doLoop) {
        EmitLine("while (true) {");
        {
            IndentGuard guard(*this);
            if (doLoop.preCondition.has_value() && doLoop.preCondition.value()) {
                const std::string cond = GenExpr(*doLoop.preCondition.value());
                if (doLoop.preIsWhile) {
                    EmitLine("if (!(" + cond + ")) break;");
                } else {
                    EmitLine("if (" + cond + ") break;");
                }
            }

            if (doLoop.body) {
                if (auto *block = dynamic_cast<const BlockStmt *>(doLoop.body.get())) {
                    GenBlock(*block);
                } else {
                    GenStmt(*doLoop.body);
                }
            }

            if (doLoop.postCondition.has_value() && doLoop.postCondition.value()) {
                const std::string cond = GenExpr(*doLoop.postCondition.value());
                if (doLoop.postIsWhile) {
                    EmitLine("if (!(" + cond + ")) break;");
                } else {
                    EmitLine("if (" + cond + ") break;");
                }
            }
        }
        EmitLine("}");
    }

    inline void CodeGenerator::GenWhile(const WhileStmt &whl) {
        const std::string cond = whl.condition ? GenExpr(*whl.condition) : std::string("false");
        EmitLine("while (" + cond + ") {");
        {
            IndentGuard guard(*this);
            if (whl.body) {
                if (auto *block = dynamic_cast<const BlockStmt *>(whl.body.get())) {
                    GenBlock(*block);
                } else {
                    GenStmt(*whl.body);
                }
            }
        }
        EmitLine("}");
    }

    inline void CodeGenerator::GenSubDef(const SubDefStmt &sub) {
        std::string subName = MangleSub(sub.name);

        std::ostringstream signature;
        for (size_t i = 0; i < sub.params.size(); ++i) {
            const ParamDecl &param = sub.params[i];
            TypeRef paramType = param.type.kind == TypeRef::Kind::Unknown ? TypeRefValueFromSuffix(param.name) : param.type;
            if (i) {
                signature << ", ";
            }
            signature << EmitParamType(paramType, param.isArray, param.byVal, param.isConst);
            signature << MangleVar(param.name, paramType);
        }

        EmitErrorDispatchFunction(subName);
        currentDispatchFn = DispatchFunctionName(subName);
        EmitLine("void " + subName + "(" + signature.str() + ") {");
        ++indentLevel;
        stmtIdCounter = 0;
        localErrGuardEmittedInProc = false;
        EmitLine("QBC_RESUME_VARS();");
        if (ProcBodyHasLocalError(sub.body.get())) {
            EmitLine("QBX::LocalErrorScope __qbc_local_err_guard_" + std::to_string(++localErrGuardCounter) + "{};");
            localErrGuardEmittedInProc = true;
        }

        // Two-pass: collect all FOR-loop temporaries, local variables, and select-case temps first, emit at function scope before any labels
        // This avoids clang's indirect-goto static analysis complaining about jumps past init.
        functionForLoopTemporaries.clear();
        currentProcForTempCount = 0;
        forLoopGenIndex = 0;
        functionLocalVariables.clear();
        functionSelectCaseTemporaries.clear();
        currentProcSelectGenIndex = 0;
        currentProcParamNames.clear();
        // Add function parameters to collected variables so GenVariable can find them
        for (const ParamDecl &param : sub.params) {
            TypeRef paramType = param.type.kind == TypeRef::Kind::Unknown ? TypeRefValueFromSuffix(param.name) : param.type;
            std::string mangled = MangleVar(param.name, paramType);
            currentProcParamNames.insert(CanonicalSymbolName(param.name));
            if (std::none_of(functionLocalVariables.begin(), functionLocalVariables.end(), [&](const LocalVarInfo &info) { return info.name == mangled; })) {
                LocalVarInfo info;
                info.name = mangled;
                info.baseName = CanonicalSymbolName(param.name);
                info.type = paramType.CppTypeName();
                info.typeRef = types.Intern(paramType);
                info.isParam = true;
                info.isFixedArray = paramType.IsFixedArray();
                if (paramType.IsArray() && !info.isFixedArray) {
                    // Dynamic array parameters may be indexed with any number of dimensions
                    // inside the procedure; reserve companion bounds for up to 4 dimensions.
                    std::size_t ndims = paramType.dimensions.empty() ? 4 : paramType.dimensions.size();
                    for (std::size_t d = 0; d < ndims; ++d) {
                        info.companionVars.push_back({mangled + "__lb_" + std::to_string(d), "0LL"});
                        info.companionVars.push_back({mangled + "__sz_" + std::to_string(d), mangled + ".size()"});
                    }
                }
                functionLocalVariables.push_back(info);
            }
        }
        if (sub.body) {
            CollectForLoopTemperies(*sub.body);
            CollectLocalVariables(*sub.body);
            CollectSelectCaseTemps(*sub.body);
        }
        EmitForLoopTempPrologue();
        EmitLocalVariablePrologue();
        EmitSelectCaseTempPrologue();
        EmitLine("if (false) goto __qbc_resume_dispatch;");

        symbols.PushScope(sub.name);
        for (const ParamDecl &param : sub.params) {
            TypeRef paramType = param.type.kind == TypeRef::Kind::Unknown ? TypeRefValueFromSuffix(param.name) : param.type;
            std::shared_ptr<TypeRef> pType = types.Intern(paramType);
            Symbol paramSym(pType->IsArray() ? SymbolKind::Array : SymbolKind::Variable, param.name, pType, sub.location);
            paramSym.isDynamic = pType->dynamicArray;
            paramSym.isStatic = !pType->dynamicArray;
            paramSym.isConst = param.isConst;
            symbols.Declare(std::move(paramSym));
        }
        subStack.push_back(&sub);
        constInlineScopes.push_back(constInlineScopes.back());
        if (sub.body) {
            if (auto *block = dynamic_cast<const BlockStmt *>(sub.body.get())) {
                GenBlock(*block);
            } else {
                GenStmt(*sub.body);
            }
        }
        EmitLine("QBC_STMT_LABEL(" + std::to_string(stmtIdCounter + 1) + ");");
        EmitLine("return;");
        EmitResumeDispatch(stmtIdCounter + 1);
        constInlineScopes.pop_back();
        subStack.pop_back();
        symbols.PopScope();
        --indentLevel;
        EmitLine("}");
    }

    inline void CodeGenerator::GenFunctionDef(const FunctionDefStmt &func) {
        std::string funcName = MangleFunction(func.name, func.returnType);
        std::string returnType = func.returnType.CppTypeName();

        std::ostringstream signature;
        for (size_t i = 0; i < func.params.size(); ++i) {
            const ParamDecl &param = func.params[i];
            TypeRef paramType = param.type.kind == TypeRef::Kind::Unknown ? TypeRefValueFromSuffix(param.name) : param.type;
            if (i) {
                signature << ", ";
            }
            signature << EmitParamType(paramType, param.isArray, param.byVal, param.isConst);
            signature << MangleVar(param.name, paramType);
        }

        std::string resultVar = MangleVar(func.name, func.returnType);
        std::string baseName(StripTypeSuffix(func.name));
        std::string baseResultVar;
        if (!baseName.empty()) {
            baseResultVar = MangleVar(baseName, func.returnType);
        }

        // Disable UBSan indirect-goto static analysis for generated functions
        // Our error recovery uses indirect goto which triggers false positives
        // when labels are inside nested control flow blocks
        EmitErrorDispatchFunction(funcName);
        currentDispatchFn = DispatchFunctionName(funcName);
        EmitLine(returnType + (func.returnByRef ? " &" : " ") + funcName + "(" + signature.str() + ") {");
        ++indentLevel;
        stmtIdCounter = 0;
        localErrGuardEmittedInProc = false;
        EmitLine("QBC_RESUME_VARS();");
        if (ProcBodyHasLocalError(func.body.get())) {
            EmitLine("QBX::LocalErrorScope __qbc_local_err_guard_" + std::to_string(++localErrGuardCounter) + "{};");
            localErrGuardEmittedInProc = true;
        }

        // Two-pass: collect all FOR-loop temporaries, local variables, and select-case temps first, emit at function scope before any labels
        functionForLoopTemporaries.clear();
        currentProcForTempCount = 0;
        forLoopGenIndex = 0;
        functionLocalVariables.clear();
        functionSelectCaseTemporaries.clear();
        currentProcSelectGenIndex = 0;
        currentProcParamNames.clear();
        // Add function parameters to collected variables so GenVariable can find them
        for (const ParamDecl &param : func.params) {
            TypeRef paramType = param.type.kind == TypeRef::Kind::Unknown ? TypeRefValueFromSuffix(param.name) : param.type;
            std::string mangled = MangleVar(param.name, paramType);
            currentProcParamNames.insert(CanonicalSymbolName(param.name));
            if (std::none_of(functionLocalVariables.begin(), functionLocalVariables.end(), [&](const LocalVarInfo &info) { return info.name == mangled; })) {
                LocalVarInfo info;
                info.name = mangled;
                info.baseName = CanonicalSymbolName(param.name);
                info.type = paramType.CppTypeName();
                info.typeRef = types.Intern(paramType);
                info.isParam = true;
                info.isFixedArray = paramType.IsFixedArray();
                if (paramType.IsArray() && !info.isFixedArray) {
                    // Dynamic array parameters may be indexed with any number of dimensions
                    // inside the procedure; reserve companion bounds for up to 4 dimensions.
                    std::size_t ndims = paramType.dimensions.empty() ? 4 : paramType.dimensions.size();
                    for (std::size_t d = 0; d < ndims; ++d) {
                        info.companionVars.push_back({mangled + "__lb_" + std::to_string(d), "0LL"});
                        info.companionVars.push_back({mangled + "__sz_" + std::to_string(d), mangled + ".size()"});
                    }
                }
                functionLocalVariables.push_back(info);
            }
        }
        if (func.body) {
            CollectForLoopTemperies(*func.body);
            CollectLocalVariables(*func.body);
            CollectSelectCaseTemps(*func.body);
        }
        EmitForLoopTempPrologue();
        EmitLocalVariablePrologue();
        EmitSelectCaseTempPrologue();

        symbols.PushScope(func.name);
        for (const ParamDecl &param : func.params) {
            TypeRef paramType = param.type.kind == TypeRef::Kind::Unknown ? TypeRefValueFromSuffix(param.name) : param.type;
            std::shared_ptr<TypeRef> pType = types.Intern(paramType);
            Symbol paramSym(pType->IsArray() ? SymbolKind::Array : SymbolKind::Variable, param.name, pType, func.location);
            paramSym.isDynamic = pType->dynamicArray;
            paramSym.isStatic = !pType->dynamicArray;
            paramSym.isConst = param.isConst;
            symbols.Declare(std::move(paramSym));
        }
        functionStack.push_back(&func);
        constInlineScopes.push_back(constInlineScopes.back());
        if (func.returnByRef) {
            EmitLine("static " + returnType + " __byref_return_storage{};");
            EmitLine(returnType + " &" + resultVar + " = __byref_return_storage;");
        } else {
            EmitLine(returnType + " " + resultVar + "{};");
        }
        if (!baseResultVar.empty() && baseResultVar != resultVar) {
            EmitLine(returnType + " &" + baseResultVar + " = " + resultVar + ";");
        }
        EmitLine("if (false) goto __qbc_resume_dispatch;");
        if (func.body) {
            if (auto *block = dynamic_cast<const BlockStmt *>(func.body.get())) {
                GenBlock(*block);
            } else {
                GenStmt(*func.body);
            }
        }
        EmitLine("QBC_STMT_LABEL(" + std::to_string(stmtIdCounter + 1) + ");");
        constInlineScopes.pop_back();
        EmitLine("return " + resultVar + ";");
        EmitResumeDispatch(stmtIdCounter + 1);
        functionStack.pop_back();
        symbols.PopScope();
        --indentLevel;
        EmitLine("}");
    }

    inline void CodeGenerator::CollectForLoopTemperies(const Stmt &stmt) {
        // Walk the AST to find all FOR loops and collect their temp info.
        // Each FOR loop gets a unique suffix for its temp variables.
        if (auto *forStmt = dynamic_cast<const ForStmt *>(&stmt)) {
            const std::string suffix = std::to_string(++currentProcForTempCount);
            ForLoopTempInfo info;
            info.stepVar = "__for_step_" + suffix;
            info.limitVar = "__for_limit_" + suffix;
            info.loopVarStmtId = stmtIdCounter; // Will be set to current stmtId after increment
            functionForLoopTemporaries.push_back(info);
            if (forStmt->body) {
                if (auto *block = dynamic_cast<const BlockStmt *>(forStmt->body.get())) {
                    for (const auto &child : block->body) {
                        if (child)
                            CollectForLoopTemperies(*child);
                    }
                } else {
                    CollectForLoopTemperies(*forStmt->body);
                }
            }
            return;
        }

        // Recurse into child statements
        if (auto *block = dynamic_cast<const BlockStmt *>(&stmt)) {
            for (const auto &child : block->body) {
                if (child)
                    CollectForLoopTemperies(*child);
            }
            return;
        }

        if (auto *ifStmt = dynamic_cast<const IfStmt *>(&stmt)) {
            // IfStmt uses branches vector (branches[0] = IF, rest = ELSEIF, last optional ELSE)
            for (const auto &branch : ifStmt->branches) {
                if (branch.body) {
                    if (auto *block = dynamic_cast<const BlockStmt *>(branch.body.get())) {
                        for (const auto &child : block->body) {
                            if (child)
                                CollectForLoopTemperies(*child);
                        }
                    } else {
                        CollectForLoopTemperies(*branch.body);
                    }
                }
            }
            return;
        }

        if (auto *sel = dynamic_cast<const SelectStmt *>(&stmt)) {
            for (const auto &caseClause : sel->cases) {
                if (caseClause.body) {
                    if (auto *block = dynamic_cast<const BlockStmt *>(caseClause.body.get())) {
                        for (const auto &child : block->body) {
                            if (child)
                                CollectForLoopTemperies(*child);
                        }
                    } else {
                        CollectForLoopTemperies(*caseClause.body);
                    }
                }
            }
            return;
        }

        if (auto *doLoop = dynamic_cast<const DoLoopStmt *>(&stmt)) {
            if (doLoop->body) {
                if (auto *block = dynamic_cast<const BlockStmt *>(doLoop->body.get())) {
                    for (const auto &child : block->body) {
                        if (child)
                            CollectForLoopTemperies(*child);
                    }
                } else {
                    CollectForLoopTemperies(*doLoop->body);
                }
            }
            return;
        }

        if (auto *whileStmt = dynamic_cast<const WhileStmt *>(&stmt)) {
            if (whileStmt->body) {
                if (auto *block = dynamic_cast<const BlockStmt *>(whileStmt->body.get())) {
                    for (const auto &child : block->body) {
                        if (child)
                            CollectForLoopTemperies(*child);
                    }
                } else {
                    CollectForLoopTemperies(*whileStmt->body);
                }
            }
            return;
        }

        // CallStmt, SubDefStmt, FunctionDefStmt and other leaf statements
        // (Dim, Assign, Print, etc.) don't contain nested statements.
    }

    inline void CodeGenerator::EmitForLoopTempPrologue() {
        // Emit all FOR-loop temporaries at function scope before any labels.
        // This avoids clang's indirect-goto static analysis complaining about
        // jumps past variable initialization.
        for (const auto &info : functionForLoopTemporaries) {
            EmitLine("auto " + info.stepVar + " = 0;");
            EmitLine("auto " + info.limitVar + " = 0;");
        }
    }

    inline void CodeGenerator::CollectSelectCaseTemps(const Stmt &stmt) {
        if (auto *sel = dynamic_cast<const SelectStmt *>(&stmt)) {
            int32_t idx = static_cast<int32_t>(functionSelectCaseTemporaries.size());
            std::string testType = "QBX::DString";
            if (sel->testExpr && sel->testExpr->type) {
                testType = sel->testExpr->type->CppTypeName();
            }
            functionSelectCaseTemporaries.push_back({"__select_value_" + std::to_string(idx), "__select_matched_" + std::to_string(idx), testType});
            for (const auto &caseClause : sel->cases) {
                if (caseClause.body) {
                    if (auto *block = dynamic_cast<const BlockStmt *>(caseClause.body.get())) {
                        for (const auto &child : block->body) {
                            if (child)
                                CollectSelectCaseTemps(*child);
                        }
                    } else {
                        CollectSelectCaseTemps(*caseClause.body);
                    }
                }
            }
            return;
        }
        if (auto *block = dynamic_cast<const BlockStmt *>(&stmt)) {
            for (const auto &child : block->body) {
                if (child)
                    CollectSelectCaseTemps(*child);
            }
        } else if (auto *ifStmt = dynamic_cast<const IfStmt *>(&stmt)) {
            for (const auto &branch : ifStmt->branches) {
                if (branch.body) {
                    if (auto *block = dynamic_cast<const BlockStmt *>(branch.body.get())) {
                        for (const auto &child : block->body) {
                            if (child)
                                CollectSelectCaseTemps(*child);
                        }
                    } else {
                        CollectSelectCaseTemps(*branch.body);
                    }
                }
            }
        } else if (auto *forStmt = dynamic_cast<const ForStmt *>(&stmt)) {
            if (forStmt->body) {
                if (auto *block = dynamic_cast<const BlockStmt *>(forStmt->body.get())) {
                    for (const auto &child : block->body) {
                        if (child)
                            CollectSelectCaseTemps(*child);
                    }
                } else {
                    CollectSelectCaseTemps(*forStmt->body);
                }
            }
        } else if (auto *doLoop = dynamic_cast<const DoLoopStmt *>(&stmt)) {
            if (doLoop->body) {
                if (auto *block = dynamic_cast<const BlockStmt *>(doLoop->body.get())) {
                    for (const auto &child : block->body) {
                        if (child)
                            CollectSelectCaseTemps(*child);
                    }
                } else {
                    CollectSelectCaseTemps(*doLoop->body);
                }
            }
        } else if (auto *whileStmt = dynamic_cast<const WhileStmt *>(&stmt)) {
            if (whileStmt->body) {
                if (auto *block = dynamic_cast<const BlockStmt *>(whileStmt->body.get())) {
                    for (const auto &child : block->body) {
                        if (child)
                            CollectSelectCaseTemps(*child);
                    }
                } else {
                    CollectSelectCaseTemps(*whileStmt->body);
                }
            }
        }
    }

    inline void CodeGenerator::EmitSelectCaseTempPrologue() {
        for (const auto &info : functionSelectCaseTemporaries) {
            EmitLine(info.testType + " " + info.testVar + "{};");
            EmitLine("bool " + info.matchedVar + " = false;");
        }
    }

    inline void CodeGenerator::CollectFileScopeData(const TranslationUnit &tu) {
        fileScopeDataStatements.clear();
        for (const StmtPtr &stmt : tu.statements) {
            if (stmt) {
                if (auto *data = dynamic_cast<const DataStmt *>(stmt.get())) {
                    fileScopeDataStatements.push_back(data);
                } else if (auto *block = dynamic_cast<const BlockStmt *>(stmt.get())) {
                    for (const StmtPtr &child : block->body) {
                        if (child) {
                            if (auto *data = dynamic_cast<const DataStmt *>(child.get())) {
                                fileScopeDataStatements.push_back(data);
                            }
                        }
                    }
                }
            }
        }
    }

    inline void CodeGenerator::EmitFileScopeData() {
        for (const DataStmt *data : fileScopeDataStatements) {
            for (const auto &item : data->items) {
                EmitLine("QBX::DataStore::Add(" + GenExpr(*item) + ");");
            }
        }
    }

    inline void CodeGenerator::CollectLocalVariables(const Stmt &stmt) {
        // First collect explicit DIM/STATIC declarations so their resolved
        // types are available when collecting expression usages.
        if (auto *dim = dynamic_cast<const DimStmt *>(&stmt)) {
            for (const DimDecl &decl : dim->decls) {
                if (decl.memberObject)
                    continue;
                SymbolKind declKind = decl.dimensions.empty() ? SymbolKind::Variable : SymbolKind::Array;
                Symbol *declSymbol = symbols.Lookup(decl.name, declKind);
                if (!declSymbol && symbols.RootScope()) {
                    declSymbol = symbols.RootScope()->LookupLocal(decl.name, declKind);
                }
                // Module-level DIM / DIM SHARED variables are declared in EmitPreamble as
                // globals; do not collect them as main() locals.  SUB/FUNCTION locals are
                // declared in child scopes and should still be collected.
                if (declSymbol && symbols.RootScope()) {
                    Symbol *rootSymbol = symbols.RootScope()->LookupLocal(CanonicalSymbolName(decl.name));
                    if (rootSymbol == declSymbol) {
                        continue;
                    }
                }

                TypeRef storageType;
                if (declSymbol && declSymbol->type) {
                    storageType = *declSymbol->type;
                } else if (decl.resolvedType) {
                    storageType = *decl.resolvedType;
                } else {
                    storageType = decl.type.kind != TypeRef::Kind::Unknown ? decl.type : *BuiltinType::Single();
                }

                std::string typeName = storageType.CppTypeName();
                std::string varName = MangleVar(decl.name, storageType);

                LocalVarInfo info;
                info.name = varName;
                info.baseName = CanonicalSymbolName(decl.name);
                info.type = typeName;
                info.typeRef = types.Intern(storageType);
                info.isFixedArray = storageType.IsFixedArray();
                info.isStatic = decl.isStatic;

                // Add companion variables for dynamic arrays
                if (!storageType.IsFixedArray() && !decl.dimensions.empty()) {
                    const std::size_t ndim = decl.dimensions.size();
                    for (std::size_t d = 0; d < ndim; ++d) {
                        info.companionVars.push_back({varName + "__lb_" + std::to_string(d), "0LL"});
                        info.companionVars.push_back({varName + "__sz_" + std::to_string(d), "0LL"});
                    }
                }

                // Avoid duplicate declarations
                if (std::none_of(functionLocalVariables.begin(), functionLocalVariables.end(),
                                 [&](const LocalVarInfo &existing) { return existing.name == varName; })) {
                    functionLocalVariables.push_back(std::move(info));
                }
            }
        }
        // Then walk expressions and child statements.
        CollectStmtExpressions(stmt);
    }

    inline void CodeGenerator::CollectStmtExpressions(const Stmt &stmt) {
        auto collectExpr = [this](const ExprPtr &expr) {
            if (expr) {
                CollectExprVariables(*expr);
            }
        };
        auto collectStmt = [this](const StmtPtr &s) {
            if (s) {
                CollectLocalVariables(*s);
            }
        };
        auto collectDimDecl = [&](const DimDecl &decl) {
            for (const auto &spec : decl.dimensions) {
                if (spec.lower.has_value()) {
                    collectExpr(spec.lower.value());
                }
                collectExpr(spec.upper);
            }
            if (decl.initializer.has_value()) {
                collectExpr(decl.initializer.value());
            }
        };

        if (auto *block = dynamic_cast<const BlockStmt *>(&stmt)) {
            for (const auto &child : block->body) {
                collectStmt(child);
            }
            return;
        }

        if (auto *ifStmt = dynamic_cast<const IfStmt *>(&stmt)) {
            for (const auto &branch : ifStmt->branches) {
                collectExpr(branch.condition);
                collectStmt(branch.body);
            }
            return;
        }

        if (auto *sel = dynamic_cast<const SelectStmt *>(&stmt)) {
            collectExpr(sel->testExpr);
            for (const auto &caseClause : sel->cases) {
                for (const auto &range : caseClause.ranges) {
                    collectExpr(range.low);
                    if (range.high.has_value()) {
                        collectExpr(range.high.value());
                    }
                }
                collectStmt(caseClause.body);
            }
            return;
        }

        if (auto *forStmt = dynamic_cast<const ForStmt *>(&stmt)) {
            std::shared_ptr<TypeRef> loopType = forStmt->varType ? forStmt->varType : TypeRefFromSuffix(forStmt->var);
            CollectLocalVariable(forStmt->var, loopType, false, 0);
            collectExpr(forStmt->start);
            collectExpr(forStmt->limit);
            if (forStmt->step.has_value()) {
                collectExpr(forStmt->step.value());
            }
            collectStmt(forStmt->body);
            return;
        }

        if (auto *doLoop = dynamic_cast<const DoLoopStmt *>(&stmt)) {
            if (doLoop->preCondition.has_value()) {
                collectExpr(doLoop->preCondition.value());
            }
            if (doLoop->postCondition.has_value()) {
                collectExpr(doLoop->postCondition.value());
            }
            collectStmt(doLoop->body);
            return;
        }

        if (auto *whileStmt = dynamic_cast<const WhileStmt *>(&stmt)) {
            collectExpr(whileStmt->condition);
            collectStmt(whileStmt->body);
            return;
        }

        if (auto *assign = dynamic_cast<const AssignStmt *>(&stmt)) {
            collectExpr(assign->lvalue);
            collectExpr(assign->rvalue);
            return;
        }

        if (auto *call = dynamic_cast<const CallStmt *>(&stmt)) {
            for (const auto &arg : call->args) {
                collectExpr(arg);
            }
            return;
        }

        if (auto *echo = dynamic_cast<const EchoStmt *>(&stmt)) {
            if (echo->value.has_value()) {
                collectExpr(echo->value.value());
            }
            return;
        }

        if (auto *print = dynamic_cast<const PrintStmt *>(&stmt)) {
            if (print->fileNum.has_value()) {
                collectExpr(print->fileNum.value());
            }
            if (print->isUsing && print->usingFmt.has_value()) {
                collectExpr(print->usingFmt.value());
            }
            for (const auto &item : print->items) {
                collectExpr(item.expr);
            }
            return;
        }

        if (auto *input = dynamic_cast<const InputStmt *>(&stmt)) {
            if (input->fileNum.has_value()) {
                collectExpr(input->fileNum.value());
            }
            if (input->prompt.has_value()) {
                collectExpr(input->prompt.value());
            }
            for (const auto &target : input->targets) {
                collectExpr(target);
            }
            return;
        }

        if (auto *open = dynamic_cast<const OpenStmt *>(&stmt)) {
            collectExpr(open->fileName);
            if (open->fileNum.has_value()) {
                collectExpr(open->fileNum.value());
            }
            if (open->recLen.has_value()) {
                collectExpr(open->recLen.value());
            }
            return;
        }

        if (auto *close = dynamic_cast<const CloseStmt *>(&stmt)) {
            for (const auto &fileNum : close->fileNums) {
                collectExpr(fileNum);
            }
            return;
        }

        if (auto *lineStmt = dynamic_cast<const LineStmt *>(&stmt)) {
            collectExpr(lineStmt->start.x);
            collectExpr(lineStmt->start.y);
            collectExpr(lineStmt->end.x);
            collectExpr(lineStmt->end.y);
            collectExpr(lineStmt->color);
            return;
        }

        if (auto *circle = dynamic_cast<const CircleStmt *>(&stmt)) {
            collectExpr(circle->center.x);
            collectExpr(circle->center.y);
            collectExpr(circle->radius);
            collectExpr(circle->color);
            collectExpr(circle->startAngle);
            collectExpr(circle->endAngle);
            collectExpr(circle->aspect);
            return;
        }

        if (auto *paint = dynamic_cast<const PaintStmt *>(&stmt)) {
            collectExpr(paint->center.x);
            collectExpr(paint->center.y);
            collectExpr(paint->fill);
            collectExpr(paint->border);
            return;
        }

        if (auto *pset = dynamic_cast<const PsetStmt *>(&stmt)) {
            collectExpr(pset->point.x);
            collectExpr(pset->point.y);
            collectExpr(pset->color);
            return;
        }

        if (auto *getPut = dynamic_cast<const GetPutStmt *>(&stmt)) {
            if (getPut->isGraphics) {
                collectExpr(getPut->start.x);
                collectExpr(getPut->start.y);
                if (getPut->isGet) {
                    collectExpr(getPut->end.x);
                    collectExpr(getPut->end.y);
                }
                collectExpr(getPut->array);
            } else {
                collectExpr(getPut->fileNum);
                if (getPut->recNum.has_value()) {
                    collectExpr(getPut->recNum.value());
                }
                collectExpr(getPut->variable);
            }
            return;
        }

        if (auto *readStmt = dynamic_cast<const ReadStmt *>(&stmt)) {
            for (const auto &target : readStmt->targets) {
                collectExpr(target);
            }
            return;
        }

        if (auto *dataStmt = dynamic_cast<const DataStmt *>(&stmt)) {
            for (const auto &item : dataStmt->items) {
                collectExpr(item);
            }
            return;
        }

        if (auto *eraseStmt = dynamic_cast<const EraseStmt *>(&stmt)) {
            for (const auto &item : eraseStmt->arrays) {
                collectExpr(item.index);
                collectExpr(item.memberObject);
            }
            return;
        }

        if (auto *onGoto = dynamic_cast<const OnGotoStmt *>(&stmt)) {
            collectExpr(onGoto->selector);
            return;
        }

        if (auto *swapStmt = dynamic_cast<const SwapStmt *>(&stmt)) {
            collectExpr(swapStmt->a);
            collectExpr(swapStmt->b);
            return;
        }

        if (auto *endStmt = dynamic_cast<const EndStmt *>(&stmt)) {
            if (endStmt->exitCode.has_value()) {
                collectExpr(endStmt->exitCode.value());
            }
            return;
        }

        if (auto *errStmt = dynamic_cast<const ErrorStmt *>(&stmt)) {
            collectExpr(errStmt->code);
            return;
        }

        if (auto *randStmt = dynamic_cast<const RandomizeStmt *>(&stmt)) {
            if (randStmt->seed.has_value()) {
                collectExpr(randStmt->seed.value());
            }
            return;
        }

        if (auto *dim = dynamic_cast<const DimStmt *>(&stmt)) {
            for (const auto &decl : dim->decls) {
                collectDimDecl(decl);
            }
            return;
        }

        if (auto *common = dynamic_cast<const CommonStmt *>(&stmt)) {
            for (const auto &decl : common->vars) {
                collectDimDecl(decl);
            }
            return;
        }

        if (auto *sharedStmt = dynamic_cast<const SharedStmt *>(&stmt)) {
            for (const auto &decl : sharedStmt->vars) {
                collectDimDecl(decl);
            }
            return;
        }

        if (auto *cst = dynamic_cast<const ConstStmt *>(&stmt)) {
            collectExpr(cst->value);
            return;
        }
    }

    inline void CodeGenerator::CollectExprVariables(const Expr &expr) {
        if (auto *lit = dynamic_cast<const IntLiteralExpr *>(&expr)) {
            (void)lit;
            return;
        }
        if (auto *lit = dynamic_cast<const FloatLiteralExpr *>(&expr)) {
            (void)lit;
            return;
        }
        if (auto *lit = dynamic_cast<const StringLiteralExpr *>(&expr)) {
            (void)lit;
            return;
        }
        if (auto *lit = dynamic_cast<const TypeLiteralExpr *>(&expr)) {
            (void)lit;
            return;
        }

        if (auto *var = dynamic_cast<const VariableExpr *>(&expr)) {
            CollectLocalVariable(var->name, var->type, false, 0);
            return;
        }

        if (auto *call = dynamic_cast<const CallExpr *>(&expr)) {
            std::shared_ptr<TypeRef> elemType = call->type ? call->type : BuiltinType::Single();
            std::size_t dims = call->args.empty() ? 1 : call->args.size();
            CollectLocalVariable(call->name, elemType, true, dims);
            for (const auto &arg : call->args) {
                if (arg) {
                    CollectExprVariables(*arg);
                }
            }
            return;
        }

        if (auto *idx = dynamic_cast<const IndexExpr *>(&expr)) {
            if (idx->object) {
                CollectExprVariables(*idx->object);
            }
            for (const auto &i : idx->indices) {
                if (i) {
                    CollectExprVariables(*i);
                }
            }
            return;
        }

        if (auto *mem = dynamic_cast<const MemberExpr *>(&expr)) {
            if (mem->object) {
                CollectExprVariables(*mem->object);
            }
            return;
        }

        if (auto *unary = dynamic_cast<const UnaryExpr *>(&expr)) {
            if (unary->operand) {
                CollectExprVariables(*unary->operand);
            }
            return;
        }

        if (auto *bin = dynamic_cast<const BinaryExpr *>(&expr)) {
            if (bin->left) {
                CollectExprVariables(*bin->left);
            }
            if (bin->right) {
                CollectExprVariables(*bin->right);
            }
            return;
        }

        if (auto *cast = dynamic_cast<const CastExpr *>(&expr)) {
            if (cast->inner) {
                CollectExprVariables(*cast->inner);
            }
            return;
        }
    }

    inline void CodeGenerator::CollectLocalVariable(std::string_view name, std::shared_ptr<TypeRef> typeRef, bool isArray, std::size_t arrayDims) {
        if (name.empty()) {
            return;
        }

        if (symbols.LookupSubOrFunction(name)) {
            return;
        }
        std::string canonicalName = CanonicalSymbolName(name);
        if (Builtins::Get().Lookup(canonicalName) || IsBuiltinVariableName(canonicalName)) {
            return;
        }

        std::shared_ptr<TypeRef> varType = typeRef;
        if (!varType || varType->kind == TypeRef::Kind::Unknown) {
            varType = TypeRefFromSuffix(name);
            if (!varType) {
                varType = BuiltinType::Single();
            }
        }

        if (isArray && arrayDims > 0) {
            std::vector<TypeRef::Dimension> dims;
            dims.reserve(arrayDims);
            for (std::size_t i = 0; i < arrayDims; ++i) {
                dims.push_back(TypeRef::Dimension{0, 10});
            }
            varType = types.MakeArray(varType, std::move(dims), false);
        }

        std::string mangled = MangleVar(name, *varType);

        // Avoid duplicates in the current function's locals (including parameters).
        if (std::any_of(functionLocalVariables.begin(), functionLocalVariables.end(), [&](const LocalVarInfo &existing) { return existing.name == mangled; })) {
            return;
        }

        // A known global/root symbol only blocks collection if it maps to the same
        // emitted C++ variable.  A scalar and an array with the same base name are
        // distinct variables in QB (e.g. DIM B(63) and B = 0 are separate).
        if (symbols.RootScope()) {
            Symbol *rootSymbol = symbols.RootScope()->LookupLocal(CanonicalSymbolName(name));
            if (rootSymbol && rootSymbol->type && MangleVar(name, *rootSymbol->type) == mangled) {
                return;
            }

            // Constants are global and cannot be shadowed by a local variable.
            // Block collection when the exact name or the suffix-stripped base is a constant
            // that would map to the same emitted variable.
            if (rootSymbol && rootSymbol->kind == SymbolKind::Constant) {
                return;
            }
            std::string baseName(StripTypeSuffix(name));
            if (baseName != name) {
                Symbol *baseSymbol = symbols.RootScope()->LookupLocal(CanonicalSymbolName(baseName));
                if (baseSymbol && baseSymbol->kind == SymbolKind::Constant && baseSymbol->type && MangleVar(baseName, *baseSymbol->type) == mangled) {
                    return;
                }
            }
        }

        LocalVarInfo info;
        info.name = mangled;
        info.baseName = CanonicalSymbolName(name);
        info.type = varType->CppTypeName();
        info.typeRef = varType;
        info.isFixedArray = varType->IsFixedArray();

        if (varType->IsArray() && !info.isFixedArray) {
            for (std::size_t d = 0; d < varType->dimensions.size(); ++d) {
                info.companionVars.push_back({mangled + "__lb_" + std::to_string(d), "0LL"});
                info.companionVars.push_back({mangled + "__sz_" + std::to_string(d), "0LL"});
            }
        }

        functionLocalVariables.push_back(std::move(info));
    }

    inline bool CodeGenerator::IsParameterName(std::string_view name) const {
        return currentProcParamNames.count(CanonicalSymbolName(name)) > 0;
    }

    inline bool CodeGenerator::IsGlobalOrKnownName(std::string_view name) const {
        if (name.empty() || !symbols.RootScope()) {
            return false;
        }
        std::string canonical = CanonicalSymbolName(name);
        return symbols.RootScope()->LookupLocal(canonical) != nullptr;
    }

    inline bool CodeGenerator::IsBuiltinVariableName(std::string_view name) const {
        static const std::unordered_set<std::string_view> kBuiltinVariableNames = {Keyword::K_TIMER,
                                                                                   Keyword::K_SCREENX,
                                                                                   Keyword::K_SCREENY,
                                                                                   Keyword::K_SCREENWIDTH,
                                                                                   Keyword::K_SCREENHEIGHT,
                                                                                   Keyword::K_FONTWIDTH,
                                                                                   Keyword::K_FONTHEIGHT,
                                                                                   Keyword::K_COMMAND,
                                                                                   Keyword::K_COMMAND_DOLLAR,
                                                                                   Keyword::K_CURDIR,
                                                                                   Keyword::K_CURDIR_DOLLAR,
                                                                                   Keyword::K_ENVIRON_DOLLAR,
                                                                                   Keyword::K_INKEY_DOLLAR,
                                                                                   Keyword::K_DATE_DOLLAR,
                                                                                   Keyword::K_TIME_DOLLAR,
                                                                                   Keyword::K_EOF,
                                                                                   Keyword::K_LOF,
                                                                                   Keyword::K_LOC,
                                                                                   Keyword::K_ERR,
                                                                                   Keyword::K_ERL,
                                                                                   Keyword::K_LBOUND,
                                                                                   Keyword::K_UBOUND,
                                                                                   Keyword::K_ASC,
                                                                                   Keyword::K_CHR,
                                                                                   Keyword::K_CHR_DOLLAR,
                                                                                   Keyword::K_SPACE,
                                                                                   Keyword::K_SPACE_DOLLAR,
                                                                                   KeywordName(TokenKind::KwString),
                                                                                   Keyword::K_STRING_DOLLAR,
                                                                                   Keyword::K_STR_DOLLAR,
                                                                                   Keyword::K_VAL,
                                                                                   Keyword::K_LEN,
                                                                                   Keyword::K_LEFT_DOLLAR,
                                                                                   Keyword::K_RIGHT_DOLLAR,
                                                                                   Keyword::K_MID_DOLLAR,
                                                                                   Keyword::K_LCASE_DOLLAR,
                                                                                   Keyword::K_UCASE_DOLLAR,
                                                                                   Keyword::K_LTRIM_DOLLAR,
                                                                                   Keyword::K_RTRIM_DOLLAR,
                                                                                   Keyword::K_TRIM_DOLLAR,
                                                                                   Keyword::K_SIN,
                                                                                   Keyword::K_COS,
                                                                                   Keyword::K_TAN,
                                                                                   Keyword::K_ATN,
                                                                                   Keyword::K_SQR,
                                                                                   Keyword::K_ABS,
                                                                                   Keyword::K_EXP,
                                                                                   Keyword::K_LOG,
                                                                                   Keyword::K_FIX,
                                                                                   Keyword::K_INT,
                                                                                   Keyword::K_SGN,
                                                                                   Keyword::K_RND,
                                                                                   Keyword::K_FRE,
                                                                                   Keyword::K_MKI_DOLLAR,
                                                                                   Keyword::K_MKL_DOLLAR,
                                                                                   Keyword::K_MKS_DOLLAR,
                                                                                   Keyword::K_MKD_DOLLAR,
                                                                                   Keyword::K_CVI,
                                                                                   Keyword::K_CVS,
                                                                                   Keyword::K_CVL,
                                                                                   Keyword::K_CVD,
                                                                                   Keyword::K_HEX_DOLLAR,
                                                                                   Keyword::K_OCT_DOLLAR,
                                                                                   Keyword::K_FREEFILE,
                                                                                   Keyword::K_UBYTE,
                                                                                   Keyword::K__STARTDIR,
                                                                                   Keyword::K__STARTDIR_DOLLAR,
                                                                                   Keyword::K__OS_DOLLAR,
                                                                                   KeywordName(TokenKind::KwExtFileExists),
                                                                                   KeywordName(TokenKind::KwExtDirExists),
                                                                                   Keyword::K__FILES,
                                                                                   Keyword::K__FILES_DOLLAR,
                                                                                   Keyword::K__ERRORLINE,
                                                                                   Keyword::K__INCLERRORLINE,
                                                                                   Keyword::K__ERRORMESSAGE_DOLLAR,
                                                                                   Keyword::K__ERROR_DOLLAR,
                                                                                   Keyword::K__ERRORFILE_DOLLAR,
                                                                                   Keyword::K__INCLERRORFILE_DOLLAR,
                                                                                   Keyword::K__SCREENX,
                                                                                   Keyword::K__SCREENY,
                                                                                   Keyword::K_COMMANDCOUNT,
                                                                                   Keyword::K__WIDTH,
                                                                                   Keyword::K__HEIGHT,
                                                                                   Keyword::K__PIXELSIZE,
                                                                                   KeywordName(TokenKind::KwExtNewImage),
                                                                                   Keyword::K__LOADIMAGE,
                                                                                   Keyword::K__SNDOPEN,
                                                                                   Keyword::K__MEMIMAGE,
                                                                                   KeywordName(TokenKind::KwExtDest),
                                                                                   KeywordName(TokenKind::KwExtSource),
                                                                                   KeywordName(TokenKind::KwExtFreeImage),
                                                                                   Keyword::K__RGBA32,
                                                                                   Keyword::K__RED32,
                                                                                   Keyword::K__GREEN32,
                                                                                   Keyword::K__BLUE32,
                                                                                   Keyword::K__ALPHA32,
                                                                                   KeywordName(TokenKind::KwExtMem),
                                                                                   KeywordName(TokenKind::KwExtOffset),
                                                                                   Keyword::K__IIF,
                                                                                   Keyword::K__EMBEDDED_DOLLAR,
                                                                                   Keyword::K__OPENHOST,
                                                                                   Keyword::K__OPENCLIENT,
                                                                                   Keyword::K_POINT,
                                                                                   Keyword::K_CINT,
                                                                                   Keyword::K_INP,
                                                                                   Keyword::K_INP_DOLLAR,
                                                                                   Keyword::K_INSTR,
                                                                                   Keyword::K_INSTR_DOLLAR,
                                                                                   Keyword::K__TOSTR_DOLLAR,
                                                                                   Keyword::K__READFILE,
                                                                                   Keyword::K__READFILE_DOLLAR,
                                                                                   Keyword::K__INPUTBOX_DOLLAR,
                                                                                   Keyword::K__MESSAGEBOX,
                                                                                   Keyword::K__MESSAGEBOX_DOLLAR,
                                                                                   Keyword::K__OPENFILEDIALOG_DOLLAR,
                                                                                   Keyword::K__SAVEFILEDIALOG_DOLLAR,
                                                                                   Keyword::K__BASE64DECODE_DOLLAR,
                                                                                   Keyword::K__BASE64ENCODE_DOLLAR,
                                                                                   Keyword::K__INFLATE_DOLLAR,
                                                                                   Keyword::K__DEFLATE_DOLLAR,
                                                                                   Keyword::K__STRCMP,
                                                                                   KeywordName(TokenKind::KwSeek),
                                                                                   Keyword::K__MOUSEINPUT,
                                                                                   Keyword::K__MOUSEX,
                                                                                   Keyword::K__MOUSEY,
                                                                                   Keyword::K__MOUSEWHEEL,
                                                                                   KeywordName(TokenKind::KwExtKeyhit),
                                                                                   Keyword::K__FONTHEIGHT,
                                                                                   Keyword::K__FONTWIDTH,
                                                                                   Keyword::K__RESIZE,
                                                                                   Keyword::K__RESIZEWIDTH,
                                                                                   Keyword::K__RESIZEHEIGHT,
                                                                                   Keyword::K__RGB32,
                                                                                   Keyword::K__RGBA32,
                                                                                   Keyword::K__HSB32,
                                                                                   Keyword::K__HSBA32,
                                                                                   Keyword::K__HUE32,
                                                                                   Keyword::K__SATURATION32,
                                                                                   Keyword::K__BRIGHTNESS32,
                                                                                   Keyword::K__RED32,
                                                                                   Keyword::K__GREEN32,
                                                                                   Keyword::K__BLUE32,
                                                                                   Keyword::K__ALPHA32,
                                                                                   Keyword::K__BIN_DOLLAR,
                                                                                   Keyword::K__ROL,
                                                                                   Keyword::K__ROR};
        return kBuiltinVariableNames.count(CanonicalSymbolName(name)) > 0;
    }

    inline std::shared_ptr<TypeRef> CodeGenerator::FindLocalArrayType(std::string_view name) const {
        for (const auto &info : functionLocalVariables) {
            if (info.typeRef && info.typeRef->IsArray() && info.name == MangleVar(name, *info.typeRef)) {
                return info.typeRef;
            }
        }
        return nullptr;
    }

    inline void CodeGenerator::EmitLocalVariablePrologue() {
        // Emit all local variables at function scope before any labels.
        // This avoids clang's indirect-goto static analysis complaining about
        // jumps past variable initialization.
        std::vector<std::string> emittedVars;
        for (const auto &info : functionLocalVariables) {
            if (std::find(emittedVars.begin(), emittedVars.end(), info.name) != emittedVars.end()) {
                continue;
            }
            emittedVars.push_back(info.name);
            if (info.isParam) {
                // The parameter variable itself is declared in the signature, but dynamic
                // array parameters still need their lb/sz companion variables.
                for (const auto &comp : info.companionVars) {
                    EmitLine("int64_t " + comp.first + " = " + comp.second + ";");
                }
                continue;
            }
            if (info.isStatic) {
                EmitLine("static " + info.type + " " + info.name + "{};");
            } else {
                EmitLine(info.type + " " + info.name + "{};");
            }
            for (const auto &comp : info.companionVars) {
                EmitLine("int64_t " + comp.first + " = " + comp.second + ";");
            }
        }
    }

    inline void CodeGenerator::GenDeclare(const DeclareStmt &) {}

    inline void CodeGenerator::GenPrint(const PrintStmt &print) {
        if (print.fileNum.has_value() && print.fileNum.value()) {
            std::string fileExpr = "static_cast<int64_t>(" + GenExpr(*print.fileNum.value()) + ")";
            bool suppressNewline = !print.items.empty() && print.items.back().sep == PrintItem::Separator::Semicolon;

            EmitLine("{");
            {
                IndentGuard guard(*this);
                EmitLine("QBX::DString __qbc_file_print_text;");
                for (const PrintItem &item : print.items) {
                    if (!item.expr) {
                        continue;
                    }
                    std::string itemExpr = GenExpr(*item.expr);
                    if (item.expr->type && item.expr->type->IsString()) {
                        EmitLine("__qbc_file_print_text = (__qbc_file_print_text + " + itemExpr + ");");
                    } else {
                        EmitLine("__qbc_file_print_text = (__qbc_file_print_text + QBX::DString::Str(static_cast<double>(" + itemExpr + "), 0, 0));");
                    }
                    if (item.sep == PrintItem::Separator::Comma) {
                        EmitLine("__qbc_file_print_text = (__qbc_file_print_text + QBX::DString(\" \"));");
                    }
                }
                EmitLine("auto __qbc_file_it = __qbc_open_files.find(" + fileExpr + ");");
                EmitLine("if (__qbc_file_it != __qbc_open_files.end() && __qbc_file_it->second) {");
                {
                    IndentGuard guard2(*this);
                    EmitLine("(*__qbc_file_it->second) << __qbc_file_print_text.Data();");
                    if (!suppressNewline) {
                        EmitLine("(*__qbc_file_it->second) << std::endl;");
                    }
                }
                EmitLine("}");
            }
            EmitLine("}");
            return;
        }

        auto emitPrintDirective = [this](const Expr &expr) -> bool {
            auto *callExpr = dynamic_cast<const CallExpr *>(&expr);
            if (!callExpr) {
                return false;
            }

            std::string upper = QBX::String::ToUpper(callExpr->name);

            if (upper == Keyword::K_SPC && callExpr->args.size() == 1) {
                EmitLine("QBX::Console::PrintSpc(static_cast<int64_t>(" + GenExpr(*callExpr->args[0]) + "));");
                return true;
            }
            if (upper == Keyword::K_TAB) {
                if (callExpr->args.empty()) {
                    EmitLine("QBX::Console::PrintTab();");
                } else {
                    EmitLine("QBX::Console::PrintTab(static_cast<int64_t>(" + GenExpr(*callExpr->args[0]) + "));");
                }
                return true;
            }
            return false;
        };

        if (print.isUsing && print.usingFmt.has_value() && print.usingFmt.value()) {
            std::string formatExpr = GenExpr(*print.usingFmt.value());

            EmitLine("{");
            {
                IndentGuard guard(*this);
                EmitLine("QBX::DString __printUsingText;");
                EmitLine("int32_t __printUsingPos = 0;");

                for (const PrintItem &item : print.items) {
                    if (item.expr) {
                        if (emitPrintDirective(*item.expr)) {
                            EmitLine("if (__printUsingText.Length() > 0) QBX::Console::Print(__printUsingText, false);");
                            EmitLine("__printUsingText = QBX::DString(\"\");");
                            continue;
                        }

                        std::string itemExpr = GenExpr(*item.expr);
                        TypeRef::Kind itemKind = item.expr->type ? item.expr->type->kind : TypeRef::Kind::Unknown;

                        switch (itemKind) {
                        case TypeRef::Kind::Single:
                            EmitLine("__printUsingPos = QBX::Format::PrintUsingSingle(" + formatExpr + ", static_cast<float>(" + itemExpr +
                                     "), __printUsingPos, __printUsingText);");
                            break;
                        case TypeRef::Kind::Double:
                            EmitLine("__printUsingPos = QBX::Format::PrintUsingDouble(" + formatExpr + ", static_cast<double>(" + itemExpr +
                                     "), __printUsingPos, __printUsingText);");
                            break;
                        case TypeRef::Kind::Float:
                            EmitLine("__printUsingPos = QBX::Format::PrintUsingFloat(" + formatExpr + ", static_cast<long double>(" + itemExpr +
                                     "), __printUsingPos, __printUsingText);");
                            break;
                        case TypeRef::Kind::UnsignedByte:
                        case TypeRef::Kind::UnsignedInteger:
                        case TypeRef::Kind::UnsignedLong:
                        case TypeRef::Kind::UnsignedInteger64:
                        case TypeRef::Kind::UnsignedOffset:
                        case TypeRef::Kind::UnsignedBit:
                            EmitLine("__printUsingPos = QBX::Format::PrintUsingUnsigned64(" + formatExpr + ", static_cast<uint64_t>(" + itemExpr +
                                     "), __printUsingPos, __printUsingText);");
                            break;
                        case TypeRef::Kind::Integer:
                        case TypeRef::Kind::Long:
                        case TypeRef::Kind::Integer64:
                        case TypeRef::Kind::Byte:
                        case TypeRef::Kind::Offset:
                        case TypeRef::Kind::Bit:
                            EmitLine("__printUsingPos = QBX::Format::PrintUsingInteger64(" + formatExpr + ", static_cast<int64_t>(" + itemExpr +
                                     "), __printUsingPos, __printUsingText);");
                            break;
                        default:
                            EmitLine("__printUsingPos = QBX::Format::PrintUsing(" + formatExpr + ", __printUsingPos, __printUsingText, " + itemExpr + ");");
                            break;
                        }
                    }

                    if (item.sep == PrintItem::Separator::Comma) {
                        EmitLine("if (__printUsingText.Length() > 0) QBX::Console::Print(__printUsingText, false);");
                        EmitLine("QBX::Console::PrintTab();");
                        EmitLine("__printUsingText = QBX::DString(\"\");");
                    }
                }

                bool newline = true;
                if (!print.items.empty() && print.items.back().sep != PrintItem::Separator::None) {
                    newline = false;
                }
                EmitLine("if (__printUsingText.Length() > 0 || " + std::string(newline ? "true" : "false") + ") QBX::Console::Print(__printUsingText, " +
                         std::string(newline ? "true" : "false") + ");");
            }
            EmitLine("}");
            return;
        }

        if (print.items.empty()) {
            EmitLine("QBX::Console::PrintNewline();");
            return;
        }
        for (size_t i = 0; i < print.items.size(); ++i) {
            const PrintItem &item = print.items[i];
            if (item.expr) {
                if (emitPrintDirective(*item.expr)) {
                    if ((i + 1 == print.items.size()) && item.sep == PrintItem::Separator::None) {
                        EmitLine("QBX::Console::PrintNewline();");
                    }
                    continue;
                }
                bool newline = (i + 1 == print.items.size()) && item.sep == PrintItem::Separator::None;
                EmitLine("QBX::Console::Print(" + GenExpr(*item.expr) + ", " + (newline ? "true" : "false") + ");");
            }
            if (item.sep == PrintItem::Separator::Comma) {
                EmitLine("QBX::Console::PrintTab();");
            }
        }
    }

    inline void CodeGenerator::GenInput(const InputStmt &input) {
        if (input.targets.empty()) {
            return;
        }

        EmitLine("{");
        {
            IndentGuard guard(*this);

            if (input.fileNum.has_value() && input.fileNum.value()) {
                std::string fileExpr = "static_cast<int64_t>(" + GenExpr(*input.fileNum.value()) + ")";
                EmitLine("{");
                {
                    IndentGuard fileGuard(*this);
                    EmitLine("auto __qbc_input_file_it = __qbc_open_files.find(" + fileExpr + ");");
                    EmitLine("std::string __qbc_input_raw;");
                    EmitLine("bool __qbc_input_have_line = (__qbc_input_file_it != __qbc_open_files.end() && __qbc_input_file_it->second && "
                             "std::getline(*__qbc_input_file_it->second, __qbc_input_raw));");
                    EmitLine("if (__qbc_input_have_line) {");
                    {
                        IndentGuard lineGuard(*this);
                        if (input.isLineInput) {
                            if (input.targets[0]) {
                                std::string targetExpr = GenExpr(*input.targets[0]);
                                EmitLine(targetExpr + " = QBX::DString(__qbc_input_raw);");
                            }
                        } else {
                            EmitLine("std::istringstream __qbc_input_stream(__qbc_input_raw);");
                            EmitLine("std::string __qbc_input_token;");
                            for (const auto &target : input.targets) {
                                if (!target) {
                                    continue;
                                }
                                EmitLine("{");
                                {
                                    IndentGuard inner(*this);
                                    EmitLine("QBX::DString __qbc_input_value = QBX::DString(\"\");");
                                    EmitLine("if (std::getline(__qbc_input_stream, __qbc_input_token, ',')) { __qbc_input_value = "
                                             "QBX::DString(__qbc_input_token); }");
                                    std::string targetExpr = GenExpr(*target);
                                    if (target->type && target->type->IsString()) {
                                        EmitLine(targetExpr + " = __qbc_input_value;");
                                    } else {
                                        std::string typeName = target->type ? target->type->CppTypeName() : "int32_t";
                                        EmitLine(targetExpr + " = static_cast<" + typeName + ">(QBX::DString::Val(__qbc_input_value));");
                                    }
                                }
                                EmitLine("}");
                            }
                        }
                    }
                    EmitLine("}");
                }
                EmitLine("}");
            } else {
                if (input.prompt.has_value() && input.prompt.value()) {
                    std::string promptExpr = GenExpr(*input.prompt.value());
                    EmitLine("QBX::Console::Print(std::string_view((" + promptExpr + ").Data()), false);");
                }
                EmitLine("QBX::Console::Print(std::string_view(\"? \"), false);");
                EmitLine("QBX::DString __qbc_input_line = QBX::Console::InputLine();");

                if (input.isLineInput) {
                    if (input.targets[0]) {
                        std::string targetExpr = GenExpr(*input.targets[0]);
                        EmitLine(targetExpr + " = __qbc_input_line;");
                    }
                } else {
                    EmitLine("std::string __qbc_input_text(__qbc_input_line.Data());");
                    EmitLine("std::istringstream __qbc_input_stream(__qbc_input_text);");
                    EmitLine("std::string __qbc_input_token;");
                    for (const auto &target : input.targets) {
                        if (!target) {
                            continue;
                        }
                        EmitLine("{");
                        {
                            IndentGuard inner(*this);
                            EmitLine("QBX::DString __qbc_input_value = QBX::DString(\"\");");
                            EmitLine("if (std::getline(__qbc_input_stream, __qbc_input_token, ',')) { __qbc_input_value = QBX::DString(__qbc_input_token); }");
                            std::string targetExpr = GenExpr(*target);
                            if (target->type && target->type->IsString()) {
                                EmitLine(targetExpr + " = __qbc_input_value;");
                            } else {
                                std::string typeName = target->type ? target->type->CppTypeName() : "int32_t";
                                EmitLine(targetExpr + " = static_cast<" + typeName + ">(QBX::DString::Val(__qbc_input_value));");
                            }
                        }
                        EmitLine("}");
                    }
                }
            }
        }
        EmitLine("}");
    }

    inline void CodeGenerator::GenOpen(const OpenStmt &open) {
        if (!open.fileName || !open.fileNum) {
            return;
        }

        std::string modeUpper = QBX::String::ToUpper(open.mode);

        std::string modeExpr = "std::ios::in";
        if (modeUpper == Keyword::K_OUTPUT) {
            modeExpr = "std::ios::out | std::ios::trunc";
        } else if (modeUpper == Keyword::K_APPEND) {
            modeExpr = "std::ios::out | std::ios::app";
        } else if (modeUpper == Keyword::K_BINARY || modeUpper == Keyword::K_RANDOM) {
            modeExpr = "std::ios::in | std::ios::out | std::ios::binary";
        }

        EmitLine("{");
        {
            IndentGuard guard(*this);
            EmitLine("std::string __qbc_open_path = " + GenExpr(*open.fileName) + ".Data();");
            EmitLine("int64_t __qbc_open_num = static_cast<int64_t>(" + GenExpr(*open.fileNum.value()) + ");");
            EmitLine("auto __qbc_stream = std::make_unique<std::fstream>(__qbc_open_path, " + modeExpr + ");");
            EmitLine("__qbc_open_files[__qbc_open_num] = std::move(__qbc_stream);");
        }
        EmitLine("}");
    }

    inline void CodeGenerator::GenClose(const CloseStmt &close) {
        if (close.fileNums.empty()) {
            EmitLine("for (auto &__qbc_pair : __qbc_open_files) {");
            {
                IndentGuard guard(*this);
                EmitLine("if (__qbc_pair.second) __qbc_pair.second->close();");
            }
            EmitLine("}");
            EmitLine("__qbc_open_files.clear();");
            return;
        }

        for (const ExprPtr &fileNum : close.fileNums) {
            if (!fileNum) {
                continue;
            }
            std::string n = "static_cast<int64_t>(" + GenExpr(*fileNum) + ")";
            EmitLine("{");
            {
                IndentGuard guard(*this);
                EmitLine("auto __qbc_close_it = __qbc_open_files.find(" + n + ");");
                EmitLine("if (__qbc_close_it != __qbc_open_files.end()) {");
                {
                    IndentGuard guard2(*this);
                    EmitLine("if (__qbc_close_it->second) __qbc_close_it->second->close();");
                    EmitLine("__qbc_open_files.erase(__qbc_close_it);");
                }
                EmitLine("}");
            }
            EmitLine("}");
        }
    }

    inline void CodeGenerator::GenCallStmt(const CallStmt &call) {
        std::string upper = QBX::String::ToUpper(call.name);

        switch (Builtins::Get().Classify(upper)) {
        case BuiltinId::AcceptFileDrop: {
            std::string enabled = "true";
            if (!call.args.empty() && call.args[0]) {
                enabled = "static_cast<bool>(" + GenExpr(*call.args[0]) + ")";
            }
            EmitLine("QBX::Graphics::AcceptFileDrop(" + enabled + ");");
            return;
        }
        case BuiltinId::AllowFullscreen:
            return;
        case BuiltinId::AutoDisplay:
            EmitLine("QBX::Graphics::SetAutoDisplay(true);");
            return;
        case BuiltinId::Display:
            EmitLine("QBX::Graphics::SetAutoDisplay(false);");
            EmitLine("QBX::Graphics::Present();");
            return;
        default:
            break;
        }

        if (upper == KeywordName(TokenKind::KwCls)) {
            EmitLine("QBX::Console::Cls();");
            return;
        }
        if (upper == KeywordName(TokenKind::KwLocate)) {
            std::string row = (call.args.size() > 0 && call.args[0]) ? GenExpr(*call.args[0]) : "0";
            std::string col = (call.args.size() > 1 && call.args[1]) ? GenExpr(*call.args[1]) : "0";
            std::string cursor = (call.args.size() > 2 && call.args[2]) ? GenExpr(*call.args[2]) : "-1";
            EmitLine("QBX::Console::Locate(static_cast<int64_t>(" + row + "), static_cast<int64_t>(" + col + "), static_cast<int32_t>(" + cursor + "));");
            return;
        }
        if (upper == KeywordName(TokenKind::KwColor)) {
            std::string fg = (call.args.size() > 0 && call.args[0]) ? GenExpr(*call.args[0]) : "-1";
            std::string bg = (call.args.size() > 1 && call.args[1]) ? GenExpr(*call.args[1]) : "-1";
            std::string border = (call.args.size() > 2 && call.args[2]) ? GenExpr(*call.args[2]) : "-1";
            EmitLine("QBX::Console::SetColor(static_cast<int32_t>(" + fg + "), static_cast<int32_t>(" + bg + "), static_cast<int32_t>(" + border + "));");
            return;
        }
        if (upper == KeywordName(TokenKind::KwWidth)) {
            std::string cols = (call.args.size() > 0 && call.args[0]) ? GenExpr(*call.args[0]) : "0";
            std::string rows = (call.args.size() > 1 && call.args[1]) ? GenExpr(*call.args[1]) : "0";
            EmitLine("QBX::Console::Width(static_cast<int64_t>(" + cols + "), static_cast<int64_t>(" + rows + "));");
            return;
        }
        if (upper == KeywordName(TokenKind::KwExtDest) && !call.args.empty()) {
            std::string arg = GenExpr(*call.args[0]);
            EmitLine("QBX::Graphics::Dest(static_cast<int64_t>(" + arg + "));");
            return;
        }
        if (upper == KeywordName(TokenKind::KwExtSource) && !call.args.empty()) {
            std::string arg = GenExpr(*call.args[0]);
            EmitLine("QBX::Graphics::Source(static_cast<int64_t>(" + arg + "));");
            return;
        }
        if (upper == KeywordName(TokenKind::KwExtFreeImage) && !call.args.empty()) {
            std::string arg = GenExpr(*call.args[0]);
            EmitLine("QBX::Graphics::FreeImage(static_cast<int64_t>(" + arg + "));");
            return;
        }
        if (upper == KeywordName(TokenKind::KwExtPutImage)) {
            int32_t srcIdx = 0;
            int32_t dstIdx = 1;
            if (call.args.size() >= 3 && call.args[0] && dynamic_cast<const IntLiteralExpr *>(call.args[0].get())) {
                // leading placeholder zero from _PUTIMAGE , src, dst
                srcIdx = 1;
                dstIdx = 2;
            }
            if (static_cast<std::size_t>(dstIdx) < call.args.size()) {
                std::string src = GenExpr(*call.args[srcIdx]);
                std::string dst = GenExpr(*call.args[dstIdx]);
                EmitLine("QBX::Graphics::PutImage(static_cast<int64_t>(" + src + "), static_cast<int64_t>(" + dst + "));");
            }
            return;
        }
        if (upper == Keyword::K__FONT && !call.args.empty()) {
            if (call.args[0]->type && call.args[0]->type->IsString()) {
                return;
            }
            std::string arg = GenExpr(*call.args[0]);
            EmitLine("QBX::Graphics::Font(static_cast<int64_t>(" + arg + "));");
            return;
        }
        if (upper == Keyword::K__PRINTSTRING && call.args.size() >= 3) {
            std::string x = GenExpr(*call.args[0]);
            std::string y = GenExpr(*call.args[1]);
            std::string text = GenExpr(*call.args[2]);
            EmitLine("QBX::Graphics::PrintStringAt(static_cast<int64_t>(" + x + "), static_cast<int64_t>(" + y + "), " + text + ".Data());");
            return;
        }
        if (upper == Keyword::K__SCREENSHOW) {
            EmitLine("QBX::Graphics::ShowWindow();");
            return;
        }
        if (upper == Keyword::K__SCREENHIDE) {
            EmitLine("QBX::Graphics::HideWindow();");
            return;
        }
        if (upper == Keyword::K__MOUSEHIDE) {
            EmitLine("QBX::Graphics::MouseHide();");
            return;
        }
        if (upper == Keyword::K__MOUSESHOW) {
            EmitLine("QBX::Graphics::MouseShow();");
            return;
        }
        if (upper == Keyword::K__ICON) {
            if (call.args.empty()) {
                EmitLine("QBX::Graphics::SetIcon();");
            } else {
                EmitLine("QBX::Graphics::SetIcon(static_cast<int64_t>(" + GenExpr(*call.args[0]) + "));");
            }
            return;
        }
        if (upper == KeywordName(TokenKind::KwExtTitle) && !call.args.empty()) {
            EmitLine("QBX::Graphics::SetTitle(" + GenExpr(*call.args[0]) + ");");
            return;
        }
        if (upper == Keyword::K__LIMIT || upper == Keyword::K__CONSOLE || upper == Keyword::K__CONTROLCHR || upper == Keyword::K__BLINK ||
            upper == Keyword::K__PALETTECOLOR) {
            return;
        }
        if (upper == KeywordName(TokenKind::KwChdir) && !call.args.empty()) {
            EmitLine("{ std::error_code __qbc_ec; std::filesystem::current_path(std::filesystem::path(" + GenExpr(*call.args[0]) + ".Data()), __qbc_ec); }");
            return;
        }
        if (upper == KeywordName(TokenKind::KwMkdir) && !call.args.empty()) {
            EmitLine("{ std::error_code __qbc_ec; std::filesystem::create_directory(std::filesystem::path(" + GenExpr(*call.args[0]) +
                     ".Data()), __qbc_ec); }");
            return;
        }
        if (upper == KeywordName(TokenKind::KwRmdir) && !call.args.empty()) {
            EmitLine("{ std::error_code __qbc_ec; std::filesystem::remove(std::filesystem::path(" + GenExpr(*call.args[0]) + ".Data()), __qbc_ec); }");
            return;
        }
        if (upper == Keyword::K_NAME && call.args.size() >= 2) {
            EmitLine("{ std::error_code __qbc_ec; std::filesystem::rename(std::filesystem::path(" + GenExpr(*call.args[0]) +
                     ".Data()), std::filesystem::path(" + GenExpr(*call.args[1]) + ".Data()), __qbc_ec); }");
            return;
        }
        if (upper == KeywordName(TokenKind::KwKill) && !call.args.empty()) {
            std::string pathExpr = GenExpr(*call.args[0]);
            EmitLine("QBX::FileSystem::Delete(" + pathExpr + ".Data());");
            return;
        }
        if (upper == KeywordName(TokenKind::KwShell)) {
            bool wait = (call.flags & 0x01) == 0; // _DONTWAIT clears the wait flag.
            bool hide = (call.flags & 0x02) != 0; // _HIDE sets the hide flag.
            if (call.args.empty()) {
                EmitLine("QBX::Shell::Open(" + std::string(hide ? "true" : "false") + ", " + std::string(wait ? "true" : "false") + ");");
            } else {
                std::string commandExpr = GenExpr(*call.args[0]);
                EmitLine("QBX::Shell::Run(" + commandExpr + ".Data(), " + std::string(hide ? "true" : "false") + ", " + std::string(wait ? "true" : "false") +
                         ");");
            }
            return;
        }

        if (upper == KeywordName(TokenKind::KwExtDest)) {
            if (!call.args.empty()) {
                EmitLine("QBX::Graphics::Dest(static_cast<int64_t>(" + GenExpr(*call.args[0]) + "));");
            }
            return;
        }
        if (upper == KeywordName(TokenKind::KwExtSource)) {
            if (!call.args.empty()) {
                EmitLine("QBX::Graphics::Source(static_cast<int64_t>(" + GenExpr(*call.args[0]) + "));");
            }
            return;
        }
        if (upper == KeywordName(TokenKind::KwExtFreeImage)) {
            if (!call.args.empty()) {
                EmitLine("QBX::Graphics::FreeImage(static_cast<int64_t>(" + GenExpr(*call.args[0]) + "));");
            }
            return;
        }
        if (upper == KeywordName(TokenKind::KwScreen)) {
            std::string mode = (call.args.size() > 0 && call.args[0]) ? GenExpr(*call.args[0]) : "0";
            std::string active = (call.args.size() > 2 && call.args[2]) ? GenExpr(*call.args[2]) : "0";
            std::string visual = (call.args.size() > 3 && call.args[3]) ? GenExpr(*call.args[3]) : "0";
            std::string passed = std::to_string(call.passedMask);
            EmitLine("QBX::Graphics::Screen(static_cast<int32_t>(" + mode + "), static_cast<int32_t>(" + active + "), static_cast<int32_t>(" + visual +
                     "), static_cast<int32_t>(" + passed + "));");
            return;
        }
        if (upper == KeywordName(TokenKind::KwPcopy) && call.args.size() >= 2) {
            std::string src = GenExpr(*call.args[0]);
            std::string dst = GenExpr(*call.args[1]);
            EmitLine("QBX::Graphics::PCopy(static_cast<int64_t>(" + src + "), static_cast<int64_t>(" + dst + "));");
            return;
        }
        if (upper == KeywordName(TokenKind::KwEnviron) && !call.args.empty()) {
            EmitLine("QBX::System::SetEnv(" + GenExpr(*call.args[0]) + ".Data());");
            return;
        }

        // _MEMFREE m — no-op for stack-referenced memory; heap memory freed elsewhere.
        if (upper == Keyword::K__MEMFREE) {
            EmitLine("/* _MEMFREE */");
            return;
        }

        // _MEMCOPY src, srcOffset, size TO dst, dstOffset
        if (upper == Keyword::K__MEMCOPY && call.args.size() >= 5) {
            const std::string srcOffset = call.args[1] ? GenExpr(*call.args[1]) : "0";
            const std::string copySize = call.args[2] ? GenExpr(*call.args[2]) : "0";
            const std::string dstOffset = call.args[4] ? GenExpr(*call.args[4]) : "0";
            EmitLine("std::memcpy(reinterpret_cast<void*>(static_cast<uintptr_t>(static_cast<intptr_t>(" + dstOffset +
                     "))), "
                     "reinterpret_cast<const void*>(static_cast<uintptr_t>(static_cast<intptr_t>(" +
                     srcOffset +
                     "))), "
                     "static_cast<std::size_t>(" +
                     copySize + "));");
            return;
        }

        // _MEMGET m, offset, dest — copy sizeof(dest) bytes from abs address offset into dest
        if (upper == Keyword::K__MEMGET && call.args.size() >= 3 && call.args[2]) {
            const std::string offsetExpr = call.args[1] ? GenExpr(*call.args[1]) : "0";
            const Expr *dest = call.args[2].get();
            const std::string destExpr = GenExpr(*dest);
            EmitLine("{");
            {
                IndentGuard guard(*this);
                EmitLine("auto& __mg_dst = " + destExpr + ";");
                EmitLine("const void* __mg_src = reinterpret_cast<const void*>(static_cast<uintptr_t>(static_cast<intptr_t>(" + offsetExpr + ")));");
                if (dest->type && dest->type->IsArray() && dest->type->elementType) {
                    if (dest->type->dynamicArray) {
                        const std::string elemType = dest->type->elementType->CppTypeName();
                        EmitLine("std::memcpy(__mg_dst.data(), __mg_src, __mg_dst.size() * sizeof(" + elemType + "));");
                    } else if (IsFixedArrayDataContiguous(*dest->type)) {
                        EmitLine("std::memcpy(" + FixedArrayDataPtrExpr(*dest->type, "__mg_dst") + ", __mg_src, " + BasicTypeSizeExpr(*dest->type) + ");");
                    } else {
                        EmitLine("std::memcpy(&__mg_dst, __mg_src, sizeof(__mg_dst));");
                    }
                } else {
                    const std::string destType = dest->type ? dest->type->CppTypeName() : "int32_t";
                    EmitLine("std::memcpy(&__mg_dst, __mg_src, sizeof(" + destType + "));");
                }
            }
            EmitLine("}");
            return;
        }

        // _MEMPUT m, offset, src — copy sizeof(src) bytes from src to abs address offset
        if (upper == Keyword::K__MEMPUT && call.args.size() >= 3 && call.args[2]) {
            const std::string offsetExpr = call.args[1] ? GenExpr(*call.args[1]) : "0";
            const Expr *src = call.args[2].get();
            const std::string srcExpr = GenExpr(*src);
            EmitLine("{");
            {
                IndentGuard guard(*this);
                EmitLine("const auto& __mp_src = " + srcExpr + ";");
                EmitLine("void* __mp_dst = reinterpret_cast<void*>(static_cast<uintptr_t>(static_cast<intptr_t>(" + offsetExpr + ")));");
                if (src->type && src->type->IsArray() && src->type->elementType) {
                    if (src->type->dynamicArray) {
                        const std::string elemType = src->type->elementType->CppTypeName();
                        EmitLine("std::memcpy(__mp_dst, __mp_src.data(), __mp_src.size() * sizeof(" + elemType + "));");
                    } else if (IsFixedArrayDataContiguous(*src->type)) {
                        EmitLine("std::memcpy(__mp_dst, " + FixedArrayDataPtrExpr(*src->type, "__mp_src") + ", " + BasicTypeSizeExpr(*src->type) + ");");
                    } else {
                        EmitLine("std::memcpy(__mp_dst, &__mp_src, sizeof(__mp_src));");
                    }
                } else {
                    const std::string srcType = src->type ? src->type->CppTypeName() : "int32_t";
                    EmitLine("std::memcpy(__mp_dst, &__mp_src, sizeof(" + srcType + "));");
                }
            }
            EmitLine("}");
            return;
        }

        // _MEMFILL m, offset, size, val — fill size bytes at offset with repeating pattern of val
        if (upper == Keyword::K__MEMFILL && call.args.size() >= 4 && call.args[3]) {
            const std::string offsetExpr = call.args[1] ? GenExpr(*call.args[1]) : "0";
            const std::string sizeExpr = call.args[2] ? GenExpr(*call.args[2]) : "0";
            const Expr *val = call.args[3].get();
            const std::string valExpr = GenExpr(*val);
            EmitLine("{");
            {
                IndentGuard guard(*this);
                EmitLine("uint8_t* __mf_base = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(static_cast<intptr_t>(" + offsetExpr + ")));");
                EmitLine("int64_t __mf_total = static_cast<int64_t>(" + sizeExpr + ");");
                // Check if val is integer literal 0 → use memset
                bool isZeroLit = false;
                if (auto *lit = dynamic_cast<const IntLiteralExpr *>(val)) {
                    if (lit->value == 0) {
                        isZeroLit = true;
                    }
                }
                if (isZeroLit) {
                    EmitLine("std::memset(__mf_base, 0, static_cast<std::size_t>(__mf_total));");
                } else if (val->type && val->type->IsArray() && val->type->elementType) {
                    // Array pattern: repeat the array data
                    EmitLine("{ const auto& __mf_val = " + valExpr + ";");
                    if (val->type->dynamicArray) {
                        const std::string elemType = val->type->elementType->CppTypeName();
                        EmitLine("  const void* __mf_pattern = __mf_val.data();");
                        EmitLine("  int64_t __mf_step = static_cast<int64_t>(__mf_val.size()) * static_cast<int64_t>(sizeof(" + elemType + "));");
                    } else {
                        EmitLine("  const void* __mf_pattern = &__mf_val;");
                        EmitLine("  int64_t __mf_step = static_cast<int64_t>(sizeof(__mf_val));");
                    }
                    EmitLine("  for (int64_t __mf_i = 0; __mf_step > 0 && __mf_i + __mf_step <= __mf_total; __mf_i += __mf_step)");
                    EmitLine("    std::memcpy(__mf_base + __mf_i, __mf_pattern, static_cast<std::size_t>(__mf_step)); }");
                } else {
                    // Scalar pattern
                    const std::string valType = val->type ? val->type->CppTypeName() : "int32_t";
                    EmitLine("{ auto __mf_val = " + valExpr + ";");
                    EmitLine("  int64_t __mf_step = static_cast<int64_t>(sizeof(" + valType + "));");
                    EmitLine("  for (int64_t __mf_i = 0; __mf_step > 0 && __mf_i + __mf_step <= __mf_total; __mf_i += __mf_step)");
                    EmitLine("    std::memcpy(__mf_base + __mf_i, &__mf_val, static_cast<std::size_t>(__mf_step)); }");
                }
            }
            EmitLine("}");
            return;
        }

        if (upper == Keyword::K__MIDISOUNDBANK && !call.args.empty()) {
            std::string bank = GenExpr(*call.args[0]);
            std::string options = call.args.size() > 1 ? GenExpr(*call.args[1]) : "QBX::DString()";
            EmitLine("QBX::Audio::LoadMidiSoundBank(" + bank + ", " + options + ");");
            return;
        }

        Symbol *procSymbol = symbols.LookupSubOrFunction(call.name, true);
        if (!procSymbol) {
            return;
        }

        // Bare function calls (without the CALL keyword) are rejected by the analyzer.
        // Defensive guard: do not emit a function call statement unless CALL was used.
        if (procSymbol->kind == SymbolKind::Function && !call.isExplicitCall) {
            return;
        }

        std::string callExpr = BuildUserCallExpr(call.name, call.args, procSymbol, call.location);
        if (!callExpr.empty()) {
            EmitLine(callExpr + ";");
        }
    }

    inline void CodeGenerator::GenGetPut(const GetPutStmt &) {}

    inline void CodeGenerator::GenData(const DataStmt &data) {
        for (const auto &item : data.items) {
            EmitLine("QBX::DataStore::Add(" + GenExpr(*item) + ");");
        }
    }

    inline void CodeGenerator::GenRead(const ReadStmt &read) {
        for (const auto &target : read.targets) {
            std::string typeName = target->type ? target->type->CppTypeName() : "int32_t";
            EmitLine(GenExpr(*target) + " = QBX::DataStore::Read<" + typeName + ">();");
        }
    }

    inline void CodeGenerator::GenRestore(const RestoreStmt &restore) {
        if (restore.label.has_value()) {
            // For labeled RESTORE, we need to find the DATA statement index.
            // Since we don't track DATA positions per label, fall back to beginning.
            EmitLine("QBX::DataStore::Restore();");
        } else {
            EmitLine("QBX::DataStore::Restore();");
        }
    }

    inline void CodeGenerator::GenLabel(const LabelStmt &label) {
        // Emit a null statement after the label so it is never the last thing
        // in a compound statement (C++20 labels cannot precede a '}' without an
        // intervening statement; this is allowed in C++23 but we target gnu++20).
        EmitLine(MangleLabel(label.label) + ": ;");
    }

    inline void CodeGenerator::GenGoto(const GotoStmt &gt) {
        EmitLine("goto " + MangleLabel(gt.label) + ";");
    }

    inline void CodeGenerator::GenOnGoto(const OnGotoStmt &ogt) {
        if (ogt.isGosub) {
            // ON ... GOSUB runtime support is not yet implemented; emit a no-op so
            // legacy programs still compile.
            (void)GenExpr(*ogt.selector);
            return;
        }

        // ON expression GOTO label1, label2, ...
        // Evaluate the expression and switch based on its value
        std::string selector = GenExpr(*ogt.selector);

        // Generate a switch statement; case values are 1-based
        EmitLine("switch (static_cast<int32_t>(" + selector + ")) {");
        {
            IndentGuard guard(*this);

            for (size_t i = 0; i < ogt.targets.size(); ++i) {
                // Case index is 1-based (first target is case 1, second is case 2, etc.)
                EmitLine("case " + std::to_string(i + 1) + ":");
                EmitLine("goto " + MangleLabel(ogt.targets[i]) + ";");
            }

            // Default: do nothing (fall through)
            EmitLine("default: break;");
        }
        EmitLine("}");
    }

    inline void CodeGenerator::GenTimer(const TimerStmt &) {
        // TIMER ON/OFF/STOP event scheduling is not yet implemented.
        (void)0;
    }

    inline void CodeGenerator::GenGosub(const GosubStmt &) {}

    inline void CodeGenerator::GenReturn(const ReturnStmt &) {}

    inline void CodeGenerator::GenExit(const ExitStmt &ex) {
        switch (ex.target) {
        case ExitStmt::Target::Sub:
            EmitLine("return;");
            break;
        case ExitStmt::Target::Function:
        case ExitStmt::Target::DefFn:
            if (!functionStack.empty()) {
                const FunctionDefStmt &func = *functionStack.back();
                EmitLine("return " + MangleVar(func.name, func.returnType) + ";");
            } else {
                EmitLine("return;");
            }
            break;
        case ExitStmt::Target::For:
        case ExitStmt::Target::Do:
        case ExitStmt::Target::While:
        case ExitStmt::Target::Select:
            EmitLine("break;");
            break;
        }
    }

    inline void CodeGenerator::GenEnd(const EndStmt &) {
        EmitLine("QBX::System::End();");
    }

    inline void CodeGenerator::GenSwap(const SwapStmt &sw) {
        if (!sw.a || !sw.b) {
            return;
        }
        EmitLine("std::swap(" + GenExpr(*sw.a) + ", " + GenExpr(*sw.b) + ");");
    }

    inline void CodeGenerator::GenErase(const EraseStmt &er) {
        for (const EraseStmt::Item &item : er.arrays) {
            if (item.memberObject) {
                // Deep member ERASE: ERASE obj(i).member1(j).leafMember
                // memberObject is the parent element; item.member is the leaf array field name.
                std::string parentExpr = GenExpr(*item.memberObject);

                // Determine member type from the parent type.
                std::string memberTypeName;
                if (item.memberObject->type) {
                    const TypeRef *parentType = item.memberObject->type.get();
                    // Unwrap array to element type if needed (e.g., MemberExpr returns array elem).
                    if (parentType->IsArray() && parentType->elementType) {
                        parentType = parentType->elementType.get();
                    }
                    if (parentType->IsUserType()) {
                        const UserTypeInfo *udti = types.FindUserType(parentType->userTypeName);
                        if (udti) {
                            if (const UserTypeField *fld = udti->FindField(item.member)) {
                                const TypeRef *fldType = fld->type.get();
                                if (fldType) {
                                    memberTypeName = fldType->CppTypeName();
                                }
                            }
                        }
                    }
                }

                // Normalize member name via the type system (case-insensitive).
                std::string resolvedMember = item.member;
                if (item.memberObject->type) {
                    const TypeRef *parentType = item.memberObject->type.get();
                    if (parentType->IsArray() && parentType->elementType) {
                        parentType = parentType->elementType.get();
                    }
                    if (parentType->IsUserType()) {
                        const UserTypeInfo *udti = types.FindUserType(parentType->userTypeName);
                        if (udti) {
                            if (const UserTypeField *fld = udti->FindField(item.member)) {
                                resolvedMember = fld->name;
                            }
                        }
                    }
                }

                if (memberTypeName.empty()) {
                    memberTypeName = "std::decay_t<decltype(" + parentExpr + "." + resolvedMember + ")>";
                }
                EmitLine(parentExpr + "." + resolvedMember + " = " + memberTypeName + "{};");
                continue;
            }

            if (!item.member.empty()) {
                // Member array erase: ERASE obj.MEMBER or ERASE obj(idx).MEMBER
                Symbol *symbol = symbols.Lookup(item.name);
                if (!symbol) {
                    continue;
                }
                const TypeRef &arrType = symbol->type ? *symbol->type : *BuiltinType::Single();
                std::string varName = MangleVar(symbol->name, arrType);

                // Look up the field type to determine the correct zero initializer.
                std::string memberTypeName;
                const TypeRef *elemType = arrType.IsArray() && arrType.elementType ? arrType.elementType.get() : &arrType;
                if (elemType->IsUserType()) {
                    const UserTypeInfo *udti = types.FindUserType(elemType->userTypeName);
                    if (udti) {
                        if (const UserTypeField *fld = udti->FindField(item.member)) {
                            const TypeRef *fldType = fld->type.get();
                            if (fldType) {
                                memberTypeName = fldType->CppTypeName();
                            }
                        }
                    }
                }
                if (memberTypeName.empty()) {
                    memberTypeName = "std::decay_t<decltype(" + varName + "." + item.member + ")>";
                }

                if (item.index && arrType.IsArray()) {
                    // Indexed: ERASE obj(idx).MEMBER — only erase that element's member.
                    int64_t lower = 0;
                    if (!arrType.dimensions.empty()) {
                        lower = arrType.dimensions[0].lower;
                    }
                    std::string idxExpr = GenExpr(*item.index);
                    std::string accessExpr = varName + "[" + idxExpr;
                    if (lower != 0) {
                        accessExpr += " - " + std::to_string(lower);
                    }
                    accessExpr += "]";
                    EmitLine(accessExpr + "." + item.member + " = " + memberTypeName + "{};");
                } else if (arrType.IsArray()) {
                    // No index: erase member across all elements.
                    EmitLine("for (auto &__erase_elem : " + varName + ") { __erase_elem." + item.member + " = " + memberTypeName + "{}; }");
                } else {
                    // Scalar UDT: fill the member array.
                    EmitLine(varName + "." + item.member + " = " + memberTypeName + "{};");
                }
                continue;
            }

            // Plain array erase: ERASE arrayName
            Symbol *symbol = symbols.Lookup(item.name, SymbolKind::Array);
            if (!symbol) {
                continue;
            }

            const TypeRef &arrayType = symbol->type ? *symbol->type : *BuiltinType::Single();
            std::string varName = MangleVar(symbol->name, arrayType);
            if (symbol->isDynamic || (arrayType.IsArray() && arrayType.dynamicArray)) {
                // Dynamic (REDIM) array: ERASE deallocates it.
                bool isParamVar = std::find_if(functionLocalVariables.begin(), functionLocalVariables.end(),
                                               [&](const LocalVarInfo &info) { return info.name == varName && info.isParam; }) != functionLocalVariables.end();
                if (!isParamVar) {
                    EmitLine(varName + ".clear();");
                }
                const std::size_t declaredDims = arrayType.dimensions.empty() ? 1 : arrayType.dimensions.size();
                for (std::size_t d = 0; d < declaredDims; ++d) {
                    EmitLine(varName + "__sz_" + std::to_string(d) + " = 0LL;");
                }
            } else {
                // Static (DIM) array: ERASE reinitializes to zero/default.
                EmitLine(varName + " = " + arrayType.CppTypeName() + "{};");
            }
        }
    }

    inline void CodeGenerator::GenLine(const LineStmt &line) {
        std::string x1 = line.startOmitted ? "QBX::Graphics::GetCursorX()" : GenCoordinate(line.start, true);
        std::string y1 = line.startOmitted ? "QBX::Graphics::GetCursorY()" : GenCoordinate(line.start, false);
        std::string x2 = GenCoordinate(line.end, true);
        std::string y2 = GenCoordinate(line.end, false);
        std::string color = line.color ? ("static_cast<uint32_t>(" + GenExpr(*line.color) + ")") : "0xFFFFFFFF";
        int32_t flags = 0;
        if (line.style == LineStmt::Style::Box) {
            flags = 1;
        } else if (line.style == LineStmt::Style::BoxFilled) {
            flags = 2;
        }
        std::string style = line.styleExpr ? ("static_cast<int32_t>(" + GenExpr(*line.styleExpr) + ")") : "0";
        std::string pattern = "0";
        EmitLine("QBX::Graphics::Line(" + x1 + ", " + y1 + ", " + x2 + ", " + y2 + ", " + color + ", " + style + ", " + pattern + ", " + std::to_string(flags) +
                 ");");
    }

    inline void CodeGenerator::GenCircle(const CircleStmt &circle) {
        std::string x = GenCoordinate(circle.center, true);
        std::string y = GenCoordinate(circle.center, false);
        std::string r = circle.radius ? ("static_cast<double>(" + GenExpr(*circle.radius) + ")") : "0.0";
        std::string color = circle.color ? ("static_cast<uint32_t>(" + GenExpr(*circle.color) + ")") : "0xFFFFFFFF";
        std::string start = circle.startAngle ? GenExpr(*circle.startAngle) : "0.0";
        std::string end = circle.endAngle ? GenExpr(*circle.endAngle) : "6.283185307179586";
        std::string aspect = circle.aspect ? GenExpr(*circle.aspect) : "1.0";
        EmitLine("QBX::Graphics::Circle(" + x + ", " + y + ", " + r + ", " + color + ", " + start + ", " + end + ", " + aspect + ", 0);");
    }

    inline void CodeGenerator::GenPaint(const PaintStmt &paint) {
        std::string x = GenCoordinate(paint.center, true);
        std::string y = GenCoordinate(paint.center, false);
        std::string border = paint.border ? ("static_cast<uint32_t>(" + GenExpr(*paint.border) + ")") : "0xFFFFFFFF";
        if (paint.fill && paint.fill->type && paint.fill->type->IsString()) {
            std::string fill = "(" + GenExpr(*paint.fill) + ")";
            EmitLine("QBX::Graphics::Paint(" + x + ", " + y + ", " + fill + ", " + border + ");");
        } else {
            std::string fill = paint.fill ? ("static_cast<uint32_t>(" + GenExpr(*paint.fill) + ")") : "0xFFFFFFFF";
            EmitLine("QBX::Graphics::Paint(" + x + ", " + y + ", " + fill + ", " + border + ");");
        }
    }

    inline void CodeGenerator::GenPset(const PsetStmt &pset) {
        std::string x = GenCoordinate(pset.point, true);
        std::string y = GenCoordinate(pset.point, false);
        std::string color = "0xFFFFFFFF";
        if (pset.color) {
            color = "static_cast<uint32_t>(" + GenExpr(*pset.color) + ")";
        } else if (pset.isPreset) {
            color = "0";
        }
        EmitLine("QBX::Graphics::PSet(" + x + ", " + y + ", " + color + ");");
    }

    inline void CodeGenerator::GenOnError(const OnErrorStmt &oe) {
        // ON _LOCAL ERROR semantics (PDS 7.1): the guard is only meaningful inside a procedure.
        // At module level it behaves like plain ON ERROR (no RAII auto-restore).
        // The guard itself is emitted proactively at the procedure entry by GenSubDef/GenFunctionDef
        // (via ProcBodyHasLocalError pre-scan), so the lambda below is a no-op in the common path.
        const bool inProc = !subStack.empty() || !functionStack.empty();
        auto emitLocalGuard = [&]() {
            if (oe.isLocal && inProc && !localErrGuardEmittedInProc) {
                // This branch is a safety net; normally the guard is pre-emitted by GenSubDef/GenFunctionDef.
                EmitLine("QBX::LocalErrorScope __qbc_local_err_guard_" + std::to_string(++localErrGuardCounter) + "{};");
                localErrGuardEmittedInProc = true;
            }
        };

        switch (oe.mode) {
        case OnErrorStmt::Mode::Disable:
            emitLocalGuard();
            EmitLine("QBX::Error::SetGotoLine(0);");
            // For plain ON ERROR GOTO 0 also clear the handler history stack.
            // For ON _LOCAL ERROR GOTO 0 inside a procedure we do NOT clear the stack.
            if (!oe.isLocal || !inProc) {
                EmitLine("QBX::Error::ClearHandlerHistory();");
            }
            break;
        case OnErrorStmt::Mode::ResumeNext:
            emitLocalGuard();
            EmitLine("QBX::Error::SetGotoLine(-1);");
            break;
        case OnErrorStmt::Mode::GotoLabel:
            if (oe.label.has_value()) {
                int32_t handlerId = EnsureErrorHandlerId(oe.label.value());
                if (oe.isLocal) {
                    localHandlerIds.insert(handlerId);
                    emitLocalGuard();
                }
                EmitLine("QBX::Error::SetGotoLine(" + std::to_string(handlerId) + ");");
            }
            break;
        case OnErrorStmt::Mode::NewHandler:
            if (oe.label.has_value()) {
                int32_t handlerId = EnsureErrorHandlerId(oe.label.value());
                EmitLine("QBX::Error::PushHandlerHistory(QBX::Error::GetGotoLine());");
                EmitLine("QBX::Error::SetGotoLine(" + std::to_string(handlerId) + ");");
            }
            break;
        case OnErrorStmt::Mode::LastHandler:
            EmitLine("if (QBX::Error::HasHandlerHistory()) {");
            {
                IndentGuard guard(*this);
                EmitLine("int32_t __qbc_last_handler = 0;");
                EmitLine("if (QBX::Error::PopHandlerHistory(__qbc_last_handler)) {");
                {
                    IndentGuard guard2(*this);
                    EmitLine("QBX::Error::SetGotoLine(__qbc_last_handler);");
                }
                EmitLine("}");
            }
            EmitLine("} else {");
            {
                IndentGuard guard(*this);
                EmitLine("QBX::Error::SetGotoLine(0);");
            }
            EmitLine("}");
            break;
        }
    }

    inline void CodeGenerator::GenResume(const ResumeStmt &res) {
        if (inErrorHandlerThunk) {
            if (res.resumeNext) {
                EmitLine("return 1;");
                return;
            }
            if (!res.label.has_value()) {
                EmitLine("return 2;");
                return;
            }
            EmitLine("return 0;");
            return;
        }

        EmitLine("if (!QBX::Error::IsHandling()) { QBX::Error::Raise(QBX::Error::Code::ResumeWithoutError); }");
        EmitLine("QBX::Error::SetHandling(false);");
        EmitLine("QBX::Error::SetErr(QBX::Error::Code::NoError);");

        if (res.resumeNext) {
            EmitLine("if (__qbc_resume_next_stmt != 0) { __qbc_resume_stmt = __qbc_resume_next_stmt; goto __qbc_resume_dispatch; }");
            EmitLine("QBX::Error::Raise(QBX::Error::Code::NoResume);");
            return;
        }

        if (res.label.has_value()) {
            EmitLine("goto " + MangleLabel(res.label.value()) + ";");
            return;
        }

        EmitLine("if (__qbc_resume_retry_stmt != 0) { __qbc_resume_stmt = __qbc_resume_retry_stmt; goto __qbc_resume_dispatch; }");
        EmitLine("QBX::Error::Raise(QBX::Error::Code::NoResume);");
    }

    inline void CodeGenerator::GenError(const ErrorStmt &err) {
        if (err.code) {
            EmitLine("QBX::Error::Raise(static_cast<QBX::Error::Code>(" + GenExpr(*err.code) + "));");
        } else {
            EmitLine("QBX::Error::Raise(QBX::Error::Code::IllegalFunctionCall);");
        }
    }

    inline void CodeGenerator::GenAssert(const AssertStmt &assertStmt) {
        if (!opts.metadata || !opts.metadata->assertsEnabled) {
            return;
        }

        std::string condExpr = "static_cast<bool>(" + GenExpr(*assertStmt.condition) + ")";
        std::string msgExpr = assertStmt.message ? GenExpr(*assertStmt.message) : "QBX::DString()";
        const std::string includedFile = assertStmt.location.file.empty() ? sourcePath : assertStmt.location.file;
        const int32_t sourceLine = assertStmt.location.line > 0 ? assertStmt.location.line : 0;
        const std::string consoleFlag = opts.metadata->assertsConsole ? "true" : "false";

        EmitLine("QBX::Error::Assert(" + condExpr + ", " + msgExpr + ", " + consoleFlag + ", " + std::to_string(sourceLine) + ", \"" +
                 EscapeCppStringLiteral(includedFile) + "\", \"" + EscapeCppStringLiteral(sourcePath) + "\");");
    }

    inline void CodeGenerator::GenRandomize(const RandomizeStmt &) {}

    inline std::string CodeGenerator::GenExpr(const Expr &expr) {
        if (auto *lit = dynamic_cast<const IntLiteralExpr *>(&expr)) {
            return GenIntLiteral(*lit);
        }
        if (auto *lit = dynamic_cast<const FloatLiteralExpr *>(&expr)) {
            return GenFloatLiteral(*lit);
        }
        if (auto *lit = dynamic_cast<const StringLiteralExpr *>(&expr)) {
            return GenStringLiteral(*lit);
        }
        if (auto *var = dynamic_cast<const VariableExpr *>(&expr)) {
            return GenVariable(*var);
        }
        if (auto *unary = dynamic_cast<const UnaryExpr *>(&expr)) {
            return GenUnary(*unary);
        }
        if (auto *bin = dynamic_cast<const BinaryExpr *>(&expr)) {
            return GenBinary(*bin);
        }
        if (auto *call = dynamic_cast<const CallExpr *>(&expr)) {
            return GenCall(*call);
        }
        if (auto *idx = dynamic_cast<const IndexExpr *>(&expr)) {
            return GenIndex(*idx);
        }
        if (auto *mem = dynamic_cast<const MemberExpr *>(&expr)) {
            return GenMember(*mem);
        }
        if (auto *cast = dynamic_cast<const CastExpr *>(&expr)) {
            return GenCast(*cast);
        }
        if (auto *typeLit = dynamic_cast<const TypeLiteralExpr *>(&expr)) {
            (void)typeLit;
            return "0";
        }
        return "0";
    }

    inline std::string CodeGenerator::GenIntLiteral(const IntLiteralExpr &lit) {
        auto emitSigned = [](int64_t value) -> std::string {
            if (value == std::numeric_limits<int64_t>::min()) {
                return "static_cast<int64_t>(0x8000000000000000ULL)";
            }
            return "static_cast<int64_t>(" + std::to_string(value) + "LL)";
        };

        auto emitUnsignedFromBits = [](uint64_t bits) -> std::string {
            std::ostringstream ss;
            ss << "static_cast<uint64_t>(0x" << std::hex << std::uppercase << bits << "ULL)";
            return ss.str();
        };

        if (lit.type && lit.type->IsUnsigned()) {
            return emitUnsignedFromBits(static_cast<uint64_t>(lit.value));
        }
        return emitSigned(lit.value);
    }

    inline std::string CodeGenerator::GenFloatLiteral(const FloatLiteralExpr &lit) {
        std::ostringstream ss;
        ss.precision(std::numeric_limits<long double>::max_digits10);
        ss << lit.value;
        return ss.str();
    }

    inline std::string CodeGenerator::GenStringLiteral(const StringLiteralExpr &lit) {
        return "QBX::DString(\"" + EscapeCppStringLiteral(lit.value) + "\")";
    }

    inline std::string CodeGenerator::GenVariable(const VariableExpr &var) {
        std::string upper = QBX::String::ToUpper(var.name);
        const BuiltinId builtinId = Builtins::Get().Classify(upper);

        if (upper == Keyword::K__TRUE || upper == KeywordName(TokenKind::KwOn)) {
            return "QBX::QBTrue";
        }
        if (upper == Keyword::K__FALSE || upper == KeywordName(TokenKind::KwOff)) {
            return "QBX::QBFalse";
        }

        switch (Builtins::Get().Classify(upper)) {
        case BuiltinId::AutoDisplay:
            return "static_cast<int32_t>(QBX::Graphics::AutoDisplay() ? -1 : 0)";
        case BuiltinId::Display:
            return "static_cast<int64_t>(QBX::Graphics::GetDisplayHandle())";
        case BuiltinId::BackgroundColor:
            return "QBX::Graphics::BackgroundColor()";
        default:
            break;
        }

        if (upper == Keyword::K__CONSOLE) {
            return "QBX::Graphics::ConsoleImageHandle()";
        }
        if (upper == Keyword::K__MOUSEINPUT) {
            return "QBX::Input::MouseInput()";
        }
        if (upper == Keyword::K__MOUSEX) {
            return "QBX::Input::MouseX()";
        }
        if (upper == Keyword::K__MOUSEY) {
            return "QBX::Input::MouseY()";
        }
        if (upper == Keyword::K__MOUSEWHEEL) {
            return "QBX::Input::MouseWheel()";
        }
        if (upper == KeywordName(TokenKind::KwExtKeyhit)) {
            return "QBX::Input::KeyHit()";
        }
        if (upper == KeywordName(TokenKind::KwExtDest)) {
            return "static_cast<int64_t>(QBX::Graphics::GetDest())";
        }
        if (upper == KeywordName(TokenKind::KwExtSource)) {
            return "static_cast<int64_t>(QBX::Graphics::GetSource())";
        }
        if (upper == Keyword::K__WIDTH) {
            return "QBX::Console::ScreenWidth()";
        }
        if (upper == Keyword::K__HEIGHT) {
            return "QBX::Console::ScreenHeight()";
        }
        if (upper == Keyword::K__FONTWIDTH) {
            return "QBX::Graphics::FontWidth()";
        }
        if (upper == Keyword::K__FONTHEIGHT) {
            return "QBX::Graphics::FontHeight()";
        }
        if (upper == Keyword::K__RESIZE) {
            return "QBX::Input::Resize()";
        }
        if (upper == Keyword::K__RESIZEWIDTH) {
            return "QBX::Input::ResizeWidth()";
        }
        if (upper == Keyword::K__RESIZEHEIGHT) {
            return "QBX::Input::ResizeHeight()";
        }
        if (upper == Keyword::K__DEVICES) {
            return "QBX::Input::Devices()";
        }
        if (upper == Keyword::K__SCREENX) {
            return "QBX::Graphics::ScreenX()";
        }
        if (upper == Keyword::K__SCREENY) {
            return "QBX::Graphics::ScreenY()";
        }
        if (upper == Keyword::K__SCREENEXISTS) {
            return "QBX::Graphics::ScreenExists()";
        }
        if (upper == Keyword::K__SCREENICON) {
            return "QBX::Graphics::ScreenIcon()";
        }
        if (upper == Keyword::K__DESKTOPWIDTH) {
            return "QBX::Graphics::DesktopWidth()";
        }
        if (upper == Keyword::K__DESKTOPHEIGHT) {
            return "QBX::Graphics::DesktopHeight()";
        }
        if (upper == Keyword::K__WINDOWHANDLE) {
            return "QBX::Graphics::WindowHandle()";
        }
        if (upper == Keyword::K__WINDOWHASFOCUS) {
            return "QBX::Graphics::WindowHasFocus()";
        }
        if (upper == Keyword::K__TITLE_DOLLAR) {
            return "QBX::Graphics::Title()";
        }
        if (builtinId == BuiltinId::Rnd) {
            return "QBX::Math::Rnd<float>()";
        }
        if (builtinId == BuiltinId::Pi) {
            return "QBX::Math::Pi<double>()";
        }
        if (upper == Keyword::K__FILES_DOLLAR) {
            return "([&]() -> QBX::DString { if (__qbc_files_enum_index < __qbc_files_enum.size()) return __qbc_files_enum[__qbc_files_enum_index++]; return "
                   "QBX::DString(\"\"); }())";
        }
        if (upper == Keyword::K_FREEFILE) {
            return "QBX::FileSystem::FreeFile()";
        }
        if (upper == Keyword::K_ERR) {
            return "QBX::Error::Number()";
        }
        if (upper == Keyword::K_ERL) {
            return "QBX::Error::Line()";
        }
        if (upper == Keyword::K__ERRORLINE) {
            return "QBX::Error::Line()";
        }
        if (upper == Keyword::K__INCLERRORLINE) {
            return "QBX::Error::IncludedLine()";
        }
        if (upper == Keyword::K__INCLERRORFILE_DOLLAR) {
            return "QBX::Error::IncludedFile()";
        }
        if (upper == Keyword::K__ERRORFILE_DOLLAR) {
            return "QBX::Error::File()";
        }
        if (upper == Keyword::K__ERRORMESSAGE_DOLLAR || upper == Keyword::K__ERROR_DOLLAR) {
            return "QBX::Error::Message()";
        }
        if (upper == Keyword::K_INKEY_DOLLAR) {
            return "QBX::Input::Inkey()";
        }
        if (upper == Keyword::K_DATE_DOLLAR) {
            return "QBX::Clock::Date()";
        }
        if (upper == Keyword::K_TIME_DOLLAR) {
            return "QBX::Clock::Time()";
        }
        if (std::string inlined = ResolveConstInlineValue(var.name); !inlined.empty()) {
            return inlined;
        }

        // First try collected local variables (function scopes are popped after semantic analysis).
        // Use the mangled name derived from the resolved type so a$ only matches a$ and not a%.
        std::string expectedVarName;
        if (var.type) {
            expectedVarName = MangleVar(var.name, *var.type);
        } else {
            expectedVarName = MangleVar(var.name, TypeRefValueFromSuffix(var.name));
        }
        auto varIt =
            std::find_if(functionLocalVariables.begin(), functionLocalVariables.end(), [&](const LocalVarInfo &info) { return info.name == expectedVarName; });
        if (varIt != functionLocalVariables.end()) {
            return varIt->name;
        }

        Symbol *symbol = symbols.Lookup(var.name);
        if (!symbol && symbols.RootScope()) {
            symbol = symbols.RootScope()->LookupLocal(var.name);
        }
        if (!symbol) {
            std::string baseName(StripTypeSuffix(var.name));
            if (baseName != var.name) {
                // The variable has an explicit type suffix. Only reuse the base
                // name if it already exists with the same type as the suffix.
                Symbol *baseSymbol = symbols.Lookup(baseName);
                if (!baseSymbol && symbols.RootScope()) {
                    baseSymbol = symbols.RootScope()->LookupLocal(baseName);
                }
                if (baseSymbol && baseSymbol->type) {
                    TypeRef suffixType = TypeRefValueFromSuffix(var.name);
                    if (baseSymbol->type->kind == suffixType.kind) {
                        symbol = baseSymbol;
                    } else if (baseSymbol->type->IsArray() && baseSymbol->type->elementType && baseSymbol->type->elementType->kind == suffixType.kind) {
                        symbol = baseSymbol;
                    }
                }
            }
            if (!symbol) {
                for (std::string_view suffix : kQbLookupSuffixes) {
                    std::string candidate = baseName + std::string(suffix);
                    symbol = symbols.Lookup(candidate);
                    if (!symbol && symbols.RootScope()) {
                        symbol = symbols.RootScope()->LookupLocal(candidate);
                    }
                    if (symbol) {
                        break;
                    }
                }
            }
        }

        if (symbol && symbol->kind == SymbolKind::Constant) {
            const TypeRef &type = symbol->type ? *symbol->type : *BuiltinType::Single();
            if (symbol->constIsStr || type.IsString()) {
                return "QBX::DString(\"" + EscapeCppStringLiteral(symbol->constStr) + "\")";
            }
            if (symbol->constIsFloat || type.kind == TypeRef::Kind::Single || type.kind == TypeRef::Kind::Double || type.kind == TypeRef::Kind::Float) {
                std::ostringstream ss;
                ss.precision(std::numeric_limits<long double>::max_digits10);
                ss << symbol->constFloat;
                return "static_cast<" + type.CppTypeName() + ">(" + ss.str() + ")";
            }
            if (type.IsUnsigned()) {
                std::ostringstream ss;
                ss << "static_cast<" << type.CppTypeName() << ">(0x" << std::hex << std::uppercase << static_cast<uint64_t>(symbol->constInt) << "ULL)";
                return ss.str();
            }
            if (symbol->constInt == std::numeric_limits<int64_t>::min()) {
                return "static_cast<" + type.CppTypeName() + ">(0x8000000000000000ULL)";
            }
            return "static_cast<" + type.CppTypeName() + ">(" + std::to_string(symbol->constInt) + "LL)";
        }

        if (symbol && symbol->kind == SymbolKind::Function) {
            if (!functionStack.empty()) {
                const FunctionDefStmt &currentFn = *functionStack.back();
                std::string currentUpper = QBX::String::ToUpper(currentFn.name);
                std::string symbolUpper = QBX::String::ToUpper(symbol->name);
                if (currentUpper == symbolUpper) {
                    return MangleVar(currentFn.name, currentFn.returnType);
                }
            }
            // An unparenthesised function name in an expression is a call with no
            // explicit arguments. Route through GenCall so default values and BYREF
            // temporaries are handled the same as an explicit Foo%() call.
            CallExpr call;
            call.location = var.location;
            call.name = symbol->name;
            call.type = symbol->type ? symbol->type : BuiltinType::Single();
            return GenCall(call);
        }

        if (symbol) {
            return MangleVar(symbol->name, symbol->type ? *symbol->type : *BuiltinType::Single());
        }

        if (upper == Keyword::K_COMMAND_DOLLAR) {
            return "QBX::System::Command()";
        }
        if (upper == Keyword::K_CURDIR_DOLLAR) {
            return "QBX::System::CurrentDirectory()";
        }

        if (!var.name.empty() && (var.name[0] == '_' || upper == Keyword::K_TIMER || upper == Keyword::K_COMMANDCOUNT)) {
            if (upper == Keyword::K_TIMER) {
                return "static_cast<double>(QBX::Clock::Timer())";
            }
            if (upper == Keyword::K__STARTDIR_DOLLAR) {
                return "QBX::System::StartDirectory()";
            }
            if (upper == Keyword::K__OS_DOLLAR) {
                return "QBX::System::OperatingSystem()";
            }
            if (var.type && var.type->IsString()) {
                return "QBX::DString(\"\")";
            }
            return "static_cast<int64_t>(0)";
        }

        if (var.type) {
            return MangleVar(var.name, *var.type);
        }

        std::shared_ptr<TypeRef> inferredType = TypeRefFromSuffix(var.name);
        if (!inferredType) {
            inferredType = BuiltinType::Single();
        }
        return MangleVar(var.name, *inferredType);
    }

    inline std::string CodeGenerator::GenUnary(const UnaryExpr &unary) {
        std::string operand = GenExpr(*unary.operand);
        if (unary.op == TokenKind::Plus) {
            return "(+" + operand + ")";
        }
        if (unary.op == TokenKind::Minus) {
            return "(-" + operand + ")";
        }
        if (unary.op == TokenKind::KwNot) {
            std::string bitType = unary.type ? unary.type->CppTypeName() : "int32_t";
            return "QBX::OpNot(static_cast<" + bitType + ">(" + operand + "))";
        }
        if (unary.op == TokenKind::KwExtNegate) {
            return "QBX::OpNegate(" + operand + ")";
        }
        return "(" + operand + ")";
    }

    inline std::string CodeGenerator::GenBinary(const BinaryExpr &bin) {
        std::string lhs = GenExpr(*bin.left);
        std::string rhs = GenExpr(*bin.right);
        switch (bin.op) {
        case TokenKind::Plus:
            if (bin.type && bin.type->IsString()) {
                // Ensure fixed-length strings and mixed string operands are converted
                // to DString before concatenation, since FString has no operator+.
                return "(QBX::DString(" + lhs + ") + QBX::DString(" + rhs + "))";
            }
            return "(" + lhs + " + " + rhs + ")";
        case TokenKind::Minus:
            return "(" + lhs + " - " + rhs + ")";
        case TokenKind::Star:
            return "(" + lhs + " * " + rhs + ")";
        case TokenKind::Slash:
            return "QBX::OpDiv(static_cast<double>(" + lhs + "), static_cast<double>(" + rhs + "))";
        case TokenKind::Backslash:
            return "QBX::OpIDiv(static_cast<int64_t>(" + lhs + "), static_cast<int64_t>(" + rhs + "))";
        case TokenKind::KwMod:
            return "QBX::OpMod(static_cast<int64_t>(" + lhs + "), static_cast<int64_t>(" + rhs + "))";
        case TokenKind::Caret:
            return "QBX::OpPow(static_cast<double>(" + lhs + "), static_cast<double>(" + rhs + "))";
        case TokenKind::Eq:
            return "QBX::ToQBBool(" + lhs + " == " + rhs + ")";
        case TokenKind::NotEq:
            return "QBX::ToQBBool(" + lhs + " != " + rhs + ")";
        case TokenKind::Lt:
            return "QBX::ToQBBool(" + lhs + " < " + rhs + ")";
        case TokenKind::LtEq:
            return "QBX::ToQBBool(" + lhs + " <= " + rhs + ")";
        case TokenKind::Gt:
            return "QBX::ToQBBool(" + lhs + " > " + rhs + ")";
        case TokenKind::GtEq:
            return "QBX::ToQBBool(" + lhs + " >= " + rhs + ")";
        case TokenKind::KwAnd:
        case TokenKind::KwOr:
        case TokenKind::KwXor:
        case TokenKind::KwEqv:
        case TokenKind::KwImp: {
            std::string bitType = bin.type ? bin.type->CppTypeName() : "int32_t";
            std::string opName;
            switch (bin.op) {
            case TokenKind::KwAnd:
                opName = "OpAnd";
                break;
            case TokenKind::KwOr:
                opName = "OpOr";
                break;
            case TokenKind::KwXor:
                opName = "OpXor";
                break;
            case TokenKind::KwEqv:
                opName = "OpEqv";
                break;
            case TokenKind::KwImp:
                opName = "OpImp";
                break;
            default:
                break;
            }
            // Wrap in a lambda to force left-to-right evaluation of lhs and rhs.
            return "[&]() { auto __lhs = static_cast<" + bitType + ">(" + lhs + "); auto __rhs = static_cast<" + bitType + ">(" + rhs +
                   "); return QBX::" + opName + "(__lhs, __rhs); }()";
        }
        case TokenKind::KwExtAndAlso:
            // Short-circuit: only evaluate rhs if lhs is true.
            return "QBX::ToQBBool(QBX::ToQBBool(" + lhs + ") && QBX::ToQBBool(" + rhs + "))";
        case TokenKind::KwExtOrElse:
            // Short-circuit: only evaluate rhs if lhs is false.
            return "QBX::ToQBBool(QBX::ToQBBool(" + lhs + ") || QBX::ToQBBool(" + rhs + "))";
        default:
            return "(" + lhs + " + " + rhs + ")";
        }
    }

    inline std::string CodeGenerator::BuildUserCallExpr(const std::string &name, const std::vector<ExprPtr> &args, Symbol *procSymbol,
                                                        const SourceLocation &loc) {
        if (!procSymbol || (procSymbol->kind != SymbolKind::Sub && procSymbol->kind != SymbolKind::Function)) {
            return "";
        }

        std::string procName;
        const std::vector<ParamDecl> *paramSource = nullptr;
        std::vector<ParamDecl> extParams;

        if (procSymbol->kind == SymbolKind::Sub) {
            procName = MangleSub(name);
            auto subIt = subDefs.find(procName);
            if (subIt != subDefs.end() && subIt->second) {
                paramSource = &subIt->second->params;
            }
        } else {
            TypeRef returnType = procSymbol->type ? *procSymbol->type : TypeRef{};
            if (returnType.kind == TypeRef::Kind::Unknown) {
                returnType = TypeRefValueFromSuffix(name);
            }
            procName = MangleFunction(name, returnType);
            auto fnIt = functionDefs.find(procName);
            if (fnIt != functionDefs.end() && fnIt->second) {
                paramSource = &fnIt->second->params;
            }
        }

        if (!paramSource && !procSymbol->params.empty()) {
            extParams.reserve(procSymbol->params.size());
            for (const auto &p : procSymbol->params) {
                ParamDecl pd;
                pd.name = p.name;
                pd.type = p.type ? *p.type : TypeRef{};
                pd.isArray = p.isArray;
                pd.byVal = p.byVal;
                pd.isConst = p.isConst;
                extParams.push_back(std::move(pd));
            }
            paramSource = &extParams;
        }

        size_t argCount = args.size();
        size_t targetCount = paramSource ? paramSource->size() : argCount;

        bool needsByRefTemps = false;
        std::vector<std::pair<std::string, std::string>> builtArgs; // (expr, tempDecl)
        builtArgs.reserve(targetCount);
        for (size_t i = 0; i < targetCount; ++i) {
            const ParamDecl *param = (paramSource && i < paramSource->size()) ? &(*paramSource)[i] : nullptr;
            const Expr *arg = (i < argCount && args[i]) ? args[i].get() : nullptr;

            std::string tempDecl;
            std::string argExpr;
            if (param) {
                if (!arg && !param->defaultValue) {
                    sink.Error("missing argument for call", loc);
                    argExpr = "{}";
                } else {
                    argExpr = BuildCallArg(*param, arg, tempDecl);
                }
            } else {
                if (arg) {
                    argExpr = GenExpr(*arg);
                } else {
                    sink.Error("missing argument for call", loc);
                    argExpr = "{}";
                }
            }

            if (!tempDecl.empty()) {
                needsByRefTemps = true;
            }
            builtArgs.emplace_back(std::move(argExpr), std::move(tempDecl));
        }

        auto formatCall = [&builtArgs, &procName](bool inLambda) {
            std::ostringstream ss;
            if (inLambda) {
                ss << "return ";
            }
            ss << procName << "(";
            for (size_t i = 0; i < builtArgs.size(); ++i) {
                if (i) {
                    ss << ", ";
                }
                ss << builtArgs[i].first;
            }
            ss << ")";
            return ss.str();
        };

        if (needsByRefTemps) {
            std::ostringstream lambda;
            lambda << "([&]() {";
            for (const auto &arg : builtArgs) {
                if (!arg.second.empty()) {
                    lambda << " " << arg.second;
                }
            }
            lambda << " " << formatCall(true) << "; }())";
            return lambda.str();
        }

        return formatCall(false);
    }

    inline std::string CodeGenerator::GenCall(const CallExpr &call) {
        std::string upper = QBX::String::ToUpper(call.name);
        const BuiltinId builtinId = Builtins::Get().Classify(upper);

        // Helpers for math builtins that are overloaded by argument type.
        auto mathResultType = [&]() -> std::string { return call.type ? call.type->CppTypeName() : std::string("double"); };
        auto mathArg = [&](const Expr &arg) -> std::string {
            if (builtinId == BuiltinId::Abs || builtinId == BuiltinId::Sgn || builtinId == BuiltinId::Int || builtinId == BuiltinId::Fix) {
                return GenExpr(arg);
            }
            return "static_cast<" + mathResultType() + ">(" + GenExpr(arg) + ")";
        };

        if (builtinId == BuiltinId::Alpha || builtinId == BuiltinId::Red || builtinId == BuiltinId::Green || builtinId == BuiltinId::Blue) {
            if (!call.args.empty()) {
                std::string color = GenExpr(*call.args[0]);
                std::string handle = (call.args.size() > 1 && call.args[1]) ? GenExpr(*call.args[1]) : "0";
                const char *method = "";
                switch (builtinId) {
                case BuiltinId::Alpha:
                    method = "Alpha";
                    break;
                case BuiltinId::Red:
                    method = "Red";
                    break;
                case BuiltinId::Green:
                    method = "Green";
                    break;
                case BuiltinId::Blue:
                    method = "Blue";
                    break;
                default:
                    break;
                }
                return "QBX::Graphics::" + std::string(method) + "(static_cast<uint32_t>(" + color + "), static_cast<int64_t>(" + handle + "))";
            }
        }
        if (builtinId == BuiltinId::Adler32 && !call.args.empty()) {
            return "static_cast<int64_t>(QBX::Codec::Adler32(" + GenExpr(*call.args[0]) + "))";
        }
        if (builtinId == BuiltinId::Crc32 && !call.args.empty()) {
            return "static_cast<int64_t>(QBX::Codec::Crc32(" + GenExpr(*call.args[0]) + "))";
        }
        if (builtinId == BuiltinId::Md5 && !call.args.empty()) {
            return "QBX::Codec::Md5(" + GenExpr(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::Sha1 && !call.args.empty()) {
            return "QBX::Codec::Sha1(" + GenExpr(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::Sha256 && !call.args.empty()) {
            return "QBX::Codec::Sha256(" + GenExpr(*call.args[0]) + ")";
        }
        if (upper == KeywordName(TokenKind::KwExtFileExists) && !call.args.empty()) {
            return "([&]() -> int32_t { std::error_code __qbc_ec; auto __qbc_p = std::filesystem::path(" + GenExpr(*call.args[0]) +
                   ".Data()); return QBX::ToQBBool(std::filesystem::exists(__qbc_p, __qbc_ec) && std::filesystem::is_regular_file(__qbc_p, __qbc_ec)); }())";
        }
        if (upper == KeywordName(TokenKind::KwExtDirExists) && !call.args.empty()) {
            return "([&]() -> int32_t { std::error_code __qbc_ec; auto __qbc_p = std::filesystem::path(" + GenExpr(*call.args[0]) +
                   ".Data()); return QBX::ToQBBool(std::filesystem::exists(__qbc_p, __qbc_ec) && std::filesystem::is_directory(__qbc_p, __qbc_ec)); }())";
        }
        if (upper == Keyword::K__FILES_DOLLAR) {
            if (call.args.empty()) {
                return "([&]() -> QBX::DString { if (__qbc_files_enum_index < __qbc_files_enum.size()) return __qbc_files_enum[__qbc_files_enum_index++]; "
                       "return QBX::DString(\"\"); }())";
            }

            std::string patternExpr = GenExpr(*call.args[0]);
            return "([&]() -> QBX::DString { __qbc_files_enum.clear(); __qbc_files_enum_index = 0; std::error_code __qbc_ec; std::string __qbc_pat = " +
                   patternExpr +
                   ".Data(); if (__qbc_pat.empty()) { __qbc_files_enum.emplace_back(QBX::DString(\".\")); __qbc_files_enum.emplace_back(QBX::DString(\"..\")); "
                   "for (const auto &__qbc_ent : std::filesystem::directory_iterator(std::filesystem::current_path(), __qbc_ec)) { if (__qbc_ec) break; "
                   "__qbc_files_enum.emplace_back(QBX::DString(__qbc_ent.path().filename().string())); } } else { if (__qbc_pat == \"*.*\") { "
                   "__qbc_files_enum.emplace_back(QBX::DString(\".\")); __qbc_files_enum.emplace_back(QBX::DString(\"..\")); } for (const auto &__qbc_ent : "
                   "std::filesystem::directory_iterator(std::filesystem::current_path(), __qbc_ec)) { if (__qbc_ec) break; std::string __qbc_name = "
                   "__qbc_ent.path().filename().string(); if (__qbc_pat == \"*\") __qbc_files_enum.emplace_back(QBX::DString(__qbc_name)); else if (__qbc_pat "
                   "== \"*.*\") { if (__qbc_name.find('.') != std::string::npos) __qbc_files_enum.emplace_back(QBX::DString(__qbc_name)); } else if "
                   "(__qbc_name "
                   "== __qbc_pat) __qbc_files_enum.emplace_back(QBX::DString(__qbc_name)); } } if (__qbc_files_enum_index < __qbc_files_enum.size()) return "
                   "__qbc_files_enum[__qbc_files_enum_index++]; return QBX::DString(\"\"); }())";
        }

        if (upper == Keyword::K_ENVIRON_DOLLAR && !call.args.empty()) {
            return "QBX::DString(QBX::System::GetEnv(" + GenExpr(*call.args[0]) + ".Data()))";
        }

        if (upper == Keyword::K_MKI_DOLLAR && !call.args.empty()) {
            return "([&]() -> QBX::DString { int16_t __v = static_cast<int16_t>(" + GenExpr(*call.args[0]) +
                   "); "
                   "return QBX::DString(std::string(reinterpret_cast<const char*>(&__v), sizeof(__v))); }())";
        }
        if (upper == Keyword::K_MKL_DOLLAR && !call.args.empty()) {
            return "([&]() -> QBX::DString { int32_t __v = static_cast<int32_t>(" + GenExpr(*call.args[0]) +
                   "); "
                   "return QBX::DString(std::string(reinterpret_cast<const char*>(&__v), sizeof(__v))); }())";
        }
        if (upper == Keyword::K_MKS_DOLLAR && !call.args.empty()) {
            return "([&]() -> QBX::DString { float __v = static_cast<float>(" + GenExpr(*call.args[0]) +
                   "); "
                   "return QBX::DString(std::string(reinterpret_cast<const char*>(&__v), sizeof(__v))); }())";
        }
        if (upper == Keyword::K_MKD_DOLLAR && !call.args.empty()) {
            return "([&]() -> QBX::DString { double __v = static_cast<double>(" + GenExpr(*call.args[0]) +
                   "); "
                   "return QBX::DString(std::string(reinterpret_cast<const char*>(&__v), sizeof(__v))); }())";
        }

        if ((upper == Keyword::K_CVI || upper == Keyword::K_CVL || upper == Keyword::K_CVS || upper == Keyword::K_CVD || upper == Keyword::K_CVSMBF ||
             upper == Keyword::K_CVDMBF) &&
            !call.args.empty()) {
            std::string argExpr = "QBX::DString __qbc_s = " + GenExpr(*call.args[0]) + "; ";
            if (upper == Keyword::K_CVI) {
                return "([&]() -> int16_t { " + argExpr +
                       "if (__qbc_s.Length() < static_cast<int64_t>(sizeof(int16_t))) return 0; int16_t __qbc_v; "
                       "std::memcpy(&__qbc_v, __qbc_s.Data(), sizeof(__qbc_v)); return __qbc_v; }())";
            }
            if (upper == Keyword::K_CVL) {
                return "([&]() -> int32_t { " + argExpr +
                       "if (__qbc_s.Length() < static_cast<int64_t>(sizeof(int32_t))) return 0; int32_t __qbc_v; "
                       "std::memcpy(&__qbc_v, __qbc_s.Data(), sizeof(__qbc_v)); return __qbc_v; }())";
            }
            if (upper == Keyword::K_CVS || upper == Keyword::K_CVSMBF) {
                return "([&]() -> float { " + argExpr +
                       "if (__qbc_s.Length() < static_cast<int64_t>(sizeof(float))) return 0.0f; float __qbc_v; "
                       "std::memcpy(&__qbc_v, __qbc_s.Data(), sizeof(__qbc_v)); return __qbc_v; }())";
            }
            if (upper == Keyword::K_CVD || upper == Keyword::K_CVDMBF) {
                return "([&]() -> double { " + argExpr +
                       "if (__qbc_s.Length() < static_cast<int64_t>(sizeof(double))) return 0.0; double __qbc_v; "
                       "std::memcpy(&__qbc_v, __qbc_s.Data(), sizeof(__qbc_v)); return __qbc_v; }())";
            }
        }

        if (upper == Keyword::K__MEMIMAGE && !call.args.empty()) {
            std::string handleExpr = GenExpr(*call.args[0]);
            std::string flagsExpr = call.args.size() > 1 ? GenExpr(*call.args[1]) : "0";
            return "QBX::Memory::ImageBlock(static_cast<int64_t>(" + handleExpr + "), static_cast<int32_t>(" + flagsExpr + "))";
        }
        if (upper == Keyword::K__WIDTH) {
            if (call.args.empty()) {
                return "QBX::Console::ScreenWidth()";
            }
            return "QBX::Graphics::GetWidth(static_cast<int64_t>(" + GenExpr(*call.args[0]) + "))";
        }
        if (upper == Keyword::K__HEIGHT) {
            if (call.args.empty()) {
                return "QBX::Console::ScreenHeight()";
            }
            return "QBX::Graphics::GetHeight(static_cast<int64_t>(" + GenExpr(*call.args[0]) + "))";
        }
        if (upper == Keyword::K__PIXELSIZE && !call.args.empty()) {
            return "QBX::Graphics::GetPixelSize(static_cast<int64_t>(" + GenExpr(*call.args[0]) + "))";
        }
        if (upper == KeywordName(TokenKind::KwExtNewImage) && !call.args.empty()) {
            std::string w = call.args.size() > 0 ? GenExpr(*call.args[0]) : "0";
            std::string h = call.args.size() > 1 ? GenExpr(*call.args[1]) : "0";
            std::string bpp = call.args.size() > 2 ? GenExpr(*call.args[2]) : "32";
            return "QBX::Graphics::NewImage(static_cast<int64_t>(" + w + "), static_cast<int64_t>(" + h + "), static_cast<int32_t>(" + bpp + "))";
        }
        if (upper == Keyword::K__LOADIMAGE && !call.args.empty()) {
            std::string filename = GenExpr(*call.args[0]);
            std::string mode = call.args.size() > 1 ? GenExpr(*call.args[1]) : "32";
            return "QBX::Graphics::LoadImage(" + filename + ".Data(), static_cast<int32_t>(" + mode + "))";
        }
        if (upper == Keyword::K__SNDOPEN && !call.args.empty()) {
            return "QBX::Audio::Open(" + GenExpr(*call.args[0]) + ")";
        }
        if (upper == Keyword::K_POINT && call.args.size() >= 2) {
            std::string x = GenExpr(*call.args[0]);
            std::string y = GenExpr(*call.args[1]);
            return "static_cast<int64_t>(QBX::Graphics::Point(static_cast<int64_t>(" + x + "), static_cast<int64_t>(" + y + ")))";
        }
        if (upper == Keyword::K__RGBA32 && call.args.size() >= 4) {
            std::string r = GenExpr(*call.args[0]);
            std::string g = GenExpr(*call.args[1]);
            std::string b = GenExpr(*call.args[2]);
            std::string a = GenExpr(*call.args[3]);
            return "QBX::Graphics::RGB(static_cast<int32_t>(" + r + "), static_cast<int32_t>(" + g + "), static_cast<int32_t>(" + b +
                   "), static_cast<int32_t>(" + a + "))";
        }
        if (upper == Keyword::K__HSB32 && call.args.size() >= 3) {
            std::string h = GenExpr(*call.args[0]);
            std::string s = GenExpr(*call.args[1]);
            std::string b = GenExpr(*call.args[2]);
            return "QBX::Graphics::HSB(static_cast<int32_t>(" + h + "), static_cast<int32_t>(" + s + "), static_cast<int32_t>(" + b + "))";
        }
        if (upper == Keyword::K__HSBA32 && call.args.size() >= 4) {
            std::string h = GenExpr(*call.args[0]);
            std::string s = GenExpr(*call.args[1]);
            std::string b = GenExpr(*call.args[2]);
            std::string a = GenExpr(*call.args[3]);
            return "QBX::Graphics::HSBA(static_cast<int32_t>(" + h + "), static_cast<int32_t>(" + s + "), static_cast<int32_t>(" + b +
                   "), static_cast<int32_t>(" + a + "))";
        }
        if (upper == Keyword::K__HUE32 && !call.args.empty()) {
            return "QBX::Graphics::Hue(static_cast<uint32_t>(" + GenExpr(*call.args[0]) + "), 0)";
        }
        if (upper == Keyword::K__SATURATION32 && !call.args.empty()) {
            return "QBX::Graphics::Saturation(static_cast<uint32_t>(" + GenExpr(*call.args[0]) + "), 0)";
        }
        if (upper == Keyword::K__BRIGHTNESS32 && !call.args.empty()) {
            return "QBX::Graphics::Brightness(static_cast<uint32_t>(" + GenExpr(*call.args[0]) + "), 0)";
        }
        if (upper == Keyword::K__RED32 && !call.args.empty()) {
            return "static_cast<int32_t>((static_cast<uint32_t>(" + GenExpr(*call.args[0]) + ") >> 16) & 0xFF)";
        }
        if (upper == Keyword::K__GREEN32 && !call.args.empty()) {
            return "static_cast<int32_t>((static_cast<uint32_t>(" + GenExpr(*call.args[0]) + ") >> 8) & 0xFF)";
        }
        if (upper == Keyword::K__BLUE32 && !call.args.empty()) {
            return "static_cast<int32_t>(static_cast<uint32_t>(" + GenExpr(*call.args[0]) + ") & 0xFF)";
        }
        if (upper == Keyword::K__ALPHA32 && !call.args.empty()) {
            return "static_cast<int32_t>((static_cast<uint32_t>(" + GenExpr(*call.args[0]) + ") >> 24) & 0xFF)";
        }
        if (builtinId == BuiltinId::BackgroundColor) {
            std::string handle = (!call.args.empty() && call.args[0]) ? GenExpr(*call.args[0]) : "-1";
            return "QBX::Graphics::BackgroundColor(static_cast<int64_t>(" + handle + "))";
        }

        if (upper == Keyword::K__MEMGET && call.args.size() >= 3) {
            if (auto *typeLit = dynamic_cast<const TypeLiteralExpr *>(call.args[2].get())) {
                const std::string offsetExpr = call.args[1] ? GenExpr(*call.args[1]) : "0";
                const std::string typeName = typeLit->typeValue.CppTypeName();
                return "([&]() -> " + typeName + " { " + typeName +
                       " __qbc_v{}; std::memcpy(&__qbc_v, "
                       "reinterpret_cast<const void*>(static_cast<uintptr_t>(static_cast<intptr_t>(" +
                       offsetExpr + "))), sizeof(__qbc_v)); return __qbc_v; }())";
            }
        }

        if (Symbol *directSymbol = symbols.Lookup(call.name, SymbolKind::Array)) {
            if (directSymbol->type && directSymbol->type->IsArray()) {
                const TypeRef &arrayType = *directSymbol->type;
                std::string base = MangleVar(directSymbol->name, arrayType);
                if (call.args.empty()) {
                    // x() with empty parens refers to the whole array (e.g. when
                    // passed to a BYREF array parameter or to UBOUND/LBOUND).
                    return base;
                }

                // Check if this is a fixed array
                if (arrayType.IsFixedArray()) {
                    // Fixed array: use nested bracket syntax
                    std::string result = base;
                    for (std::size_t k = 0; k < call.args.size() && k < arrayType.dimensions.size(); ++k) {
                        int64_t lower = arrayType.dimensions[k].lower;

                        // Check if index is a literal (can do compile-time bounds check)
                        if (auto *lit = dynamic_cast<const IntLiteralExpr *>(call.args[k].get())) {
                            int64_t idxVal = lit->value;
                            int64_t upper = arrayType.dimensions[k].upper;
                            // QB64 compatibility: allow index 0 access even when lower > 0.
                            // The underlying storage includes an offset element at index 0.
                            int64_t effectiveLower = (lower > 0) ? (lower - 1) : lower;
                            if (idxVal < effectiveLower || idxVal > upper) {
                                sink.Error("Array index " + std::to_string(idxVal) + " out of bounds for dimension " + std::to_string(k) + " (expected " +
                                               std::to_string(lower) + " to " + std::to_string(upper) + ")",
                                           call.args[k]->location);
                            }
                            // Still emit the adjusted index
                            // QB64 compatibility: when lower > 0, array has an extra element at index 0 for offset
                            // So valid indices start at cpp_index 1, not 0
                            std::string idxStr;
                            if (lower > 0 && idxVal == 0) {
                                idxStr = "0LL";
                            } else if (lower > 0) {
                                idxStr = std::to_string(idxVal - lower + 1) + "LL";
                            } else {
                                idxStr = std::to_string(idxVal - lower) + "LL";
                            }
                            result += "[static_cast<std::size_t>(" + idxStr + ")]";
                        } else {
                            // Variable index: emit runtime bounds check
                            std::string idxStr = GenExpr(*call.args[k]);
                            int64_t upper = arrayType.dimensions[k].upper;
                            // Subtract lower bound to get C++ index
                            // QB64 compatibility: when lower > 0, array has an extra element at index 0 for offset
                            // So valid indices start at cpp_index 1, not 0
                            if (lower != 0) {
                                idxStr = "(" + idxStr + " - " + std::to_string(lower) + (lower > 0 ? "LL + 1LL" : "LL") + ")";
                            }
                            // Add assertion for runtime bounds check (size includes offset element)
                            int64_t arraySize = upper - lower + 1;
                            if (lower > 0) {
                                arraySize += 1; // Extra offset element for QB64 compatibility (allows index 0 access)
                            }
                            result += "[static_cast<std::size_t>(QBX::Array::BoundsCheck(" + idxStr + ", " + std::to_string(arraySize) + "LL))]";
                        }
                    }
                    return result;
                }

                // Dynamic array: use runtime lb/sz companion variables.
                // These are updated on every REDIM so index calculations stay correct across bound changes.
                const std::size_t ndim = call.args.size();
                if (ndim == 1) {
                    std::string idxStr = "static_cast<int64_t>(" + GenExpr(*call.args[0]) + ") - " + base + "__lb_0";
                    return base + "[static_cast<std::size_t>(QBX::Array::BoundsCheck(" + idxStr + ", " + base + "__sz_0))]";
                }
                // Multi-dim: flat = (i0-lb0)*sz1*...*sz(n-1) + ... + (i(n-1)-lb(n-1))
                std::string flat;
                for (std::size_t k = 0; k < ndim; ++k) {
                    std::string kk = std::to_string(k);
                    std::string dimExpr = "QBX::Array::BoundsCheck(static_cast<int64_t>(" + GenExpr(*call.args[k]) + ") - " + base + "__lb_" + kk + ", " +
                                          base + "__sz_" + kk + ")";
                    std::string stride;
                    for (std::size_t j = k + 1; j < ndim; ++j) {
                        std::string jj = std::to_string(j);
                        stride = stride.empty() ? (base + "__sz_" + jj) : ("(" + stride + " * " + base + "__sz_" + jj + ")");
                    }
                    std::string term = stride.empty() ? ("(" + dimExpr + ")") : ("(" + dimExpr + ") * " + stride);
                    flat = flat.empty() ? term : ("(" + flat + " + " + term + ")");
                }
                return base + "[static_cast<std::size_t>(" + flat + ")]";
            }

            if (directSymbol->kind != SymbolKind::Function && directSymbol->kind != SymbolKind::Sub) {
                const TypeRef &valueType = directSymbol->type ? *directSymbol->type : *BuiltinType::Single();
                std::string base = MangleVar(directSymbol->name, valueType);
                if (call.args.empty()) {
                    return base;
                }
                return base + "[static_cast<size_t>(" + GenExpr(*call.args[0]) + ")]";
            }
        }

        if ((upper == Keyword::K_LBOUND || upper == Keyword::K_UBOUND) && !call.args.empty()) {
            const Expr *arrayArg = call.args[0].get();

            // Determine dimension index (1-based, default 1)
            int32_t dimIndex = 1;
            if (call.args.size() >= 2) {
                if (auto *dimLit = dynamic_cast<const IntLiteralExpr *>(call.args[1].get())) {
                    dimIndex = static_cast<int32_t>(dimLit->value);
                }
            }
            if (dimIndex < 1) {
                dimIndex = 1;
            }
            const std::string dimSuffix = std::to_string(dimIndex - 1);

            // Named (top-level) dynamic array: use runtime lb/sz companion variables.
            std::string arrayName;
            if (auto *var = dynamic_cast<const VariableExpr *>(arrayArg)) {
                arrayName = var->name;
            } else if (auto *arrayCall = dynamic_cast<const CallExpr *>(arrayArg)) {
                arrayName = arrayCall->name;
            }
            if (!arrayName.empty()) {
                Symbol *symbol = symbols.Lookup(arrayName, SymbolKind::Array);
                if (symbol && symbol->type && symbol->type->IsArray()) {
                    if (symbol->type->IsFixedArray() && static_cast<std::size_t>(dimIndex) <= symbol->type->dimensions.size()) {
                        const TypeRef::Dimension &dim = symbol->type->dimensions[static_cast<std::size_t>(dimIndex - 1)];
                        return "static_cast<int32_t>(" + std::string(upper == Keyword::K_LBOUND ? std::to_string(dim.lower) : std::to_string(dim.upper)) + ")";
                    }
                    // Dynamic arrays (and arrays with unknown dimensions) use companion bounds.
                    // Reserve up to 4 dimensions for parameter/dynamic arrays.
                    constexpr std::size_t kMaxDynamicDims = 4;
                    if (static_cast<std::size_t>(dimIndex) <= kMaxDynamicDims) {
                        const std::string base = MangleVar(symbol->name, *symbol->type);
                        if (upper == Keyword::K_LBOUND) {
                            return base + "__lb_" + dimSuffix;
                        }
                        return "static_cast<int64_t>(" + base + "__lb_" + dimSuffix + " + " + base + "__sz_" + dimSuffix + " - 1LL)";
                    }
                }
            }

            // TYPE member array (accessed via MemberExpr): fall back to compile-time dimensions.
            std::shared_ptr<TypeRef> arrayType;
            if (arrayArg && arrayArg->type && arrayArg->type->IsArray()) {
                arrayType = arrayArg->type;
            }
            if (arrayType && arrayType->IsArray() && static_cast<std::size_t>(dimIndex) <= arrayType->dimensions.size()) {
                const TypeRef::Dimension &dim = arrayType->dimensions[static_cast<std::size_t>(dimIndex - 1)];
                return "static_cast<int32_t>(" + std::string(upper == Keyword::K_LBOUND ? std::to_string(dim.lower) : std::to_string(dim.upper)) + ")";
            }

            return "0";
        }

        if (upper == Keyword::K_LEN && !call.args.empty()) {
            // LEN(TypeName) — query the byte size of a type by name
            // LEN(arr.member()) — empty-index access on an array field.
            // Use the semantic byte size, not C++ sizeof, so fixed arrays with
            // non-zero lower bounds (which contain an extra offset slot) report
            // the correct number of data bytes.
            if (auto *typeLit = dynamic_cast<const TypeLiteralExpr *>(call.args[0].get())) {
                return "static_cast<int64_t>(" + BasicTypeSizeExpr(typeLit->typeValue) + ")";
            }
            if (auto *argIdx = dynamic_cast<const IndexExpr *>(call.args[0].get())) {
                if (argIdx->indices.empty() && argIdx->object && argIdx->object->type && argIdx->object->type->IsArray()) {
                    const TypeRef &arrType = *argIdx->object->type;
                    if (arrType.dynamicArray && arrType.elementType) {
                        const std::string exprCode = GenExpr(*argIdx->object);
                        return "static_cast<int64_t>(" + exprCode + ".size() * sizeof(" + arrType.elementType->CppTypeName() + "))";
                    }
                    return "static_cast<int64_t>(" + BasicTypeSizeExpr(arrType) + ")";
                }
            }
            if (auto *varArg = dynamic_cast<const VariableExpr *>(call.args[0].get())) {
                Symbol *sym = symbols.Lookup(varArg->name);
                if (sym && sym->kind == SymbolKind::Array && sym->type && sym->type->IsArray() && sym->type->dynamicArray && sym->type->elementType) {
                    std::string arrayVarName = MangleVar(sym->name, *sym->type);
                    return "static_cast<int64_t>(" + arrayVarName + ".size())";
                }
                if (!sym) {
                    TypeRef resolved;
                    if (TryResolveLenTypeToken(varArg->name, resolved)) {
                        return BasicTypeSizeExpr(resolved);
                    }
                }
            }
            // LEN(array()) — empty parens: return total byte size of all array elements
            if (auto *argCall = dynamic_cast<const CallExpr *>(call.args[0].get())) {
                if (argCall->args.empty()) {
                    Symbol *sym = symbols.Lookup(argCall->name, SymbolKind::Array);
                    if (sym && sym->type && sym->type->IsArray() && sym->type->elementType) {
                        std::string arrayVarName = MangleVar(sym->name, *sym->type);
                        if (sym->type->dynamicArray) {
                            return "static_cast<int64_t>(" + arrayVarName + ".size() * sizeof(" + sym->type->elementType->CppTypeName() + "))";
                        }
                        // Fixed arrays with non-zero lower bounds contain an extra offset slot
                        // in C++, so use the semantic dimension count rather than sizeof.
                        return "static_cast<int64_t>(" + BasicTypeSizeExpr(*sym->type) + ")";
                    }
                }
            }
            // Non-string expression: return the BASIC storage size of the expression type.
            if (call.args[0]->type) {
                const TypeRef &argType = *call.args[0]->type;
                // Fixed-length string: return the declared length, not runtime length
                if (argType.kind == TypeRef::Kind::FixedString) {
                    return std::to_string(argType.fixedLength);
                }
                if (argType.IsArray()) {
                    std::string countExpr = "static_cast<int64_t>(1)";
                    for (const TypeRef::Dimension &dim : argType.dimensions) {
                        countExpr = "(" + countExpr + " * static_cast<int64_t>(" + std::to_string((dim.upper - dim.lower) + 1) + "))";
                    }
                    return countExpr;
                }
                if (!argType.IsString()) {
                    return BasicTypeSizeExpr(argType);
                }
            }
            // Variable string: return runtime length
            return "static_cast<int64_t>(" + GenExpr(*call.args[0]) + ".Length())";
        }
        if (upper == KeywordName(TokenKind::KwExtOffset) && !call.args.empty()) {
            // _OFFSET(expr) returns the memory address of expr as uint64_t
            return "static_cast<uint64_t>(reinterpret_cast<uintptr_t>(&(" + GenExpr(*call.args[0]) + ")))";
        }
        if (upper == Keyword::K_SADD && !call.args.empty()) {
            // SADD(stringExpr) returns the address of the string's data as a LONG.
            return "static_cast<int64_t>(reinterpret_cast<intptr_t>(" + GenExpr(*call.args[0]) + ".Data()))";
        }
        if ((upper == Keyword::K_VARPTR || upper == Keyword::K_VARSEG) && !call.args.empty()) {
            // VARPTR returns the address of a variable; VARSEG is meaningless in a flat address space.
            if (upper == Keyword::K_VARPTR) {
                return "static_cast<int64_t>(reinterpret_cast<intptr_t>(&(" + GenExpr(*call.args[0]) + ")))";
            }
            return "static_cast<int64_t>(0)";
        }
        if (upper == KeywordName(TokenKind::KwExtMem) && !call.args.empty()) {
            // _MEM(expr) — create a type_mem_block descriptor for a variable or array.
            const Expr *arg = call.args[0].get();

            // Case 1: array() — whole dynamic array (std::vector)
            if (auto *callArg = dynamic_cast<const CallExpr *>(arg)) {
                if (callArg->args.empty()) {
                    Symbol *sym = symbols.Lookup(callArg->name, SymbolKind::Array);
                    if (sym && sym->type && sym->type->IsArray() && sym->type->elementType) {
                        const std::string arrName = MangleVar(sym->name, *sym->type);
                        const TypeRef *leaf = LeafElementType(*sym->type);
                        const std::string leafSize = leaf ? BasicTypeSizeExpr(*leaf) : "static_cast<int64_t>(0)";
                        if (sym->type->dynamicArray) {
                            const std::string elemSize = BasicTypeSizeExpr(*sym->type->elementType);
                            return "([&]() -> QBX::type_mem_block { auto& __arr = " + arrName +
                                   "; "
                                   "QBX::type_mem_block __m{}; "
                                   "__m.offset = reinterpret_cast<intptr_t>(__arr.data()); "
                                   "__m.size = static_cast<int64_t>(__arr.size()) * " +
                                   elemSize +
                                   "; "
                                   "__m.elementsize = " +
                                   leafSize +
                                   "; "
                                   "__m.type = 0; return __m; }())";
                        }
                        const std::string offsetExpr = IsFixedArrayDataContiguous(*sym->type) ? FixedArrayDataPtrExpr(*sym->type, "__arr") : "&__arr";
                        return "([&]() -> QBX::type_mem_block { auto& __arr = " + arrName +
                               "; "
                               "QBX::type_mem_block __m{}; "
                               "__m.offset = reinterpret_cast<intptr_t>(" +
                               offsetExpr +
                               "); "
                               "__m.size = " +
                               BasicTypeSizeExpr(*sym->type) +
                               "; "
                               "__m.elementsize = " +
                               leafSize +
                               "; "
                               "__m.type = 0; return __m; }())";
                    }
                }
            }

            // Case 2: expression with array type (std::array member field)
            if (arg->type && arg->type->IsArray() && arg->type->elementType) {
                const std::string exprCode = GenExpr(*arg);
                const TypeRef *leaf = LeafElementType(*arg->type);
                const std::string leafSize = leaf ? BasicTypeSizeExpr(*leaf) : "static_cast<int64_t>(0)";
                if (arg->type->dynamicArray) {
                    const std::string elemSize = BasicTypeSizeExpr(*arg->type->elementType);
                    return "([&]() -> QBX::type_mem_block { auto& __arr = " + exprCode +
                           "; "
                           "QBX::type_mem_block __m{}; "
                           "__m.offset = reinterpret_cast<intptr_t>(__arr.data()); "
                           "__m.size = static_cast<int64_t>(__arr.size()) * " +
                           elemSize +
                           "; "
                           "__m.elementsize = " +
                           leafSize +
                           "; "
                           "__m.type = 0; return __m; }())";
                }
                const std::string offsetExpr = IsFixedArrayDataContiguous(*arg->type) ? FixedArrayDataPtrExpr(*arg->type, "__arr") : "&__arr";
                return "([&]() -> QBX::type_mem_block { auto& __arr = " + exprCode +
                       "; "
                       "QBX::type_mem_block __m{}; "
                       "__m.offset = reinterpret_cast<intptr_t>(" +
                       offsetExpr +
                       "); "
                       "__m.size = " +
                       BasicTypeSizeExpr(*arg->type) +
                       "; "
                       "__m.elementsize = " +
                       leafSize +
                       "; "
                       "__m.type = 0; return __m; }())";
            }

            // Case 3: scalar variable — take address
            {
                const std::string exprCode = GenExpr(*arg);
                const std::string logicalSize = arg->type ? BasicTypeSizeExpr(*arg->type) : "static_cast<int64_t>(sizeof(int32_t))";
                return "([&]() -> QBX::type_mem_block { QBX::type_mem_block __m{}; "
                       "__m.offset = reinterpret_cast<intptr_t>(&(" +
                       exprCode +
                       ")); "
                       "__m.size = " +
                       logicalSize +
                       "; "
                       "__m.elementsize = " +
                       logicalSize +
                       "; "
                       "__m.type = 0; return __m; }())";
            }
        }
        if (upper == Keyword::K_LEFT_DOLLAR && call.args.size() >= 2) {
            return "QBX::DString::Left(" + GenExpr(*call.args[0]) + ", static_cast<int64_t>(" + GenExpr(*call.args[1]) + "))";
        }
        if (upper == Keyword::K_RIGHT_DOLLAR && call.args.size() >= 2) {
            return "QBX::DString::Right(" + GenExpr(*call.args[0]) + ", static_cast<int64_t>(" + GenExpr(*call.args[1]) + "))";
        }
        if (upper == Keyword::K_SPACE_DOLLAR && !call.args.empty()) {
            return "QBX::String::Space(static_cast<int64_t>(" + GenExpr(*call.args[0]) + "))";
        }
        if (upper == Keyword::K_CHR_DOLLAR && !call.args.empty()) {
            return "QBX::DString::Chr(static_cast<int64_t>(" + GenExpr(*call.args[0]) + "))";
        }
        if (builtinId == BuiltinId::Rnd) {
            if (call.args.empty()) {
                return "QBX::Math::Rnd<float>()";
            }
            return "QBX::Math::Rnd<float>(static_cast<float>(" + GenExpr(*call.args[0]) + "))";
        }
        if (upper == Keyword::K_TIMER) {
            if (call.args.empty()) {
                return "static_cast<double>(QBX::Clock::Timer())";
            }
            return "static_cast<double>(QBX::Clock::Timer(static_cast<double>(" + GenExpr(*call.args[0]) + ")))";
        }
        if (upper == Keyword::K_STR_DOLLAR && !call.args.empty()) {
            return "QBX::DString::Str(static_cast<double>(" + GenExpr(*call.args[0]) + "), 0, 0)";
        }
        if (upper == Keyword::K_UCASE_DOLLAR && !call.args.empty()) {
            return "QBX::DString::UCase(" + GenExpr(*call.args[0]) + ")";
        }
        if (upper == Keyword::K_LCASE_DOLLAR && !call.args.empty()) {
            return "QBX::DString::LCase(" + GenExpr(*call.args[0]) + ")";
        }
        if ((upper == Keyword::K__TRIM_DOLLAR || upper == Keyword::K_TRIM_DOLLAR) && !call.args.empty()) {
            return "QBX::DString::Trim(" + GenExpr(*call.args[0]) + ")";
        }
        if (upper == Keyword::K_STRING_DOLLAR && call.args.size() >= 2) {
            std::string countExpr = "static_cast<int64_t>(" + GenExpr(*call.args[0]) + ")";
            std::string chExpr;
            if (call.args[1] && call.args[1]->type && call.args[1]->type->IsString()) {
                chExpr =
                    "([&]() -> char { QBX::DString __qbc_s = " + GenExpr(*call.args[1]) + "; return (__qbc_s.Length() > 0) ? __qbc_s.Data()[0] : ' '; }())";
            } else {
                chExpr = "static_cast<char>(static_cast<int32_t>(" + GenExpr(*call.args[1]) + "))";
            }
            return "([&]() -> QBX::DString { int64_t __qbc_n = " + countExpr +
                   "; if (__qbc_n < 0) __qbc_n = 0; return QBX::DString(std::string(static_cast<size_t>(__qbc_n), " + chExpr + ")); }())";
        }
        if (upper == KeywordName(TokenKind::KwExtFileExists) && !call.args.empty()) {
            return "([&]() -> int32_t { std::error_code __qbc_ec; auto __qbc_p = std::filesystem::path(" + GenExpr(*call.args[0]) +
                   ".Data()); return QBX::ToQBBool(std::filesystem::exists(__qbc_p, __qbc_ec) && std::filesystem::is_regular_file(__qbc_p, __qbc_ec)); }())";
        }
        if (upper == KeywordName(TokenKind::KwExtDirExists) && !call.args.empty()) {
            return "([&]() -> int32_t { std::error_code __qbc_ec; auto __qbc_p = std::filesystem::path(" + GenExpr(*call.args[0]) +
                   ".Data()); return QBX::ToQBBool(std::filesystem::exists(__qbc_p, __qbc_ec) && std::filesystem::is_directory(__qbc_p, __qbc_ec)); }())";
        }
        if (upper == Keyword::K__READFILE_DOLLAR) {
            if (!call.args.empty()) {
                return "QBX::DString(\"\")";
            }
        }
        if (upper == Keyword::K__INPUTBOX_DOLLAR && !call.args.empty()) {
            return "QBX::DString(\"\")";
        }
        if (upper == Keyword::K__MESSAGEBOX || upper == Keyword::K__MESSAGEBOX_DOLLAR) {
            if (!call.args.empty()) {
                return "static_cast<int64_t>(0)";
            }
        }
        if ((upper == Keyword::K__OPENFILEDIALOG_DOLLAR || upper == Keyword::K__SAVEFILEDIALOG_DOLLAR) && !call.args.empty()) {
            return "QBX::DString(\"\")";
        }
        if (builtinId == BuiltinId::Base64Decode && !call.args.empty()) {
            return "QBX::Codec::Base64Decode(" + GenExpr(*call.args[0]) + ".Data())";
        }
        if (builtinId == BuiltinId::Base64Encode && !call.args.empty()) {
            return "QBX::Codec::Base64Encode(" + GenExpr(*call.args[0]) + ".Data())";
        }
        if (upper == Keyword::K__INFLATE_DOLLAR) {
            if (call.args.size() >= 2) {
                return "QBX::Codec::Inflate(" + GenExpr(*call.args[0]) + ".Data(), static_cast<int32_t>(" + GenExpr(*call.args[1]) + "), 1)";
            }
            if (!call.args.empty()) {
                return "QBX::Codec::Inflate(" + GenExpr(*call.args[0]) + ".Data(), 0LL, 0)";
            }
        }
        if (upper == Keyword::K__DEFLATE_DOLLAR) {
            if (call.args.size() >= 2) {
                return "QBX::Codec::Deflate(" + GenExpr(*call.args[0]) + ".Data(), static_cast<int32_t>(" + GenExpr(*call.args[1]) + "), 1)";
            }
            if (!call.args.empty()) {
                return "QBX::Codec::Deflate(" + GenExpr(*call.args[0]) + ".Data(), 0LL, 0)";
            }
        }
        if (upper == Keyword::K__STRCMP && call.args.size() >= 2) {
            return "static_cast<int64_t>(QBX::String::Compare(" + GenExpr(*call.args[0]) + ".Data(), " + GenExpr(*call.args[1]) + ".Data()))";
        }
        if (upper == Keyword::K__FILES_DOLLAR) {
            if (call.args.empty()) {
                return "([&]() -> QBX::DString { if (__qbc_files_enum_index < __qbc_files_enum.size()) return __qbc_files_enum[__qbc_files_enum_index++]; "
                       "return QBX::DString(\"\"); }())";
            }

            std::string patternExpr = GenExpr(*call.args[0]);
            return "([&]() -> QBX::DString { __qbc_files_enum.clear(); __qbc_files_enum_index = 0; std::error_code __qbc_ec; std::string __qbc_pat = " +
                   patternExpr +
                   ".Data(); if (__qbc_pat.empty()) { __qbc_files_enum.emplace_back(QBX::DString(\".\")); __qbc_files_enum.emplace_back(QBX::DString(\"..\")); "
                   "for (const auto &__qbc_ent : std::filesystem::directory_iterator(std::filesystem::current_path(), __qbc_ec)) { if (__qbc_ec) break; "
                   "__qbc_files_enum.emplace_back(QBX::DString(__qbc_ent.path().filename().string())); } } else { if (__qbc_pat == \"*.*\") { "
                   "__qbc_files_enum.emplace_back(QBX::DString(\".\")); __qbc_files_enum.emplace_back(QBX::DString(\"..\")); } for (const auto &__qbc_ent : "
                   "std::filesystem::directory_iterator(std::filesystem::current_path(), __qbc_ec)) { if (__qbc_ec) break; std::string __qbc_name = "
                   "__qbc_ent.path().filename().string(); if (__qbc_pat == \"*\") __qbc_files_enum.emplace_back(QBX::DString(__qbc_name)); else if (__qbc_pat "
                   "== \"*.*\") { if (__qbc_name.find('.') != std::string::npos) __qbc_files_enum.emplace_back(QBX::DString(__qbc_name)); } else if "
                   "(__qbc_name "
                   "== __qbc_pat) __qbc_files_enum.emplace_back(QBX::DString(__qbc_name)); } } if (__qbc_files_enum_index < __qbc_files_enum.size()) return "
                   "__qbc_files_enum[__qbc_files_enum_index++]; return QBX::DString(\"\"); }())";
        }
        if (upper == KeywordName(TokenKind::KwShell) && !call.args.empty()) {
            std::string commandExpr = GenExpr(*call.args[0]);
            return "QBX::Shell::Run(" + commandExpr + ".Data(), false, true)";
        }
        if (upper == Keyword::K__SHELLHIDE && !call.args.empty()) {
            std::string commandExpr = GenExpr(*call.args[0]);
            return "QBX::Shell::Run(" + commandExpr + ".Data(), true, true)";
        }
        if (upper == KeywordName(TokenKind::KwExtKeyDown) && !call.args.empty()) {
            return "QBX::ToQBBool(QBX::Input::KeyDown(static_cast<int32_t>(" + GenExpr(*call.args[0]) + ")))";
        }
        if (upper == Keyword::K_LOF && !call.args.empty()) {
            return "static_cast<int64_t>(0)";
        }
        if (upper == Keyword::K__MOUSEBUTTON && !call.args.empty()) {
            return "QBX::ToQBBool(QBX::Input::MouseButton(static_cast<int32_t>(" + GenExpr(*call.args[0]) + ")))";
        }
        if (upper == Keyword::K__DEVICES) {
            return "QBX::Input::Devices()";
        }
        if (upper == Keyword::K__DEVICEINPUT) {
            if (call.args.empty()) {
                return "QBX::Input::DeviceInput()";
            }
            return "QBX::Input::DeviceInput(static_cast<int32_t>(" + GenExpr(*call.args[0]) + "))";
        }
        if (upper == Keyword::K__DEVICE_DOLLAR && !call.args.empty()) {
            return "QBX::Input::DeviceName(static_cast<int32_t>(" + GenExpr(*call.args[0]) + "))";
        }
        if (upper == Keyword::K__LASTAXIS && !call.args.empty()) {
            return "QBX::Input::LastAxis(static_cast<int32_t>(" + GenExpr(*call.args[0]) + "))";
        }
        if (upper == Keyword::K__LASTBUTTON && !call.args.empty()) {
            return "QBX::Input::LastButton(static_cast<int32_t>(" + GenExpr(*call.args[0]) + "))";
        }
        if (upper == Keyword::K__LASTWHEEL && !call.args.empty()) {
            return "QBX::Input::LastWheel(static_cast<int32_t>(" + GenExpr(*call.args[0]) + "))";
        }
        if (upper == Keyword::K__AXIS && !call.args.empty()) {
            return "QBX::Input::Axis(static_cast<int32_t>(" + GenExpr(*call.args[0]) + "))";
        }
        if (upper == Keyword::K__BUTTON && !call.args.empty()) {
            return "QBX::ToQBBool(QBX::Input::Button(static_cast<int32_t>(" + GenExpr(*call.args[0]) + ")))";
        }
        if (upper == Keyword::K__BUTTONCHANGE && !call.args.empty()) {
            return "QBX::Input::ButtonChange(static_cast<int32_t>(" + GenExpr(*call.args[0]) + "))";
        }
        if (upper == Keyword::K__WHEEL && !call.args.empty()) {
            return "QBX::Input::Wheel(static_cast<int32_t>(" + GenExpr(*call.args[0]) + "))";
        }
        if (upper == Keyword::K__RGB32) {
            if (call.args.size() == 1) {
                std::string v = GenExpr(*call.args[0]);
                return "QBX::Graphics::RGB(static_cast<int32_t>(" + v + "), static_cast<int32_t>(" + v + "), static_cast<int32_t>(" + v + "), 255)";
            }
            if (call.args.size() == 2) {
                std::string v = GenExpr(*call.args[0]);
                std::string a = GenExpr(*call.args[1]);
                return "QBX::Graphics::RGB(static_cast<int32_t>(" + v + "), static_cast<int32_t>(" + v + "), static_cast<int32_t>(" + v +
                       "), static_cast<int32_t>(" + a + "))";
            }
            std::string r = call.args.size() > 0 ? GenExpr(*call.args[0]) : "0";
            std::string g = call.args.size() > 1 ? GenExpr(*call.args[1]) : "0";
            std::string b = call.args.size() > 2 ? GenExpr(*call.args[2]) : "0";
            std::string a = call.args.size() > 3 ? GenExpr(*call.args[3]) : "255";
            return "QBX::Graphics::RGB(static_cast<int32_t>(" + r + "), static_cast<int32_t>(" + g + "), static_cast<int32_t>(" + b +
                   "), static_cast<int32_t>(" + a + "))";
        }
        if (upper == Keyword::K__CLAMP && call.args.size() == 3) {
            std::string value = GenExpr(*call.args[0]);
            std::string minVal = GenExpr(*call.args[1]);
            std::string maxVal = GenExpr(*call.args[2]);
            return "((" + value + ") < (" + minVal + ") ? (" + minVal + ") : ((" + value + ") > (" + maxVal + ") ? (" + maxVal + ") : (" + value + ")))";
        }
        if (upper == KeywordName(TokenKind::KwScreen)) {
            if (call.args.size() >= 2) {
                return "static_cast<int32_t>(32)";
            }
            return "static_cast<int32_t>(0)";
        }
        if (upper == Keyword::K_HEX_DOLLAR && !call.args.empty()) {
            std::string argExpr = GenExpr(*call.args[0]);
            TypeRef::Kind kind = call.args[0]->type ? call.args[0]->type->kind : TypeRef::Kind::Unknown;

            switch (kind) {
            case TypeRef::Kind::Byte:
            case TypeRef::Kind::UnsignedByte:
                return "QBX::DString::Hex(static_cast<int64_t>(static_cast<uint8_t>(" + argExpr + ")))";
            case TypeRef::Kind::Integer:
            case TypeRef::Kind::UnsignedInteger:
                return "QBX::DString::Hex(static_cast<int64_t>(static_cast<uint16_t>(" + argExpr + ")))";
            case TypeRef::Kind::Long:
            case TypeRef::Kind::UnsignedLong:
                return "QBX::DString::Hex(static_cast<int64_t>(static_cast<uint32_t>(" + argExpr + ")))";
            case TypeRef::Kind::Integer64:
            case TypeRef::Kind::UnsignedInteger64:
            case TypeRef::Kind::Offset:
            case TypeRef::Kind::UnsignedOffset:
                return "QBX::DString::Hex(static_cast<int64_t>((((static_cast<uint64_t>(" + argExpr +
                       ")) >> 16) == 0xFFFFFFFFFFFFULL) ? "
                       "((static_cast<uint64_t>(" +
                       argExpr + ")) & 0xFFFFULL) : (static_cast<uint64_t>(" + argExpr + "))))";
            default:
                return "QBX::DString::Hex(static_cast<int64_t>(" + argExpr + "))";
            }
        }
        if (upper == Keyword::K_OCT_DOLLAR && !call.args.empty()) {
            std::string argExpr = GenExpr(*call.args[0]);
            TypeRef::Kind kind = call.args[0]->type ? call.args[0]->type->kind : TypeRef::Kind::Unknown;

            switch (kind) {
            case TypeRef::Kind::Byte:
            case TypeRef::Kind::UnsignedByte:
                return "QBX::DString::Oct(static_cast<int64_t>(static_cast<uint8_t>(" + argExpr + ")))";
            case TypeRef::Kind::Integer:
            case TypeRef::Kind::UnsignedInteger:
                return "QBX::DString::Oct(static_cast<int64_t>(static_cast<uint16_t>(" + argExpr + ")))";
            case TypeRef::Kind::Long:
            case TypeRef::Kind::UnsignedLong:
                return "QBX::DString::Oct(static_cast<int64_t>(static_cast<uint32_t>(" + argExpr + ")))";
            case TypeRef::Kind::Integer64:
            case TypeRef::Kind::UnsignedInteger64:
            case TypeRef::Kind::Offset:
            case TypeRef::Kind::UnsignedOffset:
                return "QBX::DString::Oct(static_cast<int64_t>((((static_cast<uint64_t>(" + argExpr +
                       ")) >> 16) == 0xFFFFFFFFFFFFULL) ? "
                       "((static_cast<uint64_t>(" +
                       argExpr + ")) & 0xFFFFULL) : (static_cast<uint64_t>(" + argExpr + "))))";
            default:
                return "QBX::DString::Oct(static_cast<int64_t>(" + argExpr + "))";
            }
        }
        if ((upper == Keyword::K__BIN_DOLLAR || upper == Keyword::K_BIN_DOLLAR) && !call.args.empty()) {
            std::string argExpr = GenExpr(*call.args[0]);
            TypeRef::Kind kind = call.args[0]->type ? call.args[0]->type->kind : TypeRef::Kind::Unknown;

            switch (kind) {
            case TypeRef::Kind::Byte:
            case TypeRef::Kind::UnsignedByte:
                return "QBX::DString::Bin(static_cast<uint8_t>(" + argExpr + "))";
            case TypeRef::Kind::Integer:
            case TypeRef::Kind::UnsignedInteger:
                return "QBX::DString::Bin(static_cast<uint16_t>(" + argExpr + "))";
            case TypeRef::Kind::Long:
            case TypeRef::Kind::UnsignedLong:
                return "QBX::DString::Bin(static_cast<uint32_t>(" + argExpr + "))";
            case TypeRef::Kind::Integer64:
            case TypeRef::Kind::UnsignedInteger64:
            case TypeRef::Kind::Offset:
            case TypeRef::Kind::UnsignedOffset:
                return "QBX::DString::Bin(static_cast<uint64_t>(" + argExpr + "))";
            default:
                return "QBX::DString::Bin(static_cast<uint32_t>(" + argExpr + "))";
            }
        }
        if (upper == Keyword::K_MID_DOLLAR && call.args.size() >= 2) {
            std::string source = GenExpr(*call.args[0]);
            std::string start = GenExpr(*call.args[1]);
            if (call.args.size() >= 3) {
                return "QBX::DString::Mid(" + source + ", static_cast<int64_t>(" + start + "), static_cast<int64_t>(" + GenExpr(*call.args[2]) + "))";
            }
            return "QBX::DString::Mid(" + source + ", static_cast<int64_t>(" + start + "))";
        }
        if (upper == Keyword::K__TOSTR_DOLLAR && !call.args.empty()) {
            return "QBX::DString::Str(static_cast<double>(" + GenExpr(*call.args[0]) + "), 0, 0)";
        }
        if (upper == Keyword::K_ASC && !call.args.empty()) {
            std::string source = GenExpr(*call.args[0]);
            if (call.args.size() >= 2) {
                return "QBX::DString::Asc(" + source + ", static_cast<int64_t>(" + GenExpr(*call.args[1]) + "))";
            }
            return "QBX::DString::Asc(" + source + ")";
        }
        if ((upper == Keyword::K__ROL || upper == Keyword::K__ROR) && call.args.size() >= 2) {
            std::string typeName = call.type ? call.type->CppTypeName() : "int32_t";
            std::string value = GenExpr(*call.args[0]);
            std::string shift = GenExpr(*call.args[1]);
            if (upper == Keyword::K__ROL) {
                return "QBX::Math::Rol<" + typeName + ">(static_cast<" + typeName + ">(" + value + "), static_cast<int64_t>(" + shift + "))";
            }
            return "QBX::Math::Ror<" + typeName + ">(static_cast<" + typeName + ">(" + value + "), static_cast<int64_t>(" + shift + "))";
        }
        if (upper == KeywordName(TokenKind::KwExtNewImage)) {
            std::string w = call.args.size() > 0 ? GenExpr(*call.args[0]) : "640";
            std::string h = call.args.size() > 1 ? GenExpr(*call.args[1]) : "480";
            std::string bpp = call.args.size() > 2 ? GenExpr(*call.args[2]) : "32";
            return "QBX::Graphics::NewImage(static_cast<int64_t>(" + w + "), static_cast<int64_t>(" + h + "), static_cast<int32_t>(" + bpp + "))";
        }
        if (upper == KeywordName(TokenKind::KwExtDest)) {
            if (call.args.empty()) {
                return "QBX::Graphics::GetDest()";
            }
            return "(QBX::Graphics::Dest(static_cast<int64_t>(" + GenExpr(*call.args[0]) + ")), QBX::Graphics::GetDest())";
        }
        if (upper == KeywordName(TokenKind::KwExtSource)) {
            if (call.args.empty()) {
                return "QBX::Graphics::GetSource()";
            }
            return "(QBX::Graphics::Source(static_cast<int64_t>(" + GenExpr(*call.args[0]) + ")), QBX::Graphics::GetSource())";
        }
        if (upper == Keyword::K__IIF) {
            if (call.args.size() != 3) {
                sink.Error("_IIF requires exactly 3 arguments", call.location);
                return "0";
            }
            return "((" + GenExpr(*call.args[0]) + ") ? (" + GenExpr(*call.args[1]) + ") : (" + GenExpr(*call.args[2]) + "))";
        }
        if (upper == Keyword::K__EMBEDDED_DOLLAR && call.args.size() == 1) {
            return "FUNC__EMBEDDED(" + GenExpr(*call.args[0]) + ")";
        }
        if (upper == Keyword::K__OPENHOST || upper == Keyword::K__OPENCLIENT) {
            // Socket runtime API is not wired in this C++ pipeline slice yet.
            // Return the legacy failure sentinel used by current tests.
            return "0";
        }
        if (upper == Keyword::K_INPUT_DOLLAR && !call.args.empty()) {
            std::string count = "static_cast<int64_t>(" + GenExpr(*call.args[0]) + ")";
            std::string fileNum = call.args.size() > 1 ? "static_cast<int64_t>(" + GenExpr(*call.args[1]) + ")" : "0";
            return "QBX::Console::InputString(" + count + ", " + fileNum + ")";
        }
        if ((upper == Keyword::K_INSTR || upper == Keyword::K_INSTR_DOLLAR) && call.args.size() >= 2) {
            if (call.args.size() >= 3) {
                return "QBX::DString::InStr(static_cast<int64_t>(" + GenExpr(*call.args[0]) + "), " + GenExpr(*call.args[1]) + ", " + GenExpr(*call.args[2]) +
                       ")";
            }
            return "QBX::DString::InStr(" + GenExpr(*call.args[0]) + ", " + GenExpr(*call.args[1]) + ")";
        }
        if (upper == Keyword::K_VAL && !call.args.empty()) {
            return "QBX::DString::Val(" + GenExpr(*call.args[0]) + ")";
        }
        if (upper == Keyword::K_EOF && !call.args.empty()) {
            return "static_cast<int16_t>(0)";
        }
        if (upper == KeywordName(TokenKind::KwSeek) && !call.args.empty()) {
            return "static_cast<int64_t>(0)";
        }
        if (upper == Keyword::K_LTRIM_DOLLAR && !call.args.empty()) {
            return "QBX::DString::LTrim(" + GenExpr(*call.args[0]) + ")";
        }
        if (upper == Keyword::K_RTRIM_DOLLAR && !call.args.empty()) {
            return "QBX::DString::RTrim(" + GenExpr(*call.args[0]) + ")";
        }
        // Numeric type conversion builtins
        if (builtinId == BuiltinId::CInt && !call.args.empty()) {
            return "QBX::Math::CInt(static_cast<double>(" + GenExpr(*call.args[0]) + "))";
        }
        if (builtinId == BuiltinId::CLng && !call.args.empty()) {
            return "QBX::Math::CLng(static_cast<double>(" + GenExpr(*call.args[0]) + "))";
        }
        if (builtinId == BuiltinId::CSng && !call.args.empty()) {
            return "QBX::Math::CSng(static_cast<double>(" + GenExpr(*call.args[0]) + "))";
        }
        if (builtinId == BuiltinId::CDbl && !call.args.empty()) {
            return "QBX::Math::CDbl(static_cast<double>(" + GenExpr(*call.args[0]) + "))";
        }

        // Mathematical builtins backed by QBX::Math
        if (builtinId == BuiltinId::Abs && !call.args.empty()) {
            return "QBX::Math::Abs(" + mathArg(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::Sgn && !call.args.empty()) {
            return "static_cast<" + mathResultType() + ">(QBX::Math::Sgn(" + GenExpr(*call.args[0]) + "))";
        }
        if (builtinId == BuiltinId::Int && !call.args.empty()) {
            return "QBX::Math::Int(" + mathArg(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::Fix && !call.args.empty()) {
            return "QBX::Math::Fix(" + mathArg(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::Round && !call.args.empty()) {
            return "QBX::Math::Round(" + mathArg(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::Ceil && !call.args.empty()) {
            return "QBX::Math::Ceil(" + mathArg(*call.args[0]) + ")";
        }

        if (builtinId == BuiltinId::Sin && !call.args.empty()) {
            return "QBX::Math::Sin(" + mathArg(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::Cos && !call.args.empty()) {
            return "QBX::Math::Cos(" + mathArg(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::Tan && !call.args.empty()) {
            return "QBX::Math::Tan(" + mathArg(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::Atn && !call.args.empty()) {
            return "QBX::Math::Atn(" + mathArg(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::Log && !call.args.empty()) {
            return "QBX::Math::Log(" + mathArg(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::Exp && !call.args.empty()) {
            return "QBX::Math::Exp(" + mathArg(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::Sqrt && !call.args.empty()) {
            return "QBX::Math::Sqrt(" + mathArg(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::Pi) {
            if (call.args.empty()) {
                return "QBX::Math::Pi<" + mathResultType() + ">()";
            }
            return "QBX::Math::Pi(" + mathArg(*call.args[0]) + ")";
        }

        if (builtinId == BuiltinId::ACos && !call.args.empty()) {
            return "QBX::Math::ACos(" + mathArg(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::ACosh && !call.args.empty()) {
            return "QBX::Math::ACosh(" + mathArg(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::ASinh && !call.args.empty()) {
            return "QBX::Math::ASinh(" + mathArg(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::ATanh && !call.args.empty()) {
            return "QBX::Math::ATanh(" + mathArg(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::ASin && !call.args.empty()) {
            return "QBX::Math::ASin(" + mathArg(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::ArcSec && !call.args.empty()) {
            return "QBX::Math::ArcSec(" + mathArg(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::ArcCot && !call.args.empty()) {
            return "QBX::Math::ArcCot(" + mathArg(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::ArcCsc && !call.args.empty()) {
            return "QBX::Math::ArcCsc(" + mathArg(*call.args[0]) + ")";
        }

        if (builtinId == BuiltinId::Sec && !call.args.empty()) {
            return "QBX::Math::Sec(" + mathArg(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::Csc && !call.args.empty()) {
            return "QBX::Math::Csc(" + mathArg(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::Cot && !call.args.empty()) {
            return "QBX::Math::Cot(" + mathArg(*call.args[0]) + ")";
        }

        if (builtinId == BuiltinId::Sech && !call.args.empty()) {
            return "QBX::Math::Sech(" + mathArg(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::Csch && !call.args.empty()) {
            return "QBX::Math::Csch(" + mathArg(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::Coth && !call.args.empty()) {
            return "QBX::Math::Coth(" + mathArg(*call.args[0]) + ")";
        }

        if (builtinId == BuiltinId::D2R && !call.args.empty()) {
            return "QBX::Math::DegreesToRadians(" + mathArg(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::D2G && !call.args.empty()) {
            return "QBX::Math::DegreesToGradians(" + mathArg(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::R2D && !call.args.empty()) {
            return "QBX::Math::RadiansToDegrees(" + mathArg(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::R2G && !call.args.empty()) {
            return "QBX::Math::RadiansToGradians(" + mathArg(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::G2D && !call.args.empty()) {
            return "QBX::Math::GradiansToDegrees(" + mathArg(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::G2R && !call.args.empty()) {
            return "QBX::Math::GradiansToRadians(" + mathArg(*call.args[0]) + ")";
        }
        if (builtinId == BuiltinId::Atan2 && call.args.size() >= 2) {
            return "QBX::Math::Atan2(" + mathArg(*call.args[0]) + ", " + mathArg(*call.args[1]) + ")";
        }

        if (upper == Keyword::K_COMMAND_DOLLAR) {
            return "QBX::DString(\"\")";
        }
        if (upper == KeywordName(TokenKind::KwExtDirExists) || upper == KeywordName(TokenKind::KwExtFileExists)) {
            return "static_cast<int16_t>(0)";
        }
        if (upper == Keyword::K__ERRORMESSAGE_DOLLAR || upper == Keyword::K__ERROR_DOLLAR) {
            if (call.args.empty()) {
                return "QBX::Error::Message()";
            }
            return "QBX::Error::Message(static_cast<QBX::Error::Code>(" + GenExpr(*call.args[0]) + "))";
        }
        if (upper == Keyword::K_ERR) {
            return "QBX::Error::Number()";
        }
        if (upper == Keyword::K_ERL) {
            return "QBX::Error::Line()";
        }
        if (upper == Keyword::K__ERRORLINE) {
            return "QBX::Error::Line()";
        }
        if (upper == Keyword::K__INCLERRORLINE) {
            return "QBX::Error::IncludedLine()";
        }
        if (upper == Keyword::K__INCLERRORFILE_DOLLAR) {
            return "QBX::Error::IncludedFile()";
        }
        if (upper == Keyword::K__ERRORFILE_DOLLAR) {
            return "QBX::Error::File()";
        }

        if (upper == Keyword::K_INP || upper == Keyword::K_INP_DOLLAR) {
            return "static_cast<int16_t>(0)";
        }
        if (upper == Keyword::K_PEEK) {
            return "static_cast<int64_t>(0)";
        }

        if (auto localArrayType = FindLocalArrayType(call.name)) {
            return GenArrayIndex(call.name, call.args, localArrayType.get());
        }

        if (symbols.Lookup(call.name, SymbolKind::Array)) {
            return GenArrayIndex(call.name, call.args);
        }

        Symbol *procSymbol = symbols.LookupSubOrFunction(call.name);
        if (!procSymbol) {
            if (call.type && call.type->IsString()) {
                return "QBX::DString(\"\")";
            }
            return "static_cast<int64_t>(0)";
        }

        if (procSymbol->kind == SymbolKind::Function) {
            return BuildUserCallExpr(call.name, call.args, procSymbol, call.location);
        }

        if (call.type && call.type->IsString()) {
            return "QBX::DString(\"\")";
        }
        return "static_cast<int64_t>(0)";
    }

    inline std::string CodeGenerator::GenIndex(const IndexExpr &idx) {
        if (idx.isDottedCall) {
            // An expression like JPEG.Y(R, G, B) was parsed as an IndexExpr around a
            // MemberExpr because of the surrounding parentheses. Generate it as a function call.
            CallExpr call;
            call.location = idx.location;
            call.name = idx.dottedCallName;
            call.type = idx.type;
            call.args = std::move(const_cast<std::vector<ExprPtr> &>(idx.indices));
            return GenCall(call);
        }

        // For fixed arrays: use nested bracket syntax like arr[i][j][k].
        // For dynamic arrays: use flat row-major indexing with runtime companion variables.

        auto genNestedIndex = [&](const std::string &arrVar, const TypeRef &arrayType, const std::vector<ExprPtr> &indices) -> std::string {
            // Generate nested bracket syntax for fixed array: arr[i-lb0][j-lb1][k-lb2]
            // Also add compile-time bounds checks for literal indices.
            std::string result = arrVar;
            for (std::size_t k = 0; k < indices.size() && k < arrayType.dimensions.size(); ++k) {
                int64_t lower = arrayType.dimensions[k].lower;
                int64_t upper = arrayType.dimensions[k].upper;

                // Check if index is a literal (can do compile-time bounds check)
                if (auto *lit = dynamic_cast<const IntLiteralExpr *>(indices[k].get())) {
                    int64_t idxVal = lit->value;
                    // QB64 compatibility: allow index 0 access even when lower > 0.
                    // The underlying storage includes an offset element at index 0.
                    int64_t effectiveLower = (lower > 0) ? (lower - 1) : lower;
                    if (idxVal < effectiveLower || idxVal > upper) {
                        sink.Error("Array index " + std::to_string(idxVal) + " out of bounds for dimension " + std::to_string(k) + " (expected " +
                                       std::to_string(lower) + " to " + std::to_string(upper) + ")",
                                   lit->location);
                    }
                    // Still emit the adjusted index
                    // QB64 compatibility: when lower > 0, array has an extra element at index 0 for offset
                    // So valid indices start at cpp_index 1, not 0
                    std::string idxStr;
                    if (lower > 0 && idxVal == 0) {
                        idxStr = "0LL";
                    } else if (lower > 0) {
                        idxStr = std::to_string(idxVal - lower + 1) + "LL";
                    } else {
                        idxStr = std::to_string(idxVal - lower) + "LL";
                    }
                    result += "[static_cast<std::size_t>(" + idxStr + ")]";
                } else {
                    // Variable index: emit runtime bounds check
                    std::string idxStr = GenExpr(*indices[k]);
                    // Subtract lower bound to get C++ index
                    // QB64 compatibility: when lower > 0, array has an extra element at index 0 for offset
                    // So valid indices start at cpp_index 1, not 0
                    if (lower != 0) {
                        idxStr = "(" + idxStr + " - " + std::to_string(lower) + (lower > 0 ? "LL + 1LL" : "LL") + ")";
                    }
                    // Add assertion for runtime bounds check (size includes offset element)
                    int64_t arraySize = upper - lower + 1;
                    if (lower > 0) {
                        arraySize += 1; // Extra offset element for QB64 compatibility (allows index 0 access)
                    }
                    result += "[static_cast<std::size_t>(QBX::Array::BoundsCheck(" + idxStr + ", " + std::to_string(arraySize) + "LL))]";
                }
            }
            return result;
        };

        auto genFlatIndex = [&](const std::vector<TypeRef::Dimension> &dims) -> std::string {
            // Generate flat row-major index for dynamic arrays.
            // flat = (...((i0-lower0)*size1 + (i1-lower1))*size2 + ...)*sizeN + (iN-lowerN)
            std::string result;
            for (std::size_t k = 0; k < idx.indices.size(); ++k) {
                int64_t lower = (k < dims.size()) ? dims[k].lower : 0LL;
                std::string idxStr = GenExpr(*idx.indices[k]);
                if (lower != 0) {
                    idxStr = "(" + idxStr + " - " + std::to_string(lower) + "LL)";
                }
                int64_t currentSize = (k < dims.size()) ? (dims[k].upper - dims[k].lower + 1LL + (dims[k].lower > 0 ? 1LL : 0LL)) : 1LL;
                idxStr = "QBX::Array::BoundsCheck(" + idxStr + ", " + std::to_string(currentSize) + "LL)";
                if (result.empty()) {
                    result = idxStr;
                } else {
                    // Multiply existing partial result by size of dimension k, then add idxStr.
                    int64_t size = (k < dims.size()) ? (dims[k].upper - dims[k].lower + 1LL) : 1LL;
                    result = "(" + result + " * " + std::to_string(size) + "LL + " + idxStr + ")";
                }
            }
            return result.empty() ? "0" : result;
        };

        if (idx.object) {
            if (idx.indices.empty()) {
                return GenExpr(*idx.object);
            }
            // Check if this is a fixed-size array (nested std::array)
            if (idx.object->type && idx.object->type->IsArray()) {
                if (idx.object->type->IsFixedArray()) {
                    // Fixed array: use nested bracket syntax
                    return genNestedIndex(GenExpr(*idx.object), *idx.object->type, idx.indices);
                } else if (idx.indices.size() > 1) {
                    // Dynamic array with multiple dimensions: use flat indexing
                    return GenExpr(*idx.object) + "[static_cast<size_t>(" + genFlatIndex(idx.object->type->dimensions) + ")]";
                }
            }
            // Single dimension or no type info: subtract lower bound if known.
            int64_t lower =
                (idx.object->type && idx.object->type->IsArray() && !idx.object->type->dimensions.empty()) ? idx.object->type->dimensions[0].lower : 0LL;
            std::string idxStr = GenExpr(*idx.indices[0]);
            // Subtract lower bound to get C++ index
            // QB64 compatibility: when lower > 0, array has an extra element at index 0 for offset
            if (lower != 0) {
                idxStr = "(" + idxStr + " - " + std::to_string(lower) + (lower > 0 ? "LL + 1LL" : "LL") + ")";
            }
            int64_t size = (idx.object->type && idx.object->type->IsArray() && !idx.object->type->dimensions.empty())
                               ? (idx.object->type->dimensions[0].upper - idx.object->type->dimensions[0].lower + 1LL + (lower > 0 ? 1LL : 0LL))
                               : 1LL;
            return GenExpr(*idx.object) + "[static_cast<std::size_t>(QBX::Array::BoundsCheck(" + idxStr + ", " + std::to_string(size) + "LL))]";
        }

        return GenArrayIndex(idx.name, idx.indices);
    }

    inline std::string CodeGenerator::GenArrayIndex(const std::string &name, const std::vector<ExprPtr> &indices, const TypeRef *knownType) {
        std::shared_ptr<TypeRef> localArrayType;
        if (!knownType) {
            localArrayType = FindLocalArrayType(name);
            if (localArrayType) {
                knownType = localArrayType.get();
            }
        }
        const Symbol *symbol = knownType ? nullptr : symbols.Lookup(name, SymbolKind::Array);
        const TypeRef &arrayType = knownType ? *knownType : ((symbol && symbol->type) ? *symbol->type : *BuiltinType::Single());
        if (indices.empty()) {
            return MangleVar(name, arrayType);
        }

        const std::string arrVar = MangleVar(name, arrayType);
        const std::size_t ndim = indices.size();

        auto genNestedIndex = [&](const std::string &arrVar, const TypeRef &arrayType, const std::vector<ExprPtr> &indices) -> std::string {
            std::string result = arrVar;
            for (std::size_t k = 0; k < indices.size() && k < arrayType.dimensions.size(); ++k) {
                int64_t lower = arrayType.dimensions[k].lower;
                int64_t upper = arrayType.dimensions[k].upper;

                if (auto *lit = dynamic_cast<const IntLiteralExpr *>(indices[k].get())) {
                    int64_t idxVal = lit->value;
                    int64_t effectiveLower = (lower > 0) ? (lower - 1) : lower;
                    if (idxVal < effectiveLower || idxVal > upper) {
                        sink.Error("Array index " + std::to_string(idxVal) + " out of bounds for dimension " + std::to_string(k) + " (expected " +
                                       std::to_string(lower) + " to " + std::to_string(upper) + ")",
                                   lit->location);
                    }
                    std::string idxStr;
                    if (lower > 0 && idxVal == 0) {
                        idxStr = "0LL";
                    } else if (lower > 0) {
                        idxStr = std::to_string(idxVal - lower + 1) + "LL";
                    } else {
                        idxStr = std::to_string(idxVal - lower) + "LL";
                    }
                    result += "[static_cast<std::size_t>(" + idxStr + ")]";
                } else {
                    std::string idxStr = GenExpr(*indices[k]);
                    if (lower != 0) {
                        idxStr = "(" + idxStr + " - " + std::to_string(lower) + (lower > 0 ? "LL + 1LL" : "LL") + ")";
                    }
                    int64_t arraySize = upper - lower + 1;
                    if (lower > 0) {
                        arraySize += 1;
                    }
                    result += "[static_cast<std::size_t>(QBX::Array::BoundsCheck(" + idxStr + ", " + std::to_string(arraySize) + "LL))]";
                }
            }
            return result;
        };

        const bool isFixed = arrayType.IsFixedArray();

        if (isFixed) {
            return genNestedIndex(arrVar, arrayType, indices);
        }

        if (ndim > 1) {
            std::string flat;
            for (std::size_t k = 0; k < ndim; ++k) {
                std::string kk = std::to_string(k);
                std::string idxK = "QBX::Array::BoundsCheck(static_cast<int64_t>(" + GenExpr(*indices[k]) + ") - " + arrVar + "__lb_" + kk + ", " + arrVar +
                                   "__sz_" + kk + ")";
                std::string stride;
                for (std::size_t j = k + 1; j < ndim; ++j) {
                    std::string jj = std::to_string(j);
                    stride = stride.empty() ? (arrVar + "__sz_" + jj) : ("(" + stride + " * " + arrVar + "__sz_" + jj + ")");
                }
                std::string term = stride.empty() ? ("(" + idxK + ")") : ("(" + idxK + ") * " + stride);
                flat = flat.empty() ? term : ("(" + flat + " + " + term + ")");
            }
            return arrVar + "[static_cast<std::size_t>(" + flat + ")]";
        }

        std::string idxStr = "static_cast<int64_t>(" + GenExpr(*indices[0]) + ") - " + arrVar + "__lb_0";
        return arrVar + "[static_cast<std::size_t>(QBX::Array::BoundsCheck(" + idxStr + ", " + arrVar + "__sz_0))]";
    }

    inline std::string CodeGenerator::GenMember(const MemberExpr &mem) {
        if (auto *baseVar = dynamic_cast<const VariableExpr *>(mem.object.get())) {
            std::string fullName = baseVar->name + "." + mem.member;
            std::string upper = QBX::String::ToUpper(fullName);
            if (!functionStack.empty()) {
                const FunctionDefStmt &currentFn = *functionStack.back();
                std::string currentUpper = QBX::String::ToUpper(currentFn.name);
                if (currentUpper == upper) {
                    return MangleVar(currentFn.name, currentFn.returnType);
                }
            }
            if (Symbol *sym = symbols.Lookup(upper, SymbolKind::Variable)) {
                const TypeRef &type = sym->type ? *sym->type : *BuiltinType::Single();
                return MangleVar(fullName, type);
            }
        }
        return GenExpr(*mem.object) + "." + mem.member;
    }

    inline std::string CodeGenerator::GenCast(const CastExpr &cast) {
        return "static_cast<" + cast.targetType.CppTypeName() + ">(" + GenExpr(*cast.inner) + ")";
    }

    inline std::string CodeGenerator::GenCoordinate(const Coordinate &coord, bool isX) {
        const Expr *field = isX ? coord.x.get() : coord.y.get();
        if (field == nullptr) {
            return isX ? "QBX::Graphics::GetCursorX()" : "QBX::Graphics::GetCursorY()";
        }
        std::string expr = "static_cast<float>(" + GenExpr(*field) + ")";
        if (coord.step) {
            std::string cursor = isX ? "QBX::Graphics::GetCursorX()" : "QBX::Graphics::GetCursorY()";
            return "(" + cursor + " + " + expr + ")";
        }
        return expr;
    }

    inline bool CodeGenerator::IsAssignableExpr(const Expr &expr) const {
        // A parenthesized expression is a value, not a modifiable lvalue.
        if (expr.parenthesized) {
            return false;
        }

        if (auto *var = dynamic_cast<const VariableExpr *>(&expr)) {
            if (!ResolveConstInlineValue(var->name).empty()) {
                return false;
            }
            if (symbols.Lookup(var->name, SymbolKind::Constant)) {
                return false;
            }
            if (symbols.Lookup(var->name, SymbolKind::Variable)) {
                return true;
            }
            if (Symbol *symbol = symbols.Lookup(var->name)) {
                return symbol->kind != SymbolKind::Constant;
            }
            std::string upper = QBX::String::ToUpper(var->name);
            const BuiltinId builtinId = Builtins::Get().Classify(upper);
            if (upper == Keyword::K__MOUSEINPUT || upper == Keyword::K__MOUSEX || upper == Keyword::K__MOUSEY || upper == Keyword::K__MOUSEWHEEL ||
                upper == KeywordName(TokenKind::KwExtKeyhit) || upper == Keyword::K__FONTHEIGHT || upper == Keyword::K__FONTWIDTH ||
                upper == Keyword::K__RESIZE || upper == Keyword::K__RESIZEWIDTH || upper == Keyword::K__RESIZEHEIGHT || builtinId == BuiltinId::Rnd ||
                upper == Keyword::K__FILES_DOLLAR || upper == Keyword::K_FREEFILE || upper == Keyword::K_ERR || upper == Keyword::K_ERL ||
                upper == Keyword::K__ERRORLINE || upper == Keyword::K__INCLERRORLINE || upper == Keyword::K__INCLERRORFILE_DOLLAR ||
                upper == Keyword::K__ERRORFILE_DOLLAR || upper == Keyword::K__ERRORMESSAGE_DOLLAR || upper == Keyword::K__ERROR_DOLLAR ||
                upper == Keyword::K_TIMER || upper == KeywordName(TokenKind::KwWidth) || upper == Keyword::K_HEIGHT || upper == Keyword::K__STARTDIR_DOLLAR ||
                upper == Keyword::K__OS_DOLLAR || upper == Keyword::K__SCREENX || upper == Keyword::K__SCREENY || upper == Keyword::K__SCREENEXISTS ||
                upper == Keyword::K__SCREENICON || upper == Keyword::K__DESKTOPWIDTH || upper == Keyword::K__DESKTOPHEIGHT ||
                upper == Keyword::K__WINDOWHANDLE || upper == Keyword::K__WINDOWHASFOCUS || upper == Keyword::K__TITLE_DOLLAR || upper == Keyword::K__CONSOLE) {
                return false;
            }
            return true;
        }

        if (dynamic_cast<const IndexExpr *>(&expr) || dynamic_cast<const MemberExpr *>(&expr)) {
            return true;
        }

        if (auto *call = dynamic_cast<const CallExpr *>(&expr)) {
            if (symbols.Lookup(call->name, SymbolKind::Array)) {
                return true;
            }
            if (Symbol *symbol = symbols.LookupSubOrFunction(call->name)) {
                return symbol->kind == SymbolKind::Function && symbol->returnByRef;
            }
        }
        return false;
    }

    inline bool CodeGenerator::IsConstExpression(const Expr &expr) const {
        if (expr.parenthesized) {
            return false;
        }

        if (auto *var = dynamic_cast<const VariableExpr *>(&expr)) {
            Symbol *symbol = symbols.Lookup(var->name);
            return symbol && symbol->isConst;
        }

        if (auto *idx = dynamic_cast<const IndexExpr *>(&expr)) {
            if (idx->object) {
                return IsConstExpression(*idx->object);
            }
            Symbol *symbol = symbols.Lookup(idx->name, SymbolKind::Array);
            return symbol && symbol->isConst;
        }

        if (auto *mem = dynamic_cast<const MemberExpr *>(&expr)) {
            if (mem->object) {
                return IsConstExpression(*mem->object);
            }
            return false;
        }

        if (auto *call = dynamic_cast<const CallExpr *>(&expr)) {
            Symbol *symbol = symbols.Lookup(call->name, SymbolKind::Array);
            if (symbol) {
                return symbol->isConst;
            }
        }

        return false;
    }

    inline std::string CodeGenerator::CanonicalConstName(std::string_view name) {
        std::string out = QBX::String::ToUpper(name);
        return out;
    }

    inline std::string CodeGenerator::ResolveConstInlineValue(std::string_view name) const {
        auto lookup = [&](std::string_view key) -> std::string {
            std::string canonical = CanonicalConstName(key);
            for (auto it = constInlineScopes.rbegin(); it != constInlineScopes.rend(); ++it) {
                auto found = it->find(canonical);
                if (found != it->end()) {
                    return found->second;
                }
            }
            return {};
        };

        if (std::string direct = lookup(name); !direct.empty()) {
            return direct;
        }

        std::string base(StripTypeSuffix(name));

        if (std::string found = lookup(base); !found.empty()) {
            return found;
        }

        for (std::string_view suffix : kQbLookupSuffixes) {
            std::string candidate = base + std::string(suffix);
            if (std::string found = lookup(candidate); !found.empty()) {
                return found;
            }
        }

        return {};
    }

    inline std::string CodeGenerator::VarTypePrefix(const TypeRef &type) const {
        if (type.kind == TypeRef::Kind::Array) {
            if (type.elementType) {
                return VarTypePrefix(*type.elementType) + "_ARRAY";
            }
            return "ARRAY";
        }

        switch (type.kind) {
        case TypeRef::Kind::Integer:
            return "INT16";
        case TypeRef::Kind::Long:
            return "INT32";
        case TypeRef::Kind::Integer64:
            return "INT64";
        case TypeRef::Kind::Single:
            return "FLOAT32";
        case TypeRef::Kind::Double:
            return "FLOAT64";
        case TypeRef::Kind::Float:
            return "FLOAT80";
        case TypeRef::Kind::String:
        case TypeRef::Kind::FixedString:
            return KeywordName(TokenKind::KwString);
        case TypeRef::Kind::Byte:
            return "INT8";
        case TypeRef::Kind::UnsignedByte:
            return "UINT8";
        case TypeRef::Kind::UnsignedInteger:
            return "UINT16";
        case TypeRef::Kind::UnsignedLong:
            return "UINT32";
        case TypeRef::Kind::UnsignedInteger64:
            return "UINT64";
        case TypeRef::Kind::Offset:
            return std::string(Keyword::K_OFFSET);
        case TypeRef::Kind::UnsignedOffset:
            return "UOFFSET";
        case TypeRef::Kind::Bit:
            return type.IsUnsigned() ? "UBIT" : "SBIT";
        case TypeRef::Kind::UnsignedBit:
            return "UBIT";
        case TypeRef::Kind::Mem:
            return "MEM";
        case TypeRef::Kind::UserType:
            return KeywordName(TokenKind::KwType);
        default:
            return "UNKNOWN";
        }
    }

    inline std::string CodeGenerator::MangleVar(std::string_view name, const TypeRef &type) const {
        std::string prefix = VarTypePrefix(type);
        return "VAR_" + prefix + "_" + QBX::String::ToUpperIdentifier(name);
    }

    inline std::string CodeGenerator::MangleSub(std::string_view name) const {
        return "SUB_" + QBX::String::ToUpperIdentifier(name);
    }

    inline std::string CodeGenerator::MangleFunction(std::string_view name, const TypeRef &returnType) const {
        std::string cleanName = QBX::String::ToUpperIdentifier(name);
        std::string prefix = "FUNC";
        if (returnType.kind != TypeRef::Kind::Unknown) {
            prefix += "_" + VarTypePrefix(returnType);
        }
        return prefix + "_" + cleanName;
    }

    inline std::string CodeGenerator::EscapeCppStringLiteral(std::string_view text) {
        std::string escaped;
        escaped.reserve(text.size() * 2);
        for (char ch : text) {
            unsigned char uch = static_cast<unsigned char>(ch);
            if (uch == '\\' || uch == '"') {
                escaped.push_back('\\');
                escaped.push_back(static_cast<char>(uch));
            } else if (uch >= 32 && uch < 127) {
                escaped.push_back(static_cast<char>(uch));
            } else {
                escaped.append("\\x");
                constexpr const char *hex = "0123456789abcdef";
                escaped.push_back(hex[uch >> 4]);
                escaped.push_back(hex[uch & 0x0f]);
            }
        }
        return escaped;
    }

    inline std::string CodeGenerator::MangleLabel(std::string_view name) const {
        return "LABEL_" + QBX::String::ToUpperIdentifier(name);
    }

    inline std::string CodeGenerator::MangleType(std::string_view name) const {
        return "TYPE_" + QBX::String::ToUpperIdentifier(name);
    }

    inline std::string CodeGenerator::EmitParamType(const TypeRef &type, bool isArray, bool byVal, bool isConst) const {
        if (isArray) {
            const TypeRef &elemType = (type.IsArray() && type.elementType) ? *type.elementType : type;
            return "std::span<" + (isConst ? std::string("const ") : std::string{}) + elemType.CppTypeName() + ">";
        }
        return (isConst ? std::string("const ") : std::string{}) + type.CppTypeName() + (byVal ? " " : "& ");
    }

    inline std::string CodeGenerator::ByRefTempType(const TypeRef &type, bool isArray, bool isConst) const {
        if (isArray) {
            const TypeRef &elemType = (type.IsArray() && type.elementType) ? *type.elementType : type;
            return "std::span<" + (isConst ? std::string("const ") : std::string{}) + elemType.CppTypeName() + ">";
        }
        return (isConst ? std::string("const ") : std::string{}) + type.CppTypeName();
    }

    inline bool CodeGenerator::RequiresByRefTemp(const ParamDecl &param, const Expr *arg) const {
        if (param.byVal || !arg) {
            return false;
        }

        // A non-const BYREF parameter must receive a mutable lvalue. If the actual
        // argument is const, force a temporary copy that the callee can modify safely.
        if (!param.isConst && IsConstExpression(*arg)) {
            return true;
        }

        bool isAssignable = IsAssignableExpr(*arg);
        if (!isAssignable) {
            return true;
        }

        if (!arg->type || param.type.kind == TypeRef::Kind::Unknown) {
            return false;
        }

        // FString<N> -> DString conversion needs a temporary DString.
        if (param.type.IsString() && param.type.kind != TypeRef::Kind::FixedString && arg->type->kind == TypeRef::Kind::FixedString) {
            return true;
        }
        // An array passed to a const BYREF array parameter needs a std::span<const T>
        // temporary because the source span element type is not const-qualified.
        if (param.type.IsArray() && arg->type->IsArray() && param.isConst && !IsConstExpression(*arg)) {
            return true;
        }
        // float/long double -> double conversion needs a temporary.
        if (param.type.kind == TypeRef::Kind::Double && (arg->type->kind == TypeRef::Kind::Single || arg->type->kind == TypeRef::Kind::Float)) {
            return true;
        }
        // Other numeric/scalar type mismatches (e.g., Long passed to Integer BYREF).
        if (!param.type.IsArray() && !arg->type->IsArray() && !param.type.IsString() && !arg->type->IsString()) {
            if (QBX::String::TrimCopy(param.type.CppTypeName()) != QBX::String::TrimCopy(arg->type->CppTypeName())) {
                return true;
            }
        }

        return false;
    }

    inline std::string CodeGenerator::BuildCallArg(const ParamDecl &param, const Expr *arg, std::string &tempDecl) {
        tempDecl.clear();

        if (!arg && param.defaultValue) {
            arg = param.defaultValue.get();
        }
        if (!arg) {
            return "";
        }

        if (RequiresByRefTemp(param, arg)) {
            TypeRef tempType = param.type;
            if (tempType.kind == TypeRef::Kind::Unknown) {
                tempType.kind = TypeRef::Kind::Single;
            }
            std::string tempName = "__qbc_byref_tmp_" + std::to_string(++tempCounter);
            std::string tempDeclType = ByRefTempType(tempType, param.isArray, param.isConst);
            std::string tempInit = param.isArray ? GenFlatSpanExpr(*arg) : GenExpr(*arg);
            tempDecl = tempDeclType + " " + tempName + " = " + tempInit + ";";
            return tempName;
        }

        return param.isArray ? GenFlatSpanExpr(*arg) : GenExpr(*arg);
    }

    inline std::string CodeGenerator::GenFlatSpanExpr(const Expr &expr) {
        std::string base = GenExpr(expr);
        const TypeRef *arrayType = expr.type.get();
        if (auto *var = dynamic_cast<const VariableExpr *>(&expr)) {
            if (Symbol *sym = symbols.Lookup(var->name, SymbolKind::Array)) {
                if (sym->type && sym->type->IsArray()) {
                    arrayType = sym->type.get();
                }
            }
        } else if (auto *callExpr = dynamic_cast<const CallExpr *>(&expr)) {
            if (Symbol *sym = symbols.Lookup(callExpr->name, SymbolKind::Array)) {
                if (sym->type && sym->type->IsArray()) {
                    arrayType = sym->type.get();
                }
            }
        }
        // Only multi-dimensional fixed arrays need flattening; std::span<T> can bind
        // directly to 1D std::array/vector and dynamic arrays are already 1D vectors.
        if (!arrayType || !arrayType->IsFixedArray() || arrayType->dimensions.size() <= 1 || !arrayType->elementType) {
            return base;
        }
        // Multi-dimensional fixed arrays cannot be directly passed to std::span<T> parameters.
        // Flatten them to a 1D std::span over the contiguous underlying storage.
        int64_t total = 1;
        for (const auto &dim : arrayType->dimensions) {
            int64_t size = dim.upper - dim.lower + 1;
            if (size > 0) {
                total *= size;
            }
        }
        std::string ptr = base + ".data()";
        for (std::size_t d = 1; d < arrayType->dimensions.size(); ++d) {
            ptr += "->data()";
        }
        return "std::span<" + arrayType->elementType->CppTypeName() + ">(" + ptr + ", " + std::to_string(total) + ")";
    }

    inline bool CodeGenerator::TryResolveLenTypeToken(std::string_view token, TypeRef &out) const {
        std::string upper = QBX::String::ToUpper(token);

        if (StripTypeSuffix(token) != token) {
            out = TypeRefValueFromSuffix(token);
            return out.kind != TypeRef::Kind::Unknown;
        }

        TypeRef t;
        if (upper == KeywordName(TokenKind::KwInteger)) {
            t.kind = TypeRef::Kind::Integer;
        } else if (upper == KeywordName(TokenKind::KwLong)) {
            t.kind = TypeRef::Kind::Long;
        } else if (upper == KeywordName(TokenKind::KwExtInteger64)) {
            t.kind = TypeRef::Kind::Integer64;
        } else if (upper == KeywordName(TokenKind::KwSingle)) {
            t.kind = TypeRef::Kind::Single;
        } else if (upper == KeywordName(TokenKind::KwDouble)) {
            t.kind = TypeRef::Kind::Double;
        } else if (upper == KeywordName(TokenKind::KwExtFloat)) {
            t.kind = TypeRef::Kind::Float;
        } else if (upper == KeywordName(TokenKind::KwString)) {
            t.kind = TypeRef::Kind::String;
        } else if (upper == KeywordName(TokenKind::KwExtByte)) {
            t.kind = TypeRef::Kind::Byte;
        } else if (upper == KeywordName(TokenKind::KwExtOffset)) {
            t.kind = TypeRef::Kind::Offset;
        } else if (upper == KeywordName(TokenKind::KwExtMem)) {
            t.kind = TypeRef::Kind::Mem;
        } else {
            if (types.FindUserType(token)) {
                t.kind = TypeRef::Kind::UserType;
                t.userTypeName = std::string(token);
            } else if (types.FindUserType(upper)) {
                t.kind = TypeRef::Kind::UserType;
                t.userTypeName = upper;
            } else {
                return false;
            }
        }

        out = std::move(t);
        return true;
    }

    inline std::string CodeGenerator::LenTypeSizeExpr(const TypeRef &type) const {
        if (type.kind == TypeRef::Kind::FixedString) {
            return "static_cast<int64_t>(" + std::to_string(type.fixedLength) + ")";
        }
        if (type.kind == TypeRef::Kind::UserType) {
            return "static_cast<int64_t>(sizeof(" + MangleType(type.userTypeName) + "))";
        }
        if (type.kind == TypeRef::Kind::Mem) {
            return "static_cast<int64_t>(sizeof(QBX::type_mem_block))";
        }
        return "static_cast<int64_t>(sizeof(" + type.CppTypeName() + "))";
    }

    inline std::string CodeGenerator::DefaultValueExpr(const TypeRef &type) {
        if (type.kind == TypeRef::Kind::Float) {
            return "static_cast<long double>(0)";
        }
        return type.CppTypeName() + "{}";
    }

    inline std::string CodeGenerator::BasicTypeSizeExpr(const TypeRef &type) const {
        switch (type.kind) {
        case TypeRef::Kind::Byte:
        case TypeRef::Kind::UnsignedByte:
            return "static_cast<int64_t>(1)";
        case TypeRef::Kind::Integer:
        case TypeRef::Kind::UnsignedInteger:
            return "static_cast<int64_t>(2)";
        case TypeRef::Kind::Long:
        case TypeRef::Kind::UnsignedLong:
        case TypeRef::Kind::Single:
            return "static_cast<int64_t>(4)";
        case TypeRef::Kind::Integer64:
        case TypeRef::Kind::UnsignedInteger64:
        case TypeRef::Kind::Offset:
        case TypeRef::Kind::UnsignedOffset:
        case TypeRef::Kind::Double:
            return "static_cast<int64_t>(8)";
        case TypeRef::Kind::Bit:
        case TypeRef::Kind::UnsignedBit: {
            uint32_t bits = type.fixedLength > 0 ? type.fixedLength : 1;
            return "static_cast<int64_t>(" + std::to_string((bits + 7) / 8) + ")";
        }
        case TypeRef::Kind::Float:
            return "static_cast<int64_t>(sizeof(long double))";
        case TypeRef::Kind::FixedString:
            return "static_cast<int64_t>(" + std::to_string(type.fixedLength) + ")";
        case TypeRef::Kind::Mem:
            return "static_cast<int64_t>(sizeof(QBX::type_mem_block))";
        case TypeRef::Kind::UserType: {
            // Return the *logical* UDT size: C++ sizeof() includes any offset slots
            // added to fixed arrays with non-zero lower bounds and alignment padding
            // for _ALIGNED types. Subtract the storage-vs-logical gap for each field
            // so LEN and _MEM report the user-visible byte count.
            const UserTypeInfo *info = types.FindUserType(type.userTypeName);
            if (!info || info->fields.empty()) {
                return "static_cast<int64_t>(sizeof(" + MangleType(type.userTypeName) + "))";
            }
            std::string adjustment = "static_cast<int64_t>(0)";
            for (const UserTypeField &field : info->fields) {
                const std::string fieldTypeName = field.type ? field.type->CppTypeName() : "int32_t";
                const std::string fieldStorage = "sizeof(" + fieldTypeName + ")";
                const std::string fieldLogical = field.type ? BasicTypeSizeExpr(*field.type) : "static_cast<int64_t>(0)";
                adjustment = "(" + adjustment + " + (" + fieldStorage + " - " + fieldLogical + "))";
            }
            return "static_cast<int64_t>(sizeof(" + MangleType(type.userTypeName) + ") - " + adjustment + ")";
        }
        case TypeRef::Kind::Array: {
            if (!type.elementType) {
                return "static_cast<int64_t>(0)";
            }
            std::string countExpr = "static_cast<int64_t>(1)";
            for (const TypeRef::Dimension &dim : type.dimensions) {
                countExpr = "(" + countExpr + " * static_cast<int64_t>(" + std::to_string((dim.upper - dim.lower) + 1) + "))";
            }
            return "(" + countExpr + " * " + BasicTypeSizeExpr(*type.elementType) + ")";
        }
        default:
            return LenTypeSizeExpr(type);
        }
    }

    inline std::string CodeGenerator::FixedArrayDataPtrExpr(const TypeRef &type, const std::string &arrExpr) const {
        std::string expr = "&" + arrExpr;
        for (const TypeRef::Dimension &dim : type.dimensions) {
            expr += (dim.lower > 0) ? "[1]" : "[0]";
        }
        return expr;
    }

    inline const TypeRef *CodeGenerator::LeafElementType(const TypeRef &type) const {
        const TypeRef *current = &type;
        while (current && current->IsArray() && current->elementType) {
            current = current->elementType.get();
        }
        return current;
    }

    inline bool CodeGenerator::IsFixedArrayDataContiguous(const TypeRef &type) const {
        if (!type.IsFixedArray()) {
            return false;
        }
        if (type.dimensions.size() <= 1) {
            return true;
        }
        for (const TypeRef::Dimension &dim : type.dimensions) {
            if (dim.lower > 0) {
                return false;
            }
        }
        return true;
    }

} // namespace QBC
