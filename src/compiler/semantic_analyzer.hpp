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

#include "ast.hpp"
#include "diagnostics.hpp"
#include "symbol_table.hpp"
#include "type_system.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

// ── Constant-folding arithmetic helpers ──────────────────────────────────────
// Mirrors the runtime op_* functions in qbx_math.hpp but lives here so the
// compiler pipeline has zero dependency on the runtime (and therefore zero
// dependency on Raylib headers).
namespace qbx64::detail {
    static constexpr int64_t OpNot(int64_t v) noexcept {
        return ~v;
    }

    static constexpr int64_t OpAnd(int64_t a, int64_t b) noexcept {
        return a & b;
    }

    static constexpr int64_t OpOr(int64_t a, int64_t b) noexcept {
        return a | b;
    }

    static constexpr int64_t OpXor(int64_t a, int64_t b) noexcept {
        return a ^ b;
    }

    static constexpr int64_t OpEqv(int64_t a, int64_t b) noexcept {
        return ~(a ^ b);
    }

    static constexpr int64_t OpImp(int64_t a, int64_t b) noexcept {
        return (~a) | b;
    }

    static constexpr int64_t OpAndAlso(int64_t a, int64_t b) noexcept {
        return (a != 0 && b != 0) ? -1 : 0;
    }

    static constexpr int64_t OpOrElse(int64_t a, int64_t b) noexcept {
        return (a != 0 || b != 0) ? -1 : 0;
    }

    // ── Pure-math helpers for constant folding ─────────────────────────────────
    // Mirrors the func_* functions in qbx_math.hpp without any Raylib dependency.
    static inline double func_pi(double multiplier = 1.0) noexcept {
        return std::acos(-1.0) * multiplier;
    }

    static inline double func_acos(double v) noexcept {
        return std::acos(v);
    }

    static inline double func_asin(double v) noexcept {
        return std::asin(v);
    }

    static inline double func_arcsec(double v) noexcept {
        return std::acos(1.0 / v);
    }

    static inline double func_arccot(double v) noexcept {
        return std::atan(1.0 / v);
    }

    static inline double func_arccsc(double v) noexcept {
        return std::asin(1.0 / v);
    }

    static inline double func_sech(double v) noexcept {
        return 1.0 / std::cosh(v);
    }

    static inline double func_csch(double v) noexcept {
        return 1.0 / std::sinh(v);
    }

    static inline double func_coth(double v) noexcept {
        return 2.0 * std::exp(v) - 1.0;
    }

    static inline double func_cos(double v) noexcept {
        return std::cos(v);
    }

    static inline double func_sin(double v) noexcept {
        return std::sin(v);
    }

    static inline double func_tan(double v) noexcept {
        return std::tan(v);
    }

    static inline double func_log(double v) noexcept {
        return std::log(v);
    }

    static inline double func_exp(double v) noexcept {
        return std::exp(v);
    }

    static inline double func_atn(double v) noexcept {
        return std::atan(v);
    }

    static inline double func_d2r(double v) noexcept {
        return v * (func_pi() / 180.0);
    }

    static inline double func_d2g(double v) noexcept {
        return v * (10.0 / 9.0);
    }

    static inline double func_r2d(double v) noexcept {
        return v * (180.0 / func_pi());
    }

    static inline double func_r2g(double v) noexcept {
        return v * (func_pi() / 200.0);
    }

    static inline double func_g2d(double v) noexcept {
        return v * (9.0 / 10.0);
    }

    static inline double func_g2r(double v) noexcept {
        return (v * 200.0) / func_pi();
    }

    static inline double func_sec(double v) noexcept {
        return 1.0 / std::cos(v);
    }

    static inline double func_csc(double v) noexcept {
        return 1.0 / std::sin(v);
    }

    static inline double func_cot(double v) noexcept {
        return 1.0 / std::tan(v);
    }

