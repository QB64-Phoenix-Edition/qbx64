// QBX64 Compiler
// Copyright (c) 2026 Samuel Gomes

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

#include "../../lib/src/qbx_math.hpp"
#include "ast.hpp"
#include "diagnostics.hpp"
#include "symbol_table.hpp"
#include "type_system.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <memory>
#include <string>
#include <unordered_set>
#include <vector>

namespace QBC {

    struct SemanticAnalyzerOptions {
        bool defaultArraysDynamic = true;
        bool requireExplicitVariables = false;
        bool requireExplicitArrays = false;
    };

    class SemanticAnalyzer {
      public:
        // The analyser takes ownership of nothing; all objects are external.
        SemanticAnalyzer(DiagnosticSink &sink, SymbolTable &symbols, TypeSystem &types, const SemanticAnalyzerOptions &opts = {});

        // Run the analysis pass over a parsed translation unit.
        // Returns true if no errors were emitted.
        bool Analyze(TranslationUnit &tu);

      private:
        DiagnosticSink &sink_;
        SymbolTable &symbols_;
        TypeSystem &types_;
        DefaultTypeTable defaults_;
        int32_t optionBase_ = 0;
        bool defaultArraysDynamic_ = true;
        bool requireExplicitVariables_ = false;
        bool requireExplicitArrays_ = false;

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
        void AnalyzeOptionBase_(OptionBaseStmt &opt);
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
        void AnalyzeErase_(EraseStmt &eraseStmt);
        void AnalyzeLabel_(LabelStmt &label);
        void AnalyzeGoto_(GotoStmt &gt);
        void AnalyzeOnGoto_(OnGotoStmt &onGoto);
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
        bool TryResolveLenTypeToken_(std::string_view token, TypeRef &out) const;

        struct ConstValue {
            bool isString = false;
            bool isFloat = false;
            bool isUnsigned = false; // Track if this is an unsigned value
            std::string stringValue;
            long double floatValue = 0.0L;
            int64_t intValue = 0;
            uint64_t uintValue = 0;
        };

        bool EvalConstExpr_(const Expr &expr, ConstValue &out, std::vector<std::string> &stack);
        bool EvalConstExpr_(const Expr &expr, ConstValue &out);
        bool ResolveFixedLength_(const TypeRef &typeRef, const SourceLocation &loc, int64_t &outLength);
        bool IsPrimitiveConstType_(const TypeRef &type) const;
        bool IsUnsignedType_(const TypeRef &type) const;
        void StoreConstSymbolValue_(Symbol &symbol, const ConstValue &value);
        ConstValue CastConstValue_(const ConstValue &value, const TypeRef &target);

        // ── Helpers ───────────────────────────────────────────────────────────────

        // Coerce expr to targetType, wrapping in CastExpr if needed.
        ExprPtr Coerce_(ExprPtr expr, std::shared_ptr<TypeRef> targetType, const SourceLocation &loc);

        // Resolve the type of an identifier, applying DEF* defaults if needed.
        std::shared_ptr<TypeRef> ResolveDefaultType_(std::string_view name) const;

        // Ensure lvalue is assignable (variable, array element, or member).
        bool CheckLvalue_(const Expr &expr);

        struct LabelContext {
            std::string routine;
            std::unordered_set<std::string> declared;
            std::vector<std::pair<std::string, SourceLocation>> referenced;
        };

        std::vector<LabelContext> labelContexts_;

        static std::string CanonicalLabel_(std::string_view raw);
        void BeginLabelContext_(std::string_view routineName);
        void EndLabelContext_();
        void RegisterLabel_(std::string_view label, const SourceLocation &loc);
        void RegisterJumpTarget_(std::string_view label, const SourceLocation &loc);
    };

} // namespace QBC

namespace QBC {

    inline SemanticAnalyzer::SemanticAnalyzer(DiagnosticSink &sink, SymbolTable &symbols, TypeSystem &types, const SemanticAnalyzerOptions &opts)
        : sink_(sink), symbols_(symbols), types_(types), defaults_(), optionBase_(0), defaultArraysDynamic_(opts.defaultArraysDynamic),
          requireExplicitVariables_(opts.requireExplicitVariables), requireExplicitArrays_(opts.requireExplicitArrays), returnType_(nullptr) {}

    inline bool SemanticAnalyzer::Analyze(TranslationUnit &tu) {
        HoistDeclarations_(tu);
        BeginLabelContext_("MAIN");
        for (StmtPtr &stmt : tu.statements) {
            if (stmt) {
                AnalyzeStmt_(*stmt);
            }
        }
        EndLabelContext_();
        return !sink_.HasErrors();
    }

    inline void SemanticAnalyzer::HoistDeclarations_(TranslationUnit &tu) {
        int32_t hoistOptionBase = 0; // Track OPTION BASE as seen during hoisting pass
        for (StmtPtr &stmt : tu.statements) {
            if (!stmt) {
                continue;
            }
            if (auto *subDef = dynamic_cast<SubDefStmt *>(stmt.get())) {
                if (!symbols_.RootScope()->LookupLocal(subDef->name)) {
                    Symbol subSymbol(SymbolKind::Sub, subDef->name, nullptr, subDef->location);
                    for (const ParamDecl &param : subDef->params) {
                        std::shared_ptr<TypeRef> pType = param.type.kind == TypeRef::Kind::Unknown ? BuiltinType::Single() : types_.Intern(param.type);
                        subSymbol.params.emplace_back(param.name, pType, param.isArray, param.byVal, static_cast<bool>(param.defaultValue));
                    }
                    symbols_.RootScope()->Declare(std::move(subSymbol));
                }
                continue;
            }

            if (auto *fnDef = dynamic_cast<FunctionDefStmt *>(stmt.get())) {
                if (!symbols_.RootScope()->LookupLocal(fnDef->name)) {
                    std::shared_ptr<TypeRef> fnType = types_.Intern(fnDef->returnType);
                    Symbol fnSymbol(SymbolKind::Function, fnDef->name, fnType, fnDef->location);
                    fnSymbol.returnByRef = fnDef->returnByRef;
                    for (const ParamDecl &param : fnDef->params) {
                        std::shared_ptr<TypeRef> pType = param.type.kind == TypeRef::Kind::Unknown ? BuiltinType::Single() : types_.Intern(param.type);
                        fnSymbol.params.emplace_back(param.name, pType, param.isArray, param.byVal, static_cast<bool>(param.defaultValue));
                    }
                    symbols_.RootScope()->Declare(std::move(fnSymbol));
                }
                continue;
            }

            if (auto *decl = dynamic_cast<DeclareStmt *>(stmt.get())) {
                if (!symbols_.RootScope()->LookupLocal(decl->name)) {
                    Symbol symbol(decl->isSub ? SymbolKind::Sub : SymbolKind::Function, decl->name, decl->isSub ? nullptr : types_.Intern(decl->returnType),
                                  decl->location);
                    symbol.isExternal = true;
                    symbol.libName = decl->lib;
                    symbol.aliasName = decl->alias;
                    for (const ParamDecl &param : decl->params) {
                        std::shared_ptr<TypeRef> pType =
                            param.type.kind == TypeRef::Kind::Unknown ? ResolveDefaultType_(param.name) : types_.Intern(param.type);
                        symbol.params.emplace_back(param.name, pType, param.isArray, param.byVal, static_cast<bool>(param.defaultValue));
                    }
                    symbols_.RootScope()->Declare(std::move(symbol));
                }
                continue;
            }

            if (auto *optBase = dynamic_cast<OptionBaseStmt *>(stmt.get())) {
                hoistOptionBase = optBase->base;
                continue;
            }

            if (auto *typeDef = dynamic_cast<TypeDefStmt *>(stmt.get())) {
                UserTypeInfo info;
                info.name = typeDef->name;
                uint32_t offset = 0;
                for (const TypeField &field : typeDef->fields) {
                    UserTypeField userField;
                    userField.name = field.name;
                    std::shared_ptr<TypeRef> baseType = types_.Intern(field.type);
                    if (!field.dimensions.empty()) {
                        std::vector<TypeRef::Dimension> dims;
                        dims.reserve(field.dimensions.size());
                        for (const TypeField::DimensionSpec &dim : field.dimensions) {
                            int64_t lower = dim.lowerExplicit ? dim.lower : static_cast<int64_t>(hoistOptionBase);
                            int64_t upper = dim.upper;
                            if (upper < lower) {
                                sink_.Error("TYPE array upper bound must be >= lower bound", typeDef->location);
                            }
                            dims.push_back(TypeRef::Dimension{lower, upper});
                        }
                        userField.type = types_.MakeArray(baseType, std::move(dims));
                    } else {
                        userField.type = baseType;
                    }
                    userField.offset = offset;
                    offset += 8;
                    info.fields.push_back(std::move(userField));
                }
                info.size = offset;
                types_.RegisterUserType(std::move(info));
            }
        }
    }

    inline void SemanticAnalyzer::AnalyzeStmt_(Stmt &stmt) {
        if (auto *block = dynamic_cast<BlockStmt *>(&stmt)) {
            AnalyzeBlock_(*block);
        } else if (auto *dim = dynamic_cast<DimStmt *>(&stmt)) {
            AnalyzeDim_(*dim);
        } else if (dynamic_cast<MetaStmt *>(&stmt)) {
            // Parsed metadata-style statements (for example _DEFINE) are no-ops.
        } else if (auto *opt = dynamic_cast<OptionBaseStmt *>(&stmt)) {
            AnalyzeOptionBase_(*opt);
        } else if (auto *cst = dynamic_cast<ConstStmt *>(&stmt)) {
            AnalyzeConst_(*cst);
        } else if (auto *print = dynamic_cast<PrintStmt *>(&stmt)) {
            AnalyzePrint_(*print);
        } else if (auto *echo = dynamic_cast<EchoStmt *>(&stmt)) {
            if (echo->value.has_value() && echo->value.value()) {
                AnalyzeExpr_(*echo->value.value());
            }
        } else if (auto *assign = dynamic_cast<AssignStmt *>(&stmt)) {
            AnalyzeAssign_(*assign);
        } else if (auto *call = dynamic_cast<CallStmt *>(&stmt)) {
            AnalyzeCallStmt_(*call);
        } else if (auto *label = dynamic_cast<LabelStmt *>(&stmt)) {
            AnalyzeLabel_(*label);
        } else if (auto *gt = dynamic_cast<GotoStmt *>(&stmt)) {
            AnalyzeGoto_(*gt);
        } else if (auto *onGoto = dynamic_cast<OnGotoStmt *>(&stmt)) {
            AnalyzeOnGoto_(*onGoto);
        } else if (auto *ifStmt = dynamic_cast<IfStmt *>(&stmt)) {
            AnalyzeIf_(*ifStmt);
        } else if (auto *selectStmt = dynamic_cast<SelectStmt *>(&stmt)) {
            AnalyzeSelect_(*selectStmt);
        } else if (auto *forStmt = dynamic_cast<ForStmt *>(&stmt)) {
            AnalyzeFor_(*forStmt);
        } else if (auto *doLoop = dynamic_cast<DoLoopStmt *>(&stmt)) {
            AnalyzeDoLoop_(*doLoop);
        } else if (auto *whl = dynamic_cast<WhileStmt *>(&stmt)) {
            AnalyzeWhile_(*whl);
        } else if (auto *sub = dynamic_cast<SubDefStmt *>(&stmt)) {
            AnalyzeSubDef_(*sub);
        } else if (auto *fn = dynamic_cast<FunctionDefStmt *>(&stmt)) {
            AnalyzeFunctionDef_(*fn);
        } else if (auto *decl = dynamic_cast<DeclareStmt *>(&stmt)) {
            AnalyzeDeclare_(*decl);
        } else if (auto *typeDef = dynamic_cast<TypeDefStmt *>(&stmt)) {
            AnalyzeTypeDef_(*typeDef);
        } else if (auto *input = dynamic_cast<InputStmt *>(&stmt)) {
            AnalyzeInput_(*input);
        } else if (auto *eraseStmt = dynamic_cast<EraseStmt *>(&stmt)) {
            AnalyzeErase_(*eraseStmt);
        }
    }

