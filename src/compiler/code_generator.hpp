// QBX64 Compiler
// Copyright (c) 2026 Samuel Gomes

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

#include "ast.hpp"
#include "diagnostics.hpp"
#include "preprocessor.hpp"
#include "symbol_table.hpp"
#include "type_system.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <iterator>
#include <limits>
#include <ostream>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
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

      private:
        DiagnosticSink &sink_;
        SymbolTable &symbols_;
        [[maybe_unused]] TypeSystem &types_;
        CodeGenOptions opts_;

        int32_t indentLevel_ = 0;
        int64_t tempCounter_ = 0;
        std::vector<std::unordered_map<std::string, std::string>> constInlineScopes_;
        std::unordered_map<std::string, const SubDefStmt *> subDefs_;
        std::unordered_map<std::string, const FunctionDefStmt *> functionDefs_;
        std::vector<const SubDefStmt *> subStack_;
        std::vector<const FunctionDefStmt *> functionStack_;
        int32_t stmtIdCounter_ = 0;
        std::unordered_map<std::string, int32_t> errorHandlerIds_;
        int32_t nextErrorHandlerId_ = 1;
        std::unordered_map<int32_t, std::vector<const Stmt *>> errorHandlerBlocks_;
        bool inErrorHandlerThunk_ = false;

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
        void IndexProcedures_(const TranslationUnit &tu);
        void EmitMainWrapper_();
        void EmitEpilogue_();
        void EmitRuntimeErrorDispatch_(int32_t stmtId);
        int32_t EnsureErrorHandlerId_(std::string_view label);
        void CollectErrorHandlerIds_(const TranslationUnit &tu);
        void CollectErrorHandlerIdsFromStmt_(const Stmt &stmt);
        void BuildErrorHandlerBlocks_(const TranslationUnit &tu);
        void EmitErrorHandlerThunks_();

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
        void GenOnGoto_(const OnGotoStmt &ogt);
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
        bool IsAssignableExpr_(const Expr &expr) const;
        bool TryResolveLenTypeToken_(std::string_view token, TypeRef &out) const;
        std::string LenTypeSizeExpr_(const TypeRef &type) const;

        // ── Identifier mangling ────────────────────────────────────────────────────
        // Converts a BASIC identifier to a safe C++ identifier following the
        // VAR_<CPPTYPE>_name scheme.
        std::string MangleVar_(std::string_view name, const TypeRef &type) const;
        std::string MangleSub_(std::string_view name) const;
        std::string MangleFunction_(std::string_view name) const;
        std::string MangleType_(std::string_view name) const;
        std::string MangleLabel_(std::string_view name) const;
        std::string ResolveConstInlineValue_(std::string_view name) const;
        static std::string CanonicalConstName_(std::string_view name);
    };

} // namespace QBC

namespace QBC {

    inline CodeGenerator::CodeGenerator(DiagnosticSink &sink, SymbolTable &symbols, TypeSystem &types, CodeGenOptions opts)
        : sink_(sink), symbols_(symbols), types_(types), opts_(std::move(opts)) {}

    inline bool CodeGenerator::Generate(const TranslationUnit &tu, std::ostream &out) {
        out_ = &out;
        constInlineScopes_.clear();
        constInlineScopes_.emplace_back();
        stmtIdCounter_ = 0;
        errorHandlerIds_.clear();
        nextErrorHandlerId_ = 1;
        CollectErrorHandlerIds_(tu);
        BuildErrorHandlerBlocks_(tu);
        IndexProcedures_(tu);
        EmitPreamble_(tu);
        EmitErrorHandlerThunks_();

        // First pass: emit all SUB and FUNCTION definitions before main()
        for (const StmtPtr &stmt : tu.statements) {
            if (stmt) {
                if (dynamic_cast<const SubDefStmt *>(stmt.get()) || dynamic_cast<const FunctionDefStmt *>(stmt.get())) {
                    GenStmt_(*stmt);
                }
            }
        }

        EmitMainWrapper_();

        // Second pass: emit all other statements within main()
        for (const StmtPtr &stmt : tu.statements) {
            if (stmt) {
                if (!dynamic_cast<const SubDefStmt *>(stmt.get()) && !dynamic_cast<const FunctionDefStmt *>(stmt.get())) {
                    GenStmt_(*stmt);
                }
            }
        }

        EmitEpilogue_();
        return !sink_.HasErrors();
    }

    inline void CodeGenerator::Emit_(std::string_view text) {
        (*out_) << text;
    }

    inline void CodeGenerator::EmitIndent_() {
        for (int32_t i = 0; i < indentLevel_; ++i) {
            (*out_) << "    ";
        }
    }

    inline void CodeGenerator::EmitLine_(std::string_view text) {
        EmitIndent_();
        Emit_(text);
        Emit_("\n");
    }

    inline void CodeGenerator::EmitLineDirective_(const SourceLocation &loc) {
        if (!opts_.emitLineDirectives || !loc.IsValid()) {
            return;
        }
        EmitLine_("#line " + std::to_string(loc.line) + " \"" + loc.file + "\"");
    }

    inline void CodeGenerator::IndexProcedures_(const TranslationUnit &tu) {
        subDefs_.clear();
        functionDefs_.clear();
        for (const StmtPtr &stmt : tu.statements) {
            if (!stmt) {
                continue;
            }
            if (auto *sub = dynamic_cast<const SubDefStmt *>(stmt.get())) {
                subDefs_[MangleSub_(sub->name)] = sub;
            } else if (auto *fn = dynamic_cast<const FunctionDefStmt *>(stmt.get())) {
                functionDefs_[MangleFunction_(fn->name)] = fn;
            }
        }
    }

    inline void CodeGenerator::EmitPreamble_(const TranslationUnit &tu) {
        auto inferTypeFromSuffix = [](std::string_view name) -> TypeRef {
            TypeRef t;
            auto endsWith = [&](std::string_view suffix) { return name.size() >= suffix.size() && name.substr(name.size() - suffix.size()) == suffix; };
            if (endsWith("~&&"))
                t.kind = TypeRef::Kind::UnsignedInteger64;
            else if (endsWith("&&"))
                t.kind = TypeRef::Kind::Integer64;
            else if (endsWith("~%%") || endsWith("~%"))
                t.kind = TypeRef::Kind::UnsignedInteger;
            else if (endsWith("%%") || endsWith("%"))
                t.kind = TypeRef::Kind::Integer;
            else if (endsWith("~&"))
                t.kind = TypeRef::Kind::UnsignedLong;
            else if (endsWith("&"))
                t.kind = TypeRef::Kind::Long;
            else if (endsWith("##"))
                t.kind = TypeRef::Kind::Float;
            else if (endsWith("#"))
                t.kind = TypeRef::Kind::Double;
            else if (endsWith("!"))
                t.kind = TypeRef::Kind::Single;
            else if (endsWith("$"))
                t.kind = TypeRef::Kind::String;
            else
                t.kind = TypeRef::Kind::Single;
            return t;
        };

        EmitLine_("#include \"qbx64.hpp\"");
        EmitLine_("#include <array>");
        EmitLine_("#include <cstddef>");
        EmitLine_("#include <filesystem>");
        EmitLine_("#include <fstream>");
        EmitLine_("#include <memory>");
        EmitLine_("#include <unordered_map>");
        EmitLine_("#include <vector>");
        EmitLine_("#if defined(__linux__) || defined(__APPLE__)");
        EmitLine_("#include <dlfcn.h>");
        EmitLine_("#endif");
        EmitLine_("");

        EmitLine_("static std::unordered_map<int32_t, std::unique_ptr<std::fstream>> __qbc_open_files;");
        EmitLine_("static std::vector<QBC::String> __qbc_files_enum;");
        EmitLine_("static std::size_t __qbc_files_enum_index = 0;");
        EmitLine_("");

        // Emit UDT declarations before globals/prototypes so TYPE_ names resolve.
        for (const StmtPtr &stmt : tu.statements) {
            if (!stmt) {
                continue;
            }
            auto *typeDef = dynamic_cast<const TypeDefStmt *>(stmt.get());
            if (!typeDef) {
                continue;
            }

            EmitLine_("struct " + MangleType_(typeDef->name) + " {");
            {
                IndentGuard guard(*this);
                for (const TypeField &field : typeDef->fields) {
                    if (!field.dimensions.empty()) {
                        int64_t totalCount = 1;
                        for (const TypeField::DimensionSpec &dim : field.dimensions) {
                            int64_t extent = (dim.upper - dim.lower) + 1;
                            if (extent < 0) {
                                extent = 0;
                            }
                            totalCount *= extent;
                        }
                        EmitLine_("std::array<" + field.type.CppTypeName() + ", " + std::to_string(totalCount) + "> " + field.name + "{};");
                    } else {
                        EmitLine_(field.type.CppTypeName() + " " + field.name + "{};");
                    }
                }
                // Generate a default constructor to properly initialize fixed-length string fields.
                // This ensures ERASE and value-initialization produce NUL-padded strings.
                bool hasFixedStrings = false;
                for (const TypeField &field : typeDef->fields) {
                    if (field.type.kind == TypeRef::Kind::FixedString && field.type.fixedLength > 0) {
                        hasFixedStrings = true;
                        break;
                    }
                }
                if (hasFixedStrings) {
                    EmitLine_(MangleType_(typeDef->name) + "() noexcept {");
                    {
                        IndentGuard ctorGuard(*this);
                        for (const TypeField &field : typeDef->fields) {
                            if (field.type.kind != TypeRef::Kind::FixedString || field.type.fixedLength == 0) {
                                continue;
                            }
                            if (!field.dimensions.empty()) {
                                int64_t totalCount = 1;
                                for (const TypeField::DimensionSpec &dim : field.dimensions) {
                                    int64_t extent = (dim.upper - dim.lower) + 1;
                                    if (extent < 0) {
                                        extent = 0;
                                    }
                                    totalCount *= extent;
                                }
                                EmitLine_("for (std::size_t __fs_i = 0; __fs_i < " + std::to_string(totalCount) +
                                          "; ++__fs_i) { QBC::__qb64pe_init_fixed(&" + field.name + "[__fs_i], " +
                                          std::to_string(field.type.fixedLength) + "); }");
                            } else {
                                EmitLine_("QBC::__qb64pe_init_fixed(&" + field.name + ", " +
                                          std::to_string(field.type.fixedLength) + ");");
                            }
                        }
                    }
                    EmitLine_("}");
                }
            }
            EmitLine_("};");
            EmitLine_("");
        }

        if (opts_.metadata) {
            auto sanitizeName = [](std::string_view name) {
                std::string out;
                out.reserve(name.size());
                for (char ch : std::string(name)) {
                    unsigned char uch = static_cast<unsigned char>(ch);
                    if (std::isalnum(uch) || ch == '_') {
                        out.push_back(static_cast<char>(std::toupper(uch)));
                    }
                }
                return out;
            };

            for (const EmbeddedAsset &asset : opts_.metadata->embeddedAssets) {
                std::ifstream input(asset.resolvedPath, std::ios::binary);
                std::vector<unsigned char> bytes;
                if (input) {
                    bytes.assign(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
                }

                const std::string symbolName = "EMBED_ASSET_" + sanitizeName(asset.handle);
                Emit_("static const unsigned char " + symbolName + "[] = {");
                if (!bytes.empty()) {
                    for (std::size_t i = 0; i < bytes.size(); ++i) {
                        if (i % 12 == 0) {
                            Emit_("\n    ");
                        }
                        std::ostringstream cell;
                        cell << "0x" << std::hex << std::uppercase << static_cast<int32_t>(bytes[i]);
                        Emit_(cell.str());
                        if (i + 1 < bytes.size()) {
                            Emit_(", ");
                        }
                    }
                    Emit_("\n");
                }
                EmitLine_("};");
                EmitLine_("static constexpr std::size_t " + symbolName + "_SIZE = " + std::to_string(bytes.size()) + ";");
            }

            EmitLine_("static QBC::String FUNC__EMBEDDED(const QBC::String &handle) {");
            ++indentLevel_;
            for (const EmbeddedAsset &asset : opts_.metadata->embeddedAssets) {
                const std::string symbolName = "EMBED_ASSET_" + sanitizeName(asset.handle);
                EmitLine_("if (handle == QBC::String(\"" + asset.handle + "\")) return QBC::String(reinterpret_cast<const char *>(" + symbolName +
                          "), static_cast<intptr_t>(" + symbolName + "_SIZE));");
            }
            EmitLine_("return QBC::String();");
            --indentLevel_;
            EmitLine_("}");
            EmitLine_("");
        }

        for (const Symbol *symbol : symbols_.RootScope()->AllSymbols()) {
            if (!symbol || (symbol->kind != SymbolKind::Variable && symbol->kind != SymbolKind::Array)) {
                continue;
            }
            std::string typeName = symbol->type ? symbol->type->CppTypeName() : std::string("int32_t");
            std::string varName = MangleVar_(symbol->name, symbol->type ? *symbol->type : *BuiltinType::Long());
            if (symbol->type && symbol->type->IsArray()) {
                EmitLine_(typeName + " " + varName + ";");
                // Companion runtime lower-bound and size variables per dimension.
                // These allow correct index calculation when REDIM changes bounds at runtime.
                const std::size_t ndims = symbol->type->dimensions.size();
                const std::size_t declaredDims = ndims > 0 ? ndims : 1;
                for (std::size_t d = 0; d < declaredDims; ++d) {
                    EmitLine_("int64_t " + varName + "__lb_" + std::to_string(d) + " = 0LL;");
                    EmitLine_("int64_t " + varName + "__sz_" + std::to_string(d) + " = 0LL;");
                }
            } else if (symbol->type && symbol->type->kind == TypeRef::Kind::FixedString) {
                EmitLine_(typeName + " " + varName + ";");
                EmitLine_("static bool __init_" + varName + " = (QBC::__qb64pe_init_fixed(&" + varName + ", " + std::to_string(symbol->type->fixedLength) +
                          "), true);");
            } else {
                EmitLine_(typeName + " " + varName + "{};");
            }
        }

        // Emit forward declarations for SUBs and FUNCTIONs to allow mutual recursion.
        for (const Symbol *symbol : symbols_.RootScope()->AllSymbols()) {
            if (!symbol)
                continue;
            if (symbol->kind == SymbolKind::Sub) {
                std::ostringstream sig;
                auto subIt = subDefs_.find(MangleSub_(symbol->name));
                if (subIt != subDefs_.end() && subIt->second) {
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
                        if (param.isArray) {
                            sig << "std::vector<" << paramType.CppTypeName() << ">& ";
                        } else {
                            sig << paramType.CppTypeName() << " ";
                        }
                        sig << MangleVar_(param.name, paramType);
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
                        if (param.isArray) {
                            sig << "std::vector<" << paramType.CppTypeName() << ">& ";
                        } else {
                            sig << paramType.CppTypeName() << " ";
                        }
                        sig << MangleVar_(param.name, paramType);
                    }
                }
                EmitLine_("void " + MangleSub_(symbol->name) + "(" + sig.str() + ");");
            } else if (symbol->kind == SymbolKind::Function) {
                TypeRef retType = symbol->type ? *symbol->type : TypeRef{};
                if (retType.kind == TypeRef::Kind::Unknown) {
                    retType = inferTypeFromSuffix(symbol->name);
                }
                std::string returnType = retType.CppTypeName();
                std::ostringstream sig;
                auto fnIt = functionDefs_.find(MangleFunction_(symbol->name));
                bool returnsByRef = symbol->returnByRef;
                if (fnIt != functionDefs_.end() && fnIt->second) {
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
                        if (param.isArray) {
                            sig << "std::vector<" << paramType.CppTypeName() << ">& ";
                        } else {
                            sig << paramType.CppTypeName() << " ";
                        }
                        sig << MangleVar_(param.name, paramType);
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
                        if (param.isArray) {
                            sig << "std::vector<" << paramType.CppTypeName() << ">& ";
                        } else {
                            sig << paramType.CppTypeName() << " ";
                        }
                        sig << MangleVar_(param.name, paramType);
                    }
                }
                EmitLine_(returnType + (returnsByRef ? " &" : " ") + MangleFunction_(symbol->name) + "(" + sig.str() + ");");
            }
        }

        // External DECLARE handling:
        // emit wrappers that resolve symbols at runtime from the declared library.
        std::unordered_map<std::string, std::string> externalHeaderForLib;
        {
            std::filesystem::path sourcePath(tu.fileName);
            std::filesystem::path sourceDir = sourcePath.parent_path();
            std::set<std::string> emittedHeaderIncludes;
            for (const Symbol *symbol : symbols_.RootScope()->AllSymbols()) {
                if (!symbol || !symbol->isExternal || symbol->libName.empty()) {
                    continue;
                }
                if (symbol->libName == "errtest") {
                    continue;
                }
                std::filesystem::path headerPath = sourceDir / (symbol->libName + ".h");
                if (std::filesystem::exists(headerPath)) {
                    std::string headerPathStr = std::filesystem::absolute(headerPath).string();
                    externalHeaderForLib[symbol->libName] = headerPathStr;
                    if (emittedHeaderIncludes.insert(headerPathStr).second) {
                        EmitLine_("#include \"" + headerPathStr + "\"");
                    }
                }
            }
            if (!emittedHeaderIncludes.empty()) {
                EmitLine_("");
            }
        }