    static inline double func_sqr(double v) noexcept {
        return std::sqrt(v);
    }

    static inline double func_root(double v, double deg) noexcept {
        return std::pow(v, 1.0 / deg);
    }

    static inline double func_abs(double v) noexcept {
        return std::fabs(v);
    }

    static inline int64_t func_sgn(double v) noexcept {
        return v > 0.0 ? 1 : (v < 0.0 ? -1 : 0);
    }

    static inline double func_int(double v) noexcept {
        return std::floor(v);
    }

    static inline double func_fix(double v) noexcept {
        return std::trunc(v);
    }

    static inline double func_round(double v) noexcept {
        return std::round(v);
    }

    static inline double func_ceil(double v) noexcept {
        return std::ceil(v);
    }

    static inline std::string func_chr(int32_t code) {
        return std::string(1, static_cast<char>(code));
    }

    static inline int32_t func_asc(const std::string &s, intptr_t pos = 1) {
        if (pos < 1 || pos > static_cast<intptr_t>(s.size()))
            return 0;
        return static_cast<uint8_t>(s[static_cast<std::size_t>(pos - 1)]);
    }

    static inline uint32_t func_rgb32(int32_t r, int32_t g, int32_t b, int32_t a = 255) noexcept {
        return (static_cast<uint32_t>(a & 0xFF) << 24) | (static_cast<uint32_t>(r & 0xFF) << 16) | (static_cast<uint32_t>(g & 0xFF) << 8) |
               static_cast<uint32_t>(b & 0xFF);
    }
} // namespace qbx64::detail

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

        struct ConstValue {
            bool isString = false;
            bool isFloat = false;
            std::string stringValue;
            long double floatValue = 0.0L;
            int64_t intValue = 0;
        };

        bool EvalConstExpr_(const Expr &expr, ConstValue &out, std::vector<std::string> &stack);
        bool EvalConstExpr_(const Expr &expr, ConstValue &out);
        bool ResolveFixedLength_(const TypeRef &typeRef, const SourceLocation &loc, int64_t &outLength);
        bool IsPrimitiveConstType_(const TypeRef &type) const;
        void StoreConstSymbolValue_(Symbol &symbol, const ConstValue &value);
        ConstValue CastConstValue_(const ConstValue &value, const TypeRef &target);

        // ── Helpers ───────────────────────────────────────────────────────────────

        // Coerce expr to targetType, wrapping in CastExpr if needed.
        ExprPtr Coerce_(ExprPtr expr, std::shared_ptr<TypeRef> targetType, const SourceLocation &loc);

        // Resolve the type of an identifier, applying DEF* defaults if needed.
        std::shared_ptr<TypeRef> ResolveDefaultType_(std::string_view name) const;

        // Ensure lvalue is assignable (variable, array element, or member).
        bool CheckLvalue_(const Expr &expr);
    };

} // namespace qbx64

namespace qbx64 {

    inline SemanticAnalyzer::SemanticAnalyzer(DiagnosticSink &sink, SymbolTable &symbols, TypeSystem &types)
        : sink_(sink), symbols_(symbols), types_(types), defaults_(), returnType_(nullptr) {}

    inline bool SemanticAnalyzer::Analyze(TranslationUnit &tu) {
        HoistDeclarations_(tu);
        for (StmtPtr &stmt : tu.statements) {
            if (stmt) {
                AnalyzeStmt_(*stmt);
            }
        }
        return !sink_.HasErrors();
    }