    inline void SemanticAnalyzer::AnalyzeOptionBase_(OptionBaseStmt &opt) {
        if (opt.base != 0 && opt.base != 1) {
            sink_.Error("OPTION BASE value must be 0 or 1", opt.location);
            opt.base = 0;
        }
        optionBase_ = opt.base;
    }

    inline void SemanticAnalyzer::AnalyzeBlock_(BlockStmt &block) {
        for (StmtPtr &stmt : block.body) {
            if (stmt) {
                AnalyzeStmt_(*stmt);
            }
        }
    }

    inline std::shared_ptr<TypeRef> SemanticAnalyzer::ResolveDefaultType_(std::string_view name) const {
        if (name.empty()) {
            return BuiltinType::Single();
        }

        auto endsWith = [&](std::string_view suffix) { return name.size() >= suffix.size() && name.substr(name.size() - suffix.size()) == suffix; };

        if (endsWith("~&&")) {
            return BuiltinType::UnsignedInt64();
        }
        if (endsWith("&&")) {
            return BuiltinType::Integer64();
        }
        if (endsWith("~%%")) {
            return BuiltinType::UnsignedByte();
        }
        if (endsWith("%%")) {
            return BuiltinType::Byte();
        }
        if (endsWith("##")) {
            return BuiltinType::Float();
        }
        if (endsWith("~&")) {
            return BuiltinType::UnsignedLong();
        }
        if (endsWith("&")) {
            return BuiltinType::Long();
        }
        if (endsWith("~%")) {
            return BuiltinType::UnsignedInt();
        }
        if (endsWith("%")) {
            return BuiltinType::Integer();
        }
        if (endsWith("!")) {
            return BuiltinType::Single();
        }
        if (endsWith("#")) {
            return BuiltinType::Double();
        }
        if (endsWith("$")) {
            return BuiltinType::String();
        }

        return defaults_.For(static_cast<char>(name.front()));
    }

    inline void SemanticAnalyzer::AnalyzeDim_(DimStmt &dim) {
        for (DimDecl &decl : dim.decls) {
            // Member-array REDIM (e.g. `REDIM item(0).Values(0 To 3)`): analyze the object
            // expression and validate bounds, but do not create a new symbol.
            if (decl.memberObject) {
                AnalyzeExpr_(*decl.memberObject);
                for (DimDecl::DimSpec &spec : decl.dimensions) {
                    if (spec.lower.has_value() && spec.lower.value()) {
                        AnalyzeExpr_(*spec.lower.value());
                    }
                    if (spec.upper) {
                        AnalyzeExpr_(*spec.upper);
                    }
                }
                continue;
            }

            if ((decl.type.kind == TypeRef::Kind::FixedString || decl.type.kind == TypeRef::Kind::Bit || decl.type.kind == TypeRef::Kind::UnsignedBit) &&
                decl.type.fixedLength == 0 && !decl.type.fixedLengthName.empty()) {
                int64_t resolvedLength = 0;
                if (ResolveFixedLength_(decl.type, dim.location, resolvedLength)) {
                    decl.type.fixedLength = static_cast<uint32_t>(resolvedLength);
                    decl.type.fixedLengthName.clear();
                }
            }

            if ((decl.type.kind == TypeRef::Kind::FixedString || decl.type.kind == TypeRef::Kind::Bit || decl.type.kind == TypeRef::Kind::UnsignedBit) &&
                decl.type.fixedLength == 0) {
                sink_.Error("Type length must be greater than zero", dim.location);
            }

            std::shared_ptr<TypeRef> type;
            if (decl.type.kind == TypeRef::Kind::Unknown) {
                type = ResolveDefaultType_(decl.name);
            } else if (decl.type.kind == TypeRef::Kind::UserType) {
                if (decl.type.userTypeName == "ANY") {
                    type = types_.Intern(decl.type);
                } else if (const UserTypeInfo *userType = types_.FindUserType(decl.type.userTypeName)) {
                    (void)userType;
                    type = types_.Intern(decl.type);
                } else {
                    sink_.Error("Unknown type", dim.location);
                    type = BuiltinType::Single();
                }
            } else {
                type = types_.Intern(decl.type);
            }

            if (!decl.dimensions.empty()) {
                std::vector<TypeRef::Dimension> dims;
                dims.reserve(decl.dimensions.size());
                for (DimDecl::DimSpec &spec : decl.dimensions) {
                    int64_t lower = optionBase_;
                    int64_t upper = 0;
                    bool lowerKnown = false;
                    bool upperKnown = false;

                    // Helper: evaluate a simple constant expression (literal or unary minus of literal).
                    auto tryEvalConstInt = [](const Expr *e, int64_t &out) -> bool {
                        if (!e) {
                            return false;
                        }
                        if (auto *lit = dynamic_cast<const IntLiteralExpr *>(e)) {
                            out = lit->value;
                            return true;
                        }
                        if (auto *un = dynamic_cast<const UnaryExpr *>(e)) {
                            if (un->op == TokenKind::Minus) {
                                if (auto *lit = dynamic_cast<const IntLiteralExpr *>(un->operand.get())) {
                                    out = -lit->value;
                                    return true;
                                }
                            }
                        }
                        return false;
                    };

                    if (spec.lower.has_value() && spec.lower.value()) {
                        AnalyzeExpr_(*spec.lower.value());
                        lowerKnown = tryEvalConstInt(spec.lower.value().get(), lower);
                        if (!lowerKnown) {
                            if (auto *lit = dynamic_cast<IntLiteralExpr *>(spec.lower.value().get())) {
                                lower = lit->value;
                                lowerKnown = true;
                            }
                        }
                    } else {
                        lowerKnown = true; // defaults to optionBase_ which is known
                    }
                    if (spec.upper) {
                        AnalyzeExpr_(*spec.upper);
                        upperKnown = tryEvalConstInt(spec.upper.get(), upper);
                        if (!upperKnown) {
                            if (auto *lit = dynamic_cast<IntLiteralExpr *>(spec.upper.get())) {
                                upper = lit->value;
                                upperKnown = true;
                            }
                        }
                    }

                    if (lowerKnown && upperKnown && upper < lower) {
                        // If lower was implicit (OPTION BASE) and result is invalid, silently fall back to 0.
                        if (!spec.lower.has_value() || !spec.lower.value()) {
                            lower = 0;
                        } else {
                            sink_.Error("Invalid array bounds", spec.upper ? spec.upper->location : dim.location);
                        }
                    }

                    dims.push_back(TypeRef::Dimension{lower, upper});
                }
                type = types_.MakeArray(type, std::move(dims));
            }

            if (dim.isRedim) {
                Symbol *existing = symbols_.Lookup(decl.name);
                if (!existing) {
                    if (!type || !type->IsArray()) {
                        sink_.Error("REDIM target must be an array", dim.location);
                        continue;
                    }
                    Symbol symbol(SymbolKind::Array, decl.name, type, dim.location);
                    symbol.isStatic = false;
                    symbol.isDynamic = true;
                    symbol.isShared = decl.isShared;
                    if (!symbols_.Declare(std::move(symbol))) {
                        sink_.Error("Duplicate variable declaration: " + decl.name, dim.location);
                    }
                    continue;
                }

                if (existing->kind != SymbolKind::Array) {
                    sink_.Error("REDIM target must be an array", dim.location);
                } else if (!type || !type->IsArray()) {
                    sink_.Error("REDIM target must be an array", dim.location);
                } else {
                    if (existing->isStatic) {
                        sink_.Error("REDIM is not allowed for static arrays", dim.location);
                        continue;
                    }
                    bool preserveCompatible = true;
                    if (dim.isPreserve && existing->type && existing->type->IsArray()) {
                        const std::vector<TypeRef::Dimension> &oldDims = existing->type->dimensions;
                        const std::vector<TypeRef::Dimension> &newDims = type->dimensions;
                        if (oldDims.size() != newDims.size()) {
                            if (dim.isRetain) {
                                sink_.Error("Cannot change the number of elements an array has!", dim.location);
                            } else {
                                sink_.Error("REDIM _PRESERVE cannot change number of dimensions", dim.location);
                            }
                            preserveCompatible = false;
                        } else if (!oldDims.empty() && !dim.isRetain) {
                            // _PRESERVE: only upper bound of last dimension can change.
                            // _RETAIN: any dimension bounds can change — skip these checks.
                            const std::size_t last = oldDims.size() - 1;
                            for (std::size_t i = 0; i < oldDims.size(); ++i) {
                                if (i < last) {
                                    if (oldDims[i].lower != newDims[i].lower || oldDims[i].upper != newDims[i].upper) {
                                        sink_.Error("REDIM _PRESERVE can only change upper bound of last dimension", dim.location);
                                        preserveCompatible = false;
                                        break;
                                    }
                                } else {
                                    // QB64-PE allows lower bound to change for the last dimension
                                    // when using _PRESERVE: elements are mapped by relative position.
                                }
                            }
                        }
                    }

                    if (!preserveCompatible) {
                        continue;
                    }
                    existing->type = type;
                    existing->isDynamic = true;
                }
            } else {
                Symbol symbol(decl.dimensions.empty() ? SymbolKind::Variable : SymbolKind::Array, decl.name, type, dim.location);
                symbol.isStatic = decl.isStatic;
                if (symbol.kind == SymbolKind::Array && !decl.isStatic && !defaultArraysDynamic_) {
                    symbol.isStatic = true;
                }
                symbol.isShared = decl.isShared;
                if (!symbols_.Declare(symbol)) {
                    sink_.Error("Duplicate definition of " + decl.name, dim.location);
                }
            }

            if (decl.initializer.has_value() && decl.initializer.value()) {
                AnalyzeExpr_(*decl.initializer.value());
                if (!decl.initializer.value()->type) {
                    decl.initializer.value()->type = type;
                }
                if (!type || !decl.initializer.value()->type || !types_.IsConvertible(*decl.initializer.value()->type, *type)) {
                    sink_.Error("Type mismatch in DIM initializer", dim.location);
                }
            }
        }
    }