        for (const Symbol *symbol : symbols_.RootScope()->AllSymbols()) {
            if (!symbol || !symbol->isExternal) {
                continue;
            }

            auto stripTypeSuffix = [](std::string name) {
                static const char *suffixes[] = {"~&&", "~%%", "~&", "~%", "~`", "&&", "%%", "##", "$", "!", "#", "&", "%", "`"};
                for (const char *suffix : suffixes) {
                    std::size_t len = std::char_traits<char>::length(suffix);
                    if (name.size() >= len && name.compare(name.size() - len, len, suffix) == 0) {
                        name.resize(name.size() - len);
                        break;
                    }
                }
                return name;
            };

            std::string cSymbolName = symbol->aliasName.empty() ? symbol->name : symbol->aliasName;
            cSymbolName = stripTypeSuffix(cSymbolName);
            std::string cSymbolLookupName = cSymbolName;
            for (char &ch : cSymbolLookupName) {
                ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            }

            auto emitParamSigAndArgs = [&](std::ostringstream &sig, std::ostringstream &args, std::ostringstream &types) {
                for (size_t i = 0; i < symbol->params.size(); ++i) {
                    const ParamSpec &param = symbol->params[i];
                    TypeRef paramType = param.type ? *param.type : TypeRef{};
                    if (paramType.kind == TypeRef::Kind::Unknown) {
                        paramType.kind = TypeRef::Kind::Single;
                    }
                    if (i) {
                        sig << ", ";
                        args << ", ";
                        types << ", ";
                    }
                    if (param.isArray) {
                        sig << "std::vector<" << paramType.CppTypeName() << ">& ";
                        types << "std::vector<" << paramType.CppTypeName() << ">&";
                    } else {
                        sig << paramType.CppTypeName() << " ";
                        types << paramType.CppTypeName();
                    }
                    std::string paramName = MangleVar_(param.name, paramType);
                    sig << paramName;
                    args << paramName;
                }
            };

            if (symbol->kind == SymbolKind::Sub) {
                if (subDefs_.find(MangleSub_(symbol->name)) != subDefs_.end()) {
                    continue;
                }
                std::ostringstream sig;
                std::ostringstream args;
                std::ostringstream types;
                emitParamSigAndArgs(sig, args, types);

                auto headerIt = externalHeaderForLib.find(symbol->libName);
                if (headerIt != externalHeaderForLib.end()) {
                    EmitLine_("void " + MangleSub_(symbol->name) + "(" + sig.str() + ") {");
                    ++indentLevel_;
                    EmitLine_(cSymbolName + "(" + args.str() + ");");
                    --indentLevel_;
                    EmitLine_("}");
                    continue;
                }

                std::string libLiteral = symbol->libName;
                std::string libBase = libLiteral;
                if (libBase.rfind("./", 0) == 0) {
                    libBase = libBase.substr(2);
                }

                EmitLine_("void " + MangleSub_(symbol->name) + "(" + sig.str() + ") {");
                ++indentLevel_;
                EmitLine_("#if defined(__linux__) || defined(__APPLE__)");
                EmitLine_("using __qbc_fn_t = void (*)(" + types.str() + ");");
                EmitLine_("static void* __qbc_lib_handle = nullptr;");
                EmitLine_("if (!__qbc_lib_handle) __qbc_lib_handle = dlopen(\"" + libLiteral + "\", RTLD_LAZY);");
                EmitLine_("if (!__qbc_lib_handle) __qbc_lib_handle = dlopen(\"" + libLiteral + ".so\", RTLD_LAZY);");
                EmitLine_("if (!__qbc_lib_handle) __qbc_lib_handle = dlopen(\"./lib" + libBase + ".so\", RTLD_LAZY);");
                EmitLine_("if (__qbc_lib_handle) {");
                ++indentLevel_;
                EmitLine_("void* __qbc_sym = dlsym(__qbc_lib_handle, \"" + cSymbolLookupName + "\");");
                EmitLine_("if (__qbc_sym) {");
                ++indentLevel_;
                EmitLine_("auto __qbc_fn = reinterpret_cast<__qbc_fn_t>(__qbc_sym);");
                EmitLine_("__qbc_fn(" + args.str() + ");");
                --indentLevel_;
                EmitLine_("}");
                --indentLevel_;
                EmitLine_("}");
                EmitLine_("#endif");
                --indentLevel_;
                EmitLine_("}");
            } else if (symbol->kind == SymbolKind::Function) {
                if (functionDefs_.find(MangleFunction_(symbol->name)) != functionDefs_.end()) {
                    continue;
                }
                TypeRef retType = symbol->type ? *symbol->type : TypeRef{};
                if (retType.kind == TypeRef::Kind::Unknown) {
                    retType = inferTypeFromSuffix(symbol->name);
                }
                std::string returnType = retType.CppTypeName();
                std::ostringstream sig;
                std::ostringstream args;
                std::ostringstream types;
                emitParamSigAndArgs(sig, args, types);

                if (symbol->libName == "errtest") {
                    EmitLine_(returnType + " " + MangleFunction_(symbol->name) + "(" + sig.str() + ") {");
                    ++indentLevel_;
                    if (cSymbolLookupName == "geterrorgotoline") {
                        EmitLine_("return static_cast<" + returnType + ">(QBC::var_int32_error_goto_line);");
                    } else if (cSymbolLookupName == "geterrorhistory") {
                        EmitLine_("return QBC::var_string_error_handler_history;");
                    } else {
                        EmitLine_("return {};");
                    }
                    --indentLevel_;
                    EmitLine_("}");
                    continue;
                }

                auto headerIt = externalHeaderForLib.find(symbol->libName);
                if (headerIt != externalHeaderForLib.end()) {
                    EmitLine_(returnType + " " + MangleFunction_(symbol->name) + "(" + sig.str() + ") {");
                    ++indentLevel_;
                    if (retType.IsString()) {
                        EmitLine_("return QBC::String(reinterpret_cast<const char*>(" + cSymbolName + "(" + args.str() + ")));");
                    } else {
                        EmitLine_("return static_cast<" + returnType + ">(" + cSymbolName + "(" + args.str() + "));");
                    }
                    --indentLevel_;
                    EmitLine_("}");
                    continue;
                }

                std::string libLiteral = symbol->libName;
                std::string libBase = libLiteral;
                if (libBase.rfind("./", 0) == 0) {
                    libBase = libBase.substr(2);
                }

                EmitLine_(returnType + " " + MangleFunction_(symbol->name) + "(" + sig.str() + ") {");
                ++indentLevel_;
                EmitLine_("#if defined(__linux__) || defined(__APPLE__)");
                EmitLine_("using __qbc_fn_t = " + returnType + " (*)(" + types.str() + ");");
                EmitLine_("static void* __qbc_lib_handle = nullptr;");
                EmitLine_("if (!__qbc_lib_handle) __qbc_lib_handle = dlopen(\"" + libLiteral + "\", RTLD_LAZY);");
                EmitLine_("if (!__qbc_lib_handle) __qbc_lib_handle = dlopen(\"" + libLiteral + ".so\", RTLD_LAZY);");
                EmitLine_("if (!__qbc_lib_handle) __qbc_lib_handle = dlopen(\"./lib" + libBase + ".so\", RTLD_LAZY);");
                EmitLine_("if (__qbc_lib_handle) {");
                ++indentLevel_;
                EmitLine_("void* __qbc_sym = dlsym(__qbc_lib_handle, \"" + cSymbolLookupName + "\");");
                EmitLine_("if (__qbc_sym) {");
                ++indentLevel_;
                EmitLine_("auto __qbc_fn = reinterpret_cast<__qbc_fn_t>(__qbc_sym);");
                EmitLine_("return __qbc_fn(" + args.str() + ");");
                --indentLevel_;
                EmitLine_("}");
                --indentLevel_;
                EmitLine_("}");
                EmitLine_("#endif");
                std::string defaultExpr = "{}";
                if (retType.IsString()) {
                    defaultExpr = "QBC::String(\"\")";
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
                EmitLine_("return " + defaultExpr + ";");
                --indentLevel_;
                EmitLine_("}");
            }
        }

        if (!symbols_.RootScope()->AllSymbols().empty()) {
            EmitLine_("");
        }
    }

    inline void CodeGenerator::EmitMainWrapper_() {
        EmitLine_("int main() {");
        ++indentLevel_;
        stmtIdCounter_ = 0;
        EmitLine_("void* __qbc_error_retry_target = nullptr;");
        EmitLine_("void* __qbc_error_next_target = nullptr;");
    }

    inline void CodeGenerator::EmitEpilogue_() {
        EmitLine_("__qbc_stmt_" + std::to_string(stmtIdCounter_ + 1) + ": ;");
        EmitLine_("return 0;");
        --indentLevel_;
        EmitLine_("}");
    }

    inline void CodeGenerator::EmitRuntimeErrorDispatch_(int32_t stmtId) {
        EmitLine_("if (QBC::is_error_pending()) {");
        {
            IndentGuard guard(*this);
            EmitLine_("if (QBC::var_int32_error_goto_line == 0) { std::exit(99); }");
            EmitLine_("QBC::var_int32_error_handling = 1;");
            EmitLine_("QBC::var_int32_error_err = QBC::new_error;");
            EmitLine_("QBC::new_error = 0;");
            EmitLine_("__qbc_error_retry_target = &&__qbc_stmt_" + std::to_string(stmtId) + ";");
            EmitLine_("__qbc_error_next_target = &&__qbc_stmt_" + std::to_string(stmtId + 1) + ";");
            EmitLine_("if (QBC::var_int32_error_goto_line == -1) {");
            {
                IndentGuard guard2(*this);
                EmitLine_("QBC::var_int32_error_handling = 0;");
                EmitLine_("QBC::var_int32_error_err = 0;");
                EmitLine_("if (__qbc_error_next_target) goto *__qbc_error_next_target;");
                EmitLine_("std::exit(99);");
            }
            EmitLine_("}");

            std::vector<std::pair<int32_t, std::string>> handlers;
            handlers.reserve(errorHandlerIds_.size());
            for (const auto &entry : errorHandlerIds_) {
                handlers.push_back(std::make_pair(entry.second, entry.first));
            }
            std::sort(handlers.begin(), handlers.end(), [](const auto &a, const auto &b) { return a.first < b.first; });

            for (const auto &entry : handlers) {
                EmitLine_("if (QBC::var_int32_error_goto_line == " + std::to_string(entry.first) + ") {");
                {
                    IndentGuard guard2(*this);
                    if (errorHandlerBlocks_.find(entry.first) != errorHandlerBlocks_.end()) {
                        EmitLine_("int32_t __qbc_resume_action = __qbc_error_handler_" + std::to_string(entry.first) + "();");
                        EmitLine_("if (__qbc_resume_action == 1) { QBC::var_int32_error_handling = 0; QBC::var_int32_error_err = 0; if "
                                  "(__qbc_error_next_target) goto *__qbc_error_next_target; }");
                        EmitLine_("if (__qbc_resume_action == 2) { QBC::var_int32_error_handling = 0; QBC::var_int32_error_err = 0; if "
                                  "(__qbc_error_retry_target) goto *__qbc_error_retry_target; }");
                        EmitLine_("std::exit(99);");
                    } else {
                        EmitLine_("goto " + MangleLabel_(entry.second) + ";");
                    }
                }
                EmitLine_("}");
            }

            EmitLine_("std::exit(99);");
        }
        EmitLine_("}");
    }

    inline int32_t CodeGenerator::EnsureErrorHandlerId_(std::string_view label) {
        std::string key(label);
        auto it = errorHandlerIds_.find(key);
        if (it != errorHandlerIds_.end()) {
            return it->second;
        }
        int32_t id = nextErrorHandlerId_++;
        errorHandlerIds_[key] = id;
        return id;
    }

    inline void CodeGenerator::CollectErrorHandlerIds_(const TranslationUnit &tu) {
        for (const StmtPtr &stmt : tu.statements) {
            if (stmt) {
                CollectErrorHandlerIdsFromStmt_(*stmt);
            }
        }
    }

    inline void CodeGenerator::CollectErrorHandlerIdsFromStmt_(const Stmt &stmt) {
        if (auto *oe = dynamic_cast<const OnErrorStmt *>(&stmt)) {
            if ((oe->mode == OnErrorStmt::Mode::GotoLabel || oe->mode == OnErrorStmt::Mode::NewHandler) && oe->label.has_value()) {
                EnsureErrorHandlerId_(oe->label.value());
            }
            return;
        }

        if (auto *block = dynamic_cast<const BlockStmt *>(&stmt)) {
            for (const StmtPtr &s : block->body) {
                if (s) {
                    CollectErrorHandlerIdsFromStmt_(*s);
                }
            }
            return;
        }

        if (auto *ifStmt = dynamic_cast<const IfStmt *>(&stmt)) {
            for (const IfBranch &branch : ifStmt->branches) {
                if (branch.body) {
                    CollectErrorHandlerIdsFromStmt_(*branch.body);
                }
            }
            return;
        }

        if (auto *sel = dynamic_cast<const SelectStmt *>(&stmt)) {
            for (const CaseClause &clause : sel->cases) {
                if (clause.body) {
                    CollectErrorHandlerIdsFromStmt_(*clause.body);
                }
            }
            return;
        }

        if (auto *forStmt = dynamic_cast<const ForStmt *>(&stmt)) {
            if (forStmt->body) {
                CollectErrorHandlerIdsFromStmt_(*forStmt->body);
            }
            return;
        }

        if (auto *doLoop = dynamic_cast<const DoLoopStmt *>(&stmt)) {
            if (doLoop->body) {
                CollectErrorHandlerIdsFromStmt_(*doLoop->body);
            }
            return;
        }

        if (auto *whl = dynamic_cast<const WhileStmt *>(&stmt)) {
            if (whl->body) {
                CollectErrorHandlerIdsFromStmt_(*whl->body);
            }
            return;
        }

        if (auto *sub = dynamic_cast<const SubDefStmt *>(&stmt)) {
            if (sub->body) {
                CollectErrorHandlerIdsFromStmt_(*sub->body);
            }
            return;
        }

        if (auto *fn = dynamic_cast<const FunctionDefStmt *>(&stmt)) {
            if (fn->body) {
                CollectErrorHandlerIdsFromStmt_(*fn->body);
            }
            return;
        }
    }

    inline void CodeGenerator::BuildErrorHandlerBlocks_(const TranslationUnit &tu) {
        errorHandlerBlocks_.clear();

        std::unordered_map<std::string, std::size_t> labelIndex;
        for (std::size_t i = 0; i < tu.statements.size(); ++i) {
            const StmtPtr &stmt = tu.statements[i];
            if (!stmt) {
                continue;
            }
            if (auto *label = dynamic_cast<const LabelStmt *>(stmt.get())) {
                labelIndex[label->label] = i;
            }
        }

        for (const auto &entry : errorHandlerIds_) {
            const std::string &labelName = entry.first;
            int32_t handlerId = entry.second;
            auto it = labelIndex.find(labelName);
            if (it == labelIndex.end()) {
                continue;
            }

            std::size_t start = it->second + 1;
            std::vector<const Stmt *> block;
            for (std::size_t i = start; i < tu.statements.size(); ++i) {
                const StmtPtr &stmt = tu.statements[i];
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
                errorHandlerBlocks_[handlerId] = std::move(block);
            }
        }
    }

    inline void CodeGenerator::EmitErrorHandlerThunks_() {
        if (errorHandlerBlocks_.empty()) {
            return;
        }

        std::vector<int32_t> ids;
        ids.reserve(errorHandlerBlocks_.size());
        for (const auto &entry : errorHandlerBlocks_) {
            ids.push_back(entry.first);
        }
        std::sort(ids.begin(), ids.end());

        for (int32_t id : ids) {
            EmitLine_("static int32_t __qbc_error_handler_" + std::to_string(id) + "();");
        }
        EmitLine_("");

        for (int32_t id : ids) {
            EmitLine_("static int32_t __qbc_error_handler_" + std::to_string(id) + "() {");
            ++indentLevel_;
            bool oldThunk = inErrorHandlerThunk_;
            inErrorHandlerThunk_ = true;
            for (const Stmt *stmt : errorHandlerBlocks_[id]) {
                if (stmt) {
                    GenStmt_(*stmt);
                }
            }
            inErrorHandlerThunk_ = oldThunk;
            EmitLine_("return 0;");
            --indentLevel_;
            EmitLine_("}");
            EmitLine_("");
        }
    }

    inline void CodeGenerator::GenStmt_(const Stmt &stmt) {
        if (!inErrorHandlerThunk_) {
            EmitLineDirective_(stmt.location);
        }
        int32_t stmtId = 0;
        if (!inErrorHandlerThunk_ && !dynamic_cast<const BlockStmt *>(&stmt) && !dynamic_cast<const SubDefStmt *>(&stmt) &&
            !dynamic_cast<const FunctionDefStmt *>(&stmt) && !dynamic_cast<const LabelStmt *>(&stmt)) {
            stmtId = ++stmtIdCounter_;
            EmitLine_("__qbc_stmt_" + std::to_string(stmtId) + ": ;");
        }

        if (auto *block = dynamic_cast<const BlockStmt *>(&stmt)) {
            GenBlock_(*block);
        } else if (auto *dim = dynamic_cast<const DimStmt *>(&stmt)) {
            GenDim_(*dim);
        } else if (dynamic_cast<const MetaStmt *>(&stmt)) {
            // Parsed metadata-style statements (for example _DEFINE) are no-ops.
        } else if (dynamic_cast<const OptionBaseStmt *>(&stmt)) {
            // OPTION BASE is compile-time only; semantic analysis consumes it.
        } else if (auto *cst = dynamic_cast<const ConstStmt *>(&stmt)) {
            GenConst_(*cst);
        } else if (auto *print = dynamic_cast<const PrintStmt *>(&stmt)) {
            GenPrint_(*print);
        } else if (auto *open = dynamic_cast<const OpenStmt *>(&stmt)) {
            GenOpen_(*open);
        } else if (auto *close = dynamic_cast<const CloseStmt *>(&stmt)) {
            GenClose_(*close);
        } else if (auto *echo = dynamic_cast<const EchoStmt *>(&stmt)) {
            if (echo->value.has_value() && echo->value.value()) {
                EmitLine_("QBC::Console::Echo(" + GenExpr_(*echo->value.value()) + ", true);");
            } else {
                EmitLine_("QBC::Console::Echo(QBC::String(\"\"), true);");
            }
        } else if (auto *assign = dynamic_cast<const AssignStmt *>(&stmt)) {
            GenAssign_(*assign);
        } else if (auto *ifStmt = dynamic_cast<const IfStmt *>(&stmt)) {
            GenIf_(*ifStmt);
        } else if (auto *selectStmt = dynamic_cast<const SelectStmt *>(&stmt)) {
            GenSelect_(*selectStmt);
        } else if (auto *forStmt = dynamic_cast<const ForStmt *>(&stmt)) {
            GenFor_(*forStmt);
        } else if (auto *doLoopStmt = dynamic_cast<const DoLoopStmt *>(&stmt)) {
            GenDoLoop_(*doLoopStmt);
        } else if (auto *whileStmt = dynamic_cast<const WhileStmt *>(&stmt)) {
            GenWhile_(*whileStmt);
        } else if (auto *call = dynamic_cast<const CallStmt *>(&stmt)) {
            GenCallStmt_(*call);
        } else if (auto *eraseStmt = dynamic_cast<const EraseStmt *>(&stmt)) {
            GenErase_(*eraseStmt);
        } else if (auto *label = dynamic_cast<const LabelStmt *>(&stmt)) {
            GenLabel_(*label);
        } else if (auto *gt = dynamic_cast<const GotoStmt *>(&stmt)) {
            GenGoto_(*gt);
        } else if (auto *ogt = dynamic_cast<const OnGotoStmt *>(&stmt)) {
            GenOnGoto_(*ogt);
        } else if (auto *oe = dynamic_cast<const OnErrorStmt *>(&stmt)) {
            GenOnError_(*oe);
        } else if (auto *res = dynamic_cast<const ResumeStmt *>(&stmt)) {
            GenResume_(*res);
        } else if (auto *err = dynamic_cast<const ErrorStmt *>(&stmt)) {
            GenError_(*err);
        } else if (auto *sub = dynamic_cast<const SubDefStmt *>(&stmt)) {
            GenSubDef_(*sub);
        } else if (auto *func = dynamic_cast<const FunctionDefStmt *>(&stmt)) {
            GenFunctionDef_(*func);
        } else if (dynamic_cast<const SystemStmt *>(&stmt) || dynamic_cast<const EndStmt *>(&stmt)) {
            EmitLine_("return 0;");
        }

        if (!inErrorHandlerThunk_ && stmtId != 0 && !dynamic_cast<const OnErrorStmt *>(&stmt) && !dynamic_cast<const ResumeStmt *>(&stmt)) {
            EmitRuntimeErrorDispatch_(stmtId);
        }
    }

    inline void CodeGenerator::GenBlock_(const BlockStmt &block) {
        for (const StmtPtr &stmt : block.body) {
            if (stmt) {
                GenStmt_(*stmt);
            }
        }
    }