    inline void SemanticAnalyzer::HoistDeclarations_(TranslationUnit &tu) {
        for (StmtPtr &stmt : tu.statements) {
            if (!stmt) {
                continue;
            }
            if (auto *typeDef = dynamic_cast<TypeDefStmt *>(stmt.get())) {
                UserTypeInfo info;
                info.name = typeDef->name;
                uint32_t offset = 0;
                for (const TypeField &field : typeDef->fields) {
                    UserTypeField userField;
                    userField.name = field.name;
                    userField.type = types_.Intern(field.type);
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
        }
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
                    int64_t lower = 0;
                    int64_t upper = 0;
                    if (spec.lower.has_value() && spec.lower.value()) {
                        AnalyzeExpr_(*spec.lower.value());
                        if (auto *lit = dynamic_cast<IntLiteralExpr *>(spec.lower.value().get())) {
                            lower = lit->value;
                        }
                    }
                    if (spec.upper) {
                        AnalyzeExpr_(*spec.upper);
                        if (auto *lit = dynamic_cast<IntLiteralExpr *>(spec.upper.get())) {
                            upper = lit->value;
                        }
                    }
                    dims.push_back(TypeRef::Dimension{lower, upper});
                }
                type = types_.MakeArray(type, std::move(dims));
            }

            Symbol symbol(decl.dimensions.empty() ? SymbolKind::Variable : SymbolKind::Array, decl.name, type, dim.location);
            symbol.isStatic = decl.isStatic;
            symbol.isShared = decl.isShared;
            if (!symbols_.Declare(symbol)) {
                sink_.Error("Duplicate definition of " + decl.name, dim.location);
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
        return dynamic_cast<const VariableExpr *>(&expr) || dynamic_cast<const IndexExpr *>(&expr) || dynamic_cast<const MemberExpr *>(&expr);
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
            sink_.Error("Type mismatch in assignment", assign.location);
        }
    }

    inline void SemanticAnalyzer::AnalyzeCallStmt_(CallStmt &call) {
        for (ExprPtr &arg : call.args) {
            if (arg) {
                AnalyzeExpr_(*arg);
            }
        }
    }

    inline void SemanticAnalyzer::AnalyzeSubDef_(SubDefStmt &sub) {
        // Register the SUB in the root (global) scope for forward declaration
        std::shared_ptr<TypeRef> subType = nullptr; // SUBs don't return a value
        Symbol subSymbol(SymbolKind::Sub, sub.name, subType, sub.location);
        symbols_.RootScope()->Declare(std::move(subSymbol));

        // Create a new scope for the SUB body
        symbols_.PushScope(sub.name);
        inSub_ = true;
        if (sub.body) {
            AnalyzeStmt_(*sub.body);
        }
        inSub_ = false;
        symbols_.PopScope();
    }

    inline void SemanticAnalyzer::AnalyzeFunctionDef_(FunctionDefStmt &fn) {
        // Register the FUNCTION in the root (global) scope for forward declaration
        std::shared_ptr<TypeRef> fnType = types_.Intern(fn.returnType);
        Symbol fnSymbol(SymbolKind::Function, fn.name, fnType, fn.location);
        symbols_.RootScope()->Declare(std::move(fnSymbol));

        // Create a new scope for the FUNCTION body
        symbols_.PushScope(fn.name);
        inFunction_ = true;
        returnType_ = types_.Intern(fn.returnType);
        if (fn.body) {
            AnalyzeStmt_(*fn.body);
        }
        returnType_.reset();
        inFunction_ = false;
        symbols_.PopScope();
    }

    inline void SemanticAnalyzer::AnalyzeDeclare_(DeclareStmt &decl) {
        Symbol symbol(decl.isSub ? SymbolKind::Sub : SymbolKind::Function, decl.name, decl.isSub ? nullptr : types_.Intern(decl.returnType), decl.location);
        symbol.isExternal = true;
        symbol.libName = decl.lib;
        symbol.aliasName = decl.alias;
        symbols_.RootScope()->Declare(std::move(symbol));
    }

    inline void SemanticAnalyzer::AnalyzeTypeDef_(TypeDefStmt &td) {
        for (TypeField &field : td.fields) {
            if (field.type.kind == TypeRef::Kind::Unknown) {
                sink_.Error("TYPE field missing type", td.location);
            }
        }
    }

