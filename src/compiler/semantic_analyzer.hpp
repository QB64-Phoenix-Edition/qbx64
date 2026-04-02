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
#include <cctype>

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
    return defaults_.For(static_cast<char>(name.front()));
  }

  inline void SemanticAnalyzer::AnalyzeDim_(DimStmt &dim) {
    for (DimDecl &decl : dim.decls) {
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
    if (cst.value) {
      AnalyzeExpr_(*cst.value);
    }
    std::shared_ptr<TypeRef> type = cst.value && cst.value->type ? cst.value->type : BuiltinType::Single();
    Symbol symbol(SymbolKind::Constant, cst.name, type, cst.location);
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
    symbols_.PushScope(sub.name);
    inSub_ = true;
    if (sub.body) {
      AnalyzeStmt_(*sub.body);
    }
    inSub_ = false;
    symbols_.PopScope();
  }

  inline void SemanticAnalyzer::AnalyzeFunctionDef_(FunctionDefStmt &fn) {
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
    Symbol symbol(decl.isSub ? SymbolKind::Sub : SymbolKind::Function, decl.name,
            decl.isSub ? nullptr : types_.Intern(decl.returnType), decl.location);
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
    lit.type = BuiltinType::Double();
  }

  inline void SemanticAnalyzer::AnalyzeStringLiteral_(StringLiteralExpr &lit) {
    lit.type = BuiltinType::String();
  }

  inline void SemanticAnalyzer::AnalyzeVariable_(VariableExpr &var) {
    if (Symbol *symbol = symbols_.Lookup(var.name)) {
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
    if (upper == "_NEWIMAGE" || upper == "_DEST" || upper == "_SOURCE" || upper == "_FREEIMAGE" || upper == "SCREEN" ||
      upper == "_OPENHOST" || upper == "_OPENCLIENT") {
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