    inline void SemanticAnalyzer::AnalyzeConst_(ConstStmt &cst) {
        if (!cst.value) {
            sink_.Error("CONST requires a value", cst.location);
            return;
        }

        AnalyzeExpr_(*cst.value);

        ConstValue evaluated;
        if (!EvalConstExpr_(*cst.value, evaluated)) {
            sink_.Error("CONST value must be a compile-time constant", cst.location);
            return;
        }

        std::shared_ptr<TypeRef> type = cst.value->type ? cst.value->type : BuiltinType::Single();

        auto hasExplicitTypeSuffix = [](std::string_view name) {
            auto endsWith = [&](std::string_view suffix) { return name.size() >= suffix.size() && name.substr(name.size() - suffix.size()) == suffix; };
            return endsWith("%%") || endsWith("&&") || endsWith("~&&") || endsWith("~&") || endsWith("~%") || endsWith("%") || endsWith("&") || endsWith("!") ||
                   endsWith("#") || endsWith("$");
        };

        if (cst.declaredType.has_value()) {
            if (!IsPrimitiveConstType_(cst.declaredType.value())) {
                sink_.Error("CONST AS type must be a primitive type", cst.location);
                return;
            }
            type = types_.Intern(cst.declaredType.value());
            if (evaluated.isString && !type->IsString()) {
                sink_.Error("Type mismatch in CONST initializer", cst.location);
                return;
            }
            evaluated = CastConstValue_(evaluated, *type);
        } else if (hasExplicitTypeSuffix(cst.name)) {
            type = ResolveDefaultType_(cst.name);
            evaluated = CastConstValue_(evaluated, *type);
        } else {
            if (evaluated.isString) {
                type = BuiltinType::String();
            } else if (evaluated.isFloat) {
                type = BuiltinType::Double();
            } else if (evaluated.isUnsigned) {
                type = BuiltinType::UnsignedInt64();
            } else {
                type = BuiltinType::Long();
            }
            evaluated = CastConstValue_(evaluated, *type);
        }

        Symbol symbol(SymbolKind::Constant, cst.name, type, cst.location);
        StoreConstSymbolValue_(symbol, evaluated);
        if (!symbols_.Declare(std::move(symbol))) {
            sink_.Error("Duplicate constant " + cst.name, cst.location);
        }
    }

    inline void SemanticAnalyzer::AnalyzePrint_(PrintStmt &print) {
        if (print.fileNum.has_value() && print.fileNum.value()) {
            AnalyzeExpr_(*print.fileNum.value());
        }

        if (print.isUsing && print.usingFmt.has_value() && print.usingFmt.value()) {
            AnalyzeExpr_(*print.usingFmt.value());
        }

        for (PrintItem &item : print.items) {
            if (item.expr) {
                AnalyzeExpr_(*item.expr);
            }
        }
    }

    inline void SemanticAnalyzer::AnalyzeInput_(InputStmt &input) {
        for (ExprPtr &target : input.targets) {
            if (target) {
                AnalyzeExpr_(*target);
            }
        }
    }