    inline void SemanticAnalyzer::AnalyzeIf_(IfStmt &) {}

    inline void SemanticAnalyzer::AnalyzeSelect_(SelectStmt &) {}

    inline void SemanticAnalyzer::AnalyzeFor_(ForStmt &) {}

    inline void SemanticAnalyzer::AnalyzeDoLoop_(DoLoopStmt &) {}

    inline void SemanticAnalyzer::AnalyzeWhile_(WhileStmt &) {}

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
                sink_.Error("Type mismatch in expression", bin.location);
            }
        }
    }

    inline void SemanticAnalyzer::AnalyzeCall_(CallExpr &call) {
        std::string upper = call.name;
        for (char &ch : upper) {
            ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        }
        for (ExprPtr &arg : call.args) {
            if (arg) {
                AnalyzeExpr_(*arg);
            }
        }
        if (upper == "LEN") {
            call.type = BuiltinType::Long();
            return;
        }
        if (upper == "_NEWIMAGE" || upper == "_DEST" || upper == "_SOURCE" || upper == "_FREEIMAGE" || upper == "SCREEN" || upper == "_OPENHOST" ||
            upper == "_OPENCLIENT") {
            call.type = BuiltinType::Long();
            return;
        }
        if (upper == "_IIF") {
            if (call.args.size() >= 3 && call.args[1] && call.args[2] && call.args[1]->type && call.args[2]->type) {
                call.type = types_.BinaryResultType(*call.args[1]->type, TokenKind::Eq, *call.args[2]->type);
            }
            if (!call.type) {
                call.type = BuiltinType::Single();
            }
            return;
        }
        if (Symbol *symbol = symbols_.LookupSubOrFunction(call.name)) {
            call.type = symbol->type ? symbol->type : BuiltinType::Single();
            return;
        }
        call.type = ResolveDefaultType_(call.name);
    }

    inline void SemanticAnalyzer::AnalyzeIndex_(IndexExpr &idx) {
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
                }
            }

            // Apply type suffix semantics for sign extension
            if (!lit->numericSuffix.empty()) {
                if (lit->numericSuffix == "~%%") {
                    out.intValue = static_cast<int64_t>(static_cast<uint8_t>(out.intValue));
                } else if (lit->numericSuffix == "~%") {
                    out.intValue = static_cast<int64_t>(static_cast<uint16_t>(out.intValue));
                } else if (lit->numericSuffix == "~&") {
                    out.intValue = static_cast<int64_t>(static_cast<uint32_t>(out.intValue));
                } else if (lit->numericSuffix == "~&&") {
                    out.intValue = static_cast<int64_t>(static_cast<uint64_t>(out.intValue));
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
                out.floatValue = qbx64::detail::func_pi();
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
                    return makeFloat(qbx64::detail::func_pi());
                }
                if (needArgs(1)) {
                    return makeFloat(qbx64::detail::func_pi(static_cast<double>(asFloat(args[0]))));
                }
                return false;
            }
            if (upper == "_ACOS" && needArgs(1))
                return makeFloat(qbx64::detail::func_acos(static_cast<double>(asFloat(args[0]))));
            if (upper == "_ASIN" && needArgs(1))
                return makeFloat(qbx64::detail::func_asin(static_cast<double>(asFloat(args[0]))));
            if (upper == "_ARCSEC" && needArgs(1))
                return makeFloat(qbx64::detail::func_arcsec(static_cast<double>(asFloat(args[0]))));
            if (upper == "_ARCCOT" && needArgs(1))
                return makeFloat(qbx64::detail::func_arccot(static_cast<double>(asFloat(args[0]))));
            if (upper == "_ARCCSC" && needArgs(1))
                return makeFloat(qbx64::detail::func_arccsc(static_cast<double>(asFloat(args[0]))));
            if (upper == "_SECH" && needArgs(1))
                return makeFloat(qbx64::detail::func_sech(static_cast<double>(asFloat(args[0]))));
            if (upper == "_CSCH" && needArgs(1))
                return makeFloat(qbx64::detail::func_csch(static_cast<double>(asFloat(args[0]))));
            if (upper == "_COTH" && needArgs(1))
                return makeFloat(qbx64::detail::func_coth(static_cast<double>(asFloat(args[0]))));
            if (upper == "COS" && needArgs(1))
                return makeFloat(qbx64::detail::func_cos(static_cast<double>(asFloat(args[0]))));
            if (upper == "SIN" && needArgs(1))
                return makeFloat(qbx64::detail::func_sin(static_cast<double>(asFloat(args[0]))));
            if (upper == "TAN" && needArgs(1))
                return makeFloat(qbx64::detail::func_tan(static_cast<double>(asFloat(args[0]))));
            if (upper == "LOG" && needArgs(1))
                return makeFloat(qbx64::detail::func_log(static_cast<double>(asFloat(args[0]))));
            if (upper == "EXP" && needArgs(1))
                return makeFloat(qbx64::detail::func_exp(static_cast<double>(asFloat(args[0]))));
            if (upper == "ATN" && needArgs(1))
                return makeFloat(qbx64::detail::func_atn(static_cast<double>(asFloat(args[0]))));
            if (upper == "_D2R" && needArgs(1))
                return makeFloat(qbx64::detail::func_d2r(static_cast<double>(asFloat(args[0]))));
            if (upper == "_D2G" && needArgs(1))
                return makeFloat(qbx64::detail::func_d2g(static_cast<double>(asFloat(args[0]))));
            if (upper == "_R2D" && needArgs(1))
                return makeFloat(qbx64::detail::func_r2d(static_cast<double>(asFloat(args[0]))));
            if (upper == "_R2G" && needArgs(1))
                return makeFloat(qbx64::detail::func_r2g(static_cast<double>(asFloat(args[0]))));
            if (upper == "_G2D" && needArgs(1))
                return makeFloat(qbx64::detail::func_g2d(static_cast<double>(asFloat(args[0]))));
            if (upper == "_G2R" && needArgs(1))
                return makeFloat(qbx64::detail::func_g2r(static_cast<double>(asFloat(args[0]))));
            if (upper == "_SEC" && needArgs(1))
                return makeFloat(qbx64::detail::func_sec(static_cast<double>(asFloat(args[0]))));
            if (upper == "_CSC" && needArgs(1))
                return makeFloat(qbx64::detail::func_csc(static_cast<double>(asFloat(args[0]))));
            if (upper == "_COT" && needArgs(1))
                return makeFloat(qbx64::detail::func_cot(static_cast<double>(asFloat(args[0]))));
            if (upper == "SQR" && needArgs(1))
                return makeFloat(qbx64::detail::func_sqr(static_cast<double>(asFloat(args[0]))));
            if (upper == "_ROOTOP" && needArgs(2))
                return makeFloat(qbx64::detail::func_root(static_cast<double>(asFloat(args[0])), static_cast<double>(asFloat(args[1]))));
            if (upper == "ABS" && needArgs(1)) {
                if (args[0].isFloat)
                    return makeFloat(qbx64::detail::func_abs(static_cast<double>(args[0].floatValue)));
                return makeInt(args[0].intValue < 0 ? -args[0].intValue : args[0].intValue);
            }
            if (upper == "SGN" && needArgs(1)) {
                return makeInt(qbx64::detail::func_sgn(static_cast<double>(asFloat(args[0]))));
            }
            if (upper == "INT" && needArgs(1))
                return makeFloat(qbx64::detail::func_int(static_cast<double>(asFloat(args[0]))));
            if (upper == "FIX" && needArgs(1))
                return makeFloat(qbx64::detail::func_fix(static_cast<double>(asFloat(args[0]))));
            if (upper == "_ROUND" && needArgs(1))
                return makeFloat(qbx64::detail::func_round(static_cast<double>(asFloat(args[0]))));
            if (upper == "_CEIL" && needArgs(1))
                return makeFloat(qbx64::detail::func_ceil(static_cast<double>(asFloat(args[0]))));

            if (upper == "CHR$" && needArgs(1)) {
                return makeString(qbx64::detail::func_chr(static_cast<int32_t>(asInt(args[0]))));
            }
            if (upper == "ASC" && needArgs(1) && args[0].isString && !args[0].stringValue.empty()) {
                return makeInt(qbx64::detail::func_asc(args[0].stringValue, 1));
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
                return makeInt(qbx64::detail::func_rgb32(static_cast<int32_t>(r), static_cast<int32_t>(g), static_cast<int32_t>(b), static_cast<int32_t>(a)));
            }
            if (upper == "_RGBA32" && needArgs(4)) {
                int64_t r = asInt(args[0]) & 0xFF;
                int64_t g = asInt(args[1]) & 0xFF;
                int64_t b = asInt(args[2]) & 0xFF;
                int64_t a = asInt(args[3]) & 0xFF;
                return makeInt(qbx64::detail::func_rgb32(static_cast<int32_t>(r), static_cast<int32_t>(g), static_cast<int32_t>(b), static_cast<int32_t>(a)));
            }
            if ((upper == "_RGB" && needArgs(4)) || (upper == "_RGBA" && needArgs(5))) {
                return makeInt(0);
            }
            if (upper == "_RED32" && needArgs(1))
                return makeInt((asInt(args[0]) >> 16) & 0xFF);
            if (upper == "_GREEN32" && needArgs(1))
                return makeInt((asInt(args[0]) >> 8) & 0xFF);
            if (upper == "_BLUE32" && needArgs(1))
                return makeInt(asInt(args[0]) & 0xFF);
            if (upper == "_ALPHA32" && needArgs(1))
                return makeInt((asInt(args[0]) >> 24) & 0xFF);
            if (upper == "_RED" && needArgs(2))
                return makeInt(0);
            if (upper == "_GREEN" && needArgs(2))
                return makeInt(0);
            if (upper == "_BLUE" && needArgs(2))
                return makeInt(0);
            if (upper == "_ALPHA" && needArgs(2))
                return makeInt(255);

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
                } else {
                    out.intValue = -out.intValue;
                }
                return true;
            case TokenKind::KwNot:
                out.isFloat = false;
                out.intValue = qbx64::detail::OpNot(out.intValue);
                return true;
            default:
                return false;
            }
        }
        if (auto *unary = dynamic_cast<const UnaryExpr *>(&expr)) {
            if (!unary->operand) {
                return false;
            }
            ConstValue val;
            if (!EvalConstExpr_(*unary->operand, val, stack)) {
                return false;
            }

            auto asFloat = [](const ConstValue &v) -> long double {
                if (v.isFloat) {
                    return v.floatValue;
                }
                return static_cast<long double>(v.intValue);
            };

            auto asInt = [](const ConstValue &v) -> int64_t {
                if (v.isFloat) {
                    return static_cast<int64_t>(v.floatValue);
                }
                return v.intValue;
            };

            bool useFloat = val.isFloat;
            out = ConstValue{};

            switch (unary->op) {
            case TokenKind::Minus:
                if (useFloat) {
                    out.isFloat = true;
                    out.floatValue = -asFloat(val);
                    out.intValue = static_cast<int64_t>(out.floatValue);
                } else {
                    out.intValue = -asInt(val);
                }
                return true;
            case TokenKind::KwNot:
                out.intValue = qbx64::detail::OpNot(asInt(val));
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
                return static_cast<long double>(v.intValue);
            };

            auto asInt = [](const ConstValue &v) -> int64_t {
                if (v.isFloat) {
                    return static_cast<int64_t>(v.floatValue);
                }
                return v.intValue;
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
                out.intValue = asInt(lhs) / asInt(rhs);
                return true;
            case TokenKind::KwMod:
                if (lhs.isString || rhs.isString) {
                    return false;
                }
                out.intValue = asInt(lhs) % asInt(rhs);
                return true;
            case TokenKind::Caret: {
                // Power operator: base ^ exponent
                if (lhs.isString || rhs.isString) {
                    return false;
                }
                long double base = asFloat(lhs);
                long double exp = asFloat(rhs);
                long double result = std::pow(base, exp);
                if (useFloat) {
                    out.isFloat = true;
                    out.floatValue = result;
                    out.intValue = static_cast<int64_t>(result);
                } else {
                    out.intValue = static_cast<int64_t>(result);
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
                } else {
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
                out.intValue = cond ? -1 : 0;
                return true;
            }
            case TokenKind::KwAnd:
                out.intValue = qbx64::detail::OpAnd(asInt(lhs), asInt(rhs));
                return true;
            case TokenKind::KwExtAndAlso:
                out.intValue = qbx64::detail::OpAndAlso(asInt(lhs), asInt(rhs));
                return true;
            case TokenKind::KwOr:
                out.intValue = qbx64::detail::OpOr(asInt(lhs), asInt(rhs));
                return true;
            case TokenKind::KwExtOrElse:
                out.intValue = qbx64::detail::OpOrElse(asInt(lhs), asInt(rhs));
                return true;
            case TokenKind::KwXor:
                out.intValue = qbx64::detail::OpXor(asInt(lhs), asInt(rhs));
                return true;
            case TokenKind::KwEqv:
                out.intValue = qbx64::detail::OpEqv(asInt(lhs), asInt(rhs));
                return true;
            case TokenKind::KwImp:
                out.intValue = qbx64::detail::OpImp(asInt(lhs), asInt(rhs));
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

    inline void SemanticAnalyzer::StoreConstSymbolValue_(Symbol &symbol, const ConstValue &value) {
        symbol.constIsStr = value.isString;
        symbol.constIsFloat = value.isFloat && !value.isString;
        symbol.constStr = value.stringValue;
        symbol.constFloat = value.floatValue;
        symbol.constInt = value.intValue;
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
            out.floatValue = value.isFloat ? value.floatValue : static_cast<long double>(value.intValue);
            out.intValue = static_cast<int64_t>(out.floatValue);
            return out;
        }

        out.isString = false;
        out.isFloat = false;
        int64_t baseInt = value.isFloat ? static_cast<int64_t>(value.floatValue) : value.intValue;

        switch (target.kind) {
        case TypeRef::Kind::Byte:
            out.intValue = static_cast<int64_t>(static_cast<int8_t>(baseInt));
            break;
        case TypeRef::Kind::Integer:
            out.intValue = static_cast<int64_t>(static_cast<int16_t>(baseInt));
            break;
        case TypeRef::Kind::Long:
            out.intValue = static_cast<int64_t>(static_cast<int32_t>(baseInt));
            break;
        case TypeRef::Kind::Integer64:
            out.intValue = static_cast<int64_t>(baseInt);
            break;
        case TypeRef::Kind::UnsignedByte:
            out.intValue = static_cast<int64_t>(static_cast<uint8_t>(baseInt));
            break;
        case TypeRef::Kind::UnsignedInteger:
            out.intValue = static_cast<int64_t>(static_cast<uint16_t>(baseInt));
            break;
        case TypeRef::Kind::UnsignedLong:
            out.intValue = static_cast<int64_t>(static_cast<uint32_t>(baseInt));
            break;
        case TypeRef::Kind::UnsignedInteger64:
            out.intValue = static_cast<int64_t>(static_cast<uint64_t>(baseInt));
            break;
        default:
            out.intValue = baseInt;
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

} // namespace qbx64
