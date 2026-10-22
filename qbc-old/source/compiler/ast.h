#ifndef QBCOMPILER_AST_H
#define QBCOMPILER_AST_H

#include "lexer.h"
#include <cstdint>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace compiler {

    // Forward declarations
    class ASTVisitor;
    class ASTNode;

    // Type enumeration for BASIC types
    enum class BasicType { INTEGER, LONG, SINGLE, DOUBLE, STRING, USER_DEFINED, UNKNOWN };

    // Convert type string to BasicType
    BasicType string_to_type(const std::string &type_str);

    // Convert BasicType to string
    const char *type_to_string(BasicType type);

    // Base class for all AST nodes
    class ASTNode {
      public:
        virtual ~ASTNode() = default;
        virtual void accept(ASTVisitor &visitor) = 0;
        virtual SourceLocation location() const = 0;
    };

    // Expression nodes
    class Expression : public ASTNode {
      public:
        virtual ~Expression() = default;
        virtual BasicType get_type() const = 0;
    };

    // Integer literal
    class IntegerLiteral : public Expression {
      public:
        int64_t value;
        SourceLocation loc;

        IntegerLiteral(int64_t v, const SourceLocation &l) : value(v), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }

        BasicType get_type() const override {
            return BasicType::INTEGER;
        }
    };

    // Float literal
    class FloatLiteral : public Expression {
      public:
        double value;
        SourceLocation loc;

        FloatLiteral(double v, const SourceLocation &l) : value(v), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }

        BasicType get_type() const override {
            return BasicType::DOUBLE;
        }
    };

    // String literal
    class StringLiteral : public Expression {
      public:
        std::string value;
        SourceLocation loc;

        StringLiteral(const std::string &v, const SourceLocation &l) : value(v), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }

        BasicType get_type() const override {
            return BasicType::STRING;
        }
    };

    // Variable reference
    class Variable : public Expression {
      public:
        std::string name;
        BasicType type;
        SourceLocation loc;

        Variable(const std::string &n, BasicType t, const SourceLocation &l) : name(n), type(t), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }

        BasicType get_type() const override {
            return type;
        }
    };

    // Array access
    class ArrayAccess : public Expression {
      public:
        std::string array_name;
        std::vector<std::unique_ptr<Expression>> indices;
        BasicType element_type;
        SourceLocation loc;

        ArrayAccess(const std::string &name, BasicType t, const SourceLocation &l) : array_name(name), element_type(t), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }

        BasicType get_type() const override {
            return element_type;
        }
    };

    // Binary operation
    class BinaryOp : public Expression {
      public:
        enum class Op { ADD, SUB, MUL, DIV, INT_DIV, MOD, POWER, EQ, NE, LT, GT, LE, GE, AND, OR, XOR, EQV, IMP };

        std::unique_ptr<Expression> left;
        Op op;
        std::unique_ptr<Expression> right;
        BasicType result_type;
        SourceLocation loc;

        BinaryOp(std::unique_ptr<Expression> l, Op o, std::unique_ptr<Expression> r, BasicType t, const SourceLocation &lloc)
            : left(std::move(l)), op(o), right(std::move(r)), result_type(t), loc(lloc) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }

        BasicType get_type() const override {
            return result_type;
        }

        static const char *op_to_string(Op op);
    };

    // Unary operation
    class UnaryOp : public Expression {
      public:
        enum class Op { NOT, NEG, PLUS };

        std::unique_ptr<Expression> operand;
        Op op;
        BasicType result_type;
        SourceLocation loc;

        UnaryOp(std::unique_ptr<Expression> e, Op o, BasicType t, const SourceLocation &l) : operand(std::move(e)), op(o), result_type(t), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }

        BasicType get_type() const override {
            return result_type;
        }

        static const char *op_to_string(Op op);
    };

    // Function call
    class FunctionCall : public Expression {
      public:
        std::string function_name;
        std::vector<std::unique_ptr<Expression>> arguments;
        BasicType return_type;
        SourceLocation loc;

        FunctionCall(const std::string &name, BasicType t, const SourceLocation &l) : function_name(name), return_type(t), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }

        BasicType get_type() const override {
            return return_type;
        }
    };

    // Statement nodes
    class Statement : public ASTNode {
      public:
        int line_number = 0;             // Optional line number (0 if none)
        std::unique_ptr<Statement> prev; // Previous statement in linked list
        virtual ~Statement() = default;

        void set_prev(std::unique_ptr<Statement> p) {
            prev = std::move(p);
        }
    };

    // Assignment statement
    class Assignment : public Statement {
      public:
        std::unique_ptr<Expression> target;
        std::unique_ptr<Expression> value;
        SourceLocation loc;

        Assignment(std::unique_ptr<Expression> t, std::unique_ptr<Expression> v, const SourceLocation &l) : target(std::move(t)), value(std::move(v)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // PRINT statement
    class PrintStatement : public Statement {
      public:
        struct PrintItem {
            std::unique_ptr<Expression> expr;
            bool tab;    // Use TAB() instead of comma
            bool spc;    // Use SPC() for spacing
            int tab_pos; // Position for TAB()

            PrintItem() : tab(false), spc(false), tab_pos(0) {}

            PrintItem(std::unique_ptr<Expression> e, bool t, int pos) : expr(std::move(e)), tab(t), spc(false), tab_pos(pos) {}

            // Move constructor/assignment
            PrintItem(PrintItem &&other) noexcept = default;
            PrintItem &operator=(PrintItem &&other) noexcept = default;

            // Disable copy
            PrintItem(const PrintItem &) = delete;
            PrintItem &operator=(const PrintItem &) = delete;
        };

        std::vector<PrintItem> items;
        SourceLocation loc;

        PrintStatement(const SourceLocation &l) : loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // INPUT statement
    class InputStatement : public Statement {
      public:
        std::string prompt;
        std::vector<std::string> variables;
        SourceLocation loc;

        InputStatement(const std::string &p, const SourceLocation &l) : prompt(p), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // WRITE statement
    class WriteStatement : public Statement {
      public:
        std::vector<std::unique_ptr<Expression>> expressions;
        SourceLocation loc;

        WriteStatement(const SourceLocation &l) : loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // VIEW PRINT statement
    class ViewPrintStatement : public Statement {
      public:
        std::unique_ptr<Expression> top;
        std::unique_ptr<Expression> bottom;
        SourceLocation loc;

        ViewPrintStatement(std::unique_ptr<Expression> t, std::unique_ptr<Expression> b, const SourceLocation &l)
            : top(std::move(t)), bottom(std::move(b)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // LINE INPUT statement
    class LineInputStatement : public Statement {
      public:
        std::string prompt;
        std::string variable;
        SourceLocation loc;

        LineInputStatement(const std::string &p, const std::string &var, const SourceLocation &l) : prompt(p), variable(var), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // IF statement
    class IfStatement : public Statement {
      public:
        struct ElseIfClause {
            std::unique_ptr<Expression> condition;
            std::vector<std::unique_ptr<Statement>> statements;
        };

        std::unique_ptr<Expression> condition;
        std::vector<std::unique_ptr<Statement>> then_block;
        std::vector<ElseIfClause> elseif_blocks;
        std::vector<std::unique_ptr<Statement>> else_block;
        SourceLocation loc;

        IfStatement(std::unique_ptr<Expression> c, const SourceLocation &l) : condition(std::move(c)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // FOR loop
    class ForStatement : public Statement {
      public:
        std::string loop_var;
        std::unique_ptr<Expression> start;
        std::unique_ptr<Expression> end;
        std::unique_ptr<Expression> step;
        std::vector<std::unique_ptr<Statement>> body;
        SourceLocation loc;

        ForStatement(const std::string &var, const SourceLocation &l) : loop_var(var), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // DO loop
    class DoStatement : public Statement {
      public:
        enum class Type { DO_WHILE, DO_UNTIL, LOOP_WHILE, LOOP_UNTIL, LOOP_FOREVER };

        Type type;
        std::unique_ptr<Expression> condition;
        std::vector<std::unique_ptr<Statement>> body;
        SourceLocation loc;

        DoStatement(Type t, const SourceLocation &l) : type(t), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // WHILE loop
    class WhileStatement : public Statement {
      public:
        std::unique_ptr<Expression> condition;
        std::vector<std::unique_ptr<Statement>> body;
        SourceLocation loc;

        WhileStatement(std::unique_ptr<Expression> c, const SourceLocation &l) : condition(std::move(c)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // SELECT CASE statement
    class SelectCaseStatement : public Statement {
      public:
        struct CaseClause {
            std::vector<std::unique_ptr<Expression>> conditions;
            std::vector<std::unique_ptr<Statement>> statements;
        };

        std::unique_ptr<Expression> test_expr;
        std::vector<CaseClause> cases;
        std::vector<std::unique_ptr<Statement>> case_else;
        SourceLocation loc;

        SelectCaseStatement(std::unique_ptr<Expression> e, const SourceLocation &l) : test_expr(std::move(e)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // GOTO statement
    class GotoStatement : public Statement {
      public:
        int line_number;
        std::string label;
        bool is_label;
        SourceLocation loc;

        GotoStatement(int ln, const SourceLocation &l) : line_number(ln), is_label(false), loc(l) {}

        GotoStatement(const std::string &lbl, const SourceLocation &l) : label(lbl), is_label(true), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // GOSUB statement
    class GosubStatement : public Statement {
      public:
        int line_number;
        std::string label;
        bool is_label;
        SourceLocation loc;

        GosubStatement(int ln, const SourceLocation &l) : line_number(ln), is_label(false), loc(l) {}

        GosubStatement(const std::string &lbl, const SourceLocation &l) : label(lbl), is_label(true), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // RETURN statement
    class ReturnStatement : public Statement {
      public:
        int target_line; // Optional line number (0 if not specified)
        std::string target_label; // Optional label (empty if not specified)
        bool has_target;
        SourceLocation loc;

        ReturnStatement(int target, const std::string &label, bool has_target_, const SourceLocation &l)
            : target_line(target), target_label(label), has_target(has_target_), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // RESUME statement
    class ResumeStatement : public Statement {
      public:
        enum ResumeType {
            RESUME_0,       // RESUME or RESUME 0
            RESUME_NEXT,     // RESUME NEXT
            RESUME_LABEL    // RESUME line_number or label
        };
        
        ResumeType type;
        int target_line;     // For RESUME_LABEL with line number
        std::string target_label;  // For RESUME_LABEL with label
        SourceLocation loc;

        ResumeStatement(ResumeType t, const SourceLocation &l) : type(t), target_line(0), loc(l) {}
        ResumeStatement(int line, const SourceLocation &l) : type(RESUME_LABEL), target_line(line), loc(l) {}
        ResumeStatement(const std::string &label, const SourceLocation &l) : type(RESUME_LABEL), target_line(0), target_label(label), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // EXIT statement
    class ExitStatement : public Statement {
      public:
        enum class ExitType { FOR, DO, WHILE, FUNCTION, SUB };

        ExitType exit_type;
        SourceLocation loc;

        ExitStatement(ExitType t, const SourceLocation &l) : exit_type(t), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // CHAIN statement
    class ChainStatement : public Statement {
      public:
        std::unique_ptr<Expression> program_name;
        SourceLocation loc;

        ChainStatement(std::unique_ptr<Expression> prog_name, const SourceLocation &l)
            : program_name(std::move(prog_name)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // RUN statement
    class RunStatement : public Statement {
      public:
        std::unique_ptr<Expression> program_name;
        SourceLocation loc;

        RunStatement(std::unique_ptr<Expression> prog_name, const SourceLocation &l)
            : program_name(std::move(prog_name)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // ON GOTO statement
    class OnGotoStatement : public Statement {
      public:
        std::unique_ptr<Expression> expression;
        std::vector<int> line_numbers;
        std::vector<std::string> labels;
        bool is_gosub;
        SourceLocation loc;

        OnGotoStatement(std::unique_ptr<Expression> expr, const std::vector<int> &lines, const std::vector<std::string> &lbls, bool gosub, const SourceLocation &l)
            : expression(std::move(expr)), line_numbers(lines), labels(lbls), is_gosub(gosub), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // END statement
    class EndStatement : public Statement {
      public:
        SourceLocation loc;

        EndStatement(const SourceLocation &l) : loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // STOP statement
    class StopStatement : public Statement {
      public:
        SourceLocation loc;

        StopStatement(const SourceLocation &l) : loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // SYSTEM statement
    class SystemStatement : public Statement {
      public:
        std::unique_ptr<Expression> exit_code; // Optional exit code (defaults to 0)
        SourceLocation loc;

        SystemStatement(std::unique_ptr<Expression> code, const SourceLocation &l) : exit_code(std::move(code)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // SHELL statement
    class ShellStatement : public Statement {
      public:
        std::unique_ptr<Expression> command; // Shell command to execute
        SourceLocation loc;

        ShellStatement(std::unique_ptr<Expression> cmd, const SourceLocation &l) : command(std::move(cmd)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // PCOPY statement
    class PCopyStatement : public Statement {
      public:
        std::unique_ptr<Expression> source_page;
        std::unique_ptr<Expression> dest_page;
        SourceLocation loc;

        PCopyStatement(std::unique_ptr<Expression> src, std::unique_ptr<Expression> dst, const SourceLocation &l)
            : source_page(std::move(src)), dest_page(std::move(dst)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // ERROR statement
    class ErrorStatement : public Statement {
      public:
        std::unique_ptr<Expression> error_code; // Error code to trigger
        SourceLocation loc;

        ErrorStatement(std::unique_ptr<Expression> code, const SourceLocation &l) : error_code(std::move(code)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // Expression statement (standalone expression used as a statement)
    class ExpressionStatement : public Statement {
      public:
        std::unique_ptr<Expression> expr;
        SourceLocation loc;

        ExpressionStatement(std::unique_ptr<Expression> e, const SourceLocation &l) : expr(std::move(e)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // DIM statement
    class DimStatement : public Statement {
      public:
        struct ArrayDecl {
            std::string name;
            BasicType type;
            std::vector<std::unique_ptr<Expression>> dimensions;
            bool is_user_type = false;
            std::string user_type_name;
        };

        std::vector<ArrayDecl> arrays;
        SourceLocation loc;

        DimStatement(const SourceLocation &l) : loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // REDIM statement
    class RedimStatement : public Statement {
      public:
        struct ArrayDecl {
            std::string name;
            BasicType type;
            std::vector<std::unique_ptr<Expression>> dimensions;
            bool is_user_type = false;
            std::string user_type_name;
        };

        std::vector<ArrayDecl> arrays;
        bool preserve;
        SourceLocation loc;

        RedimStatement(bool p, const SourceLocation &l) : preserve(p), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // CONST statement
    class ConstStatement : public Statement {
      public:
        struct ConstDecl {
            std::string name;
            BasicType type;
            std::unique_ptr<Expression> value;
        };

        std::vector<ConstDecl> constants;
        SourceLocation loc;

        ConstStatement(const SourceLocation &l) : loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // Member access (variable.field)
    class MemberAccess : public Expression {
      public:
        std::unique_ptr<Expression> object;
        std::string field_name;
        SourceLocation loc;

        MemberAccess(std::unique_ptr<Expression> obj, const std::string &field, const SourceLocation &l)
            : object(std::move(obj)), field_name(field), loc(l) {}

        BasicType get_type() const override {
            return BasicType::UNKNOWN;
        }

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // TYPE definition (user-defined type)
    class TypeDefinition : public Statement {
      public:
        struct Field {
            std::string name;
            BasicType type;
            std::string user_type_name; // For user-defined type fields
            std::vector<int> array_dimensions; // For array fields
        };

        std::string type_name;
        std::vector<Field> fields;
        SourceLocation loc;

        TypeDefinition(const std::string &name, const SourceLocation &l) : type_name(name), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // DECLARE statement
    class DeclareStatement : public Statement {
      public:
        bool is_function;
        std::string name;
        std::vector<std::pair<std::string, BasicType>> parameters;
        BasicType return_type;
        SourceLocation loc;

        DeclareStatement(bool func, const std::string &n, const SourceLocation &l) : is_function(func), name(n), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // SUB definition
    class SubDefinition : public Statement {
      public:
        struct Parameter {
            std::string name;
            BasicType type;
            bool by_ref; // BYREF vs BYVAL
        };

        std::string name;
        std::vector<Parameter> parameters;
        std::vector<std::unique_ptr<Statement>> body;
        bool is_static;
        SourceLocation loc;

        SubDefinition(const std::string &n, const SourceLocation &l) : name(n), is_static(false), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // FUNCTION definition
    class FunctionDefinition : public Statement {
      public:
        struct Parameter {
            std::string name;
            BasicType type;
            bool by_ref;
        };

        std::string name;
        std::vector<Parameter> parameters;
        BasicType return_type;
        std::vector<std::unique_ptr<Statement>> body;
        bool is_static;
        SourceLocation loc;

        FunctionDefinition(const std::string &n, const SourceLocation &l) : name(n), is_static(false), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // CALL statement
    class CallStatement : public Statement {
      public:
        std::string sub_name;
        std::vector<std::unique_ptr<Expression>> arguments;
        SourceLocation loc;

        CallStatement(const std::string &name, const SourceLocation &l) : sub_name(name), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // CLS statement
    class ClsStatement : public Statement {
      public:
        int type; // 0=entire screen, 1=graphics viewport, 2=text viewport, -1=auto
        SourceLocation loc;

        ClsStatement(int t, const SourceLocation &l) : type(t), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // CLEAR statement
    class ClearStatement : public Statement {
      public:
        SourceLocation loc;

        ClearStatement(const SourceLocation &l) : loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // ERASE statement
    class EraseStatement : public Statement {
      public:
        std::vector<std::string> array_names; // List of array names to erase
        SourceLocation loc;

        EraseStatement(std::vector<std::string> names, const SourceLocation &l) : array_names(std::move(names)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // BEEP statement
    class BeepStatement : public Statement {
      public:
        SourceLocation loc;

        BeepStatement(const SourceLocation &l) : loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // SOUND statement
    class SoundStatement : public Statement {
      public:
        std::unique_ptr<Expression> frequency; // Frequency in Hz
        std::unique_ptr<Expression> duration;  // Duration in clock ticks
        std::unique_ptr<Expression> volume;    // Volume (0-15, optional)
        SourceLocation loc;

        SoundStatement(std::unique_ptr<Expression> f, std::unique_ptr<Expression> d,
                      std::unique_ptr<Expression> v, const SourceLocation &l)
            : frequency(std::move(f)), duration(std::move(d)), volume(std::move(v)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // 3-channel SOUND statement (Tandy/PCjr)
    class Sound3Statement : public Statement {
      public:
        std::unique_ptr<Expression> frequency; // Frequency in Hz
        std::unique_ptr<Expression> duration;  // Duration in clock ticks
        std::unique_ptr<Expression> volume;    // Volume (0-15)
        std::unique_ptr<Expression> voice;     // Voice/channel (0-3)
        SourceLocation loc;

        Sound3Statement(std::unique_ptr<Expression> f, std::unique_ptr<Expression> d,
                        std::unique_ptr<Expression> v, std::unique_ptr<Expression> ch,
                        const SourceLocation &l)
            : frequency(std::move(f)), duration(std::move(d)), volume(std::move(v)),
              voice(std::move(ch)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // BEEP switch (Tandy/PCjr)
    class BeepSwitchStatement : public Statement {
      public:
        std::string state; // ON or OFF
        SourceLocation loc;

        BeepSwitchStatement(const std::string &s, const SourceLocation &l)
            : state(s), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // SOUND switch (Tandy/PCjr)
    class SoundSwitchStatement : public Statement {
      public:
        std::string state; // ON or OFF
        SourceLocation loc;

        SoundSwitchStatement(const std::string &s, const SourceLocation &l)
            : state(s), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // NOISE statement (Tandy/PCjr)
    class NoiseStatement : public Statement {
      public:
        std::unique_ptr<Expression> source;   // Noise source (0-7)
        std::unique_ptr<Expression> volume;   // Volume (0-15)
        std::unique_ptr<Expression> duration; // Duration
        SourceLocation loc;

        NoiseStatement(std::unique_ptr<Expression> s, std::unique_ptr<Expression> v, std::unique_ptr<Expression> d, const SourceLocation &l)
            : source(std::move(s)), volume(std::move(v)), duration(std::move(d)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // PLAY statement (Tandy/PCjr)
    class PlayStatement : public Statement {
      public:
        std::vector<std::unique_ptr<Expression>> music_strings; // Multiple music strings (up to 3 for Tandy/PCjr)
        SourceLocation loc;

        PlayStatement(std::vector<std::unique_ptr<Expression>> s, const SourceLocation &l)
            : music_strings(std::move(s)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // PLAY function (Tandy/PCjr)
    class PlayFunction : public Expression {
      public:
        SourceLocation loc;

        PlayFunction(const SourceLocation &l) : loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // PLAY switch (Tandy/PCjr) - event trapping
    class PlaySwitchStatement : public Statement {
      public:
        std::string state; // ON, OFF, or STOP
        SourceLocation loc;

        PlaySwitchStatement(const std::string &s, const SourceLocation &l)
            : state(s), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // RANDOMIZE statement
    class RandomizeStatement : public Statement {
      public:
        std::unique_ptr<Expression> seed; // Optional seed expression
        SourceLocation loc;

        RandomizeStatement(std::unique_ptr<Expression> s, const SourceLocation &l) : seed(std::move(s)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // SLEEP statement
    class SleepStatement : public Statement {
      public:
        std::unique_ptr<Expression> duration; // Duration in seconds (optional, defaults to 1)
        SourceLocation loc;

        SleepStatement(std::unique_ptr<Expression> d, const SourceLocation &l) : duration(std::move(d)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // KILL statement
    class KillStatement : public Statement {
      public:
        std::unique_ptr<Expression> filename; // File path to delete
        SourceLocation loc;

        KillStatement(std::unique_ptr<Expression> f, const SourceLocation &l) : filename(std::move(f)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // LSET statement
    class LsetStatement : public Statement {
      public:
        std::unique_ptr<Expression> destination; // Destination variable
        std::unique_ptr<Expression> source;      // Source expression
        SourceLocation loc;

        LsetStatement(std::unique_ptr<Expression> dest, std::unique_ptr<Expression> src, const SourceLocation &l)
            : destination(std::move(dest)), source(std::move(src)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // MID$ statement (string modification)
    class MidStatement : public Statement {
      public:
        std::unique_ptr<Expression> target;      // String variable to modify
        std::unique_ptr<Expression> start;       // Starting position (1-based)
        std::unique_ptr<Expression> length;      // Length (optional)
        std::unique_ptr<Expression> replacement; // Replacement string
        SourceLocation loc;

        MidStatement(std::unique_ptr<Expression> tgt, std::unique_ptr<Expression> st, std::unique_ptr<Expression> len, std::unique_ptr<Expression> repl,
                     const SourceLocation &l)
            : target(std::move(tgt)), start(std::move(st)), length(std::move(len)), replacement(std::move(repl)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // RSET statement
    class RsetStatement : public Statement {
      public:
        std::unique_ptr<Expression> destination; // Destination variable
        std::unique_ptr<Expression> source;      // Source expression
        SourceLocation loc;

        RsetStatement(std::unique_ptr<Expression> dest, std::unique_ptr<Expression> src, const SourceLocation &l)
            : destination(std::move(dest)), source(std::move(src)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // MKDIR statement
    class MkdirStatement : public Statement {
      public:
        std::unique_ptr<Expression> pathname; // Directory path to create
        SourceLocation loc;

        MkdirStatement(std::unique_ptr<Expression> p, const SourceLocation &l) : pathname(std::move(p)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // RMDIR statement
    class RmdirStatement : public Statement {
      public:
        std::unique_ptr<Expression> pathname; // Directory path to remove
        SourceLocation loc;

        RmdirStatement(std::unique_ptr<Expression> p, const SourceLocation &l) : pathname(std::move(p)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // FILES statement
    class FilesStatement : public Statement {
      public:
        std::unique_ptr<Expression> pattern; // Optional file pattern (e.g., "*.BAS")
        SourceLocation loc;

        FilesStatement(std::unique_ptr<Expression> p, const SourceLocation &l) : pattern(std::move(p)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // CHDIR statement
    class ChdirStatement : public Statement {
      public:
        std::unique_ptr<Expression> pathname; // Directory path to change to
        SourceLocation loc;

        ChdirStatement(std::unique_ptr<Expression> p, const SourceLocation &l) : pathname(std::move(p)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // NAME statement
    class NameStatement : public Statement {
      public:
        std::unique_ptr<Expression> old_name; // Old filename
        std::unique_ptr<Expression> new_name; // New filename
        SourceLocation loc;

        NameStatement(std::unique_ptr<Expression> old, std::unique_ptr<Expression> newn, const SourceLocation &l)
            : old_name(std::move(old)), new_name(std::move(newn)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // LOCATE statement
    class LocateStatement : public Statement {
      public:
        std::unique_ptr<Expression> row;     // Optional row
        std::unique_ptr<Expression> col;     // Optional column
        std::unique_ptr<Expression> c_vis;   // Optional cursor visibility
        std::unique_ptr<Expression> c_start; // Optional cursor start scan line
        std::unique_ptr<Expression> c_stop;  // Optional cursor stop scan line
        SourceLocation loc;

        LocateStatement(const SourceLocation &l) : loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // COLOR statement
    class ColorStatement : public Statement {
      public:
        std::unique_ptr<Expression> foreground; // Optional foreground color
        std::unique_ptr<Expression> background; // Optional background color
        std::unique_ptr<Expression> border;     // Optional border color
        SourceLocation loc;

        ColorStatement(const SourceLocation &l) : loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // PSET statement
    class PsetStatement : public Statement {
      public:
        bool step;                         // STEP flag
        std::unique_ptr<Expression> x;     // X coordinate
        std::unique_ptr<Expression> y;     // Y coordinate
        std::unique_ptr<Expression> color; // Optional color
        SourceLocation loc;

        PsetStatement(bool s, const SourceLocation &l) : step(s), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // PRESET statement
    class PresetStatement : public Statement {
      public:
        bool step;                         // STEP flag
        std::unique_ptr<Expression> x;     // X coordinate
        std::unique_ptr<Expression> y;     // Y coordinate
        std::unique_ptr<Expression> color; // Optional color
        SourceLocation loc;

        PresetStatement(bool s, const SourceLocation &l) : step(s), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // LINE statement
    class LineStatement : public Statement {
      public:
        bool step1;                        // STEP flag for first point
        std::unique_ptr<Expression> x1;    // X coordinate of first point
        std::unique_ptr<Expression> y1;    // Y coordinate of first point
        bool step2;                        // STEP flag for second point
        std::unique_ptr<Expression> x2;    // X coordinate of second point (optional)
        std::unique_ptr<Expression> y2;    // Y coordinate of second point (optional)
        std::unique_ptr<Expression> color; // Optional color
        int fill_mode;                     // 0=none, 1=box, 2=box_filled
        std::unique_ptr<Expression> style; // Optional style
        SourceLocation loc;

        LineStatement(bool s1, const SourceLocation &l) : step1(s1), step2(false), fill_mode(0), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // CIRCLE statement
    class CircleStatement : public Statement {
      public:
        bool step;                               // STEP flag
        std::unique_ptr<Expression> x;           // X coordinate of center
        std::unique_ptr<Expression> y;           // Y coordinate of center
        std::unique_ptr<Expression> radius;      // Radius
        std::unique_ptr<Expression> color;       // Optional color
        std::unique_ptr<Expression> start_angle; // Optional start angle
        std::unique_ptr<Expression> end_angle;   // Optional end angle
        std::unique_ptr<Expression> aspect;      // Optional aspect ratio
        SourceLocation loc;

        CircleStatement(bool s, const SourceLocation &l) : step(s), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // PAINT statement
    class PaintStatement : public Statement {
      public:
        bool step;                                // STEP flag
        std::unique_ptr<Expression> x;            // X coordinate
        std::unique_ptr<Expression> y;            // Y coordinate
        std::unique_ptr<Expression> paint_color;  // Paint color (numeric or string)
        std::unique_ptr<Expression> border_color; // Optional border color
        std::unique_ptr<Expression> background;   // Optional background (string)
        bool is_string_pattern;                   // True if paint_color is a string pattern
        SourceLocation loc;

        PaintStatement(bool s, const SourceLocation &l) : step(s), is_string_pattern(false), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // SCREEN statement
    class ScreenStatement : public Statement {
      public:
        std::unique_ptr<Expression> mode;        // Screen mode (required)
        std::unique_ptr<Expression> colorswitch; // Color/monochrome switch (optional)
        std::unique_ptr<Expression> apage;       // Active video page (optional)
        std::unique_ptr<Expression> vpage;       // Visible video page (optional)
        SourceLocation loc;

        ScreenStatement(const SourceLocation &l) : loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // SWAP statement
    class SwapStatement : public Statement {
      public:
        std::unique_ptr<Expression> left;  // First variable
        std::unique_ptr<Expression> right; // Second variable
        SourceLocation loc;

        SwapStatement(const SourceLocation &l) : loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // OPEN statement
    class OpenStatement : public Statement {
      public:
        std::unique_ptr<Expression> filename;    // File name (string)
        std::unique_ptr<Expression> file_number; // File number (integer)
        std::string mode;                        // INPUT, OUTPUT, APPEND, RANDOM, BINARY
        std::string access;                      // READ, WRITE, READ WRITE (optional)
        std::string lock;                        // SHARED, LOCK READ, LOCK WRITE (optional)
        std::unique_ptr<Expression> reclen;      // Record length (optional, for RANDOM mode)
        SourceLocation loc;

        OpenStatement(const SourceLocation &l) : loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // CLOSE statement
    class CloseStatement : public Statement {
      public:
        std::vector<std::unique_ptr<Expression>> file_numbers; // File number(s) to close
        SourceLocation loc;

        CloseStatement(const SourceLocation &l) : loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // SEEK statement
    class SeekStatement : public Statement {
      public:
        std::unique_ptr<Expression> file_number; // File number
        std::unique_ptr<Expression> position;   // Position to seek to
        SourceLocation loc;

        SeekStatement(std::unique_ptr<Expression> fn, std::unique_ptr<Expression> pos, const SourceLocation &l)
            : file_number(std::move(fn)), position(std::move(pos)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // Label (line number or named label)
    class Label : public Statement {
      public:
        std::string label_name;
        bool is_number;
        SourceLocation loc;

        Label(int ln, const SourceLocation &l) : Statement(), label_name("L_" + std::to_string(ln)), is_number(true), loc(l) {
            Statement::line_number = ln; // Set inherited Statement::line_number
        }

        Label(const std::string &name, const SourceLocation &l) : Statement(), label_name(name), is_number(false), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // DATA statement
    class DataStatement : public Statement {
      public:
        std::vector<std::string> values;
        SourceLocation loc;

        DataStatement(const SourceLocation &l) : loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // DEF type statements (DEFINT, DEFSNG, DEFDBL, DEFSTR)
    class DefTypeStatement : public Statement {
      public:
        BasicType type;           // INTEGER, SINGLE, DOUBLE, or STRING
        std::string letter_range; // e.g., "A-C" or "X"
        SourceLocation loc;

        DefTypeStatement(BasicType t, const std::string &range, const SourceLocation &l) : type(t), letter_range(range), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // OPTION BASE statement
    class OptionBaseStatement : public Statement {
      public:
        int base; // 0 or 1
        SourceLocation loc;

        OptionBaseStatement(int b, const SourceLocation &l) : base(b), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // READ statement
    class ReadStatement : public Statement {
      public:
        std::vector<std::string> variables;
        SourceLocation loc;

        ReadStatement(const SourceLocation &l) : loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // RESTORE statement
    class RestoreStatement : public Statement {
      public:
        std::string label; // Optional label (identifier or line number)
        SourceLocation loc;

        RestoreStatement(const SourceLocation &l) : loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // ENVIRON statement
    class EnvironStatement : public Statement {
      public:
        std::string env_string; // Environment string (e.g., "PATH=/usr/bin")
        SourceLocation loc;

        EnvironStatement(const std::string &str, const SourceLocation &l) : env_string(str), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // GET statement - capture screen rectangle to array
    class GetStatement : public Statement {
      public:
        std::unique_ptr<Expression> x1;
        std::unique_ptr<Expression> y1;
        std::unique_ptr<Expression> x2;
        std::unique_ptr<Expression> y2;
        std::unique_ptr<Expression> array;
        SourceLocation loc;

        GetStatement(std::unique_ptr<Expression> x1_, std::unique_ptr<Expression> y1_, std::unique_ptr<Expression> x2_, std::unique_ptr<Expression> y2_,
                     std::unique_ptr<Expression> array_, const SourceLocation &l)
            : x1(std::move(x1_)), y1(std::move(y1_)), x2(std::move(x2_)), y2(std::move(y2_)), array(std::move(array_)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // PUT statement - draw array to screen
    class PutStatement : public Statement {
      public:
        std::unique_ptr<Expression> x;
        std::unique_ptr<Expression> y;
        std::unique_ptr<Expression> array;
        SourceLocation loc;

        PutStatement(std::unique_ptr<Expression> x_, std::unique_ptr<Expression> y_, std::unique_ptr<Expression> array_, const SourceLocation &l)
            : x(std::move(x_)), y(std::move(y_)), array(std::move(array_)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // PALETTE statement - change color attribute mappings
    class PaletteStatement : public Statement {
      public:
        std::unique_ptr<Expression> attribute;
        std::unique_ptr<Expression> color;
        SourceLocation loc;

        PaletteStatement(std::unique_ptr<Expression> attribute_, std::unique_ptr<Expression> color_, const SourceLocation &l)
            : attribute(std::move(attribute_)), color(std::move(color_)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // PRINT USING statement - formatted output
    class PrintUsingStatement : public Statement {
      public:
        std::unique_ptr<Expression> format_string;
        std::vector<std::unique_ptr<Expression>> expressions;
        SourceLocation loc;

        PrintUsingStatement(std::unique_ptr<Expression> format_, std::vector<std::unique_ptr<Expression>> exprs_, const SourceLocation &l)
            : format_string(std::move(format_)), expressions(std::move(exprs_)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // KEY statement - function key soft-key assignments
    class KeyStatement : public Statement {
      public:
        enum class KeyAction { ASSIGN, ON, OFF, LIST };
        KeyAction action;
        int key_number; // 1-10 for F1-F10, 30-31 for F11-F12
        std::unique_ptr<Expression> key_string; // For ASSIGN action
        SourceLocation loc;

        KeyStatement(KeyAction action_, int key_number_, std::unique_ptr<Expression> key_string_, const SourceLocation &l) 
            : action(action_), key_number(key_number_), key_string(std::move(key_string_)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // ON ERROR statement - error handling
    class OnErrorStatement : public Statement {
      public:
        enum class ErrorAction { GOTO, RESUME_NEXT };
        ErrorAction action;
        std::string label; // For GOTO action
        SourceLocation loc;

        OnErrorStatement(ErrorAction action_, const std::string &label_, const SourceLocation &l) : action(action_), label(label_), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // WIDTH statement - set screen or file width
    class WidthStatement : public Statement {
      public:
        std::unique_ptr<Expression> columns; // Screen columns (required)
        std::unique_ptr<Expression> rows;    // Screen rows (optional)
        SourceLocation loc;

        WidthStatement(std::unique_ptr<Expression> columns_, std::unique_ptr<Expression> rows_, const SourceLocation &l)
            : columns(std::move(columns_)), rows(std::move(rows_)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // VIEW statement - set graphics viewport
    class ViewStatement : public Statement {
      public:
        bool screen; // SCREEN flag for absolute coordinates
        std::unique_ptr<Expression> x1;
        std::unique_ptr<Expression> y1;
        std::unique_ptr<Expression> x2;
        std::unique_ptr<Expression> y2;
        std::unique_ptr<Expression> fill;
        std::unique_ptr<Expression> border;
        SourceLocation loc;

        ViewStatement(bool screen_, std::unique_ptr<Expression> x1_, std::unique_ptr<Expression> y1_, std::unique_ptr<Expression> x2_,
                      std::unique_ptr<Expression> y2_, std::unique_ptr<Expression> fill_, std::unique_ptr<Expression> border_, const SourceLocation &l)
            : screen(screen_), x1(std::move(x1_)), y1(std::move(y1_)), x2(std::move(x2_)), y2(std::move(y2_)), fill(std::move(fill_)),
              border(std::move(border_)), loc(l) {}

        void accept(ASTVisitor &visitor) override;

        SourceLocation location() const override {
            return loc;
        }
    };

    // Program AST
    class Program {
      public:
        std::vector<std::unique_ptr<Statement>> statements;
        std::vector<std::unique_ptr<SubDefinition>> subs;
        std::vector<std::unique_ptr<FunctionDefinition>> functions;
        std::vector<std::unique_ptr<TypeDefinition>> types;

        void accept(ASTVisitor &visitor);
    };

    // Visitor pattern for AST traversal
    class ASTVisitor {
      public:
        virtual ~ASTVisitor() = default;

        // Expression visitors
        virtual void visit(IntegerLiteral &node) = 0;
        virtual void visit(FloatLiteral &node) = 0;
        virtual void visit(StringLiteral &node) = 0;
        virtual void visit(Variable &node) = 0;
        virtual void visit(MemberAccess &node) = 0;
        virtual void visit(ArrayAccess &node) = 0;
        virtual void visit(BinaryOp &node) = 0;
        virtual void visit(UnaryOp &node) = 0;
        virtual void visit(FunctionCall &node) = 0;

        // Statement visitors
        virtual void visit(Assignment &node) = 0;
        virtual void visit(PrintStatement &node) = 0;
        virtual void visit(WriteStatement &node) = 0;
        virtual void visit(ViewPrintStatement &node) = 0;
        virtual void visit(LineInputStatement &node) = 0;
        virtual void visit(InputStatement &node) = 0;
        virtual void visit(IfStatement &node) = 0;
        virtual void visit(ForStatement &node) = 0;
        virtual void visit(DoStatement &node) = 0;
        virtual void visit(WhileStatement &node) = 0;
        virtual void visit(SelectCaseStatement &node) = 0;
        virtual void visit(GotoStatement &node) = 0;
        virtual void visit(GosubStatement &node) = 0;
        virtual void visit(ReturnStatement &node) = 0;
        virtual void visit(ChainStatement &node) = 0;
        virtual void visit(RunStatement &node) = 0;
        virtual void visit(ExitStatement &node) = 0;
        virtual void visit(ResumeStatement &node) = 0;
        virtual void visit(OnGotoStatement &node) = 0;
        virtual void visit(EndStatement &node) = 0;
        virtual void visit(StopStatement &node) = 0;
        virtual void visit(SystemStatement &node) = 0;
        virtual void visit(ShellStatement &node) = 0;
        virtual void visit(ErrorStatement &node) = 0;
        virtual void visit(ExpressionStatement &node) = 0;
        virtual void visit(DimStatement &node) = 0;
        virtual void visit(RedimStatement &node) = 0;
        virtual void visit(ConstStatement &node) = 0;
        virtual void visit(TypeDefinition &node) = 0;
        virtual void visit(DeclareStatement &node) = 0;
        virtual void visit(SubDefinition &node) = 0;
        virtual void visit(FunctionDefinition &node) = 0;
        virtual void visit(CallStatement &node) = 0;
        virtual void visit(ClsStatement &node) = 0;
        virtual void visit(ClearStatement &node) = 0;
        virtual void visit(EraseStatement &node) = 0;
        virtual void visit(BeepStatement &node) = 0;
        virtual void visit(BeepSwitchStatement &node) = 0;
        virtual void visit(SoundStatement &node) = 0;
        virtual void visit(Sound3Statement &node) = 0;
        virtual void visit(SoundSwitchStatement &node) = 0;
        virtual void visit(NoiseStatement &node) = 0;
        virtual void visit(PlayStatement &node) = 0;
        virtual void visit(PlayFunction &node) = 0;
        virtual void visit(PlaySwitchStatement &node) = 0;
        virtual void visit(SleepStatement &node) = 0;
        virtual void visit(RandomizeStatement &node) = 0;
        virtual void visit(KillStatement &node) = 0;
        virtual void visit(LsetStatement &node) = 0;
        virtual void visit(MidStatement &node) = 0;
        virtual void visit(RsetStatement &node) = 0;
        virtual void visit(MkdirStatement &node) = 0;
        virtual void visit(RmdirStatement &node) = 0;
        virtual void visit(FilesStatement &node) = 0;
        virtual void visit(ChdirStatement &node) = 0;
        virtual void visit(NameStatement &node) = 0;
        virtual void visit(LocateStatement &node) = 0;
        virtual void visit(ColorStatement &node) = 0;
        virtual void visit(PsetStatement &node) = 0;
        virtual void visit(PresetStatement &node) = 0;
        virtual void visit(LineStatement &node) = 0;
        virtual void visit(CircleStatement &node) = 0;
        virtual void visit(PaintStatement &node) = 0;
        virtual void visit(ScreenStatement &node) = 0;
        virtual void visit(OptionBaseStatement &node) = 0;
        virtual void visit(SwapStatement &node) = 0;
        virtual void visit(PCopyStatement &node) = 0;
        virtual void visit(OpenStatement &node) = 0;
        virtual void visit(CloseStatement &node) = 0;
        virtual void visit(SeekStatement &node) = 0;
        virtual void visit(Label &node) = 0;
        virtual void visit(DataStatement &node) = 0;
        virtual void visit(DefTypeStatement &node) = 0;
        virtual void visit(ReadStatement &node) = 0;
        virtual void visit(RestoreStatement &node) = 0;
        virtual void visit(EnvironStatement &node) = 0;
        virtual void visit(GetStatement &node) = 0;
        virtual void visit(PutStatement &node) = 0;
        virtual void visit(PaletteStatement &node) = 0;
        virtual void visit(OnErrorStatement &node) = 0;
        virtual void visit(PrintUsingStatement &node) = 0;
        virtual void visit(WidthStatement &node) = 0;
        virtual void visit(KeyStatement &node) = 0;
        virtual void visit(ViewStatement &node) = 0;

        // Program visitor
        virtual void visit(Program &node) = 0;
    };

    // Inline accept implementations
    inline void IntegerLiteral::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void FloatLiteral::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void StringLiteral::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void Variable::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void MemberAccess::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void ArrayAccess::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void BinaryOp::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void UnaryOp::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void FunctionCall::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void Assignment::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void PrintStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void WriteStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void ViewPrintStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void LineInputStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void InputStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void IfStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void ForStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void DoStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void WhileStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void SelectCaseStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void GotoStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void GosubStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void ReturnStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void ResumeStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void ChainStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void RunStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void ExitStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void OnGotoStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void EndStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void StopStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void SystemStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void ShellStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void ErrorStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void ExpressionStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void DimStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void RedimStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void ConstStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void TypeDefinition::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void DeclareStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void SubDefinition::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void FunctionDefinition::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void CallStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void ClsStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void ClearStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void EraseStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void BeepStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void BeepSwitchStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void SoundStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void Sound3Statement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void SoundSwitchStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void NoiseStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void PlayStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void PlayFunction::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void PlaySwitchStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void SleepStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void RandomizeStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void KillStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void LsetStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void MidStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void RsetStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void MkdirStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void RmdirStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void FilesStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void ChdirStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void NameStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void LocateStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void ColorStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void PsetStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void PresetStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void LineStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void CircleStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void PaintStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void ScreenStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void SwapStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void PCopyStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void OpenStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void CloseStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void SeekStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void Label::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void DataStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void DefTypeStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void OptionBaseStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void ReadStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void RestoreStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void EnvironStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void GetStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void PutStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void PaletteStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void OnErrorStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void PrintUsingStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void WidthStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void KeyStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void ViewStatement::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

    inline void Program::accept(ASTVisitor &visitor) {
        visitor.visit(*this);
    }

} // namespace compiler

#endif // QBCOMPILER_AST_H