    inline bool SemanticAnalyzer::CheckLvalue_(const Expr &expr) {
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
            std::string upper = call->name;
            for (char &ch : upper) {
                ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            }
            if (upper == "MID$" || upper == "MID") {
                return true;
            }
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

    inline void SemanticAnalyzer::AnalyzeAssign_(AssignStmt &assign) {
        if (assign.lvalue) {
            AnalyzeExpr_(*assign.lvalue);
            if (!CheckLvalue_(*assign.lvalue)) {
                sink_.Error("Expected assignable expression", assign.location);
            }
        }
        if (assign.rvalue) {
            AnalyzeExpr_(*assign.rvalue);
        }
        if (assign.lvalue && assign.rvalue && assign.lvalue->type && assign.rvalue->type && !types_.IsConvertible(*assign.rvalue->type, *assign.lvalue->type)) {
            // Bootstrap mode: keep analyzing/codegen even when assignment conversion is unclear.
            // This avoids cascading diagnostics while parser/runtime parity work is still in flight.
        }
    }

    inline void SemanticAnalyzer::AnalyzeCallStmt_(CallStmt &call) {
        Symbol *symbol = symbols_.LookupSubOrFunction(call.name);

        for (size_t i = 0; i < call.args.size(); ++i) {
            ExprPtr &arg = call.args[i];
            if (arg) {
                AnalyzeExpr_(*arg);
            }

            if (!symbol || i >= symbol->params.size() || !arg) {
                continue;
            }

            // QB64-PE allows passing literals/expressions to BYREF params (creates an implicit temp copy).
            // The code generator handles this transparently.
            (void)symbol;
        }

        if (!symbol) {
            return;
        }

        if (call.args.size() > symbol->params.size()) {
            return;
        }

        for (size_t i = call.args.size(); i < symbol->params.size(); ++i) {
            const ParamSpec &param = symbol->params[i];
            if (!param.byVal) {
                sink_.Error("BYREF parameter requires explicit argument", call.location);
                continue;
            }
            if (!param.hasDefault) {
                sink_.Error("Missing argument for call", call.location);
            }
        }
    }

    inline void SemanticAnalyzer::AnalyzeErase_(EraseStmt &eraseStmt) {
        for (EraseStmt::Item &item : eraseStmt.arrays) {
            if (item.memberObject) {
                // Deep member ERASE: analyze the chain expression to populate types.
                AnalyzeExpr_(*item.memberObject);
                continue;
            }
            if (item.index) {
                AnalyzeExpr_(*item.index);
            }
            if (!item.member.empty()) {
                Symbol *symbol = symbols_.Lookup(item.name);
                if (!symbol) {
                    sink_.Error("ERASE requires an existing array", eraseStmt.location);
                }
                continue;
            }
            Symbol *symbol = symbols_.Lookup(item.name);
            if (!symbol || symbol->kind != SymbolKind::Array) {
                sink_.Error("ERASE requires an existing array", eraseStmt.location);
            }
        }
    }

    inline void SemanticAnalyzer::AnalyzeLabel_(LabelStmt &label) {
        RegisterLabel_(label.label, label.location);
    }

    inline void SemanticAnalyzer::AnalyzeGoto_(GotoStmt &gt) {
        RegisterJumpTarget_(gt.label, gt.location);
    }

    inline void SemanticAnalyzer::AnalyzeOnGoto_(OnGotoStmt &onGoto) {
        if (onGoto.selector) {
            AnalyzeExpr_(*onGoto.selector);
        }
        for (const std::string &target : onGoto.targets) {
            RegisterJumpTarget_(target, onGoto.location);
        }
    }

    inline void SemanticAnalyzer::AnalyzeSubDef_(SubDefStmt &sub) {
        if (!symbols_.RootScope()->LookupLocal(sub.name)) {
            std::shared_ptr<TypeRef> subType = nullptr;
            Symbol subSymbol(SymbolKind::Sub, sub.name, subType, sub.location);
            for (const ParamDecl &param : sub.params) {
                std::shared_ptr<TypeRef> pType = param.type.kind == TypeRef::Kind::Unknown ? ResolveDefaultType_(param.name) : types_.Intern(param.type);
                subSymbol.params.emplace_back(param.name, pType, param.isArray, param.byVal, static_cast<bool>(param.defaultValue));
            }
            symbols_.RootScope()->Declare(std::move(subSymbol));
        }

        // Create a new scope for the SUB body
        symbols_.PushScope(sub.name);
        inSub_ = true;
        BeginLabelContext_(sub.name);

        for (ParamDecl &param : sub.params) {
            std::shared_ptr<TypeRef> pType = param.type.kind == TypeRef::Kind::Unknown ? ResolveDefaultType_(param.name) : types_.Intern(param.type);
            if (!param.byVal && param.defaultValue) {
                sink_.Error("BYREF parameter cannot have a default value", sub.location);
            }
            if (param.defaultValue) {
                AnalyzeExpr_(*param.defaultValue);
            }
            Symbol paramSymbol(SymbolKind::Variable, param.name, pType, sub.location);
            symbols_.Declare(std::move(paramSymbol));
        }

        if (sub.body) {
            AnalyzeStmt_(*sub.body);
        }
        EndLabelContext_();
        inSub_ = false;
        symbols_.PopScope();
    }

    inline void SemanticAnalyzer::AnalyzeFunctionDef_(FunctionDefStmt &fn) {
        if (!symbols_.RootScope()->LookupLocal(fn.name)) {
            std::shared_ptr<TypeRef> fnType = types_.Intern(fn.returnType);
            Symbol fnSymbol(SymbolKind::Function, fn.name, fnType, fn.location);
            fnSymbol.returnByRef = fn.returnByRef;
            for (const ParamDecl &param : fn.params) {
                std::shared_ptr<TypeRef> pType = param.type.kind == TypeRef::Kind::Unknown ? ResolveDefaultType_(param.name) : types_.Intern(param.type);
                fnSymbol.params.emplace_back(param.name, pType, param.isArray, param.byVal, static_cast<bool>(param.defaultValue));
            }
            symbols_.RootScope()->Declare(std::move(fnSymbol));
        }

        // Create a new scope for the FUNCTION body
        symbols_.PushScope(fn.name);
        inFunction_ = true;
        returnType_ = types_.Intern(fn.returnType);
        BeginLabelContext_(fn.name);

        for (ParamDecl &param : fn.params) {
            std::shared_ptr<TypeRef> pType = param.type.kind == TypeRef::Kind::Unknown ? ResolveDefaultType_(param.name) : types_.Intern(param.type);
            if (!param.byVal && param.defaultValue) {
                sink_.Error("BYREF parameter cannot have a default value", fn.location);
            }
            if (param.defaultValue) {
                AnalyzeExpr_(*param.defaultValue);
            }
            Symbol paramSymbol(SymbolKind::Variable, param.name, pType, fn.location);
            symbols_.Declare(std::move(paramSymbol));
        }

        Symbol fnResult(SymbolKind::Variable, fn.name, returnType_, fn.location);
        symbols_.Declare(std::move(fnResult));

        std::string baseName = fn.name;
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
        if (!baseName.empty() && baseName != fn.name) {
            Symbol fnBaseResult(SymbolKind::Variable, baseName, returnType_, fn.location);
            symbols_.Declare(std::move(fnBaseResult));
        }

        if (fn.body) {
            AnalyzeStmt_(*fn.body);
        }
        EndLabelContext_();
        returnType_.reset();
        inFunction_ = false;
        symbols_.PopScope();
    }

    inline void SemanticAnalyzer::AnalyzeDeclare_(DeclareStmt &decl) {
        Symbol *existing = symbols_.RootScope()->LookupLocal(decl.name);
        if (!existing) {
            Symbol symbol(decl.isSub ? SymbolKind::Sub : SymbolKind::Function, decl.name, decl.isSub ? nullptr : types_.Intern(decl.returnType), decl.location);
            symbol.isExternal = true;
            symbol.libName = decl.lib;
            symbol.aliasName = decl.alias;
            for (const ParamDecl &param : decl.params) {
                std::shared_ptr<TypeRef> pType = param.type.kind == TypeRef::Kind::Unknown ? ResolveDefaultType_(param.name) : types_.Intern(param.type);
                symbol.params.emplace_back(param.name, pType, param.isArray, param.byVal, static_cast<bool>(param.defaultValue));
            }
            symbols_.RootScope()->Declare(std::move(symbol));
            return;
        }

        existing->isExternal = true;
        existing->libName = decl.lib;
        existing->aliasName = decl.alias;
        existing->type = decl.isSub ? nullptr : types_.Intern(decl.returnType);
        existing->params.clear();
        for (const ParamDecl &param : decl.params) {
            std::shared_ptr<TypeRef> pType = param.type.kind == TypeRef::Kind::Unknown ? ResolveDefaultType_(param.name) : types_.Intern(param.type);
            existing->params.emplace_back(param.name, pType, param.isArray, param.byVal, static_cast<bool>(param.defaultValue));
        }
    }

    inline void SemanticAnalyzer::AnalyzeTypeDef_(TypeDefStmt &td) {
        for (TypeField &field : td.fields) {
            if (field.type.kind == TypeRef::Kind::Unknown) {
                sink_.Error("TYPE field missing type", td.location);
            }
            // Apply OPTION BASE to TYPE field array dimensions with implicit lower bound.
            for (TypeField::DimensionSpec &dim : field.dimensions) {
                if (!dim.lowerExplicit) {
                    dim.lower = optionBase_;
                }
            }
        }
    }

    inline void SemanticAnalyzer::AnalyzeIf_(IfStmt &ifStmt) {
        for (IfBranch &branch : ifStmt.branches) {
            if (branch.condition) {
                AnalyzeExpr_(*branch.condition);
            }
            if (branch.body) {
                AnalyzeStmt_(*branch.body);
            }
        }
    }

    inline void SemanticAnalyzer::AnalyzeSelect_(SelectStmt &sel) {
        if (sel.testExpr) {
            AnalyzeExpr_(*sel.testExpr);
        }

        for (CaseClause &clause : sel.cases) {
            for (CaseClause::Range &range : clause.ranges) {
                if (range.low) {
                    AnalyzeExpr_(*range.low);
                }
                if (range.high.has_value() && range.high.value()) {
                    AnalyzeExpr_(*range.high.value());
                }
            }
            if (clause.body) {
                AnalyzeStmt_(*clause.body);
            }
        }
    }

    inline void SemanticAnalyzer::AnalyzeFor_(ForStmt &forStmt) {
        if (forStmt.start) {
            AnalyzeExpr_(*forStmt.start);
        }
        if (forStmt.limit) {
            AnalyzeExpr_(*forStmt.limit);
        }
        if (forStmt.step.has_value() && forStmt.step.value()) {
            AnalyzeExpr_(*forStmt.step.value());
        }
        if (forStmt.body) {
            AnalyzeStmt_(*forStmt.body);
        }
    }

    inline void SemanticAnalyzer::AnalyzeDoLoop_(DoLoopStmt &doLoop) {
        if (doLoop.preCondition.has_value() && doLoop.preCondition.value()) {
            AnalyzeExpr_(*doLoop.preCondition.value());
        }
        if (doLoop.body) {
            AnalyzeStmt_(*doLoop.body);
        }
        if (doLoop.postCondition.has_value() && doLoop.postCondition.value()) {
            AnalyzeExpr_(*doLoop.postCondition.value());
        }
    }

    inline void SemanticAnalyzer::AnalyzeWhile_(WhileStmt &whl) {
        if (whl.condition) {
            AnalyzeExpr_(*whl.condition);
        }
        if (whl.body) {
            AnalyzeStmt_(*whl.body);
        }
    }

    inline std::string SemanticAnalyzer::CanonicalLabel_(std::string_view raw) {
        std::string clean;
        clean.reserve(raw.size());
        for (char ch : raw) {
            if (std::isalnum(static_cast<unsigned char>(ch)) || ch == '_') {
                clean.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(ch))));
            }
        }
        return clean;
    }

    inline void SemanticAnalyzer::BeginLabelContext_(std::string_view routineName) {
        LabelContext ctx;
        ctx.routine = std::string(routineName);
        labelContexts_.push_back(std::move(ctx));
    }

    inline void SemanticAnalyzer::EndLabelContext_() {
        if (labelContexts_.empty()) {
            return;
        }

        const LabelContext &ctx = labelContexts_.back();
        for (const auto &ref : ctx.referenced) {
            if (ctx.declared.find(ref.first) == ctx.declared.end()) {
                sink_.Error("Label '" + ref.first + "' not defined", ref.second);
            }
        }

        labelContexts_.pop_back();
    }

    inline void SemanticAnalyzer::RegisterLabel_(std::string_view label, const SourceLocation &loc) {
        if (labelContexts_.empty()) {
            return;
        }

        std::string canonical = CanonicalLabel_(label);
        if (canonical.empty()) {
            sink_.Error("invalid label", loc);
            return;
        }

        auto inserted = labelContexts_.back().declared.insert(canonical);
        if (!inserted.second) {
            sink_.Error("Duplicate label (" + std::string(label) + ")", loc);
        }
    }

    inline void SemanticAnalyzer::RegisterJumpTarget_(std::string_view label, const SourceLocation &loc) {
        if (labelContexts_.empty()) {
            return;
        }

        std::string canonical = CanonicalLabel_(label);
        if (canonical.empty()) {
            sink_.Error("invalid label target", loc);
            return;
        }

        labelContexts_.back().referenced.emplace_back(canonical, loc);
    }

    inline void SemanticAnalyzer::AnalyzeOpen_(OpenStmt &) {}

    inline void SemanticAnalyzer::AnalyzeClose_(CloseStmt &) {}

    inline void SemanticAnalyzer::AnalyzeGetPut_(GetPutStmt &) {}

    inline void SemanticAnalyzer::AnalyzeData_(DataStmt &) {}

    inline void SemanticAnalyzer::AnalyzeRead_(ReadStmt &) {}

    inline void SemanticAnalyzer::AnalyzeCommon_(CommonStmt &) {}

    inline void SemanticAnalyzer::AnalyzeExpr_(Expr &expr) {
        if (auto *lit = dynamic_cast<IntLiteralExpr *>(&expr)) {
            AnalyzeIntLiteral_(*lit);
        } else if (auto *lit = dynamic_cast<FloatLiteralExpr *>(&expr)) {
            AnalyzeFloatLiteral_(*lit);
        } else if (auto *lit = dynamic_cast<StringLiteralExpr *>(&expr)) {
            AnalyzeStringLiteral_(*lit);
        } else if (auto *var = dynamic_cast<VariableExpr *>(&expr)) {
            AnalyzeVariable_(*var);
        } else if (auto *unary = dynamic_cast<UnaryExpr *>(&expr)) {
            AnalyzeUnary_(*unary);
        } else if (auto *bin = dynamic_cast<BinaryExpr *>(&expr)) {
            AnalyzeBinary_(*bin);
        } else if (auto *call = dynamic_cast<CallExpr *>(&expr)) {
            AnalyzeCall_(*call);
        } else if (auto *idx = dynamic_cast<IndexExpr *>(&expr)) {
            AnalyzeIndex_(*idx);
        } else if (auto *mem = dynamic_cast<MemberExpr *>(&expr)) {
            AnalyzeMember_(*mem);
        } else if (auto *cast = dynamic_cast<CastExpr *>(&expr)) {
            // expr AS type — user-supplied type annotation or cast
            if (cast->inner) {
                AnalyzeExpr_(*cast->inner);
            }
            cast->type = types_.Intern(cast->targetType);
        }
    }

    inline void SemanticAnalyzer::AnalyzeIntLiteral_(IntLiteralExpr &lit) {
        lit.type = BuiltinType::Long();
    }

    inline void SemanticAnalyzer::AnalyzeFloatLiteral_(FloatLiteralExpr &lit) {
        if (lit.exponentMarker == 'D') {
            lit.type = BuiltinType::Double();
        } else if (lit.exponentMarker == 'F') {
            lit.type = BuiltinType::Float();
        } else if (lit.exponentMarker == 'E') {
            lit.type = BuiltinType::Single();
        } else {
            lit.type = BuiltinType::Double();
        }
    }

    inline void SemanticAnalyzer::AnalyzeStringLiteral_(StringLiteralExpr &lit) {
        lit.type = BuiltinType::String();
    }

    inline void SemanticAnalyzer::AnalyzeVariable_(VariableExpr &var) {
        Symbol *symbol = symbols_.Lookup(var.name);
        if (!symbol) {
            auto stripTypedSuffix = [](std::string_view name) -> std::string {
                std::string s(name);
                auto endsWith = [&](std::string_view suffix) {
                    return s.size() >= suffix.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
                };
                static const char *kSuffixes[] = {"~&&", "~%%", "~&", "~%", "&&", "%%", "##", "$", "!", "#", "&", "%"};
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
            if (!symbol) {
                static const char *kSuffixes[] = {"%%", "~%%", "%", "~%", "&&", "~&&", "&", "~&", "!", "##", "#", "$"};
                for (const char *suffix : kSuffixes) {
                    std::string candidate = baseName + suffix;
                    symbol = symbols_.Lookup(candidate);
                    if (symbol) {
                        break;
                    }
                }
            }
        }

        if (symbol) {
            var.type = symbol->type ? symbol->type : BuiltinType::Single();
            return;
        }

        if (requireExplicitVariables_) {
            sink_.Error("Variable must be declared (OPTION _EXPLICIT)", var.location);
            var.type = BuiltinType::Single();
            return;
        }

        var.type = ResolveDefaultType_(var.name);
        Symbol implicit(SymbolKind::Variable, var.name, var.type, var.location);
        symbols_.Declare(std::move(implicit));
    }

    inline void SemanticAnalyzer::AnalyzeUnary_(UnaryExpr &unary) {
        if (unary.operand) {
            AnalyzeExpr_(*unary.operand);
            if (unary.operand->type) {
                unary.type = types_.UnaryResultType(unary.op, *unary.operand->type);
            }
        }
    }

    inline void SemanticAnalyzer::AnalyzeBinary_(BinaryExpr &bin) {
        if (bin.left) {
            AnalyzeExpr_(*bin.left);
        }
        if (bin.right) {
            AnalyzeExpr_(*bin.right);
        }
        if (bin.left && bin.right && bin.left->type && bin.right->type) {
            bin.type = types_.BinaryResultType(*bin.left->type, bin.op, *bin.right->type);
            if (!bin.type) {
                bin.type = BuiltinType::Single();
            }
        }
    }

    inline void SemanticAnalyzer::AnalyzeCall_(CallExpr &call) {
        std::string upper = call.name;
        for (char &ch : upper) {
            ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        }

        if (upper == "LEN") {
            if (call.args.size() == 1) {
                if (auto *var = dynamic_cast<VariableExpr *>(call.args[0].get())) {
                    // LEN(typeName) extension: treat unresolved type-like token as a type query.
                    if (!symbols_.Lookup(var->name)) {
                        TypeRef resolved;
                        if (TryResolveLenTypeToken_(var->name, resolved)) {
                            var->type = types_.Intern(resolved);
                            call.type = BuiltinType::Long();
                            return;
                        }
                    }
                }
            }

            for (ExprPtr &arg : call.args) {
                if (arg) {
                    AnalyzeExpr_(*arg);
                }
            }
            call.type = BuiltinType::Long();
            return;
        }

        if (upper == "_OFFSET" && call.args.size() == 1) {
            AnalyzeExpr_(*call.args[0]);
            call.type = BuiltinType::MakeBuiltin(TypeRef::Kind::UnsignedInteger64);
            return;
        }

        // _MEM(expr) — create a mem block descriptor for a variable/array
        if (upper == "_MEM" && call.args.size() == 1) {
            AnalyzeExpr_(*call.args[0]);
            call.type = BuiltinType::MakeBuiltin(TypeRef::Kind::Mem);
            return;
        }

        Symbol *symbol = symbols_.LookupSubOrFunction(call.name);

        for (size_t i = 0; i < call.args.size(); ++i) {
            ExprPtr &arg = call.args[i];
            if (arg) {
                AnalyzeExpr_(*arg);
            }

            if (!symbol || i >= symbol->params.size() || !arg) {
                continue;
            }

            // QB64-PE allows passing literals/expressions to BYREF params (creates an implicit temp copy).
            (void)symbol;
        }
        if (upper == "_EMBEDDED$") {
            call.type = BuiltinType::String();
            return;
        }
        if (upper == "_NEWIMAGE" || upper == "_DEST" || upper == "_SOURCE" || upper == "_FREEIMAGE" || upper == "SCREEN" || upper == "_OPENHOST" ||
            upper == "_OPENCLIENT") {
            call.type = BuiltinType::Long();
            return;
        }
        if (upper == "_IIF") {
            if (call.args.size() != 3) {
                sink_.Error("_IIF requires exactly 3 arguments", call.location);
                call.type = BuiltinType::Single();
                return;
            }

            if (call.args[1] && call.args[2] && call.args[1]->type && call.args[2]->type) {
                if (call.args[1]->type->kind == call.args[2]->type->kind) {
                    call.type = call.args[1]->type;
                } else {
                    call.type = types_.BinaryResultType(*call.args[1]->type, TokenKind::Eq, *call.args[2]->type);
                }
            }
            if (!call.type) {
                sink_.Error("Type mismatch in _IIF branches", call.location);
                call.type = BuiltinType::Single();
            }
            return;
        }

        if (Symbol *directSymbol = symbols_.Lookup(call.name)) {
            if (directSymbol->kind == SymbolKind::Array) {
                if (directSymbol->type && directSymbol->type->IsArray() && directSymbol->type->elementType) {
                    call.type = directSymbol->type->elementType;
                } else {
                    call.type = BuiltinType::Single();
                }
                return;
            }
        }

        if (Symbol *symbol = symbols_.LookupSubOrFunction(call.name)) {
            if (call.args.size() > symbol->params.size()) {
                call.type = symbol->type ? symbol->type : BuiltinType::Single();
                return;
            }

            for (size_t i = call.args.size(); i < symbol->params.size(); ++i) {
                const ParamSpec &param = symbol->params[i];
                if (!param.byVal) {
                    sink_.Error("BYREF parameter requires explicit argument", call.location);
                    continue;
                }
                if (!param.hasDefault) {
                    sink_.Error("Missing argument for call", call.location);
                }
            }

            call.type = symbol->type ? symbol->type : BuiltinType::Single();
            return;
        }
        call.type = ResolveDefaultType_(call.name);
    }

    inline bool SemanticAnalyzer::TryResolveLenTypeToken_(std::string_view token, TypeRef &out) const {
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

    inline void SemanticAnalyzer::AnalyzeIndex_(IndexExpr &idx) {
        if (idx.object) {
            AnalyzeExpr_(*idx.object);
            for (ExprPtr &expr : idx.indices) {
                if (expr) {
                    AnalyzeExpr_(*expr);
                }
            }

            if (!idx.object->type) {
                return;
            }
            if (idx.object->type->IsArray() && idx.object->type->elementType) {
                idx.type = idx.object->type->elementType;
            } else {
                idx.type = idx.object->type;
            }
            return;
        }

        for (ExprPtr &expr : idx.indices) {
            if (expr) {
                AnalyzeExpr_(*expr);
            }
        }
        if (Symbol *symbol = symbols_.Lookup(idx.name)) {
            if (symbol->type && symbol->type->IsArray() && symbol->type->elementType) {
                idx.type = symbol->type->elementType;
            } else {
                idx.type = symbol->type;
            }
            return;
        }

        if (requireExplicitArrays_) {
            sink_.Error("Array must be declared (OPTION _EXPLICITARRAY)", idx.location);
            idx.type = BuiltinType::Single();
            return;
        }

        TypeRef implicitElem = *ResolveDefaultType_(idx.name);
        auto elemType = types_.Intern(implicitElem);
        std::vector<TypeRef::Dimension> dims;
        dims.push_back(TypeRef::Dimension{0, 10});
        auto arrayType = types_.MakeArray(elemType, std::move(dims));
        Symbol implicit(SymbolKind::Array, idx.name, arrayType, idx.location);
        symbols_.Declare(std::move(implicit));
        idx.type = elemType;
    }

    inline void SemanticAnalyzer::AnalyzeMember_(MemberExpr &mem) {
        if (mem.object) {
            AnalyzeExpr_(*mem.object);
        }
        if (!mem.object || !mem.object->type) {
            return;
        }
        std::shared_ptr<TypeRef> objectType = mem.object->type;
        if (objectType->IsArray() && objectType->elementType) {
            objectType = objectType->elementType;
        }

        // Handle _MEM type member access: .SIZE, .ELEMENTSIZE, .OFFSET, .TYPE
        if (objectType->kind == TypeRef::Kind::Mem) {
            std::string upper = mem.member;
            for (char &ch : upper) {
                ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            }
            if (upper == "SIZE" || upper == "ELEMENTSIZE") {
                mem.member = (upper == "SIZE") ? "size" : "elementsize";
                mem.type = BuiltinType::MakeBuiltin(TypeRef::Kind::Integer64);
            } else if (upper == "OFFSET") {
                mem.member = "offset";
                mem.type = BuiltinType::MakeBuiltin(TypeRef::Kind::UnsignedInteger64);
            } else if (upper == "TYPE") {
                mem.member = "type";
                mem.type = BuiltinType::MakeBuiltin(TypeRef::Kind::Long);
            } else {
                sink_.Error("Unknown _MEM field: " + mem.member, mem.location);
                mem.type = BuiltinType::MakeBuiltin(TypeRef::Kind::Long);
            }
            return;
        }

        if (!objectType->IsUserType()) {
            sink_.Error("Member access on non-UDT value", mem.location);
            return;
        }
        const UserTypeInfo *userType = types_.FindUserType(objectType->userTypeName);
        if (!userType) {
            sink_.Error("Unknown type", mem.location);
            return;
        }
        if (const UserTypeField *field = userType->FindField(mem.member)) {
            mem.member = field->name; // normalize to declared case
            mem.type = field->type;
        } else {
            sink_.Error("Unknown TYPE field " + mem.member, mem.location);
        }
    }

    inline bool SemanticAnalyzer::EvalConstExpr_(const Expr &expr, ConstValue &out) {
        std::vector<std::string> stack;
        return EvalConstExpr_(expr, out, stack);
    }

    inline bool SemanticAnalyzer::EvalConstExpr_(const Expr &expr, ConstValue &out, std::vector<std::string> &stack) {
        if (auto *lit = dynamic_cast<const IntLiteralExpr *>(&expr)) {
            out = ConstValue{};
            out.intValue = lit->value;
            out.uintValue = static_cast<uint64_t>(lit->value);

            if (lit->rawText.size() > 2 && lit->rawText[0] == '&') {
                char basePrefix = static_cast<char>(std::toupper(static_cast<unsigned char>(lit->rawText[1])));
                int base = 10;
                int bitsPerDigit = 0;
                if (basePrefix == 'H') {
                    base = 16;
                    bitsPerDigit = 4;
                } else if (basePrefix == 'O') {
                    base = 8;
                    bitsPerDigit = 3;
                } else if (basePrefix == 'B') {
                    base = 2;
                    bitsPerDigit = 1;
                }

                if (base != 10) {
                    uint64_t raw = 0;
                    try {
                        raw = std::stoull(lit->rawText.substr(2), nullptr, base);
                    } catch (...) {
                        raw = 0;
                    }

                    int bitWidth = static_cast<int>((lit->rawText.size() - 2) * bitsPerDigit);
                    if (bitWidth > 0 && bitWidth < 64) {
                        uint64_t mask = (uint64_t{1} << bitWidth) - 1;
                        raw &= mask;
                        uint64_t signBit = uint64_t{1} << (bitWidth - 1);
                        if ((raw & signBit) != 0) {
                            raw |= ~mask;
                        }
                    }
                    out.intValue = static_cast<int64_t>(raw);
                    out.uintValue = raw;
                }
            }

            // Apply type suffix semantics for sign extension and detect unsigned types
            if (!lit->numericSuffix.empty()) {
                if (lit->numericSuffix == "~%%" || lit->numericSuffix == "~~%%") {
                    // Unsigned byte
                    out.isUnsigned = (lit->numericSuffix == "~~%%");
                    out.intValue = static_cast<int64_t>(static_cast<uint8_t>(out.intValue));
                    out.uintValue = static_cast<uint8_t>(out.intValue);
                } else if (lit->numericSuffix == "~%" || lit->numericSuffix == "~~%") {
                    // Unsigned integer
                    out.isUnsigned = (lit->numericSuffix == "~~%");
                    out.intValue = static_cast<int64_t>(static_cast<uint16_t>(out.intValue));
                    out.uintValue = static_cast<uint16_t>(out.intValue);
                } else if (lit->numericSuffix == "~&" || lit->numericSuffix == "~~&") {
                    // Unsigned long
                    out.isUnsigned = (lit->numericSuffix == "~~&");
                    out.intValue = static_cast<int64_t>(static_cast<uint32_t>(out.intValue));
                    out.uintValue = static_cast<uint32_t>(out.intValue);
                } else if (lit->numericSuffix == "~&&" || lit->numericSuffix == "~~~&&") {
                    // Unsigned 64-bit
                    out.isUnsigned = (lit->numericSuffix == "~~~&&");
                    out.uintValue = static_cast<uint64_t>(out.intValue);
                } else if (lit->numericSuffix[0] == '%') {
                    // Integer (16-bit): sign-extend from 16 bits
                    int16_t val16 = static_cast<int16_t>(lit->value & 0xFFFF);
                    out.intValue = static_cast<int64_t>(val16);
                } else if (lit->numericSuffix[0] == '&') {
                    // Long (32-bit): sign-extend from 32 bits
                    int32_t val32 = static_cast<int32_t>(lit->value & 0xFFFFFFFF);
                    out.intValue = static_cast<int64_t>(val32);
                }
            }
            return true;
        }
        if (auto *lit = dynamic_cast<const FloatLiteralExpr *>(&expr)) {
            out = ConstValue{};
            out.isFloat = true;
            out.floatValue = lit->value;
            out.intValue = static_cast<int64_t>(lit->value);
            return true;
        }
        if (auto *lit = dynamic_cast<const StringLiteralExpr *>(&expr)) {
            out = ConstValue{};
            out.isString = true;
            out.stringValue = lit->value;
            return true;
        }
        if (auto *var = dynamic_cast<const VariableExpr *>(&expr)) {
            std::string upperName = var->name;
            for (char &ch : upperName) {
                ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            }
            if (upperName == "_PI") {
                out = ConstValue{};
                out.isFloat = true;
                out.floatValue = QBC::func_pi<double>();
                out.intValue = static_cast<int64_t>(out.floatValue);
                return true;
            }

            Symbol *symbol = symbols_.Lookup(var->name);
            if (!symbol || symbol->kind != SymbolKind::Constant) {
                auto stripTypedSuffix = [](std::string_view name) -> std::string {
                    std::string s(name);
                    auto endsWith = [&](std::string_view suffix) {
                        return s.size() >= suffix.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
                    };

                    static const char *kSuffixes[] = {"~&&", "~%%", "~&", "~%", "&&", "%%", "##", "$", "!", "#", "&", "%"};
                    for (const char *suffix : kSuffixes) {
                        if (endsWith(suffix)) {
                            s.resize(s.size() - std::char_traits<char>::length(suffix));
                            break;
                        }
                    }
                    return s;
                };

                std::string baseName = stripTypedSuffix(var->name);
                Symbol *resolved = symbols_.Lookup(baseName);
                if (resolved && resolved->kind == SymbolKind::Constant) {
                    symbol = resolved;
                } else {
                    symbol = nullptr;
                    static const char *kSuffixes[] = {"%%", "~%%", "%", "~%", "&&", "~&&", "&", "~&", "!", "##", "#", "$"};
                    for (const char *suffix : kSuffixes) {
                        std::string candidate = baseName;
                        candidate += suffix;
                        Symbol *candidateSymbol = symbols_.Lookup(candidate);
                        if (candidateSymbol && candidateSymbol->kind == SymbolKind::Constant) {
                            symbol = candidateSymbol;
                            break;
                        }
                    }
                }
            }
            if (!symbol || symbol->kind != SymbolKind::Constant) {
                return false;
            }
            if (std::find(stack.begin(), stack.end(), symbol->name) != stack.end()) {
                return false;
            }
            out = ConstValue{};
            if (symbol->constIsStr) {
                out.isString = true;
                out.stringValue = symbol->constStr;
            } else if (symbol->constIsFloat) {
                out.isFloat = true;
                out.floatValue = symbol->constFloat;
                out.intValue = static_cast<int64_t>(symbol->constFloat);
            } else {
                out.intValue = symbol->constInt;
            }
            return true;
        }
        if (auto *call = dynamic_cast<const CallExpr *>(&expr)) {
            std::string upper = call->name;
            for (char &ch : upper) {
                ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            }

            std::vector<ConstValue> args;
            args.reserve(call->args.size());
            for (const ExprPtr &arg : call->args) {
                if (!arg) {
                    return false;
                }
                ConstValue value;
                if (!EvalConstExpr_(*arg, value, stack)) {
                    return false;
                }
                args.push_back(std::move(value));
            }

            auto asFloat = [](const ConstValue &v) -> long double {
                if (v.isString) {
                    return 0.0L;
                }
                return v.isFloat ? v.floatValue : static_cast<long double>(v.intValue);
            };

            auto asInt = [](const ConstValue &v) -> int64_t {
                if (v.isString) {
                    return 0;
                }
                return v.isFloat ? static_cast<int64_t>(v.floatValue) : v.intValue;
            };

            auto needArgs = [&](size_t count) { return args.size() == count; };

            auto makeFloat = [&](long double value) {
                out = ConstValue{};
                out.isFloat = true;
                out.floatValue = value;
                out.intValue = static_cast<int64_t>(value);
                return true;
            };

            auto makeInt = [&](int64_t value) {
                out = ConstValue{};
                out.intValue = value;
                return true;
            };

            auto makeString = [&](std::string value) {
                out = ConstValue{};
                out.isString = true;
                out.stringValue = std::move(value);
                return true;
            };

            if (upper == "_PI") {
                if (args.empty()) {
                    return makeFloat(QBC::func_pi<double>());
                }
                if (needArgs(1)) {
                    return makeFloat(QBC::func_pi<double>(static_cast<double>(asFloat(args[0]))));
                }
                return false;
            }
            if (upper == "_ACOS" && needArgs(1))
                return makeFloat(QBC::func_acos(static_cast<double>(asFloat(args[0]))));
            if (upper == "_ASIN" && needArgs(1))
                return makeFloat(QBC::func_asin(static_cast<double>(asFloat(args[0]))));
            if (upper == "_ARCSEC" && needArgs(1))
                return makeFloat(QBC::func_arcsec(static_cast<double>(asFloat(args[0]))));
            if (upper == "_ARCCOT" && needArgs(1))
                return makeFloat(QBC::func_arccot(static_cast<double>(asFloat(args[0]))));
            if (upper == "_ARCCSC" && needArgs(1))
                return makeFloat(QBC::func_arccsc(static_cast<double>(asFloat(args[0]))));
            if (upper == "_SECH" && needArgs(1))
                return makeFloat(QBC::func_sech(static_cast<double>(asFloat(args[0]))));
            if (upper == "_CSCH" && needArgs(1))
                return makeFloat(QBC::func_csch(static_cast<double>(asFloat(args[0]))));
            if (upper == "_COTH" && needArgs(1))
                return makeFloat(QBC::func_coth(static_cast<double>(asFloat(args[0]))));
            if (upper == "COS" && needArgs(1))
                return makeFloat(QBC::func_cos(static_cast<double>(asFloat(args[0]))));
            if (upper == "SIN" && needArgs(1))
                return makeFloat(QBC::func_sin(static_cast<double>(asFloat(args[0]))));
            if (upper == "TAN" && needArgs(1))
                return makeFloat(QBC::func_tan(static_cast<double>(asFloat(args[0]))));
            if (upper == "LOG" && needArgs(1))
                return makeFloat(QBC::func_log(static_cast<double>(asFloat(args[0]))));
            if (upper == "EXP" && needArgs(1))
                return makeFloat(QBC::func_exp(static_cast<double>(asFloat(args[0]))));
            if (upper == "ATN" && needArgs(1))
                return makeFloat(QBC::func_atn(static_cast<double>(asFloat(args[0]))));
            if (upper == "_D2R" && needArgs(1))
                return makeFloat(QBC::func_d2r(static_cast<double>(asFloat(args[0]))));
            if (upper == "_D2G" && needArgs(1))
                return makeFloat(QBC::func_d2g(static_cast<double>(asFloat(args[0]))));
            if (upper == "_R2D" && needArgs(1))
                return makeFloat(QBC::func_r2d(static_cast<double>(asFloat(args[0]))));
            if (upper == "_R2G" && needArgs(1))
                return makeFloat(QBC::func_r2g(static_cast<double>(asFloat(args[0]))));
            if (upper == "_G2D" && needArgs(1))
                return makeFloat(QBC::func_g2d(static_cast<double>(asFloat(args[0]))));
            if (upper == "_G2R" && needArgs(1))
                return makeFloat(QBC::func_g2r(static_cast<double>(asFloat(args[0]))));
            if (upper == "_SEC" && needArgs(1))
                return makeFloat(QBC::func_sec(static_cast<double>(asFloat(args[0]))));
            if (upper == "_CSC" && needArgs(1))
                return makeFloat(QBC::func_csc(static_cast<double>(asFloat(args[0]))));
            if (upper == "_COT" && needArgs(1))
                return makeFloat(QBC::func_cot(static_cast<double>(asFloat(args[0]))));
            if (upper == "SQR" && needArgs(1))
                return makeFloat(QBC::func_sqr(static_cast<double>(asFloat(args[0]))));
            if (upper == "_ROOTOP" && needArgs(2))
                return makeFloat(QBC::func_root(static_cast<double>(asFloat(args[0])), static_cast<double>(asFloat(args[1]))));
            if (upper == "ABS" && needArgs(1)) {
                if (args[0].isFloat)
                    return makeFloat(QBC::func_abs(static_cast<double>(args[0].floatValue)));
                return makeInt(args[0].intValue < 0 ? -args[0].intValue : args[0].intValue);
            }
            if (upper == "SGN" && needArgs(1)) {
                return makeInt(QBC::func_sgn(static_cast<double>(asFloat(args[0]))));
            }
            // Type conversion functions for const evaluation
            if (upper == "CINT" && needArgs(1)) {
                // Convert to INTEGER (16-bit signed)
                int16_t val = static_cast<int16_t>(asInt(args[0]));
                return makeInt(static_cast<int64_t>(val));
            }
            if (upper == "CLNG" && needArgs(1)) {
                // Convert to LONG (32-bit signed)
                int32_t val = static_cast<int32_t>(asInt(args[0]));
                return makeInt(static_cast<int64_t>(val));
            }
            if (upper == "CSNG" && needArgs(1)) {
                // Convert to SINGLE (32-bit float)
                return makeFloat(static_cast<float>(asFloat(args[0])));
            }
            if (upper == "CDBL" && needArgs(1)) {
                // Convert to DOUBLE (64-bit float)
                return makeFloat(static_cast<double>(asFloat(args[0])));
            }
            if (upper == "INT" && needArgs(1))
                return makeFloat(QBC::func_int(static_cast<double>(asFloat(args[0]))));
            if (upper == "FIX" && needArgs(1))
                return makeFloat(QBC::func_fix(static_cast<double>(asFloat(args[0]))));
            if (upper == "_ROUND" && needArgs(1))
                return makeFloat(QBC::func_round(static_cast<double>(asFloat(args[0]))));
            if (upper == "_CEIL" && needArgs(1))
                return makeFloat(QBC::func_ceil(static_cast<double>(asFloat(args[0]))));

            if (upper == "CHR$" && needArgs(1)) {
                return makeString(QBC::func_chr(static_cast<int32_t>(asInt(args[0]))));
            }
            if (upper == "ASC" && needArgs(1) && args[0].isString && !args[0].stringValue.empty()) {
                return makeInt(QBC::func_asc(args[0].stringValue, 1));
            }

            if (upper == "_RGB32") {
                int64_t r = 0;
                int64_t g = 0;
                int64_t b = 0;
                int64_t a = 255;
                if (needArgs(1)) {
                    r = g = b = asInt(args[0]) & 0xFF;
                } else if (needArgs(2)) {
                    r = g = b = asInt(args[0]) & 0xFF;
                    a = asInt(args[1]) & 0xFF;
                } else if (needArgs(3)) {
                    r = asInt(args[0]) & 0xFF;
                    g = asInt(args[1]) & 0xFF;
                    b = asInt(args[2]) & 0xFF;
                } else if (needArgs(4)) {
                    r = asInt(args[0]) & 0xFF;
                    g = asInt(args[1]) & 0xFF;
                    b = asInt(args[2]) & 0xFF;
                    a = asInt(args[3]) & 0xFF;
                } else {
                    return false;
                }
                return makeInt(QBC::func_rgb32(static_cast<int32_t>(r), static_cast<int32_t>(g), static_cast<int32_t>(b), static_cast<int32_t>(a)));
            }
            if (upper == "_RGBA32" && needArgs(4)) {
                int64_t r = asInt(args[0]) & 0xFF;
                int64_t g = asInt(args[1]) & 0xFF;
                int64_t b = asInt(args[2]) & 0xFF;
                int64_t a = asInt(args[3]) & 0xFF;
                return makeInt(QBC::func_rgb32(static_cast<int32_t>(r), static_cast<int32_t>(g), static_cast<int32_t>(b), static_cast<int32_t>(a)));
            }
            if (upper == "_RGB" && needArgs(4))
                return makeInt(QBC::func_rgb(static_cast<int32_t>(asInt(args[0])), static_cast<int32_t>(asInt(args[1])), static_cast<int32_t>(asInt(args[2])),
                                             static_cast<int32_t>(asInt(args[3]))));
            if (upper == "_RGBA" && needArgs(5))
                return makeInt(QBC::func_rgba(static_cast<int32_t>(asInt(args[0])), static_cast<int32_t>(asInt(args[1])), static_cast<int32_t>(asInt(args[2])),
                                              static_cast<int32_t>(asInt(args[3])), static_cast<int32_t>(asInt(args[4]))));
            if (upper == "_RED32" && needArgs(1))
                return makeInt(QBC::func_red32(static_cast<uint32_t>(asInt(args[0]))));
            if (upper == "_GREEN32" && needArgs(1))
                return makeInt(QBC::func_green32(static_cast<uint32_t>(asInt(args[0]))));
            if (upper == "_BLUE32" && needArgs(1))
                return makeInt(QBC::func_blue32(static_cast<uint32_t>(asInt(args[0]))));
            if (upper == "_ALPHA32" && needArgs(1))
                return makeInt(QBC::func_alpha32(static_cast<uint32_t>(asInt(args[0]))));
            if (upper == "_RED" && needArgs(2))
                return makeInt(QBC::func_red(static_cast<int32_t>(asInt(args[0])), static_cast<int32_t>(asInt(args[1]))));
            if (upper == "_GREEN" && needArgs(2))
                return makeInt(QBC::func_green(static_cast<int32_t>(asInt(args[0])), static_cast<int32_t>(asInt(args[1]))));
            if (upper == "_BLUE" && needArgs(2))
                return makeInt(QBC::func_blue(static_cast<int32_t>(asInt(args[0])), static_cast<int32_t>(asInt(args[1]))));
            if (upper == "_ALPHA" && needArgs(2))
                return makeInt(QBC::func_alpha(static_cast<int32_t>(asInt(args[0])), static_cast<int32_t>(asInt(args[1]))));

            return false;
        }
        if (auto *unary = dynamic_cast<const UnaryExpr *>(&expr)) {
            if (!unary->operand) {
                return false;
            }
            ConstValue operand;
            if (!EvalConstExpr_(*unary->operand, operand, stack) || operand.isString) {
                return false;
            }
            out = operand;
            switch (unary->op) {
            case TokenKind::Plus:
                return true;
            case TokenKind::Minus:
                if (out.isFloat) {
                    out.floatValue = -out.floatValue;
                    out.intValue = static_cast<int64_t>(out.floatValue);
                } else if (out.isUnsigned) {
                    // Negation of unsigned: preserve uintValue (2's complement)
                    out.uintValue = -out.uintValue;
                    out.intValue = static_cast<int64_t>(out.uintValue);
                } else {
                    out.intValue = -out.intValue;
                }
                return true;
            case TokenKind::KwNot:
                out.isFloat = false;
                if (out.isUnsigned) {
                    out.uintValue = QBC::OpNot(out.uintValue);
                    out.intValue = static_cast<int64_t>(out.uintValue);
                } else {
                    out.intValue = QBC::OpNot(out.intValue);
                }
                return true;
            case TokenKind::KwExtNegate:
                out.isFloat = false;
                out.intValue = QBC::OpNegate(out.intValue);
                return true;
            default:
                return false;
            }
        }
        if (auto *bin = dynamic_cast<const BinaryExpr *>(&expr)) {
            if (!bin->left || !bin->right) {
                return false;
            }
            ConstValue lhs;
            ConstValue rhs;
            if (!EvalConstExpr_(*bin->left, lhs, stack) || !EvalConstExpr_(*bin->right, rhs, stack)) {
                return false;
            }

            auto asFloat = [](const ConstValue &v) -> long double {
                if (v.isFloat) {
                    return v.floatValue;
                }
                return static_cast<long double>(v.isUnsigned ? v.uintValue : v.intValue);
            };

            auto asInt = [](const ConstValue &v) -> int64_t {
                if (v.isFloat) {
                    return static_cast<int64_t>(v.floatValue);
                }
                // For unsigned values, return the int representation (may be negative if > INT64_MAX)
                return v.isUnsigned ? static_cast<int64_t>(v.uintValue) : v.intValue;
            };

            auto asUint = [](const ConstValue &v) -> uint64_t {
                if (v.isFloat) {
                    return static_cast<uint64_t>(v.floatValue);
                }
                return v.isUnsigned ? v.uintValue : static_cast<uint64_t>(v.intValue);
            };

            bool useFloat = lhs.isFloat || rhs.isFloat;
            out = ConstValue{};

            switch (bin->op) {
            case TokenKind::Plus:
                if (lhs.isString || rhs.isString) {
                    if (!lhs.isString || !rhs.isString) {
                        return false;
                    }
                    out.isString = true;
                    out.stringValue = lhs.stringValue + rhs.stringValue;
                    return true;
                }
                if (useFloat) {
                    out.isFloat = true;
                    out.floatValue = asFloat(lhs) + asFloat(rhs);
                    out.intValue = static_cast<int64_t>(out.floatValue);
                } else if (lhs.isUnsigned || rhs.isUnsigned) {
                    out.isUnsigned = true;
                    out.uintValue = asUint(lhs) + asUint(rhs);
                    out.intValue = static_cast<int64_t>(out.uintValue);
                } else {
                    out.intValue = asInt(lhs) + asInt(rhs);
                }
                return true;
            case TokenKind::Minus:
                if (lhs.isString || rhs.isString) {
                    return false;
                }
                if (useFloat) {
                    out.isFloat = true;
                    out.floatValue = asFloat(lhs) - asFloat(rhs);
                    out.intValue = static_cast<int64_t>(out.floatValue);
                } else if (lhs.isUnsigned || rhs.isUnsigned) {
                    out.isUnsigned = true;
                    out.uintValue = asUint(lhs) - asUint(rhs);
                    out.intValue = static_cast<int64_t>(out.uintValue);
                } else {
                    out.intValue = asInt(lhs) - asInt(rhs);
                }
                return true;
            case TokenKind::Star:
                if (lhs.isString || rhs.isString) {
                    return false;
                }
                if (useFloat) {
                    out.isFloat = true;
                    out.floatValue = asFloat(lhs) * asFloat(rhs);
                    out.intValue = static_cast<int64_t>(out.floatValue);
                } else if (lhs.isUnsigned || rhs.isUnsigned) {
                    out.isUnsigned = true;
                    out.uintValue = asUint(lhs) * asUint(rhs);
                    out.intValue = static_cast<int64_t>(out.uintValue);
                } else {
                    out.intValue = asInt(lhs) * asInt(rhs);
                }
                return true;
            case TokenKind::Slash:
                if (lhs.isString || rhs.isString) {
                    return false;
                }
                out.isFloat = true;
                out.floatValue = asFloat(lhs) / asFloat(rhs);
                out.intValue = static_cast<int64_t>(out.floatValue);
                return true;
            case TokenKind::Backslash:
                if (lhs.isString || rhs.isString) {
                    return false;
                }
                if (lhs.isUnsigned || rhs.isUnsigned) {
                    out.isUnsigned = true;
                    out.uintValue = static_cast<uint64_t>(QBC::OpIDiv(asUint(lhs), asUint(rhs)));
                    out.intValue = static_cast<int64_t>(out.uintValue);
                } else {
                    out.intValue = QBC::OpIDiv(asInt(lhs), asInt(rhs));
                }
                return true;
            case TokenKind::KwMod:
                if (lhs.isString || rhs.isString) {
                    return false;
                }
                if (lhs.isUnsigned || rhs.isUnsigned) {
                    out.isUnsigned = true;
                    out.uintValue = static_cast<uint64_t>(QBC::OpMod(asUint(lhs), asUint(rhs)));
                    out.intValue = static_cast<int64_t>(out.uintValue);
                } else {
                    out.intValue = QBC::OpMod(asInt(lhs), asInt(rhs));
                }
                return true;
            case TokenKind::Caret: {
                // Power operator: base ^ exponent
                if (lhs.isString || rhs.isString) {
                    return false;
                }
                long double result = QBC::OpPow(static_cast<long double>(asFloat(lhs)), static_cast<long double>(asFloat(rhs)));
                if (useFloat) {
                    out.isFloat = true;
                    out.floatValue = result;
                    out.intValue = static_cast<int64_t>(result);
                } else {
                    // Integer power result
                    out.intValue = static_cast<int64_t>(result);
                    out.uintValue = static_cast<uint64_t>(result);
                    if (lhs.isUnsigned || rhs.isUnsigned) {
                        out.isUnsigned = true;
                    }
                }
                return true;
            }
            case TokenKind::Eq:
            case TokenKind::NotEq:
            case TokenKind::Lt:
            case TokenKind::LtEq:
            case TokenKind::Gt:
            case TokenKind::GtEq: {
                bool cond = false;
                if (lhs.isString || rhs.isString) {
                    if (!lhs.isString || !rhs.isString) {
                        return false;
                    }
                    if (bin->op == TokenKind::Eq)
                        cond = lhs.stringValue == rhs.stringValue;
                    if (bin->op == TokenKind::NotEq)
                        cond = lhs.stringValue != rhs.stringValue;
                    if (bin->op == TokenKind::Lt)
                        cond = lhs.stringValue < rhs.stringValue;
                    if (bin->op == TokenKind::LtEq)
                        cond = lhs.stringValue <= rhs.stringValue;
                    if (bin->op == TokenKind::Gt)
                        cond = lhs.stringValue > rhs.stringValue;
                    if (bin->op == TokenKind::GtEq)
                        cond = lhs.stringValue >= rhs.stringValue;
                } else if (useFloat) {
                    long double l = asFloat(lhs);
                    long double r = asFloat(rhs);
                    if (bin->op == TokenKind::Eq)
                        cond = l == r;
                    if (bin->op == TokenKind::NotEq)
                        cond = l != r;
                    if (bin->op == TokenKind::Lt)
                        cond = l < r;
                    if (bin->op == TokenKind::LtEq)
                        cond = l <= r;
                    if (bin->op == TokenKind::Gt)
                        cond = l > r;
                    if (bin->op == TokenKind::GtEq)
                        cond = l >= r;
                } else if (lhs.isUnsigned || rhs.isUnsigned) {
                    // Unsigned comparison path
                    uint64_t l = asUint(lhs);
                    uint64_t r = asUint(rhs);
                    if (bin->op == TokenKind::Eq)
                        cond = l == r;
                    if (bin->op == TokenKind::NotEq)
                        cond = l != r;
                    if (bin->op == TokenKind::Lt)
                        cond = l < r;
                    if (bin->op == TokenKind::LtEq)
                        cond = l <= r;
                    if (bin->op == TokenKind::Gt)
                        cond = l > r;
                    if (bin->op == TokenKind::GtEq)
                        cond = l >= r;
                } else {
                    // Signed comparison path
                    int64_t l = asInt(lhs);
                    int64_t r = asInt(rhs);
                    if (bin->op == TokenKind::Eq)
                        cond = l == r;
                    if (bin->op == TokenKind::NotEq)
                        cond = l != r;
                    if (bin->op == TokenKind::Lt)
                        cond = l < r;
                    if (bin->op == TokenKind::LtEq)
                        cond = l <= r;
                    if (bin->op == TokenKind::Gt)
                        cond = l > r;
                    if (bin->op == TokenKind::GtEq)
                        cond = l >= r;
                }
                out.intValue = QBC::ToQBBool(cond);
                return true;
            }
            case TokenKind::KwAnd:
                if (lhs.isUnsigned || rhs.isUnsigned) {
                    out.isUnsigned = true;
                    out.uintValue = QBC::OpAnd(asUint(lhs), asUint(rhs));
                    out.intValue = static_cast<int64_t>(out.uintValue);
                } else {
                    out.intValue = QBC::OpAnd(asInt(lhs), asInt(rhs));
                }
                return true;
            case TokenKind::KwExtAndAlso:
                out.intValue = QBC::OpAndAlso(asInt(lhs), asInt(rhs));
                return true;
            case TokenKind::KwOr:
                if (lhs.isUnsigned || rhs.isUnsigned) {
                    out.isUnsigned = true;
                    out.uintValue = QBC::OpOr(asUint(lhs), asUint(rhs));
                    out.intValue = static_cast<int64_t>(out.uintValue);
                } else {
                    out.intValue = QBC::OpOr(asInt(lhs), asInt(rhs));
                }
                return true;
            case TokenKind::KwExtOrElse:
                out.intValue = QBC::OpOrElse(asInt(lhs), asInt(rhs));
                return true;
            case TokenKind::KwXor:
                if (lhs.isUnsigned || rhs.isUnsigned) {
                    out.isUnsigned = true;
                    out.uintValue = QBC::OpXor(asUint(lhs), asUint(rhs));
                    out.intValue = static_cast<int64_t>(out.uintValue);
                } else {
                    out.intValue = QBC::OpXor(asInt(lhs), asInt(rhs));
                }
                return true;
            case TokenKind::KwEqv:
                out.intValue = QBC::OpEqv(asInt(lhs), asInt(rhs));
                return true;
            case TokenKind::KwImp:
                out.intValue = QBC::OpImp(asInt(lhs), asInt(rhs));
                return true;
            default:
                return false;
            }
        }
        return false;
    }

    inline bool SemanticAnalyzer::ResolveFixedLength_(const TypeRef &typeRef, const SourceLocation &loc, int64_t &outLength) {
        if (!typeRef.fixedLengthName.empty()) {
            Symbol *symbol = symbols_.Lookup(typeRef.fixedLengthName);
            if (!symbol || symbol->kind != SymbolKind::Constant) {
                sink_.Error("Unknown constant " + typeRef.fixedLengthName, loc);
                return false;
            }
            if (symbol->constIsStr || symbol->constIsFloat) {
                sink_.Error("Type length constant must be an integer", loc);
                return false;
            }
            outLength = symbol->constInt;
        } else {
            outLength = static_cast<int64_t>(typeRef.fixedLength);
        }

        if (outLength <= 0) {
            sink_.Error("Type length must be greater than zero", loc);
            return false;
        }
        return true;
    }

    inline bool SemanticAnalyzer::IsPrimitiveConstType_(const TypeRef &type) const {
        switch (type.kind) {
        case TypeRef::Kind::Integer:
        case TypeRef::Kind::Long:
        case TypeRef::Kind::Integer64:
        case TypeRef::Kind::Single:
        case TypeRef::Kind::Double:
        case TypeRef::Kind::Float:
        case TypeRef::Kind::String:
        case TypeRef::Kind::Byte:
        case TypeRef::Kind::UnsignedByte:
        case TypeRef::Kind::UnsignedInteger:
        case TypeRef::Kind::UnsignedLong:
        case TypeRef::Kind::UnsignedInteger64:
        case TypeRef::Kind::Offset:
        case TypeRef::Kind::UnsignedOffset:
        case TypeRef::Kind::Bit:
        case TypeRef::Kind::UnsignedBit:
            return true;
        default:
            return false;
        }
    }

    inline bool SemanticAnalyzer::IsUnsignedType_(const TypeRef &type) const {
        switch (type.kind) {
        case TypeRef::Kind::UnsignedByte:
        case TypeRef::Kind::UnsignedInteger:
        case TypeRef::Kind::UnsignedLong:
        case TypeRef::Kind::UnsignedInteger64:
        case TypeRef::Kind::UnsignedOffset:
        case TypeRef::Kind::UnsignedBit:
            return true;
        default:
            return false;
        }
    }

    inline void SemanticAnalyzer::StoreConstSymbolValue_(Symbol &symbol, const ConstValue &value) {
        symbol.constIsStr = value.isString;
        symbol.constIsFloat = value.isFloat && !value.isString;
        symbol.constStr = value.stringValue;
        symbol.constFloat = value.floatValue;
        symbol.constInt = value.intValue;
        // Store unsigned flag: if unsigned, use uintValue; otherwise use intValue
        symbol.constIsUnsigned = value.isUnsigned;
        symbol.constUint = value.uintValue;
    }

    inline SemanticAnalyzer::ConstValue SemanticAnalyzer::CastConstValue_(const ConstValue &value, const TypeRef &target) {
        ConstValue out = value;
        if (target.IsString()) {
            out = ConstValue{};
            out.isString = true;
            if (value.isString) {
                out.stringValue = value.stringValue;
            } else if (value.isFloat) {
                out.stringValue = std::to_string(static_cast<double>(value.floatValue));
            } else if (value.isUnsigned) {
                out.stringValue = std::to_string(value.uintValue);
            } else {
                out.stringValue = std::to_string(value.intValue);
            }
            return out;
        }

        if (value.isString) {
            return ConstValue{};
        }

        if (target.kind == TypeRef::Kind::Single || target.kind == TypeRef::Kind::Double || target.kind == TypeRef::Kind::Float) {
            out.isString = false;
            out.isFloat = true;
            if (value.isFloat) {
                out.floatValue = value.floatValue;
            } else if (value.isUnsigned) {
                out.floatValue = static_cast<long double>(value.uintValue);
            } else {
                out.floatValue = static_cast<long double>(value.intValue);
            }
            out.intValue = static_cast<int64_t>(out.floatValue);
            out.uintValue = static_cast<uint64_t>(out.floatValue);
            return out;
        }

        out.isString = false;
        out.isFloat = false;
        uint64_t baseUint =
            value.isFloat ? static_cast<uint64_t>(value.floatValue) : (value.isUnsigned ? value.uintValue : static_cast<uint64_t>(value.intValue));
        int64_t baseSint = value.isFloat ? static_cast<int64_t>(value.floatValue) : (value.isUnsigned ? static_cast<int64_t>(value.uintValue) : value.intValue);

        switch (target.kind) {
        case TypeRef::Kind::Byte: {
            int8_t val = static_cast<int8_t>(baseSint);
            out.intValue = static_cast<int64_t>(val);
            out.uintValue = static_cast<uint64_t>(out.intValue);
            out.isUnsigned = false;
            break;
        }
        case TypeRef::Kind::Integer: {
            int16_t val = static_cast<int16_t>(baseSint);
            out.intValue = static_cast<int64_t>(val);
            out.uintValue = static_cast<uint64_t>(out.intValue);
            out.isUnsigned = false;
            break;
        }
        case TypeRef::Kind::Long: {
            int32_t val = static_cast<int32_t>(baseSint);
            out.intValue = static_cast<int64_t>(val);
            out.uintValue = static_cast<uint64_t>(out.intValue);
            out.isUnsigned = false;
            break;
        }
        case TypeRef::Kind::Integer64:
            out.intValue = baseSint;
            out.uintValue = static_cast<uint64_t>(baseSint);
            out.isUnsigned = false;
            break;
        case TypeRef::Kind::UnsignedByte: {
            uint8_t val = static_cast<uint8_t>(baseUint);
            out.uintValue = val;
            out.intValue = static_cast<int64_t>(val);
            out.isUnsigned = true;
            break;
        }
        case TypeRef::Kind::UnsignedInteger: {
            uint16_t val = static_cast<uint16_t>(baseUint);
            out.uintValue = val;
            out.intValue = static_cast<int64_t>(val);
            out.isUnsigned = true;
            break;
        }
        case TypeRef::Kind::UnsignedLong: {
            uint32_t val = static_cast<uint32_t>(baseUint);
            out.uintValue = val;
            out.intValue = static_cast<int64_t>(val);
            out.isUnsigned = true;
            break;
        }
        case TypeRef::Kind::UnsignedInteger64:
            out.uintValue = baseUint;
            out.intValue = static_cast<int64_t>(baseUint);
            out.isUnsigned = true;
            break;
        case TypeRef::Kind::Offset:
            out.intValue = baseSint;
            out.uintValue = static_cast<uint64_t>(baseSint);
            out.isUnsigned = false;
            break;
        case TypeRef::Kind::UnsignedOffset:
            out.uintValue = baseUint;
            out.intValue = static_cast<int64_t>(baseUint);
            out.isUnsigned = true;
            break;
        case TypeRef::Kind::Bit:
            out.intValue = baseSint & 1;
            out.uintValue = static_cast<uint64_t>(out.intValue);
            out.isUnsigned = false;
            break;
        case TypeRef::Kind::UnsignedBit: {
            uint64_t val = baseUint & 1;
            out.uintValue = val;
            out.intValue = static_cast<int64_t>(val);
            out.isUnsigned = true;
            break;
        }
        default:
            out.intValue = baseSint;
            out.uintValue = baseUint;
            out.isUnsigned = IsUnsignedType_(target);
            break;
        }
        return out;
    }

    inline ExprPtr SemanticAnalyzer::Coerce_(ExprPtr expr, std::shared_ptr<TypeRef> targetType, const SourceLocation &loc) {
        if (!expr || !targetType) {
            return expr;
        }
        if (!expr->type || expr->type->kind == targetType->kind) {
            return expr;
        }
        auto cast = std::make_unique<CastExpr>();
        cast->location = loc;
        cast->type = targetType;
        cast->targetType = *targetType;
        cast->inner = std::move(expr);
        return cast;
    }

} // namespace QBC
