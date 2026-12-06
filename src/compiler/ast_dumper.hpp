// QBX64 Compiler
// Copyright (c) 2026, QB64 Phoenix Edition Team

#pragma once

#include "ast.hpp"
#include <cstdio>
#include <string>
#include <string_view>
#include <typeinfo>

namespace QBC {

    class AstDumper {
      public:
        static void Dump(const TranslationUnit &tu) {
            std::printf("TranslationUnit: %s\n", tu.fileName.c_str());
            for (const auto &stmt : tu.statements) {
                DumpStmt(stmt.get(), 1);
            }
        }

      private:
        static void PrintIndent(int indent) {
            for (int i = 0; i < indent; ++i) {
                std::printf("  ");
            }
        }

        static void DumpExpr(const Expr *expr, int indent) {
            PrintIndent(indent);
            if (!expr) {
                std::printf("<null expr>\n");
                return;
            }

            std::printf("[%s]", expr->NodeKind().data());
            if (auto var = dynamic_cast<const VariableExpr *>(expr)) {
                std::printf(" name='%s'\n", var->name.c_str());
            } else if (auto lit = dynamic_cast<const IntLiteralExpr *>(expr)) {
                std::printf(" value='%lld'\n", static_cast<long long>(lit->value));
            } else if (auto lit = dynamic_cast<const FloatLiteralExpr *>(expr)) {
                std::printf(" value='%Lf'\n", lit->value);
            } else if (auto lit = dynamic_cast<const StringLiteralExpr *>(expr)) {
                std::printf(" value='%s'\n", lit->value.c_str());
            } else if (auto bin = dynamic_cast<const BinaryExpr *>(expr)) {
                std::printf(" op=%d\n", static_cast<int>(bin->op));
                DumpExpr(bin->left.get(), indent + 1);
                DumpExpr(bin->right.get(), indent + 1);
            } else if (auto un = dynamic_cast<const UnaryExpr *>(expr)) {
                std::printf(" op=%d\n", static_cast<int>(un->op));
                DumpExpr(un->operand.get(), indent + 1);
            } else if (auto call = dynamic_cast<const CallExpr *>(expr)) {
                std::printf(" name='%s'\n", call->name.c_str());
                for (const auto &arg : call->args) {
                    DumpExpr(arg.get(), indent + 1);
                }
            } else if (auto idx = dynamic_cast<const IndexExpr *>(expr)) {
                std::printf("\n");
                DumpExpr(idx->object.get(), indent + 1);
                for (const auto &arg : idx->indices) {
                    DumpExpr(arg.get(), indent + 1);
                }
            } else if (auto mem = dynamic_cast<const MemberExpr *>(expr)) {
                std::printf(" member='%s'\n", mem->member.c_str());
                DumpExpr(mem->object.get(), indent + 1);
            } else if (auto cast = dynamic_cast<const CastExpr *>(expr)) {
                std::printf("\n");
                DumpExpr(cast->inner.get(), indent + 1);
            } else {
                std::printf("\n");
            }
        }

        static void DumpStmt(const Stmt *stmt, int indent) {
            PrintIndent(indent);
            if (!stmt) {
                std::printf("<null stmt>\n");
                return;
            }

            std::printf("[%s]", stmt->NodeKind().data());

            if (auto asgn = dynamic_cast<const AssignStmt *>(stmt)) {
                std::printf("\n");
                DumpExpr(asgn->lvalue.get(), indent + 1);
                DumpExpr(asgn->rvalue.get(), indent + 1);
            } else if (auto call = dynamic_cast<const CallStmt *>(stmt)) {
                std::printf(" name='%s'\n", call->name.c_str());
                for (const auto &arg : call->args) {
                    DumpExpr(arg.get(), indent + 1);
                }
            } else if (auto ifstmt = dynamic_cast<const IfStmt *>(stmt)) {
                std::printf("\n");
                for (const auto &branch : ifstmt->branches) {
                    PrintIndent(indent + 1);
                    std::printf("Branch:\n");
                    if (branch.condition) {
                        DumpExpr(branch.condition.get(), indent + 2);
                    } else {
                        PrintIndent(indent + 2);
                        std::printf("<else>\n");
                    }
                    DumpStmt(branch.body.get(), indent + 2);
                }
            } else if (auto forstmt = dynamic_cast<const ForStmt *>(stmt)) {
                std::printf(" var='%s'\n", forstmt->var.c_str());
                DumpExpr(forstmt->start.get(), indent + 1);
                DumpExpr(forstmt->limit.get(), indent + 1);
                if (forstmt->step)
                    DumpExpr(forstmt->step->get(), indent + 1);
                DumpStmt(forstmt->body.get(), indent + 1);
            } else if (auto whilestmt = dynamic_cast<const WhileStmt *>(stmt)) {
                std::printf("\n");
                DumpExpr(whilestmt->condition.get(), indent + 1);
                DumpStmt(whilestmt->body.get(), indent + 1);
            } else if (auto dostmt = dynamic_cast<const DoLoopStmt *>(stmt)) {
                std::printf("\n");
                if (dostmt->preCondition)
                    DumpExpr(dostmt->preCondition->get(), indent + 1);
                if (dostmt->postCondition)
                    DumpExpr(dostmt->postCondition->get(), indent + 1);
                DumpStmt(dostmt->body.get(), indent + 1);
            } else if (auto selstmt = dynamic_cast<const SelectStmt *>(stmt)) {
                std::printf("\n");
                DumpExpr(selstmt->testExpr.get(), indent + 1);
                for (const auto &cas : selstmt->cases) {
                    PrintIndent(indent + 1);
                    std::printf("Case:\n");
                    for (const auto &range : cas.ranges) {
                        DumpExpr(range.low.get(), indent + 2);
                        if (range.high)
                            DumpExpr(range.high->get(), indent + 2);
                    }
                    DumpStmt(cas.body.get(), indent + 2);
                }
            } else if (auto subdef = dynamic_cast<const SubDefStmt *>(stmt)) {
                std::printf(" name='%s'\n", subdef->name.c_str());
                DumpStmt(subdef->body.get(), indent + 1);
            } else if (auto funcdef = dynamic_cast<const FunctionDefStmt *>(stmt)) {
                std::printf(" name='%s'\n", funcdef->name.c_str());
                DumpStmt(funcdef->body.get(), indent + 1);
            } else if (auto print = dynamic_cast<const PrintStmt *>(stmt)) {
                std::printf("\n");
                for (const auto &item : print->items) {
                    if (item.expr)
                        DumpExpr(item.expr.get(), indent + 1);
                }
            } else {
                std::printf("\n");
            }
        }
    };

} // namespace QBC