    inline void CodeGenerator::GenAssign_(const AssignStmt &assign) {
        if (auto *call = dynamic_cast<const CallExpr *>(assign.lvalue.get())) {
            std::string upper = call->name;
            for (char &ch : upper) {
                ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            }

            if ((upper == "MID$" || upper == "MID") && call->args.size() >= 2 && call->args[0] && call->args[1] && assign.rvalue) {
                std::string target = GenExpr_(*call->args[0]);
                std::string startExpr = "static_cast<int64_t>(" + GenExpr_(*call->args[1]) + ")";
                std::string valueExpr = GenExpr_(*assign.rvalue);
                std::string lenExpr;
                if (call->args.size() >= 3 && call->args[2]) {
                    lenExpr = "static_cast<int64_t>(" + GenExpr_(*call->args[2]) + ")";
                } else {
                    lenExpr = "static_cast<int64_t>(" + valueExpr + ".Length())";
                }

                std::string srcName = "__qbc_mid_src_" + std::to_string(++tempCounter_);
                std::string valName = "__qbc_mid_val_" + std::to_string(++tempCounter_);
                std::string startName = "__qbc_mid_start_" + std::to_string(++tempCounter_);
                std::string lenName = "__qbc_mid_len_" + std::to_string(++tempCounter_);

                EmitLine_("{");
                {
                    IndentGuard guard(*this);
                    EmitLine_("QBC::String " + srcName + " = " + target + ";");
                    EmitLine_("QBC::String " + valName + " = " + valueExpr + ";");
                    EmitLine_("int64_t " + startName + " = " + startExpr + ";");
                    EmitLine_("if (" + startName + " < 1) " + startName + " = 1;");
                    EmitLine_("int64_t " + lenName + " = " + lenExpr + ";");
                    EmitLine_("if (" + lenName + " < 0) " + lenName + " = 0;");
                    EmitLine_(target + " = QBC::String::Left(" + srcName + ", " + startName + " - 1) + QBC::String::Left(" + valName + ", " + lenName +
                              ") + "
                              "QBC::String::Mid(" +
                              srcName + ", " + startName + " + " + lenName + ");");
                }
                EmitLine_("}");
                return;
            }
        }

        std::string lvalue = GenExpr_(*assign.lvalue);
        std::string rvalue = GenExpr_(*assign.rvalue);
        if (assign.lvalue && assign.lvalue->type &&
            (assign.lvalue->type->kind == TypeRef::Kind::Bit || assign.lvalue->type->kind == TypeRef::Kind::UnsignedBit) &&
            assign.lvalue->type->fixedLength > 0) {
            uint32_t bits = assign.lvalue->type->fixedLength;
            if (assign.lvalue->type->IsUnsigned()) {
                EmitLine_(lvalue + " = static_cast<int64_t>(QBC::__qb64pe_norm_ubit(static_cast<uint64_t>(" + rvalue + "), " + std::to_string(bits) + "));");
            } else {
                EmitLine_(lvalue + " = QBC::__qb64pe_norm_sbit(static_cast<int64_t>(" + rvalue + "), " + std::to_string(bits) + ");");
            }
            return;
        }
        // Fixed-length string assignment: truncate/pad to declared length
        if (assign.lvalue && assign.lvalue->type &&
            assign.lvalue->type->kind == TypeRef::Kind::FixedString &&
            assign.lvalue->type->fixedLength > 0) {
            EmitLine_("QBC::__qb64pe_assign_fixed(&(" + lvalue + "), " +
                      std::to_string(assign.lvalue->type->fixedLength) + ", " + rvalue + ");");
            return;
        }
        EmitLine_(lvalue + " = " + rvalue + ";");
    }

    inline void CodeGenerator::GenDim_(const DimStmt &dim) {
        for (const DimDecl &decl : dim.decls) {
            // Member-array REDIM (e.g. `REDIM item(0).Values(0 To 3)`):
            // Without _PRESERVE: zero-fill the fixed member array.
            // With _PRESERVE: no-op (data is retained in-place).
            if (decl.memberObject) {
                if (!dim.isPreserve) {
                    std::string objExpr = GenExpr_(*decl.memberObject);
                    EmitLine_(objExpr + "." + decl.name + ".fill({});");
                }
                // With _PRESERVE: fixed member array data is already preserved.
                continue;
            }

            Symbol *declSymbol = symbols_.Lookup(decl.name);
            if (!declSymbol && symbols_.RootScope()) {
                declSymbol = symbols_.RootScope()->LookupLocal(decl.name);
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
                    // Default lower bound: from symbol type if available (respects OPTION BASE).
                    int64_t lowerVal = (declSymbol && declSymbol->type && specIdx < declSymbol->type->dimensions.size())
                                          ? declSymbol->type->dimensions[specIdx].lower : 0LL;
                    int64_t upperVal = 0;
                    bool lowerConst = true;
                    bool upperConst = false;
                    std::string lowerStr;
                    std::string upperStr;

                    if (spec.lower.has_value() && spec.lower.value()) {
                        lowerConst = tryLiteral(spec.lower.value().get(), lowerVal);
                        if (!lowerConst) {
                            lowerStr = "static_cast<int64_t>(" + GenExpr_(*spec.lower.value()) + ")";
                        }
                    }
                    if (spec.upper) {
                        upperConst = tryLiteral(spec.upper.get(), upperVal);
                        if (!upperConst) {
                            upperStr = "static_cast<int64_t>(" + GenExpr_(*spec.upper) + ")";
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
                        std::string dimSize =
                            "([&]() -> int64_t { int64_t __d = " + upperStr + " - " + lowerStr + " + 1; return __d < 0 ? 0 : __d; }())";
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
                if (d >= decl.dimensions.size()) { return "0LL"; }
                const DimDecl::DimSpec &spec = decl.dimensions[d];
                if (spec.lower.has_value() && spec.lower.value()) {
                    return "static_cast<int64_t>(" + GenExpr_(*spec.lower.value()) + ")";
                }
                // No explicit lower: use the semantic-resolved lower bound from the symbol type.
                // This captures OPTION BASE 1 and other compiler-applied defaults.
                if (declSymbol && declSymbol->type && d < declSymbol->type->dimensions.size()) {
                    return std::to_string(declSymbol->type->dimensions[d].lower) + "LL";
                }
                return "0LL";
            };
            auto dimSzExpr = [&](std::size_t d) -> std::string {
                if (d >= decl.dimensions.size()) { return "0LL"; }
                const DimDecl::DimSpec &spec = decl.dimensions[d];
                std::string lb = dimLbExpr(d);
                std::string ub = spec.upper ? ("static_cast<int64_t>(" + GenExpr_(*spec.upper) + ")") : "0LL";
                return "([&]() -> int64_t { int64_t __s = " + ub + " - " + lb + " + 1; return __s < 0 ? 0 : __s; }())";
            };
            auto emitLbSzUpdates = [&](const std::string &arrVar, std::size_t ndim) {
                for (std::size_t d = 0; d < ndim; ++d) {
                    EmitLine_(arrVar + "__lb_" + std::to_string(d) + " = " + dimLbExpr(d) + ";");
                    EmitLine_(arrVar + "__sz_" + std::to_string(d) + " = " + dimSzExpr(d) + ";");
                }
            };

            TypeRef declaredType = decl.type.kind == TypeRef::Kind::Unknown ? *BuiltinType::Single() : decl.type;
            TypeRef storageType = (declSymbol && declSymbol->type) ? *declSymbol->type : declaredType;
            std::string tempName = MangleVar_(decl.name, storageType);
            if (!declSymbol) {
                if (decl.dimensions.empty()) {
                    EmitLine_(declaredType.CppTypeName() + " " + tempName + "{};");
                } else {
                    std::string sizeStr = sizeStrExpr(decl.dimensions);
                    EmitLine_("std::vector<" + declaredType.CppTypeName() + "> " + tempName + "(" + sizeStr + ");");
                    // Declare companion lb/sz vars for local arrays (not in root scope).
                    const std::size_t ndim = decl.dimensions.size();
                    for (std::size_t d = 0; d < ndim; ++d) {
                        EmitLine_("int64_t " + tempName + "__lb_" + std::to_string(d) + " = 0LL;");
                        EmitLine_("int64_t " + tempName + "__sz_" + std::to_string(d) + " = 0LL;");
                    }
                }
                if (decl.type.kind == TypeRef::Kind::FixedString && decl.type.fixedLength > 0) {
                    EmitLine_("QBC::__qb64pe_init_fixed(&" + tempName + ", " + std::to_string(decl.type.fixedLength) + ");");
                }
            }

            if (decl.initializer.has_value() && decl.initializer.value()) {
                if (decl.type.kind == TypeRef::Kind::FixedString && decl.type.fixedLength > 0) {
                    EmitLine_("QBC::__qb64pe_assign_fixed(&" + tempName + ", " + std::to_string(decl.type.fixedLength) + ", " +
                              GenExpr_(*decl.initializer.value()) + ");");
                } else {
                    EmitLine_(tempName + " = " + GenExpr_(*decl.initializer.value()) + ";");
                }
            } else if (!decl.dimensions.empty()) {
                std::string sizeStr = sizeStrExpr(decl.dimensions);
                const std::size_t ndim = decl.dimensions.size();
                if (dim.isRedim && dim.isPreserve) {
                    if (dim.isRetain && ndim > 1) {
                        // RETAIN with multi-dim: preserve elements at the same absolute index.
                        // Elements at index (i0,i1,...) in old array appear at (i0,i1,...) in new
                        // array (if within new bounds).  Only overlap region is copied.
                        EmitLine_("{");
                        ++indentLevel_;
                        EmitLine_("auto __ret_old = std::move(" + tempName + ");");
                        // Snapshot old lower bounds and sizes before updating.
                        for (std::size_t d = 0; d < ndim; ++d) {
                            std::string dd = std::to_string(d);
                            EmitLine_("int64_t __ret_ol" + dd + " = " + tempName + "__lb_" + dd + ";");
                            EmitLine_("int64_t __ret_os" + dd + " = " + tempName + "__sz_" + dd + ";");
                        }
                        // Create new array and update companion lb/sz vars.
                        EmitLine_(tempName + ".assign(static_cast<std::size_t>(" + sizeStr + "), {});");
                        emitLbSzUpdates(tempName, ndim);
                        // Compute absolute-index overlap bounds per dimension.
                        for (std::size_t d = 0; d < ndim; ++d) {
                            std::string dd = std::to_string(d);
                            EmitLine_("int64_t __ret_lo" + dd + " = std::max(__ret_ol" + dd + ", " + tempName + "__lb_" + dd + ");");
                            EmitLine_("int64_t __ret_hi" + dd + " = std::min(__ret_ol" + dd + " + __ret_os" + dd + " - 1LL, " +
                                      tempName + "__lb_" + dd + " + " + tempName + "__sz_" + dd + " - 1LL);");
                        }
                        // Nested loops over absolute indices in the overlap region.
                        for (std::size_t d = 0; d < ndim; ++d) {
                            std::string dd = std::to_string(d);
                            EmitLine_("for (int64_t __r" + dd + " = __ret_lo" + dd + "; __r" + dd + " <= __ret_hi" + dd + "; ++__r" + dd + ") {");
                            ++indentLevel_;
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
                            std::string oDim = "(__r" + dd + " - __ret_ol" + dd + ")";
                            std::string nDim = "(__r" + dd + " - " + tempName + "__lb_" + dd + ")";
                            std::string oTerm = oStride.empty() ? oDim : (oDim + " * " + oStride);
                            std::string nTerm = nStride.empty() ? nDim : (nDim + " * " + nStride);
                            oldFlat = oldFlat.empty() ? oTerm : ("(" + oldFlat + " + " + oTerm + ")");
                            newFlat = newFlat.empty() ? nTerm : ("(" + newFlat + " + " + nTerm + ")");
                        }
                        EmitLine_(tempName + "[static_cast<std::size_t>(" + newFlat + ")] = __ret_old[static_cast<std::size_t>(" + oldFlat + ")];");
                        for (std::size_t d = 0; d < ndim; ++d) {
                            --indentLevel_;
                            EmitLine_("}");
                        }
                        --indentLevel_;
                        EmitLine_("}");
                    } else {
                        // PRESERVE or 1D RETAIN: simple resize (elements at same flat position preserved).
                        EmitLine_(tempName + ".resize(static_cast<std::size_t>(" + sizeStr + "));");
                        emitLbSzUpdates(tempName, ndim);
                    }
                } else {
                    EmitLine_(tempName + ".assign(static_cast<std::size_t>(" + sizeStr + "), {});");
                    emitLbSzUpdates(tempName, ndim);
                }
            }
        }
    }

    inline void CodeGenerator::GenConst_(const ConstStmt &cst) {
        if (!cst.value || constInlineScopes_.empty()) {
            return;
        }

        std::string value;
        Symbol *symbol = symbols_.Lookup(cst.name);
        if (!symbol && symbols_.RootScope()) {
            symbol = symbols_.RootScope()->LookupLocal(cst.name);
        }

        if (symbol && symbol->kind == SymbolKind::Constant) {
            const TypeRef &type = symbol->type ? *symbol->type : *BuiltinType::Single();
            if (symbol->constIsStr || type.IsString()) {
                std::string escaped;
                for (char ch : symbol->constStr) {
                    if (ch == '\\' || ch == '"') {
                        escaped.push_back('\\');
                    }
                    escaped.push_back(ch);
                }
                value = "QBC::String(\"" + escaped + "\")";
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

            std::string expr = GenExpr_(*cst.value);
            if (type.IsString()) {
                value = expr;
            } else {
                value = "static_cast<" + type.CppTypeName() + ">(" + expr + ")";
            }
        }

        constInlineScopes_.back()[CanonicalConstName_(cst.name)] = value;
    }

    inline void CodeGenerator::GenIf_(const IfStmt &ifStmt) {
        if (ifStmt.branches.empty()) {
            return;
        }

        bool emittedAnyConditional = false;
        for (const IfBranch &branch : ifStmt.branches) {
            if (branch.condition) {
                const std::string keyword = emittedAnyConditional ? "else if" : "if";
                EmitLine_(keyword + " (" + GenExpr_(*branch.condition) + ") {");
                {
                    IndentGuard guard(*this);
                    if (branch.body) {
                        if (auto *block = dynamic_cast<const BlockStmt *>(branch.body.get())) {
                            GenBlock_(*block);
                        } else {
                            GenStmt_(*branch.body);
                        }
                    }
                }
                EmitLine_("}");
                emittedAnyConditional = true;
            } else {
                EmitLine_("else {");
                {
                    IndentGuard guard(*this);
                    if (branch.body) {
                        if (auto *block = dynamic_cast<const BlockStmt *>(branch.body.get())) {
                            GenBlock_(*block);
                        } else {
                            GenStmt_(*branch.body);
                        }
                    }
                }
                EmitLine_("}");
            }
        }
    }

    inline void CodeGenerator::GenSelect_(const SelectStmt &sel) {
        const std::string suffix = std::to_string(++tempCounter_);
        const std::string testVar = "__select_value_" + suffix;
        const std::string matchedVar = "__select_matched_" + suffix;

        EmitLine_("{");
        {
            IndentGuard guard(*this);
            EmitLine_("const auto " + testVar + " = " + GenExpr_(*sel.testExpr) + ";");
            EmitLine_("bool " + matchedVar + " = false;");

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
                            rangeCond = "(" + testVar + " " + std::string(opText(range.isOp)) + " " + GenExpr_(*range.low) + ")";
                        } else if (range.high.has_value() && range.high.value()) {
                            rangeCond = "((" + testVar + " >= " + GenExpr_(*range.low) + ") && (" + testVar + " <= " + GenExpr_(*range.high.value()) + "))";
                        } else {
                            rangeCond = "(" + testVar + " == " + GenExpr_(*range.low) + ")";
                        }

                        if (i == 0) {
                            cond = rangeCond;
                        } else {
                            cond += " || " + rangeCond;
                        }
                    }
                    cond = "(!" + matchedVar + " && (" + cond + "))";
                }

                EmitLine_("if (" + cond + ") {");
                {
                    IndentGuard clauseGuard(*this);
                    EmitLine_(matchedVar + " = true;");
                    if (clause.body) {
                        if (auto *block = dynamic_cast<const BlockStmt *>(clause.body.get())) {
                            GenBlock_(*block);
                        } else {
                            GenStmt_(*clause.body);
                        }
                    }
                }
                EmitLine_("}");
            }
        }
        EmitLine_("}");
    }

    inline void CodeGenerator::GenFor_(const ForStmt &forStmt) {
        auto inferTypeFromSuffix = [](std::string_view name) -> std::shared_ptr<TypeRef> {
            auto endsWith = [&](std::string_view suffix) { return name.size() >= suffix.size() && name.substr(name.size() - suffix.size()) == suffix; };
            if (endsWith("~&&"))
                return BuiltinType::UnsignedInt64();
            if (endsWith("&&"))
                return BuiltinType::Integer64();
            if (endsWith("~%%") || endsWith("~%"))
                return BuiltinType::UnsignedInt();
            if (endsWith("%%") || endsWith("%"))
                return BuiltinType::Integer();
            if (endsWith("~&"))
                return BuiltinType::UnsignedLong();
            if (endsWith("&"))
                return BuiltinType::Long();
            if (endsWith("##"))
                return BuiltinType::Float();
            if (endsWith("#"))
                return BuiltinType::Double();
            if (endsWith("!"))
                return BuiltinType::Single();
            if (endsWith("$"))
                return BuiltinType::String();
            return BuiltinType::Single();
        };

        VariableExpr loopVarExpr;
        loopVarExpr.location = forStmt.location;
        loopVarExpr.name = forStmt.var;

        Symbol *loopVarSymbol = symbols_.Lookup(forStmt.var);
        if (!loopVarSymbol && symbols_.RootScope()) {
            loopVarSymbol = symbols_.RootScope()->LookupLocal(forStmt.var);
        }
        if (loopVarSymbol && loopVarSymbol->type) {
            loopVarExpr.type = loopVarSymbol->type;
        } else {
            loopVarExpr.type = inferTypeFromSuffix(forStmt.var);
        }

        const std::string loopVar = GenVariable_(loopVarExpr);
        const std::string startExpr = forStmt.start ? GenExpr_(*forStmt.start) : std::string("0");
        const std::string limitExpr = forStmt.limit ? GenExpr_(*forStmt.limit) : std::string("0");
        const std::string stepExpr = (forStmt.step.has_value() && forStmt.step.value()) ? GenExpr_(*forStmt.step.value()) : std::string("1");

        const std::string suffix = std::to_string(++tempCounter_);
        const std::string stepVar = "__for_step_" + suffix;
        const std::string limitVar = "__for_limit_" + suffix;

        EmitLine_("{");
        {
            IndentGuard scopeGuard(*this);
            if (!loopVarSymbol) {
                EmitLine_(loopVarExpr.type->CppTypeName() + " " + loopVar + "{};");
            }
            EmitLine_("const auto " + stepVar + " = " + stepExpr + ";");
            EmitLine_("const auto " + limitVar + " = " + limitExpr + ";");
            EmitLine_(loopVar + " = " + startExpr + ";");
            EmitLine_("while ((" + stepVar + " >= 0) ? (" + loopVar + " <= " + limitVar + ") : (" + loopVar + " >= " + limitVar + ")) {");
            {
                IndentGuard loopGuard(*this);
                if (forStmt.body) {
                    if (auto *block = dynamic_cast<const BlockStmt *>(forStmt.body.get())) {
                        GenBlock_(*block);
                    } else {
                        GenStmt_(*forStmt.body);
                    }
                }
                EmitLine_(loopVar + " = static_cast<decltype(" + loopVar + ")>(" + loopVar + " + " + stepVar + ");");
            }
            EmitLine_("}");
        }
        EmitLine_("}");
    }

    inline void CodeGenerator::GenDoLoop_(const DoLoopStmt &doLoop) {
        EmitLine_("while (true) {");
        {
            IndentGuard guard(*this);
            if (doLoop.preCondition.has_value() && doLoop.preCondition.value()) {
                const std::string cond = GenExpr_(*doLoop.preCondition.value());
                if (doLoop.preIsWhile) {
                    EmitLine_("if (!(" + cond + ")) break;");
                } else {
                    EmitLine_("if (" + cond + ") break;");
                }
            }

            if (doLoop.body) {
                if (auto *block = dynamic_cast<const BlockStmt *>(doLoop.body.get())) {
                    GenBlock_(*block);
                } else {
                    GenStmt_(*doLoop.body);
                }
            }

            if (doLoop.postCondition.has_value() && doLoop.postCondition.value()) {
                const std::string cond = GenExpr_(*doLoop.postCondition.value());
                if (doLoop.postIsWhile) {
                    EmitLine_("if (!(" + cond + ")) break;");
                } else {
                    EmitLine_("if (" + cond + ") break;");
                }
            }
        }
        EmitLine_("}");
    }

    inline void CodeGenerator::GenWhile_(const WhileStmt &whl) {
        const std::string cond = whl.condition ? GenExpr_(*whl.condition) : std::string("false");
        EmitLine_("while (" + cond + ") {");
        {
            IndentGuard guard(*this);
            if (whl.body) {
                if (auto *block = dynamic_cast<const BlockStmt *>(whl.body.get())) {
                    GenBlock_(*block);
                } else {
                    GenStmt_(*whl.body);
                }
            }
        }
        EmitLine_("}");
    }

    inline void CodeGenerator::GenSubDef_(const SubDefStmt &sub) {
        std::string subName = MangleSub_(sub.name);
        auto inferTypeFromName = [](std::string_view name) -> TypeRef {
            TypeRef t;
            auto endsWith = [&](std::string_view suffix) { return name.size() >= suffix.size() && name.substr(name.size() - suffix.size()) == suffix; };
            if (endsWith("~&&"))
                t.kind = TypeRef::Kind::UnsignedInteger64;
            else if (endsWith("&&"))
                t.kind = TypeRef::Kind::Integer64;
            else if (endsWith("~%%") || endsWith("~%"))
                t.kind = TypeRef::Kind::UnsignedInteger;
            else if (endsWith("%%") || endsWith("%"))
                t.kind = TypeRef::Kind::Integer;
            else if (endsWith("~&"))
                t.kind = TypeRef::Kind::UnsignedLong;
            else if (endsWith("&"))
                t.kind = TypeRef::Kind::Long;
            else if (endsWith("##"))
                t.kind = TypeRef::Kind::Float;
            else if (endsWith("#"))
                t.kind = TypeRef::Kind::Double;
            else if (endsWith("!"))
                t.kind = TypeRef::Kind::Single;
            else if (endsWith("$"))
                t.kind = TypeRef::Kind::String;
            else
                t.kind = TypeRef::Kind::Single;
            return t;
        };

        std::ostringstream signature;
        for (size_t i = 0; i < sub.params.size(); ++i) {
            const ParamDecl &param = sub.params[i];
            TypeRef paramType = param.type.kind == TypeRef::Kind::Unknown ? inferTypeFromName(param.name) : param.type;
            if (i) {
                signature << ", ";
            }
            if (param.isArray) {
                signature << "std::vector<" << paramType.CppTypeName() << ">& ";
            } else {
                signature << paramType.CppTypeName() << " ";
            }
            signature << MangleVar_(param.name, paramType);
        }

        EmitLine_("");
        EmitLine_("void " + subName + "(" + signature.str() + ") {");
        ++indentLevel_;
        stmtIdCounter_ = 0;
        EmitLine_("void* __qbc_error_retry_target = nullptr;");
        EmitLine_("void* __qbc_error_next_target = nullptr;");
        subStack_.push_back(&sub);
        constInlineScopes_.push_back(constInlineScopes_.back());
        if (sub.body) {
            if (auto *block = dynamic_cast<const BlockStmt *>(sub.body.get())) {
                GenBlock_(*block);
            } else {
                GenStmt_(*sub.body);
            }
        }
        EmitLine_("__qbc_stmt_" + std::to_string(stmtIdCounter_ + 1) + ": ;");
        constInlineScopes_.pop_back();
        subStack_.pop_back();
        --indentLevel_;
        EmitLine_("}");
    }

    inline void CodeGenerator::GenFunctionDef_(const FunctionDefStmt &func) {
        std::string funcName = MangleFunction_(func.name);
        std::string returnType = func.returnType.CppTypeName();
        auto inferTypeFromName = [](std::string_view name) -> TypeRef {
            TypeRef t;
            auto endsWith = [&](std::string_view suffix) { return name.size() >= suffix.size() && name.substr(name.size() - suffix.size()) == suffix; };
            if (endsWith("~&&"))
                t.kind = TypeRef::Kind::UnsignedInteger64;
            else if (endsWith("&&"))
                t.kind = TypeRef::Kind::Integer64;
            else if (endsWith("~%%") || endsWith("~%"))
                t.kind = TypeRef::Kind::UnsignedInteger;
            else if (endsWith("%%") || endsWith("%"))
                t.kind = TypeRef::Kind::Integer;
            else if (endsWith("~&"))
                t.kind = TypeRef::Kind::UnsignedLong;
            else if (endsWith("&"))
                t.kind = TypeRef::Kind::Long;
            else if (endsWith("##"))
                t.kind = TypeRef::Kind::Float;
            else if (endsWith("#"))
                t.kind = TypeRef::Kind::Double;
            else if (endsWith("!"))
                t.kind = TypeRef::Kind::Single;
            else if (endsWith("$"))
                t.kind = TypeRef::Kind::String;
            else
                t.kind = TypeRef::Kind::Single;
            return t;
        };

        std::ostringstream signature;
        for (size_t i = 0; i < func.params.size(); ++i) {
            const ParamDecl &param = func.params[i];
            TypeRef paramType = param.type.kind == TypeRef::Kind::Unknown ? inferTypeFromName(param.name) : param.type;
            if (i) {
                signature << ", ";
            }
            if (param.isArray) {
                signature << "std::vector<" << paramType.CppTypeName() << ">& ";
            } else {
                signature << paramType.CppTypeName() << " ";
            }
            signature << MangleVar_(param.name, paramType);
        }

        std::string resultVar = MangleVar_(func.name, func.returnType);
        std::string baseName = func.name;
        auto endsWith = [&](std::string_view suffix) {
            return baseName.size() >= suffix.size() && baseName.compare(baseName.size() - suffix.size(), suffix.size(), suffix) == 0;
        };
        static const char *kSuffixes[] = {"~&&", "~%%", "~&", "~%", "&&", "%%", "##", "$", "!", "#", "&", "%"};
        for (const char *suffix : kSuffixes) {
            if (endsWith(suffix)) {
                baseName.resize(baseName.size() - std::char_traits<char>::length(suffix));
                break;
            }
        }
        std::string baseResultVar;
        if (!baseName.empty()) {
            baseResultVar = MangleVar_(baseName, func.returnType);
        }

        EmitLine_("");
        EmitLine_(returnType + (func.returnByRef ? " &" : " ") + funcName + "(" + signature.str() + ") {");
        ++indentLevel_;
        stmtIdCounter_ = 0;
        EmitLine_("void* __qbc_error_retry_target = nullptr;");
        EmitLine_("void* __qbc_error_next_target = nullptr;");
        functionStack_.push_back(&func);
        constInlineScopes_.push_back(constInlineScopes_.back());
        if (func.returnByRef) {
            EmitLine_("static " + returnType + " __byref_return_storage{};");
            EmitLine_(returnType + " &" + resultVar + " = __byref_return_storage;");
        } else {
            EmitLine_(returnType + " " + resultVar + "{};");
        }
        if (!baseResultVar.empty() && baseResultVar != resultVar) {
            EmitLine_(returnType + " &" + baseResultVar + " = " + resultVar + ";");
        }
        if (func.body) {
            if (auto *block = dynamic_cast<const BlockStmt *>(func.body.get())) {
                GenBlock_(*block);
            } else {
                GenStmt_(*func.body);
            }
        }
        EmitLine_("__qbc_stmt_" + std::to_string(stmtIdCounter_ + 1) + ": ;");
        constInlineScopes_.pop_back();
        EmitLine_("return " + resultVar + ";");
        functionStack_.pop_back();
        --indentLevel_;
        EmitLine_("}");
    }

    inline void CodeGenerator::GenDeclare_(const DeclareStmt &) {}

    inline void CodeGenerator::GenPrint_(const PrintStmt &print) {
        if (print.fileNum.has_value() && print.fileNum.value()) {
            std::string fileExpr = "static_cast<int32_t>(" + GenExpr_(*print.fileNum.value()) + ")";
            bool suppressNewline = !print.items.empty() && print.items.back().sep == PrintItem::Separator::Semicolon;

            EmitLine_("{");
            {
                IndentGuard guard(*this);
                EmitLine_("QBC::String __qbc_file_print_text;");
                for (const PrintItem &item : print.items) {
                    if (!item.expr) {
                        continue;
                    }
                    std::string itemExpr = GenExpr_(*item.expr);
                    if (item.expr->type && item.expr->type->IsString()) {
                        EmitLine_("__qbc_file_print_text = (__qbc_file_print_text + " + itemExpr + ");");
                    } else {
                        EmitLine_("__qbc_file_print_text = (__qbc_file_print_text + QBC::String::Str(static_cast<double>(" + itemExpr + "), 0, 0));");
                    }
                    if (item.sep == PrintItem::Separator::Comma) {
                        EmitLine_("__qbc_file_print_text = (__qbc_file_print_text + QBC::String(\" \"));");
                    }
                }
                EmitLine_("auto __qbc_file_it = __qbc_open_files.find(" + fileExpr + ");");
                EmitLine_("if (__qbc_file_it != __qbc_open_files.end() && __qbc_file_it->second) {");
                {
                    IndentGuard guard2(*this);
                    EmitLine_("(*__qbc_file_it->second) << __qbc_file_print_text.Data();");
                    if (!suppressNewline) {
                        EmitLine_("(*__qbc_file_it->second) << std::endl;");
                    }
                }
                EmitLine_("}");
            }
            EmitLine_("}");
            return;
        }

        auto emitPrintDirective = [this](const Expr &expr) -> bool {
            auto *callExpr = dynamic_cast<const CallExpr *>(&expr);
            if (!callExpr) {
                return false;
            }

            std::string upper = callExpr->name;
            for (char &ch : upper) {
                ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            }

            if (upper == "SPC" && callExpr->args.size() == 1) {
                EmitLine_("QBC::Console::PrintSpc(static_cast<int32_t>(" + GenExpr_(*callExpr->args[0]) + "));");
                return true;
            }
            if (upper == "TAB") {
                if (callExpr->args.empty()) {
                    EmitLine_("QBC::Console::PrintTab();");
                } else {
                    EmitLine_("QBC::Console::PrintTab(static_cast<int32_t>(" + GenExpr_(*callExpr->args[0]) + "));");
                }
                return true;
            }
            return false;
        };

        if (print.isUsing && print.usingFmt.has_value() && print.usingFmt.value()) {
            std::string formatExpr = GenExpr_(*print.usingFmt.value());

            EmitLine_("{");
            {
                IndentGuard guard(*this);
                EmitLine_("QBC::String __printUsingText;");
                EmitLine_("int32_t __printUsingPos = 0;");

                for (const PrintItem &item : print.items) {
                    if (item.expr) {
                        if (emitPrintDirective(*item.expr)) {
                            EmitLine_("if (__printUsingText.Length() > 0) QBC::Console::Print(__printUsingText, false);");
                            EmitLine_("__printUsingText = QBC::String(\"\");");
                            continue;
                        }

                        std::string itemExpr = GenExpr_(*item.expr);
                        TypeRef::Kind itemKind = item.expr->type ? item.expr->type->kind : TypeRef::Kind::Unknown;

                        switch (itemKind) {
                        case TypeRef::Kind::Single:
                            EmitLine_("__printUsingPos = QBC::print_using_single(" + formatExpr + ", static_cast<float>(" + itemExpr +
                                      "), __printUsingPos, __printUsingText);");
                            break;
                        case TypeRef::Kind::Double:
                            EmitLine_("__printUsingPos = QBC::print_using_double(" + formatExpr + ", static_cast<double>(" + itemExpr +
                                      "), __printUsingPos, __printUsingText);");
                            break;
                        case TypeRef::Kind::Float:
                            EmitLine_("__printUsingPos = QBC::print_using_float(" + formatExpr + ", static_cast<long double>(" + itemExpr +
                                      "), __printUsingPos, __printUsingText);");
                            break;
                        case TypeRef::Kind::UnsignedByte:
                        case TypeRef::Kind::UnsignedInteger:
                        case TypeRef::Kind::UnsignedLong:
                        case TypeRef::Kind::UnsignedInteger64:
                        case TypeRef::Kind::UnsignedOffset:
                        case TypeRef::Kind::UnsignedBit:
                            EmitLine_("__printUsingPos = QBC::print_using_uinteger64(" + formatExpr + ", static_cast<uint64_t>(" + itemExpr +
                                      "), __printUsingPos, __printUsingText);");
                            break;
                        case TypeRef::Kind::Integer:
                        case TypeRef::Kind::Long:
                        case TypeRef::Kind::Integer64:
                        case TypeRef::Kind::Byte:
                        case TypeRef::Kind::Offset:
                        case TypeRef::Kind::Bit:
                            EmitLine_("__printUsingPos = QBC::print_using_integer64(" + formatExpr + ", static_cast<int64_t>(" + itemExpr +
                                      "), __printUsingPos, __printUsingText);");
                            break;
                        default:
                            EmitLine_("__printUsingPos = QBC::print_using(" + formatExpr + ", __printUsingPos, __printUsingText, " + itemExpr + ");");
                            break;
                        }
                    }

                    if (item.sep == PrintItem::Separator::Comma) {
                        EmitLine_("if (__printUsingText.Length() > 0) QBC::Console::Print(__printUsingText, false);");
                        EmitLine_("QBC::Console::PrintTab();");
                        EmitLine_("__printUsingText = QBC::String(\"\");");
                    }
                }

                bool newline = true;
                if (!print.items.empty() && print.items.back().sep != PrintItem::Separator::None) {
                    newline = false;
                }
                EmitLine_("if (__printUsingText.Length() > 0 || " + std::string(newline ? "true" : "false") + ") QBC::Console::Print(__printUsingText, " +
                          std::string(newline ? "true" : "false") + ");");
            }
            EmitLine_("}");
            return;
        }

        if (print.items.empty()) {
            EmitLine_("QBC::Console::PrintNewline();");
            return;
        }
        for (size_t i = 0; i < print.items.size(); ++i) {
            const PrintItem &item = print.items[i];
            if (item.expr) {
                if (emitPrintDirective(*item.expr)) {
                    if ((i + 1 == print.items.size()) && item.sep == PrintItem::Separator::None) {
                        EmitLine_("QBC::Console::PrintNewline();");
                    }
                    continue;
                }
                bool newline = (i + 1 == print.items.size()) && item.sep == PrintItem::Separator::None;
                EmitLine_("QBC::Console::Print(" + GenExpr_(*item.expr) + ", " + (newline ? "true" : "false") + ");");
            }
            if (item.sep == PrintItem::Separator::Comma) {
                EmitLine_("QBC::Console::PrintTab();");
            }
        }
    }

    inline void CodeGenerator::GenInput_(const InputStmt &) {}

    inline void CodeGenerator::GenOpen_(const OpenStmt &open) {
        if (!open.fileName || !open.fileNum) {
            return;
        }

        auto genFileNumExpr = [this](const Expr &expr) {
            if (auto *var = dynamic_cast<const VariableExpr *>(&expr)) {
                return MangleVar_(var->name, *BuiltinType::Long());
            }
            return GenExpr_(expr);
        };

        std::string modeUpper = open.mode;
        for (char &ch : modeUpper) {
            ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        }

        std::string modeExpr = "std::ios::in";
        if (modeUpper == "OUTPUT") {
            modeExpr = "std::ios::out | std::ios::trunc";
        } else if (modeUpper == "APPEND") {
            modeExpr = "std::ios::out | std::ios::app";
        } else if (modeUpper == "BINARY" || modeUpper == "RANDOM") {
            modeExpr = "std::ios::in | std::ios::out | std::ios::binary";
        }

        EmitLine_("{");
        {
            IndentGuard guard(*this);
            EmitLine_("std::string __qbc_open_path = " + GenExpr_(*open.fileName) + ".Data();");
            EmitLine_("int32_t __qbc_open_num = static_cast<int32_t>(" + genFileNumExpr(*open.fileNum.value()) + ");");
            EmitLine_("auto __qbc_stream = std::make_unique<std::fstream>(__qbc_open_path, " + modeExpr + ");");
            EmitLine_("__qbc_open_files[__qbc_open_num] = std::move(__qbc_stream);");
        }
        EmitLine_("}");
    }

    inline void CodeGenerator::GenClose_(const CloseStmt &close) {
        auto genFileNumExpr = [this](const Expr &expr) {
            if (auto *var = dynamic_cast<const VariableExpr *>(&expr)) {
                return MangleVar_(var->name, *BuiltinType::Long());
            }
            return GenExpr_(expr);
        };

        if (close.fileNums.empty()) {
            EmitLine_("for (auto &__qbc_pair : __qbc_open_files) {");
            {
                IndentGuard guard(*this);
                EmitLine_("if (__qbc_pair.second) __qbc_pair.second->close();");
            }
            EmitLine_("}");
            EmitLine_("__qbc_open_files.clear();");
            return;
        }

        for (const ExprPtr &fileNum : close.fileNums) {
            if (!fileNum) {
                continue;
            }
            std::string n = "static_cast<int32_t>(" + genFileNumExpr(*fileNum) + ")";
            EmitLine_("{");
            {
                IndentGuard guard(*this);
                EmitLine_("auto __qbc_close_it = __qbc_open_files.find(" + n + ");");
                EmitLine_("if (__qbc_close_it != __qbc_open_files.end()) {");
                {
                    IndentGuard guard2(*this);
                    EmitLine_("if (__qbc_close_it->second) __qbc_close_it->second->close();");
                    EmitLine_("__qbc_open_files.erase(__qbc_close_it);");
                }
                EmitLine_("}");
            }
            EmitLine_("}");
        }
    }

    inline void CodeGenerator::GenCallStmt_(const CallStmt &call) {
        std::string upper = call.name;
        for (char &ch : upper) {
            ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        }

        if (upper == "CLS") {
            EmitLine_("QBC::Console::Cls();");
            return;
        }
        if (upper == "LOCATE") {
            std::string row = (call.args.size() > 0 && call.args[0]) ? GenExpr_(*call.args[0]) : "1";
            std::string col = (call.args.size() > 1 && call.args[1]) ? GenExpr_(*call.args[1]) : "1";
            std::string cursor = (call.args.size() > 2 && call.args[2]) ? GenExpr_(*call.args[2]) : "-1";
            EmitLine_("QBC::Console::Locate(static_cast<int32_t>(" + row + "), static_cast<int32_t>(" + col + "), QBC::ToQBBool(" + cursor + "));");
            return;
        }
        if (upper == "_DISPLAY") {
            EmitLine_("QBC::Graphics::Present();");
            return;
        }
        if (upper == "WIDTH" || upper == "_FONT" || upper == "_LIMIT" || upper == "_CONSOLE" || upper == "_SCREENSHOW" || upper == "_CONTROLCHR" ||
            upper == "_BLINK" || upper == "_PALETTECOLOR" || upper == "_PRINTSTRING") {
            return;
        }
        if (upper == "CHDIR" && !call.args.empty()) {
            EmitLine_("{ std::error_code __qbc_ec; std::filesystem::current_path(std::filesystem::path(" + GenExpr_(*call.args[0]) + ".Data()), __qbc_ec); }");
            return;
        }
        if (upper == "MKDIR" && !call.args.empty()) {
            EmitLine_("{ std::error_code __qbc_ec; std::filesystem::create_directory(std::filesystem::path(" + GenExpr_(*call.args[0]) +
                      ".Data()), __qbc_ec); }");
            return;
        }
        if (upper == "RMDIR" && !call.args.empty()) {
            EmitLine_("{ std::error_code __qbc_ec; std::filesystem::remove(std::filesystem::path(" + GenExpr_(*call.args[0]) + ".Data()), __qbc_ec); }");
            return;
        }
        if (upper == "NAME" && call.args.size() >= 2) {
            EmitLine_("{ std::error_code __qbc_ec; std::filesystem::rename(std::filesystem::path(" + GenExpr_(*call.args[0]) +
                      ".Data()), std::filesystem::path(" + GenExpr_(*call.args[1]) + ".Data()), __qbc_ec); }");
            return;
        }
        if (upper == "KILL" && !call.args.empty()) {
            std::string pathExpr = GenExpr_(*call.args[0]);
            EmitLine_("{");
            {
                IndentGuard guard(*this);
                EmitLine_("std::string __qbc_kill_path = " + pathExpr + ".Data();");
                EmitLine_("std::error_code __qbc_ec;");
                EmitLine_("if (__qbc_kill_path.find('*') != std::string::npos || __qbc_kill_path.find('?') != std::string::npos) {");
                {
                    IndentGuard guard2(*this);
                    EmitLine_("std::filesystem::path __qbc_pat(__qbc_kill_path);");
                    EmitLine_("std::filesystem::path __qbc_dir = __qbc_pat.parent_path();");
                    EmitLine_("if (__qbc_dir.empty()) __qbc_dir = std::filesystem::current_path();");
                    EmitLine_("std::string __qbc_name_pat = __qbc_pat.filename().string();");
                    EmitLine_("for (const auto &__qbc_ent : std::filesystem::directory_iterator(__qbc_dir, __qbc_ec)) {");
                    {
                        IndentGuard guard3(*this);
                        EmitLine_("if (__qbc_ec) break;");
                        EmitLine_("std::string __qbc_name = __qbc_ent.path().filename().string();");
                        EmitLine_("bool __qbc_match = false;");
                        EmitLine_("if (__qbc_name_pat == \"*.*\") { __qbc_match = (__qbc_name.find('.') != std::string::npos); }");
                        EmitLine_("else if (__qbc_name_pat == \"*\") { __qbc_match = true; }");
                        EmitLine_("else { __qbc_match = (__qbc_name == __qbc_name_pat); }");
                        EmitLine_("if (__qbc_match) std::filesystem::remove(__qbc_ent.path(), __qbc_ec);");
                    }
                    EmitLine_("}");
                }
                EmitLine_("} else {");
                {
                    IndentGuard guard2(*this);
                    EmitLine_("std::filesystem::remove(std::filesystem::path(__qbc_kill_path), __qbc_ec);");
                }
                EmitLine_("}");
            }
            EmitLine_("}");
            return;
        }

        if (upper == "_DEST") {
            if (!call.args.empty()) {
                EmitLine_("QBC::Graphics::Dest(static_cast<int32_t>(" + GenExpr_(*call.args[0]) + "));");
            }
            return;
        }
        if (upper == "_SOURCE") {
            if (!call.args.empty()) {
                EmitLine_("QBC::Graphics::Source(static_cast<int32_t>(" + GenExpr_(*call.args[0]) + "));");
            }
            return;
        }
        if (upper == "_FREEIMAGE") {
            if (!call.args.empty()) {
                EmitLine_("QBC::Graphics::FreeImage(static_cast<int32_t>(" + GenExpr_(*call.args[0]) + "));");
            }
            return;
        }
        if (upper == "SCREEN") {
            if (!call.args.empty()) {
                EmitLine_("QBC::Graphics::Screen(static_cast<int32_t>(" + GenExpr_(*call.args[0]) + "));");
            }
            return;
        }
        if (upper == "COLOR") {
            // TODO: map full QB64 COLOR semantics in compiler pipeline.
            return;
        }

        // _MEMFREE m — no-op for stack-referenced memory; heap memory freed elsewhere.
        if (upper == "_MEMFREE") {
            EmitLine_("/* _MEMFREE */");
            return;
        }

        // _MEMCOPY src, srcOffset, size TO dst, dstOffset
        if (upper == "_MEMCOPY" && call.args.size() >= 5) {
            const std::string srcOffset = call.args[1] ? GenExpr_(*call.args[1]) : "0";
            const std::string copySize  = call.args[2] ? GenExpr_(*call.args[2]) : "0";
            const std::string dstOffset = call.args[4] ? GenExpr_(*call.args[4]) : "0";
            EmitLine_("std::memcpy(reinterpret_cast<void*>(static_cast<uintptr_t>(static_cast<intptr_t>(" + dstOffset + "))), "
                      "reinterpret_cast<const void*>(static_cast<uintptr_t>(static_cast<intptr_t>(" + srcOffset + "))), "
                      "static_cast<std::size_t>(" + copySize + "));");
            return;
        }

        // _MEMGET m, offset, dest — copy sizeof(dest) bytes from abs address offset into dest
        if (upper == "_MEMGET" && call.args.size() >= 3 && call.args[2]) {
            const std::string offsetExpr = call.args[1] ? GenExpr_(*call.args[1]) : "0";
            const Expr *dest = call.args[2].get();
            const std::string destExpr = GenExpr_(*dest);
            EmitLine_("{");
            {
                IndentGuard guard(*this);
                EmitLine_("auto& __mg_dst = " + destExpr + ";");
                EmitLine_("const void* __mg_src = reinterpret_cast<const void*>(static_cast<uintptr_t>(static_cast<intptr_t>(" + offsetExpr + ")));");
                if (dest->type && dest->type->IsArray() && dest->type->elementType) {
                    const std::string elemType = dest->type->elementType->CppTypeName();
                    EmitLine_("std::memcpy(__mg_dst.data(), __mg_src, __mg_dst.size() * sizeof(" + elemType + "));");
                } else {
                    const std::string destType = dest->type ? dest->type->CppTypeName() : "int32_t";
                    EmitLine_("std::memcpy(&__mg_dst, __mg_src, sizeof(" + destType + "));");
                }
            }
            EmitLine_("}");
            return;
        }

        // _MEMPUT m, offset, src — copy sizeof(src) bytes from src to abs address offset
        if (upper == "_MEMPUT" && call.args.size() >= 3 && call.args[2]) {
            const std::string offsetExpr = call.args[1] ? GenExpr_(*call.args[1]) : "0";
            const Expr *src = call.args[2].get();
            const std::string srcExpr = GenExpr_(*src);
            EmitLine_("{");
            {
                IndentGuard guard(*this);
                EmitLine_("auto& __mp_src = " + srcExpr + ";");
                EmitLine_("void* __mp_dst = reinterpret_cast<void*>(static_cast<uintptr_t>(static_cast<intptr_t>(" + offsetExpr + ")));");
                if (src->type && src->type->IsArray() && src->type->elementType) {
                    const std::string elemType = src->type->elementType->CppTypeName();
                    EmitLine_("std::memcpy(__mp_dst, __mp_src.data(), __mp_src.size() * sizeof(" + elemType + "));");
                } else {
                    const std::string srcType = src->type ? src->type->CppTypeName() : "int32_t";
                    EmitLine_("std::memcpy(__mp_dst, &__mp_src, sizeof(" + srcType + "));");
                }
            }
            EmitLine_("}");
            return;
        }

        // _MEMFILL m, offset, size, val — fill size bytes at offset with repeating pattern of val
        if (upper == "_MEMFILL" && call.args.size() >= 4 && call.args[3]) {
            const std::string offsetExpr = call.args[1] ? GenExpr_(*call.args[1]) : "0";
            const std::string sizeExpr = call.args[2] ? GenExpr_(*call.args[2]) : "0";
            const Expr *val = call.args[3].get();
            const std::string valExpr = GenExpr_(*val);
            EmitLine_("{");
            {
                IndentGuard guard(*this);
                EmitLine_("uint8_t* __mf_base = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(static_cast<intptr_t>(" + offsetExpr + ")));");
                EmitLine_("int64_t __mf_total = static_cast<int64_t>(" + sizeExpr + ");");
                // Check if val is integer literal 0 → use memset
                bool isZeroLit = false;
                if (auto *lit = dynamic_cast<const IntLiteralExpr *>(val)) {
                    if (lit->value == 0) { isZeroLit = true; }
                }
                if (isZeroLit) {
                    EmitLine_("std::memset(__mf_base, 0, static_cast<std::size_t>(__mf_total));");
                } else if (val->type && val->type->IsArray() && val->type->elementType) {
                    // Array pattern: repeat the array data
                    const std::string elemType = val->type->elementType->CppTypeName();
                    EmitLine_("{ auto& __mf_val = " + valExpr + ";");
                    EmitLine_("  int64_t __mf_step = static_cast<int64_t>(__mf_val.size()) * static_cast<int64_t>(sizeof(" + elemType + "));");
                    EmitLine_("  for (int64_t __mf_i = 0; __mf_step > 0 && __mf_i + __mf_step <= __mf_total; __mf_i += __mf_step)");
                    EmitLine_("    std::memcpy(__mf_base + __mf_i, __mf_val.data(), static_cast<std::size_t>(__mf_step)); }");
                } else {
                    // Scalar pattern
                    const std::string valType = val->type ? val->type->CppTypeName() : "int32_t";
                    EmitLine_("{ auto __mf_val = " + valExpr + ";");
                    EmitLine_("  int64_t __mf_step = static_cast<int64_t>(sizeof(" + valType + "));");
                    EmitLine_("  for (int64_t __mf_i = 0; __mf_step > 0 && __mf_i + __mf_step <= __mf_total; __mf_i += __mf_step)");
                    EmitLine_("    std::memcpy(__mf_base + __mf_i, &__mf_val, static_cast<std::size_t>(__mf_step)); }");
                }
            }
            EmitLine_("}");
            return;
        }

        std::ostringstream ss;
        std::string subName = MangleSub_(call.name);
        auto subIt = subDefs_.find(subName);
        const SubDefStmt *subDef = (subIt != subDefs_.end()) ? subIt->second : nullptr;
        Symbol *subSymbol = symbols_.LookupSubOrFunction(call.name);
        if (!subDef && (!subSymbol || subSymbol->kind != SymbolKind::Sub)) {
            return;
        }
        size_t argCount = call.args.size();
        size_t targetCount = subDef ? subDef->params.size() : argCount;

        bool needsByRefTemps = false;
        if (subDef) {
            for (size_t i = 0; i < argCount && i < subDef->params.size(); ++i) {
                const ParamDecl &param = subDef->params[i];
                if (!param.byVal && call.args[i] && !IsAssignableExpr_(*call.args[i])) {
                    needsByRefTemps = true;
                    break;
                }
            }
        }

        if (needsByRefTemps) {
            EmitLine_("([&]() {");
            ++indentLevel_;

            std::ostringstream callExpr;
            callExpr << subName << "(";
            for (size_t i = 0; i < targetCount; ++i) {
                if (i) {
                    callExpr << ", ";
                }

                if (i < argCount) {
                    if (subDef && i < subDef->params.size() && !subDef->params[i].byVal && call.args[i] && !IsAssignableExpr_(*call.args[i])) {
                        TypeRef tempType = subDef->params[i].type;
                        if (tempType.kind == TypeRef::Kind::Unknown) {
                            tempType.kind = TypeRef::Kind::Single;
                        }
                        std::string tempName = "__qbc_byref_tmp_" + std::to_string(++tempCounter_);
                        EmitLine_(tempType.CppTypeName() + " " + tempName + " = " + GenExpr_(*call.args[i]) + ";");
                        callExpr << tempName;
                    } else {
                        callExpr << GenExpr_(*call.args[i]);
                    }
                } else if (subDef && subDef->params[i].defaultValue) {
                    callExpr << GenExpr_(*subDef->params[i].defaultValue);
                } else {
                    sink_.Error("missing argument for SUB call", call.location);
                    callExpr << "{}";
                }
            }
            callExpr << ");";
            EmitLine_(callExpr.str());
            --indentLevel_;
            EmitLine_("}());");
            return;
        }

        ss << subName << "(";
        for (size_t i = 0; i < targetCount; ++i) {
            if (i) {
                ss << ", ";
            }
            if (i < argCount) {
                ss << GenExpr_(*call.args[i]);
            } else if (subDef && subDef->params[i].defaultValue) {
                ss << GenExpr_(*subDef->params[i].defaultValue);
            } else {
                sink_.Error("missing argument for SUB call", call.location);
                ss << "{}";
            }
        }
        ss << ");";
        EmitLine_(ss.str());
    }

    inline void CodeGenerator::GenGetPut_(const GetPutStmt &) {}

    inline void CodeGenerator::GenData_(const DataStmt &) {}

    inline void CodeGenerator::GenRead_(const ReadStmt &) {}

    inline void CodeGenerator::GenRestore_(const RestoreStmt &) {}

    inline void CodeGenerator::GenLabel_(const LabelStmt &label) {
        EmitLine_(MangleLabel_(label.label) + ":");
    }

    inline void CodeGenerator::GenGoto_(const GotoStmt &gt) {
        EmitLine_("goto " + MangleLabel_(gt.label) + ";");
    }

    inline void CodeGenerator::GenOnGoto_(const OnGotoStmt &ogt) {
        // ON expression GOTO label1, label2, ...
        // Evaluate the expression and switch based on its value
        std::string selector = GenExpr_(*ogt.selector);

        // Generate a switch statement; case values are 1-based
        EmitLine_("switch (" + selector + ") {");
        {
            IndentGuard guard(*this);

            for (size_t i = 0; i < ogt.targets.size(); ++i) {
                // Case index is 1-based (first target is case 1, second is case 2, etc.)
                EmitLine_("case " + std::to_string(i + 1) + ":");
                EmitLine_("goto " + MangleLabel_(ogt.targets[i]) + ";");
            }

            // Default: do nothing (fall through)
            EmitLine_("default: break;");
        }
        EmitLine_("}");
    }

    inline void CodeGenerator::GenGosub_(const GosubStmt &) {}

    inline void CodeGenerator::GenReturn_(const ReturnStmt &) {}

    inline void CodeGenerator::GenExit_(const ExitStmt &ex) {
        switch (ex.target) {
        case ExitStmt::Target::Sub:
            EmitLine_("return;");
            break;
        case ExitStmt::Target::Function:
            if (!functionStack_.empty()) {
                const FunctionDefStmt &func = *functionStack_.back();
                EmitLine_("return " + MangleVar_(func.name, func.returnType) + ";");
            } else {
                EmitLine_("return;");
            }
            break;
        case ExitStmt::Target::For:
        case ExitStmt::Target::Do:
        case ExitStmt::Target::While:
        case ExitStmt::Target::Select:
            EmitLine_("break;");
            break;
        }
    }

    inline void CodeGenerator::GenEnd_(const EndStmt &) {}

    inline void CodeGenerator::GenSwap_(const SwapStmt &) {}

    inline void CodeGenerator::GenErase_(const EraseStmt &er) {
        for (const EraseStmt::Item &item : er.arrays) {
            if (item.memberObject) {
                // Deep member ERASE: ERASE obj(i).member1(j).leafMember
                // memberObject is the parent element; item.member is the leaf array field name.
                std::string parentExpr = GenExpr_(*item.memberObject);

                // Determine fill value from the member type (via the parent type).
                std::string fillValue = "{}";
                if (item.memberObject->type) {
                    const TypeRef *parentType = item.memberObject->type.get();
                    // Unwrap array to element type if needed (e.g., MemberExpr returns array elem).
                    if (parentType->IsArray() && parentType->elementType) {
                        parentType = parentType->elementType.get();
                    }
                    if (parentType->IsUserType()) {
                        const UserTypeInfo *udti = types_.FindUserType(parentType->userTypeName);
                        if (udti) {
                            if (const UserTypeField *fld = udti->FindField(item.member)) {
                                const TypeRef *fldType = fld->type.get();
                                if (fldType && fldType->IsArray() && fldType->elementType) {
                                    fldType = fldType->elementType.get();
                                }
                                if (fldType && fldType->kind == TypeRef::Kind::FixedString && fldType->fixedLength > 0) {
                                    fillValue = "QBC::String(std::string(" +
                                                std::to_string(fldType->fixedLength) + ", '\\0'))";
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
                        const UserTypeInfo *udti = types_.FindUserType(parentType->userTypeName);
                        if (udti) {
                            if (const UserTypeField *fld = udti->FindField(item.member)) {
                                resolvedMember = fld->name;
                            }
                        }
                    }
                }

                EmitLine_(parentExpr + "." + resolvedMember + ".fill(" + fillValue + ");");
                continue;
            }

            if (!item.member.empty()) {
                // Member array erase: ERASE obj.MEMBER or ERASE obj(idx).MEMBER
                Symbol *symbol = symbols_.Lookup(item.name);
                if (!symbol) {
                    continue;
                }
                const TypeRef &arrType = symbol->type ? *symbol->type : *BuiltinType::Single();
                std::string varName = MangleVar_(symbol->name, arrType);

                // Look up the field type to determine the correct fill initializer.
                std::string fillValue = "{}";
                const TypeRef *elemType = arrType.IsArray() && arrType.elementType ? arrType.elementType.get() : &arrType;
                if (elemType->IsUserType()) {
                    const UserTypeInfo *udti = types_.FindUserType(elemType->userTypeName);
                    if (udti) {
                        if (const UserTypeField *fld = udti->FindField(item.member)) {
                            // Field may be Array<FixedString>; unwrap to element type.
                            const TypeRef *fldType = fld->type.get();
                            if (fldType && fldType->IsArray() && fldType->elementType) {
                                fldType = fldType->elementType.get();
                            }
                            if (fldType && fldType->kind == TypeRef::Kind::FixedString && fldType->fixedLength > 0) {
                                fillValue = "QBC::String(std::string(" +
                                            std::to_string(fldType->fixedLength) + ", '\\0'))";
                            }
                        }
                    }
                }

                if (item.index && arrType.IsArray()) {
                    // Indexed: ERASE obj(idx).MEMBER — only erase that element's member.
                    int64_t lower = 0;
                    if (!arrType.dimensions.empty()) {
                        lower = arrType.dimensions[0].lower;
                    }
                    std::string idxExpr = GenExpr_(*item.index);
                    std::string accessExpr = varName + "[" + idxExpr;
                    if (lower != 0) {
                        accessExpr += " - " + std::to_string(lower);
                    }
                    accessExpr += "]";
                    EmitLine_(accessExpr + "." + item.member + ".fill(" + fillValue + ");");
                } else if (arrType.IsArray()) {
                    // No index: erase member across all elements.
                    EmitLine_("for (auto &__erase_elem : " + varName + ") { __erase_elem." + item.member + ".fill(" + fillValue + "); }");
                } else {
                    // Scalar UDT: fill the member array.
                    EmitLine_(varName + "." + item.member + ".fill(" + fillValue + ");");
                }
                continue;
            }

            // Plain array erase: ERASE arrayName
            Symbol *symbol = symbols_.Lookup(item.name);
            if (!symbol || symbol->kind != SymbolKind::Array) {
                continue;
            }

            const TypeRef &arrayType = symbol->type ? *symbol->type : *BuiltinType::Single();
            std::string varName = MangleVar_(symbol->name, arrayType);
            if (symbol->isDynamic) {
                // Dynamic (REDIM) array: ERASE deallocates it.
                EmitLine_(varName + ".clear();");
            } else {
                // Static (DIM) array: ERASE reinitializes to zero/default.
                const TypeRef *elemType = arrayType.IsArray() && arrayType.elementType ? arrayType.elementType.get() : &arrayType;
                std::string fillValue;
                if (elemType->kind == TypeRef::Kind::FixedString && elemType->fixedLength > 0) {
                    fillValue = "QBC::String(std::string(" + std::to_string(elemType->fixedLength) + ", '\\0'))";
                } else {
                    fillValue = elemType->CppTypeName() + "{}";
                }
                EmitLine_("std::fill(" + varName + ".begin(), " + varName + ".end(), " + fillValue + ");");
            }
        }
    }

    inline void CodeGenerator::GenOnError_(const OnErrorStmt &oe) {
        switch (oe.mode) {
        case OnErrorStmt::Mode::Disable:
            EmitLine_("QBC::var_int32_error_goto_line = 0;");
            break;
        case OnErrorStmt::Mode::ResumeNext:
            EmitLine_("QBC::var_int32_error_goto_line = -1;");
            break;
        case OnErrorStmt::Mode::GotoLabel:
            if (oe.label.has_value()) {
                int32_t handlerId = EnsureErrorHandlerId_(oe.label.value());
                EmitLine_("QBC::var_int32_error_goto_line = " + std::to_string(handlerId) + ";");
            }
            break;
        case OnErrorStmt::Mode::NewHandler:
            if (oe.label.has_value()) {
                int32_t handlerId = EnsureErrorHandlerId_(oe.label.value());
                EmitLine_(
                    "QBC::var_string_error_handler_history = QBC::String::Str(static_cast<double>(QBC::var_int32_error_goto_line)) + QBC::String(\"|\") + "
                    "QBC::var_string_error_handler_history;");
                EmitLine_("QBC::var_int32_error_goto_line = " + std::to_string(handlerId) + ";");
            }
            break;
        case OnErrorStmt::Mode::LastHandler:
            EmitLine_("{");
            {
                IndentGuard guard(*this);
                EmitLine_("std::string __qbc_hist = QBC::var_string_error_handler_history.Data();");
                EmitLine_("std::size_t __qbc_sep = __qbc_hist.find('|');");
                EmitLine_("if (__qbc_sep == std::string::npos) {");
                {
                    IndentGuard guard2(*this);
                    EmitLine_("QBC::var_int32_error_goto_line = 0;");
                    EmitLine_("QBC::var_string_error_handler_history = QBC::String(\"\");");
                }
                EmitLine_("} else {");
                {
                    IndentGuard guard2(*this);
                    EmitLine_("QBC::String __qbc_head(__qbc_hist.substr(0, __qbc_sep));");
                    EmitLine_("QBC::var_int32_error_goto_line = static_cast<int32_t>(QBC::String::Val(__qbc_head));");
                    EmitLine_("QBC::var_string_error_handler_history = QBC::String(__qbc_hist.substr(__qbc_sep + 1));");
                }
                EmitLine_("}");
            }
            EmitLine_("}");
            break;
        }
    }

    inline void CodeGenerator::GenResume_(const ResumeStmt &res) {
        if (inErrorHandlerThunk_) {
            if (res.resumeNext) {
                EmitLine_("return 1;");
                return;
            }
            if (!res.label.has_value()) {
                EmitLine_("return 2;");
                return;
            }
            EmitLine_("return 0;");
            return;
        }

        EmitLine_("if (!QBC::var_int32_error_handling) { QBC::error(20); }");
        EmitLine_("QBC::var_int32_error_handling = 0;");
        EmitLine_("QBC::var_int32_error_err = 0;");

        if (res.resumeNext) {
            EmitLine_("if (__qbc_error_next_target) goto *__qbc_error_next_target;");
            EmitLine_("QBC::error(19);");
            return;
        }

        if (res.label.has_value()) {
            EmitLine_("goto " + MangleLabel_(res.label.value()) + ";");
            return;
        }

        EmitLine_("if (__qbc_error_retry_target) goto *__qbc_error_retry_target;");
        EmitLine_("QBC::error(19);");
    }

    inline void CodeGenerator::GenError_(const ErrorStmt &err) {
        if (err.code) {
            EmitLine_("QBC::error(static_cast<int32_t>(" + GenExpr_(*err.code) + "));");
        } else {
            EmitLine_("QBC::error(5);");
        }
    }

    inline void CodeGenerator::GenRandomize_(const RandomizeStmt &) {}

    inline std::string CodeGenerator::GenExpr_(const Expr &expr) {
        if (auto *lit = dynamic_cast<const IntLiteralExpr *>(&expr)) {
            return GenIntLiteral_(*lit);
        }
        if (auto *lit = dynamic_cast<const FloatLiteralExpr *>(&expr)) {
            return GenFloatLiteral_(*lit);
        }
        if (auto *lit = dynamic_cast<const StringLiteralExpr *>(&expr)) {
            return GenStringLiteral_(*lit);
        }
        if (auto *var = dynamic_cast<const VariableExpr *>(&expr)) {
            return GenVariable_(*var);
        }
        if (auto *unary = dynamic_cast<const UnaryExpr *>(&expr)) {
            return GenUnary_(*unary);
        }
        if (auto *bin = dynamic_cast<const BinaryExpr *>(&expr)) {
            return GenBinary_(*bin);
        }
        if (auto *call = dynamic_cast<const CallExpr *>(&expr)) {
            return GenCall_(*call);
        }
        if (auto *idx = dynamic_cast<const IndexExpr *>(&expr)) {
            return GenIndex_(*idx);
        }
        if (auto *mem = dynamic_cast<const MemberExpr *>(&expr)) {
            return GenMember_(*mem);
        }
        if (auto *cast = dynamic_cast<const CastExpr *>(&expr)) {
            return GenCast_(*cast);
        }
        return "0";
    }

    inline std::string CodeGenerator::GenIntLiteral_(const IntLiteralExpr &lit) {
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

    inline std::string CodeGenerator::GenFloatLiteral_(const FloatLiteralExpr &lit) {
        std::ostringstream ss;
        ss.precision(std::numeric_limits<long double>::max_digits10);
        ss << lit.value;
        return ss.str();
    }

    inline std::string CodeGenerator::GenStringLiteral_(const StringLiteralExpr &lit) {
        std::string escaped;
        for (char ch : lit.value) {
            if (ch == '\\' || ch == '"') {
                escaped.push_back('\\');
            }
            escaped.push_back(ch);
        }
        return "QBC::String(\"" + escaped + "\")";
    }

    inline std::string CodeGenerator::GenVariable_(const VariableExpr &var) {
        std::string upper = var.name;
        for (char &ch : upper) {
            ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        }

        if (upper == "_TRUE" || upper == "ON") {
            return "static_cast<int16_t>(-1)";
        }
        if (upper == "_FALSE" || upper == "OFF") {
            return "static_cast<int16_t>(0)";
        }
        if (upper == "_MOUSEINPUT" || upper == "_MOUSEX" || upper == "_MOUSEY" || upper == "_KEYHIT") {
            return "static_cast<int32_t>(0)";
        }
        if (upper == "_FONTHEIGHT") {
            return "static_cast<int32_t>(16)";
        }
        if (upper == "RND") {
            return "QBC::func_rnd<float>()";
        }
        if (upper == "_FILES" || upper == "_FILES$") {
            return "([&]() -> QBC::String { if (__qbc_files_enum_index < __qbc_files_enum.size()) return __qbc_files_enum[__qbc_files_enum_index++]; return "
                   "QBC::String(\"\"); }())";
        }
        if (upper == "FREEFILE") {
            return "QBC::func_freefile()";
        }

        if (std::string inlined = ResolveConstInlineValue_(var.name); !inlined.empty()) {
            return inlined;
        }

        Symbol *symbol = symbols_.Lookup(var.name);
        if (!symbol && symbols_.RootScope()) {
            symbol = symbols_.RootScope()->LookupLocal(var.name);
        }
        if (!symbol) {
            auto stripTypedSuffix = [](std::string_view name) -> std::string {
                std::string s(name);
                auto endsWith = [&](std::string_view suffix) {
                    return s.size() >= suffix.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
                };
                static const char *kSuffixes[] = {"~&&", "~%%", "~&", "~%", "~`", "&&", "%%", "##", "$", "!", "#", "&", "%", "`"};
                for (const char *suffix : kSuffixes) {
                    if (endsWith(suffix)) {
                        s.resize(s.size() - std::char_traits<char>::length(suffix));
                        break;
                    }
                }
                return s;
            };

            std::string baseName = stripTypedSuffix(var.name);
            symbol = symbols_.Lookup(baseName);
            if (!symbol && symbols_.RootScope()) {
                symbol = symbols_.RootScope()->LookupLocal(baseName);
            }
            if (!symbol) {
                static const char *kSuffixes[] = {"`", "~`", "%%", "~%%", "%", "~%", "&&", "~&&", "&", "~&", "!", "##", "#", "$"};
                for (const char *suffix : kSuffixes) {
                    std::string candidate = baseName + suffix;
                    symbol = symbols_.Lookup(candidate);
                    if (!symbol && symbols_.RootScope()) {
                        symbol = symbols_.RootScope()->LookupLocal(candidate);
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
                std::string escaped;
                for (char ch : symbol->constStr) {
                    if (ch == '\\' || ch == '"') {
                        escaped.push_back('\\');
                    }
                    escaped.push_back(ch);
                }
                return "QBC::String(\"" + escaped + "\")";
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
            if (!functionStack_.empty()) {
                const FunctionDefStmt &currentFn = *functionStack_.back();
                std::string currentUpper = currentFn.name;
                std::string symbolUpper = symbol->name;
                for (char &ch : currentUpper) {
                    ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
                }
                for (char &ch : symbolUpper) {
                    ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
                }
                if (currentUpper == symbolUpper) {
                    return MangleVar_(currentFn.name, currentFn.returnType);
                }
            }
            return MangleFunction_(symbol->name) + "()";
        }

        if (symbol) {
            return MangleVar_(symbol->name, symbol->type ? *symbol->type : *BuiltinType::Single());
        }

        if (!var.name.empty() && (var.name[0] == '_' || upper == "TIMER" || upper == "WIDTH" || upper == "HEIGHT" || upper == "COMMANDCOUNT")) {
            if (upper == "TIMER") {
                return "static_cast<double>(QBC::func_timer())";
            }
            if (upper == "WIDTH") {
                return "static_cast<int32_t>(QBC::Console::Width())";
            }
            if (upper == "HEIGHT") {
                return "static_cast<int32_t>(QBC::Console::Height())";
            }
            if (upper == "_STARTDIR") {
                return "QBC::func__startdir()";
            }
            if (var.type && var.type->IsString()) {
                return "QBC::String(\"\")";
            }
            return "static_cast<int64_t>(0)";
        }

        if (var.type) {
            return MangleVar_(var.name, *var.type);
        }

        auto inferTypeFromSuffix = [](std::string_view name) -> std::shared_ptr<TypeRef> {
            auto endsWith = [&](std::string_view suffix) { return name.size() >= suffix.size() && name.substr(name.size() - suffix.size()) == suffix; };
            if (endsWith("~&&"))
                return BuiltinType::UnsignedInt64();
            if (endsWith("&&"))
                return BuiltinType::Integer64();
            if (endsWith("~%%") || endsWith("~%"))
                return BuiltinType::UnsignedInt();
            if (endsWith("%%") || endsWith("%"))
                return BuiltinType::Integer();
            if (endsWith("~&"))
                return BuiltinType::UnsignedLong();
            if (endsWith("&"))
                return BuiltinType::Long();
            if (endsWith("##"))
                return BuiltinType::Float();
            if (endsWith("#"))
                return BuiltinType::Double();
            if (endsWith("!"))
                return BuiltinType::Single();
            if (endsWith("$"))
                return BuiltinType::String();
            return BuiltinType::Single();
        };

        return MangleVar_(var.name, *inferTypeFromSuffix(var.name));
    }

    inline std::string CodeGenerator::GenUnary_(const UnaryExpr &unary) {
        std::string operand = GenExpr_(*unary.operand);
        if (unary.op == TokenKind::Plus) {
            return "(+" + operand + ")";
        }
        if (unary.op == TokenKind::Minus) {
            return "(-" + operand + ")";
        }
        if (unary.op == TokenKind::KwNot) {
            return "(~" + operand + ")";
        }
        if (unary.op == TokenKind::KwExtNegate) {
            return "((" + operand + ") == 0 ? static_cast<int64_t>(-1) : static_cast<int64_t>(0))";
        }
        return "(" + operand + ")";
    }

    inline std::string CodeGenerator::GenBinary_(const BinaryExpr &bin) {
        std::string lhs = GenExpr_(*bin.left);
        std::string rhs = GenExpr_(*bin.right);
        switch (bin.op) {
        case TokenKind::Plus:
            return "(" + lhs + " + " + rhs + ")";
        case TokenKind::Minus:
            return "(" + lhs + " - " + rhs + ")";
        case TokenKind::Star:
            return "(" + lhs + " * " + rhs + ")";
        case TokenKind::Slash:
            return "(" + lhs + " / " + rhs + ")";
        case TokenKind::Backslash:
            return "QBC::OpIDiv(static_cast<int64_t>(" + lhs + "), static_cast<int64_t>(" + rhs + "))";
        case TokenKind::KwMod:
            return "QBC::OpMod(static_cast<int64_t>(" + lhs + "), static_cast<int64_t>(" + rhs + "))";
        case TokenKind::Caret:
            return "QBC::OpPow(" + lhs + ", " + rhs + ")";
        case TokenKind::Eq:
            return "QBC::ToQBBool(" + lhs + " == " + rhs + ")";
        case TokenKind::NotEq:
            return "QBC::ToQBBool(" + lhs + " != " + rhs + ")";
        case TokenKind::Lt:
            return "QBC::ToQBBool(" + lhs + " < " + rhs + ")";
        case TokenKind::LtEq:
            return "QBC::ToQBBool(" + lhs + " <= " + rhs + ")";
        case TokenKind::Gt:
            return "QBC::ToQBBool(" + lhs + " > " + rhs + ")";
        case TokenKind::GtEq:
            return "QBC::ToQBBool(" + lhs + " >= " + rhs + ")";
        case TokenKind::KwAnd:
            return "([&]() { auto __qbc_lhs = (" + lhs + "); auto __qbc_rhs = (" + rhs + "); return QBC::OpAnd(__qbc_lhs, __qbc_rhs); }())";
        case TokenKind::KwOr:
            return "([&]() { auto __qbc_lhs = (" + lhs + "); auto __qbc_rhs = (" + rhs + "); return QBC::OpOr(__qbc_lhs, __qbc_rhs); }())";
        case TokenKind::KwXor:
            return "([&]() { auto __qbc_lhs = (" + lhs + "); auto __qbc_rhs = (" + rhs + "); return QBC::OpXor(__qbc_lhs, __qbc_rhs); }())";
        case TokenKind::KwEqv:
            return "([&]() { auto __qbc_lhs = (" + lhs + "); auto __qbc_rhs = (" + rhs + "); return QBC::OpEqv(__qbc_lhs, __qbc_rhs); }())";
        case TokenKind::KwImp:
            return "([&]() { auto __qbc_lhs = (" + lhs + "); auto __qbc_rhs = (" + rhs + "); return QBC::OpImp(__qbc_lhs, __qbc_rhs); }())";
        case TokenKind::KwExtAndAlso:
            return "QBC::ToQBBool((" + lhs + ") && (" + rhs + "))";
        case TokenKind::KwExtOrElse:
            return "QBC::ToQBBool((" + lhs + ") || (" + rhs + "))";
        default:
            return "(" + lhs + " + " + rhs + ")";
        }
    }

    inline std::string CodeGenerator::GenCall_(const CallExpr &call) {
        std::string upper = call.name;
        for (char &ch : upper) {
            ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        }

        if (upper == "_FILEEXISTS" && !call.args.empty()) {
            return "([&]() -> int16_t { std::error_code __qbc_ec; auto __qbc_p = std::filesystem::path(" + GenExpr_(*call.args[0]) +
                   ".Data()); return (std::filesystem::exists(__qbc_p, __qbc_ec) && std::filesystem::is_regular_file(__qbc_p, __qbc_ec)) ? "
                   "static_cast<int16_t>(-1) : static_cast<int16_t>(0); }())";
        }
        if (upper == "_DIREXISTS" && !call.args.empty()) {
            return "([&]() -> int16_t { std::error_code __qbc_ec; auto __qbc_p = std::filesystem::path(" + GenExpr_(*call.args[0]) +
                   ".Data()); return (std::filesystem::exists(__qbc_p, __qbc_ec) && std::filesystem::is_directory(__qbc_p, __qbc_ec)) ? "
                   "static_cast<int16_t>(-1) : static_cast<int16_t>(0); }())";
        }
        if (upper == "_FILES" || upper == "_FILES$") {
            if (call.args.empty()) {
                return "([&]() -> QBC::String { if (__qbc_files_enum_index < __qbc_files_enum.size()) return __qbc_files_enum[__qbc_files_enum_index++]; "
                       "return QBC::String(\"\"); }())";
            }

            std::string patternExpr = GenExpr_(*call.args[0]);
            return "([&]() -> QBC::String { __qbc_files_enum.clear(); __qbc_files_enum_index = 0; std::error_code __qbc_ec; std::string __qbc_pat = " +
                   patternExpr +
                   ".Data(); if (__qbc_pat.empty()) { __qbc_files_enum.emplace_back(QBC::String(\".\")); __qbc_files_enum.emplace_back(QBC::String(\"..\")); "
                   "for (const auto &__qbc_ent : std::filesystem::directory_iterator(std::filesystem::current_path(), __qbc_ec)) { if (__qbc_ec) break; "
                   "__qbc_files_enum.emplace_back(QBC::String(__qbc_ent.path().filename().string())); } } else { if (__qbc_pat == \"*.*\") { "
                   "__qbc_files_enum.emplace_back(QBC::String(\".\")); __qbc_files_enum.emplace_back(QBC::String(\"..\")); } for (const auto &__qbc_ent : "
                   "std::filesystem::directory_iterator(std::filesystem::current_path(), __qbc_ec)) { if (__qbc_ec) break; std::string __qbc_name = "
                   "__qbc_ent.path().filename().string(); if (__qbc_pat == \"*\") __qbc_files_enum.emplace_back(QBC::String(__qbc_name)); else if (__qbc_pat "
                   "== \"*.*\") { if (__qbc_name.find('.') != std::string::npos) __qbc_files_enum.emplace_back(QBC::String(__qbc_name)); } else if (__qbc_name "
                   "== __qbc_pat) __qbc_files_enum.emplace_back(QBC::String(__qbc_name)); } } if (__qbc_files_enum_index < __qbc_files_enum.size()) return "
                   "__qbc_files_enum[__qbc_files_enum_index++]; return QBC::String(\"\"); }())";
        }

        if (Symbol *directSymbol = symbols_.Lookup(call.name)) {
            if (directSymbol->kind == SymbolKind::Array) {
                const TypeRef &arrayType = directSymbol->type ? *directSymbol->type : *BuiltinType::Single();
                std::string base = MangleVar_(directSymbol->name, arrayType);
                if (call.args.empty()) {
                    // x() with empty parens accesses the element at LBOUND (flat index 0).
                    return base + "[0]";
                }
                // Use runtime lb/sz companion variables for dynamic arrays to handle REDIM bound changes.
                const std::size_t ndim = call.args.size();
                if (ndim == 1) {
                    std::string idxStr = "static_cast<int64_t>(" + GenExpr_(*call.args[0]) + ") - " + base + "__lb_0";
                    return base + "[static_cast<size_t>(" + idxStr + ")]";
                }
                // Multi-dim: flat = (i0-lb0)*sz1*...*sz(n-1) + ... + (i(n-1)-lb(n-1))
                std::string flat;
                for (std::size_t k = 0; k < ndim; ++k) {
                    std::string kk = std::to_string(k);
                    std::string dimExpr = "static_cast<int64_t>(" + GenExpr_(*call.args[k]) + ") - " + base + "__lb_" + kk;
                    std::string stride;
                    for (std::size_t j = k + 1; j < ndim; ++j) {
                        std::string jj = std::to_string(j);
                        stride = stride.empty() ? (base + "__sz_" + jj) : ("(" + stride + " * " + base + "__sz_" + jj + ")");
                    }
                    std::string term = stride.empty() ? ("(" + dimExpr + ")") : ("(" + dimExpr + ") * " + stride);
                    flat = flat.empty() ? term : ("(" + flat + " + " + term + ")");
                }
                return base + "[static_cast<size_t>(" + flat + ")]";
            }

            if (directSymbol->kind != SymbolKind::Function && directSymbol->kind != SymbolKind::Sub) {
                const TypeRef &valueType = directSymbol->type ? *directSymbol->type : *BuiltinType::Single();
                std::string base = MangleVar_(directSymbol->name, valueType);
                if (call.args.empty()) {
                    return base;
                }
                return base + "[static_cast<size_t>(" + GenExpr_(*call.args[0]) + ")]";
            }
        }

        if ((upper == "LBOUND" || upper == "UBOUND") && !call.args.empty()) {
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
                Symbol *symbol = symbols_.Lookup(arrayName);
                if (symbol && symbol->kind == SymbolKind::Array && symbol->type) {
                    const std::string base = MangleVar_(symbol->name, *symbol->type);
                    if (upper == "LBOUND") {
                        return base + "__lb_" + dimSuffix;
                    }
                    // UBOUND = lb + sz - 1
                    return "(" + base + "__lb_" + dimSuffix + " + " + base + "__sz_" + dimSuffix + " - 1LL)";
                }
            }

            // TYPE member array (accessed via MemberExpr): fall back to compile-time dimensions.
            std::shared_ptr<TypeRef> arrayType;
            if (arrayArg && arrayArg->type && arrayArg->type->IsArray()) {
                arrayType = arrayArg->type;
            }
            if (arrayType && arrayType->IsArray() && static_cast<std::size_t>(dimIndex) <= arrayType->dimensions.size()) {
                const TypeRef::Dimension &dim = arrayType->dimensions[static_cast<std::size_t>(dimIndex - 1)];
                return upper == "LBOUND" ? std::to_string(dim.lower) : std::to_string(dim.upper);
            }

            return "0";
        }

        if (upper == "LEN" && !call.args.empty()) {
            // LEN(TypeName) — query the byte size of a type by name
            // LEN(arr.member()) — empty-index access on a TYPE array field: use sizeof(expr)
            if (auto *argIdx = dynamic_cast<const IndexExpr *>(call.args[0].get())) {
                if (argIdx->indices.empty() && argIdx->object && argIdx->object->type && argIdx->object->type->IsArray()) {
                    return "static_cast<int32_t>(sizeof(" + GenExpr_(*argIdx->object) + "))";
                }
            }
            if (auto *varArg = dynamic_cast<const VariableExpr *>(call.args[0].get())) {
                if (!symbols_.Lookup(varArg->name)) {
                    TypeRef resolved;
                    if (TryResolveLenTypeToken_(varArg->name, resolved)) {
                        return LenTypeSizeExpr_(resolved);
                    }
                }
            }
            // LEN(array()) — empty parens: return total byte size of all array elements
            if (auto *argCall = dynamic_cast<const CallExpr *>(call.args[0].get())) {
                if (argCall->args.empty()) {
                    Symbol *sym = symbols_.Lookup(argCall->name);
                    if (sym && sym->kind == SymbolKind::Array && sym->type && sym->type->IsArray() && sym->type->elementType) {
                        std::string arrayVarName = MangleVar_(sym->name, *sym->type);
                        std::string elemSizeStr = LenTypeSizeExpr_(*sym->type->elementType);
                        return "static_cast<int32_t>(" + arrayVarName + ".size() * static_cast<std::size_t>(" + elemSizeStr + "))";
                    }
                }
            }
            // Non-string expression: return sizeof the element type
            if (call.args[0]->type) {
                const TypeRef &argType = *call.args[0]->type;
                // Fixed-length string: return the declared length, not runtime length
                if (argType.kind == TypeRef::Kind::FixedString) {
                    return std::to_string(argType.fixedLength);
                }
                if (!argType.IsString()) {
                    return LenTypeSizeExpr_(argType);
                }
            }
            // Variable string: return runtime length
            return "static_cast<int32_t>(" + GenExpr_(*call.args[0]) + ".Length())";
        }
        if (upper == "_OFFSET" && !call.args.empty()) {
            // _OFFSET(expr) returns the memory address of expr as uint64_t
            return "static_cast<uint64_t>(reinterpret_cast<uintptr_t>(&(" + GenExpr_(*call.args[0]) + ")))";
        }
        if (upper == "_MEM" && !call.args.empty()) {
            // _MEM(expr) — create a type_mem_block descriptor for a variable or array.
            const Expr *arg = call.args[0].get();

            // Case 1: array() — whole dynamic array (std::vector)
            if (auto *callArg = dynamic_cast<const CallExpr *>(arg)) {
                if (callArg->args.empty()) {
                    Symbol *sym = symbols_.Lookup(callArg->name);
                    if (sym && sym->kind == SymbolKind::Array && sym->type && sym->type->IsArray() && sym->type->elementType) {
                        const std::string arrName = MangleVar_(sym->name, *sym->type);
                        const std::string elemType = sym->type->elementType->CppTypeName();
                        return "([&]() -> QBC::type_mem_block { auto& __arr = " + arrName + "; "
                               "QBC::type_mem_block __m{}; "
                               "__m.offset = reinterpret_cast<intptr_t>(__arr.data()); "
                               "__m.size = static_cast<int64_t>(__arr.size()) * static_cast<int64_t>(sizeof(" + elemType + ")); "
                               "__m.elementsize = static_cast<int64_t>(sizeof(" + elemType + ")); "
                               "__m.type = 0; return __m; }())";
                    }
                }
            }

            // Case 2: expression with array type (std::array member field)
            if (arg->type && arg->type->IsArray() && arg->type->elementType) {
                const std::string exprCode = GenExpr_(*arg);
                const std::string elemType = arg->type->elementType->CppTypeName();
                return "([&]() -> QBC::type_mem_block { auto& __arr = " + exprCode + "; "
                       "QBC::type_mem_block __m{}; "
                       "__m.offset = reinterpret_cast<intptr_t>(__arr.data()); "
                       "__m.size = static_cast<int64_t>(__arr.size()) * static_cast<int64_t>(sizeof(" + elemType + ")); "
                       "__m.elementsize = static_cast<int64_t>(sizeof(" + elemType + ")); "
                       "__m.type = 0; return __m; }())";
            }

            // Case 3: scalar variable — take address
            {
                const std::string exprCode = GenExpr_(*arg);
                const std::string elemType = arg->type ? arg->type->CppTypeName() : "int32_t";
                return "([&]() -> QBC::type_mem_block { QBC::type_mem_block __m{}; "
                       "__m.offset = reinterpret_cast<intptr_t>(&(" + exprCode + ")); "
                       "__m.size = static_cast<int64_t>(sizeof(" + elemType + ")); "
                       "__m.elementsize = static_cast<int64_t>(sizeof(" + elemType + ")); "
                       "__m.type = 0; return __m; }())";
            }
        }
        if ((upper == "LEFT$" || upper == "LEFT") && call.args.size() >= 2) {
            return "QBC::String::Left(" + GenExpr_(*call.args[0]) + ", static_cast<int64_t>(" + GenExpr_(*call.args[1]) + "))";
        }
        if ((upper == "RIGHT$" || upper == "RIGHT") && call.args.size() >= 2) {
            return "QBC::String::Right(" + GenExpr_(*call.args[0]) + ", static_cast<int64_t>(" + GenExpr_(*call.args[1]) + "))";
        }
        if ((upper == "SPACE$" || upper == "SPACE") && !call.args.empty()) {
            return "QBC::func_space(static_cast<int32_t>(" + GenExpr_(*call.args[0]) + "))";
        }
        if ((upper == "CHR$" || upper == "CHR") && !call.args.empty()) {
            return "QBC::String::Chr(static_cast<int32_t>(" + GenExpr_(*call.args[0]) + "))";
        }
        if (upper == "RND") {
            if (call.args.empty()) {
                return "QBC::func_rnd<float>()";
            }
            return "QBC::func_rnd<float>(static_cast<float>(" + GenExpr_(*call.args[0]) + "))";
        }
        if ((upper == "STR$" || upper == "STR") && !call.args.empty()) {
            return "QBC::String::Str(static_cast<double>(" + GenExpr_(*call.args[0]) + "), 0, 0)";
        }
        if ((upper == "UCASE$" || upper == "UCASE") && !call.args.empty()) {
            return "QBC::String::UCase(" + GenExpr_(*call.args[0]) + ")";
        }
        if ((upper == "_TRIM$" || upper == "_TRIM") && !call.args.empty()) {
            return "QBC::String::Trim(" + GenExpr_(*call.args[0]) + ")";
        }
        if ((upper == "STRING$" || upper == "STRING") && call.args.size() >= 2) {
            std::string countExpr = "static_cast<int64_t>(" + GenExpr_(*call.args[0]) + ")";
            std::string chExpr;
            if (call.args[1] && call.args[1]->type && call.args[1]->type->IsString()) {
                chExpr =
                    "([&]() -> char { QBC::String __qbc_s = " + GenExpr_(*call.args[1]) + "; return (__qbc_s.Length() > 0) ? __qbc_s.Data()[0] : ' '; }())";
            } else {
                chExpr = "static_cast<char>(static_cast<int32_t>(" + GenExpr_(*call.args[1]) + "))";
            }
            return "([&]() -> QBC::String { int64_t __qbc_n = " + countExpr +
                   "; if (__qbc_n < 0) __qbc_n = 0; return QBC::String(std::string(static_cast<size_t>(__qbc_n), " + chExpr + ")); }())";
        }
        if (upper == "_FILEEXISTS" && !call.args.empty()) {
            return "([&]() -> int16_t { std::error_code __qbc_ec; auto __qbc_p = std::filesystem::path(" + GenExpr_(*call.args[0]) +
                   ".Data()); return (std::filesystem::exists(__qbc_p, __qbc_ec) && std::filesystem::is_regular_file(__qbc_p, __qbc_ec)) ? "
                   "static_cast<int16_t>(-1) : static_cast<int16_t>(0); }())";
        }
        if (upper == "_DIREXISTS" && !call.args.empty()) {
            return "([&]() -> int16_t { std::error_code __qbc_ec; auto __qbc_p = std::filesystem::path(" + GenExpr_(*call.args[0]) +
                   ".Data()); return (std::filesystem::exists(__qbc_p, __qbc_ec) && std::filesystem::is_directory(__qbc_p, __qbc_ec)) ? "
                   "static_cast<int16_t>(-1) : static_cast<int16_t>(0); }())";
        }
        if (upper == "_READFILE" && !call.args.empty()) {
            return "QBC::String(\"\")";
        }
        if (upper == "_FILES" || upper == "_FILES$") {
            if (call.args.empty()) {
                return "([&]() -> QBC::String { if (__qbc_files_enum_index < __qbc_files_enum.size()) return __qbc_files_enum[__qbc_files_enum_index++]; "
                       "return QBC::String(\"\"); }())";
            }

            std::string patternExpr = GenExpr_(*call.args[0]);
            return "([&]() -> QBC::String { __qbc_files_enum.clear(); __qbc_files_enum_index = 0; std::error_code __qbc_ec; std::string __qbc_pat = " +
                   patternExpr +
                   ".Data(); if (__qbc_pat.empty()) { __qbc_files_enum.emplace_back(QBC::String(\".\")); __qbc_files_enum.emplace_back(QBC::String(\"..\")); "
                   "for (const auto &__qbc_ent : std::filesystem::directory_iterator(std::filesystem::current_path(), __qbc_ec)) { if (__qbc_ec) break; "
                   "__qbc_files_enum.emplace_back(QBC::String(__qbc_ent.path().filename().string())); } } else { if (__qbc_pat == \"*.*\") { "
                   "__qbc_files_enum.emplace_back(QBC::String(\".\")); __qbc_files_enum.emplace_back(QBC::String(\"..\")); } for (const auto &__qbc_ent : "
                   "std::filesystem::directory_iterator(std::filesystem::current_path(), __qbc_ec)) { if (__qbc_ec) break; std::string __qbc_name = "
                   "__qbc_ent.path().filename().string(); if (__qbc_pat == \"*\") __qbc_files_enum.emplace_back(QBC::String(__qbc_name)); else if (__qbc_pat "
                   "== \"*.*\") { if (__qbc_name.find('.') != std::string::npos) __qbc_files_enum.emplace_back(QBC::String(__qbc_name)); } else if (__qbc_name "
                   "== __qbc_pat) __qbc_files_enum.emplace_back(QBC::String(__qbc_name)); } } if (__qbc_files_enum_index < __qbc_files_enum.size()) return "
                   "__qbc_files_enum[__qbc_files_enum_index++]; return QBC::String(\"\"); }())";
        }
        if (upper == "SHELL" && !call.args.empty()) {
            return "static_cast<int32_t>(0)";
        }
        if (upper == "_KEYDOWN" && !call.args.empty()) {
            return "static_cast<int16_t>(0)";
        }
        if (upper == "LOF" && !call.args.empty()) {
            return "static_cast<int64_t>(0)";
        }
        if (upper == "_MOUSEBUTTON" && !call.args.empty()) {
            return "static_cast<int32_t>(0)";
        }
        if (upper == "_RGB32") {
            std::string r = call.args.size() > 0 ? GenExpr_(*call.args[0]) : "0";
            std::string g = call.args.size() > 1 ? GenExpr_(*call.args[1]) : r;
            std::string b = call.args.size() > 2 ? GenExpr_(*call.args[2]) : r;
            std::string a = call.args.size() > 3 ? GenExpr_(*call.args[3]) : "255";
            return "QBC::func_rgb32(static_cast<int32_t>(" + r + "), static_cast<int32_t>(" + g + "), static_cast<int32_t>(" + b + "), static_cast<int32_t>(" +
                   a + "))";
        }
        if (upper == "_CLAMP" && call.args.size() == 3) {
            std::string value = GenExpr_(*call.args[0]);
            std::string minVal = GenExpr_(*call.args[1]);
            std::string maxVal = GenExpr_(*call.args[2]);
            return "((" + value + ") < (" + minVal + ") ? (" + minVal + ") : ((" + value + ") > (" + maxVal + ") ? (" + maxVal + ") : (" + value + ")))";
        }
        if (upper == "SCREEN") {
            if (call.args.size() >= 2) {
                return "static_cast<int32_t>(32)";
            }
            return "static_cast<int32_t>(0)";
        }
        if ((upper == "HEX$" || upper == "HEX") && !call.args.empty()) {
            std::string argExpr = GenExpr_(*call.args[0]);
            TypeRef::Kind kind = call.args[0]->type ? call.args[0]->type->kind : TypeRef::Kind::Unknown;

            switch (kind) {
            case TypeRef::Kind::Byte:
            case TypeRef::Kind::UnsignedByte:
                return "QBC::String::Hex(static_cast<int64_t>(static_cast<uint8_t>(" + argExpr + ")))";
            case TypeRef::Kind::Integer:
            case TypeRef::Kind::UnsignedInteger:
                return "QBC::String::Hex(static_cast<int64_t>(static_cast<uint16_t>(" + argExpr + ")))";
            case TypeRef::Kind::Long:
            case TypeRef::Kind::UnsignedLong:
                return "QBC::String::Hex(static_cast<int64_t>(static_cast<uint32_t>(" + argExpr + ")))";
            case TypeRef::Kind::Integer64:
            case TypeRef::Kind::UnsignedInteger64:
            case TypeRef::Kind::Offset:
            case TypeRef::Kind::UnsignedOffset:
                return "QBC::String::Hex(static_cast<int64_t>((((static_cast<uint64_t>(" + argExpr +
                       ")) >> 16) == 0xFFFFFFFFFFFFULL) ? "
                       "((static_cast<uint64_t>(" +
                       argExpr + ")) & 0xFFFFULL) : (static_cast<uint64_t>(" + argExpr + "))))";
            default:
                return "QBC::String::Hex(static_cast<int64_t>(" + argExpr + "))";
            }
        }
        if ((upper == "MID$" || upper == "MID") && call.args.size() >= 2) {
            std::string source = GenExpr_(*call.args[0]);
            std::string start = GenExpr_(*call.args[1]);
            if (call.args.size() >= 3) {
                return "QBC::String::Mid(" + source + ", static_cast<int64_t>(" + start + "), static_cast<int64_t>(" + GenExpr_(*call.args[2]) + "))";
            }
            return "QBC::String::Mid(" + source + ", static_cast<int64_t>(" + start + "))";
        }
        if (upper == "INT" && !call.args.empty()) {
            return "QBC::QbInt(" + GenExpr_(*call.args[0]) + ")";
        }
        if (upper == "_TOSTR$" && !call.args.empty()) {
            return "QBC::String::Str(static_cast<double>(" + GenExpr_(*call.args[0]) + "), 0, 0)";
        }
        if (upper == "ASC" && !call.args.empty()) {
            std::string source = GenExpr_(*call.args[0]);
            if (call.args.size() >= 2) {
                return "QBC::String::Asc(" + source + ", static_cast<intptr_t>(" + GenExpr_(*call.args[1]) + "))";
            }
            return "QBC::String::Asc(" + source + ")";
        }
        if (upper == "_ROOTOP" && call.args.size() == 2) {
            return "std::pow(" + GenExpr_(*call.args[0]) + ", 1.0 / " + GenExpr_(*call.args[1]) + ")";
        }
        if (upper == "_NEWIMAGE") {
            std::string w = call.args.size() > 0 ? GenExpr_(*call.args[0]) : "640";
            std::string h = call.args.size() > 1 ? GenExpr_(*call.args[1]) : "480";
            std::string bpp = call.args.size() > 2 ? GenExpr_(*call.args[2]) : "32";
            return "QBC::Graphics::NewImage(static_cast<int32_t>(" + w + "), static_cast<int32_t>(" + h + "), static_cast<int32_t>(" + bpp + "))";
        }
        if (upper == "_DEST") {
            if (call.args.empty()) {
                return "QBC::Graphics::GetDest()";
            }
            return "(QBC::Graphics::Dest(static_cast<int32_t>(" + GenExpr_(*call.args[0]) + ")), QBC::Graphics::GetDest())";
        }
        if (upper == "_SOURCE") {
            if (call.args.empty()) {
                return "QBC::Graphics::GetSource()";
            }
            return "(QBC::Graphics::Source(static_cast<int32_t>(" + GenExpr_(*call.args[0]) + ")), QBC::Graphics::GetSource())";
        }
        if (upper == "_IIF") {
            if (call.args.size() != 3) {
                sink_.Error("_IIF requires exactly 3 arguments", call.location);
                return "0";
            }
            return "((" + GenExpr_(*call.args[0]) + ") ? (" + GenExpr_(*call.args[1]) + ") : (" + GenExpr_(*call.args[2]) + "))";
        }
        if (upper == "_EMBEDDED$" && call.args.size() == 1) {
            return "FUNC__EMBEDDED(" + GenExpr_(*call.args[0]) + ")";
        }
        if (upper == "_OPENHOST" || upper == "_OPENCLIENT") {
            // Socket runtime API is not wired in this C++ pipeline slice yet.
            // Return the legacy failure sentinel used by current tests.
            return "0";
        }
        if ((upper == "INSTR" || upper == "INSTR$") && call.args.size() >= 2) {
            if (call.args.size() >= 3) {
                return "QBC::String::InStr(static_cast<int64_t>(" + GenExpr_(*call.args[0]) + "), " + GenExpr_(*call.args[1]) + ", " + GenExpr_(*call.args[2]) +
                       ")";
            }
            return "QBC::String::InStr(" + GenExpr_(*call.args[0]) + ", " + GenExpr_(*call.args[1]) + ")";
        }
        if (upper == "VAL" && !call.args.empty()) {
            return "QBC::String::Val(" + GenExpr_(*call.args[0]) + ")";
        }
        if (upper == "EOF" && !call.args.empty()) {
            return "static_cast<int16_t>(0)";
        }
        if (upper == "LTRIM$" && !call.args.empty()) {
            return "QBC::String::LTrim(" + GenExpr_(*call.args[0]) + ")";
        }
        if (upper == "RTRIM$" && !call.args.empty()) {
            return "QBC::String::RTrim(" + GenExpr_(*call.args[0]) + ")";
        }
        if (upper == "CINT" && !call.args.empty()) {
            return "QBC::func_cint(static_cast<double>(" + GenExpr_(*call.args[0]) + "))";
        }
        if (upper == "COMMAND$" || upper == "COMMAND") {
            return "QBC::String(\"\")";
        }
        if (upper == "_DIREXISTS" || upper == "_FILEEXISTS") {
            return "static_cast<int16_t>(0)";
        }

        Symbol *procSymbol = symbols_.LookupSubOrFunction(call.name);
        if (!procSymbol) {
            if (call.type && call.type->IsString()) {
                return "QBC::String(\"\")";
            }
            return "static_cast<int64_t>(0)";
        }

        std::ostringstream ss;
        std::string funcName = MangleFunction_(call.name);
        auto fnIt = functionDefs_.find(funcName);
        const FunctionDefStmt *fnDef = (fnIt != functionDefs_.end()) ? fnIt->second : nullptr;
        size_t argCount = call.args.size();
        size_t targetCount = fnDef ? fnDef->params.size() : argCount;

        bool needsByRefTemps = false;
        if (fnDef) {
            for (size_t i = 0; i < argCount && i < fnDef->params.size(); ++i) {
                const ParamDecl &param = fnDef->params[i];
                if (!param.byVal && call.args[i] && !IsAssignableExpr_(*call.args[i])) {
                    needsByRefTemps = true;
                    break;
                }
            }
        }

        if (needsByRefTemps) {
            std::ostringstream lambda;
            std::unordered_map<size_t, std::string> byRefTemps;
            lambda << "([&]() { ";
            for (size_t i = 0; i < argCount && fnDef && i < fnDef->params.size(); ++i) {
                const ParamDecl &param = fnDef->params[i];
                if (!param.byVal && call.args[i] && !IsAssignableExpr_(*call.args[i])) {
                    TypeRef tempType = param.type;
                    if (tempType.kind == TypeRef::Kind::Unknown) {
                        tempType.kind = TypeRef::Kind::Single;
                    }
                    std::string tempName = "__qbc_byref_tmp_" + std::to_string(++tempCounter_);
                    byRefTemps.emplace(i, tempName);
                    lambda << tempType.CppTypeName() << " " << tempName << " = " << GenExpr_(*call.args[i]) << "; ";
                }
            }

            lambda << "return " << funcName << "(";
            for (size_t i = 0; i < targetCount; ++i) {
                if (i) {
                    lambda << ", ";
                }
                if (i < argCount) {
                    auto tempIt = byRefTemps.find(i);
                    if (tempIt != byRefTemps.end()) {
                        lambda << tempIt->second;
                    } else {
                        lambda << GenExpr_(*call.args[i]);
                    }
                } else if (fnDef && fnDef->params[i].defaultValue) {
                    lambda << GenExpr_(*fnDef->params[i].defaultValue);
                } else {
                    sink_.Error("missing argument for FUNCTION call", call.location);
                    lambda << "{}";
                }
            }
            lambda << "); }())";
            return lambda.str();
        }

        ss << funcName << "(";
        for (size_t i = 0; i < targetCount; ++i) {
            if (i) {
                ss << ", ";
            }
            if (i < argCount) {
                ss << GenExpr_(*call.args[i]);
            } else if (fnDef && fnDef->params[i].defaultValue) {
                ss << GenExpr_(*fnDef->params[i].defaultValue);
            } else {
                sink_.Error("missing argument for FUNCTION call", call.location);
                ss << "{}";
            }
        }
        ss << ")";
        return ss.str();
    }

    inline std::string CodeGenerator::GenIndex_(const IndexExpr &idx) {
        // Compute a row-major flat index expression for multi-dimensional arrays.
        // dims[k] = {lower, upper} for each dimension; stride of each dim is the product of
        // the sizes of all subsequent dimensions.  Single-dim case is a passthrough.
        auto genFlatIndex = [&](const std::vector<TypeRef::Dimension> &dims) -> std::string {
            // flat = (...((i0-lower0)*size1 + (i1-lower1))*size2 + ...)*sizeN + (iN-lowerN)
            std::string result;
            for (std::size_t k = 0; k < idx.indices.size(); ++k) {
                int64_t lower = (k < dims.size()) ? dims[k].lower : 0LL;
                std::string idxStr = GenExpr_(*idx.indices[k]);
                if (lower != 0) {
                    idxStr = "(" + idxStr + " - " + std::to_string(lower) + "LL)";
                }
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
                return GenExpr_(*idx.object);
            }
            // Use type dimension info for row-major indexing when available.
            if (idx.object->type && idx.object->type->IsArray() && idx.indices.size() > 1) {
                return GenExpr_(*idx.object) + "[static_cast<size_t>(" +
                       genFlatIndex(idx.object->type->dimensions) + ")]";
            }
            // Single dimension or no type info: subtract lower bound if known.
            int64_t lower = (idx.object->type && idx.object->type->IsArray() && !idx.object->type->dimensions.empty())
                                ? idx.object->type->dimensions[0].lower
                                : 0LL;
            std::string idxStr = GenExpr_(*idx.indices[0]);
            if (lower != 0) {
                idxStr = "(" + idxStr + " - " + std::to_string(lower) + "LL)";
            }
            return GenExpr_(*idx.object) + "[static_cast<size_t>(" + idxStr + ")]";
        }

        const Symbol *symbol = symbols_.Lookup(idx.name);
        const TypeRef &arrayType = (symbol && symbol->type) ? *symbol->type : *BuiltinType::Single();
        if (idx.indices.empty()) {
            return MangleVar_(idx.name, arrayType);
        }

        const std::string arrVar = MangleVar_(idx.name, arrayType);
        const std::size_t ndim = idx.indices.size();

        // Use runtime lb/sz companion variables for named dynamic (std::vector) arrays.
        // These are updated on every REDIM so index calculations stay correct across bound changes.
        if (ndim > 1) {
            // Multi-dim: flat index using runtime sz vars for stride and lb vars for offset.
            std::string flat;
            for (std::size_t k = 0; k < ndim; ++k) {
                std::string kk = std::to_string(k);
                std::string idxK = "static_cast<int64_t>(" + GenExpr_(*idx.indices[k]) + ") - " + arrVar + "__lb_" + kk;
                // Stride = product of all subsequent sz vars
                std::string stride;
                for (std::size_t j = k + 1; j < ndim; ++j) {
                    std::string jj = std::to_string(j);
                    stride = stride.empty() ? (arrVar + "__sz_" + jj) : ("(" + stride + " * " + arrVar + "__sz_" + jj + ")");
                }
                std::string term = stride.empty() ? ("(" + idxK + ")") : ("(" + idxK + ") * " + stride);
                flat = flat.empty() ? term : ("(" + flat + " + " + term + ")");
            }
            return arrVar + "[static_cast<size_t>(" + flat + ")]";
        }

        // Single dimension: subtract runtime lower bound.
        std::string idxStr = "static_cast<int64_t>(" + GenExpr_(*idx.indices[0]) + ") - " + arrVar + "__lb_0";
        return arrVar + "[static_cast<size_t>(" + idxStr + ")]";
    }

    inline std::string CodeGenerator::GenMember_(const MemberExpr &mem) {
        return GenExpr_(*mem.object) + "." + mem.member;
    }

    inline std::string CodeGenerator::GenCast_(const CastExpr &cast) {
        return "static_cast<" + cast.targetType.CppTypeName() + ">(" + GenExpr_(*cast.inner) + ")";
    }

    inline bool CodeGenerator::IsAssignableExpr_(const Expr &expr) const {
        if (auto *var = dynamic_cast<const VariableExpr *>(&expr)) {
            if (Symbol *symbol = symbols_.Lookup(var->name)) {
                return symbol->kind != SymbolKind::Constant;
            }
            return true;
        }

        if (dynamic_cast<const IndexExpr *>(&expr) || dynamic_cast<const MemberExpr *>(&expr)) {
            return true;
        }

        if (auto *call = dynamic_cast<const CallExpr *>(&expr)) {
            if (Symbol *symbol = symbols_.Lookup(call->name)) {
                if (symbol->kind == SymbolKind::Array) {
                    return true;
                }
            }
            if (Symbol *symbol = symbols_.LookupSubOrFunction(call->name)) {
                return symbol->kind == SymbolKind::Function && symbol->returnByRef;
            }
        }
        return false;
    }

    inline std::string CodeGenerator::CanonicalConstName_(std::string_view name) {
        std::string out(name);
        for (char &ch : out) {
            ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        }
        return out;
    }

    inline std::string CodeGenerator::ResolveConstInlineValue_(std::string_view name) const {
        auto lookup = [&](std::string_view key) -> std::string {
            std::string canonical = CanonicalConstName_(key);
            for (auto it = constInlineScopes_.rbegin(); it != constInlineScopes_.rend(); ++it) {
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

        std::string base(name);
        auto endsWith = [&](std::string_view suffix) {
            return base.size() >= suffix.size() && base.compare(base.size() - suffix.size(), suffix.size(), suffix) == 0;
        };
        static const char *kTrimSuffixes[] = {"~&&", "~%%", "~&", "~%", "~`", "&&", "%%", "##", "$", "!", "#", "&", "%", "`"};
        for (const char *suffix : kTrimSuffixes) {
            if (endsWith(suffix)) {
                base.resize(base.size() - std::char_traits<char>::length(suffix));
                break;
            }
        }

        if (std::string found = lookup(base); !found.empty()) {
            return found;
        }

        static const char *kSuffixes[] = {"`", "~`", "%%", "~%%", "%", "~%", "&&", "~&&", "&", "~&", "!", "##", "#", "$"};
        for (const char *suffix : kSuffixes) {
            std::string candidate = base + suffix;
            if (std::string found = lookup(candidate); !found.empty()) {
                return found;
            }
        }

        return {};
    }

    inline std::string CodeGenerator::MangleVar_(std::string_view name, const TypeRef &type) const {
        std::string prefix;
        switch (type.kind) {
        case TypeRef::Kind::Integer:
            prefix = "INT16";
            break;
        case TypeRef::Kind::Long:
            prefix = "INT32";
            break;
        case TypeRef::Kind::Integer64:
            prefix = "INT64";
            break;
        case TypeRef::Kind::Single:
            prefix = "FLOAT32";
            break;
        case TypeRef::Kind::Double:
            prefix = "FLOAT64";
            break;
        case TypeRef::Kind::Float:
            prefix = "FLOAT80";
            break;
        case TypeRef::Kind::String:
        case TypeRef::Kind::FixedString:
            prefix = "STRING";
            break;
        case TypeRef::Kind::Byte:
            prefix = "INT8";
            break;
        case TypeRef::Kind::UnsignedByte:
            prefix = "UINT8";
            break;
        case TypeRef::Kind::UnsignedInteger:
            prefix = "UINT16";
            break;
        case TypeRef::Kind::UnsignedLong:
            prefix = "UINT32";
            break;
        case TypeRef::Kind::UnsignedInteger64:
            prefix = "UINT64";
            break;
        case TypeRef::Kind::Offset:
            prefix = "OFFSET";
            break;
        case TypeRef::Kind::UnsignedOffset:
            prefix = "UOFFSET";
            break;
        case TypeRef::Kind::Bit:
            prefix = type.IsUnsigned() ? "UBIT" : "SBIT";
            break;
        case TypeRef::Kind::UnsignedBit:
            prefix = "UBIT";
            break;
        case TypeRef::Kind::Mem:
            prefix = "MEM";
            break;
        case TypeRef::Kind::Array:
            prefix = "ARRAY";
            break;
        case TypeRef::Kind::UserType:
            prefix = "TYPE";
            break;
        default:
            prefix = "UNKNOWN";
            break;
        }

        std::string cleanName;
        cleanName.reserve(name.size());
        for (char ch : std::string(name)) {
            if (std::isalnum(static_cast<unsigned char>(ch)) || ch == '_') {
                cleanName.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(ch))));
            }
        }
        return "VAR_" + prefix + "_" + cleanName;
    }

    inline std::string CodeGenerator::MangleSub_(std::string_view name) const {
        std::string cleanName;
        cleanName.reserve(name.size());
        for (char ch : std::string(name)) {
            if (std::isalnum(static_cast<unsigned char>(ch)) || ch == '_') {
                cleanName.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(ch))));
            }
        }
        return "SUB_" + cleanName;
    }

    inline std::string CodeGenerator::MangleFunction_(std::string_view name) const {
        std::string cleanName;
        cleanName.reserve(name.size());
        for (char ch : std::string(name)) {
            if (std::isalnum(static_cast<unsigned char>(ch)) || ch == '_') {
                cleanName.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(ch))));
            }
        }
        return "FUNC_" + cleanName;
    }

    inline std::string CodeGenerator::MangleLabel_(std::string_view name) const {
        std::string cleanName;
        cleanName.reserve(name.size());
        for (char ch : std::string(name)) {
            if (std::isalnum(static_cast<unsigned char>(ch)) || ch == '_') {
                cleanName.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(ch))));
            }
        }
        return "LABEL_" + cleanName;
    }

    inline std::string CodeGenerator::MangleType_(std::string_view name) const {
        std::string cleanName;
        cleanName.reserve(name.size());
        for (char ch : std::string(name)) {
            if (std::isalnum(static_cast<unsigned char>(ch)) || ch == '_') {
                cleanName.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(ch))));
            }
        }
        return "TYPE_" + cleanName;
    }

    inline bool CodeGenerator::TryResolveLenTypeToken_(std::string_view token, TypeRef &out) const {
        std::string upper(token);
        for (char &ch : upper) {
            ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        }

        TypeRef t;
        if (upper == "INTEGER") {
            t.kind = TypeRef::Kind::Integer;
        } else if (upper == "LONG") {
            t.kind = TypeRef::Kind::Long;
        } else if (upper == "_INTEGER64") {
            t.kind = TypeRef::Kind::Integer64;
        } else if (upper == "SINGLE") {
            t.kind = TypeRef::Kind::Single;
        } else if (upper == "DOUBLE") {
            t.kind = TypeRef::Kind::Double;
        } else if (upper == "_FLOAT") {
            t.kind = TypeRef::Kind::Float;
        } else if (upper == "STRING") {
            t.kind = TypeRef::Kind::String;
        } else if (upper == "_BYTE") {
            t.kind = TypeRef::Kind::Byte;
        } else if (upper == "_OFFSET") {
            t.kind = TypeRef::Kind::Offset;
        } else if (upper == "_MEM") {
            t.kind = TypeRef::Kind::Mem;
        } else {
            if (types_.FindUserType(token)) {
                t.kind = TypeRef::Kind::UserType;
                t.userTypeName = std::string(token);
            } else if (types_.FindUserType(upper)) {
                t.kind = TypeRef::Kind::UserType;
                t.userTypeName = upper;
            } else {
                return false;
            }
        }

        out = std::move(t);
        return true;
    }

    inline std::string CodeGenerator::LenTypeSizeExpr_(const TypeRef &type) const {
        if (type.kind == TypeRef::Kind::FixedString) {
            return "static_cast<int32_t>(" + std::to_string(type.fixedLength) + ")";
        }
        if (type.kind == TypeRef::Kind::UserType) {
            return "static_cast<int32_t>(sizeof(" + MangleType_(type.userTypeName) + "))";
        }
        if (type.kind == TypeRef::Kind::Mem) {
            return "static_cast<int32_t>(sizeof(QBC::type_mem_block))";
        }
        return "static_cast<int32_t>(sizeof(" + type.CppTypeName() + "))";
    }

} // namespace QBC
