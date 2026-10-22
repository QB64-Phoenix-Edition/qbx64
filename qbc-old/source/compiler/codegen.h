#ifndef QBCOMPILER_CODEGEN_H
#define QBCOMPILER_CODEGEN_H

#include "ast.h"
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace compiler {

    // Forward declaration
    class VariableCollector;

    // Code generation target
    enum class CodeGenTarget {
        C,        // Generate C code
        BYTECODE, // Generate bytecode (future)
        NATIVE    // Generate native code (future)
    };

    // Code generation options
    struct CodeGenOptions {
        CodeGenTarget target;
        bool optimize;
        bool debug_info;
        std::string output_file;

        CodeGenOptions() : target(CodeGenTarget::C), optimize(false), debug_info(false) {}
    };

    // Target platform interface
    struct TargetPlatform {
        std::string name;
        std::string os;
        std::string arch;

        TargetPlatform(const std::string &n = "generic", const std::string &o = "unknown", const std::string &a = "unknown") : name(n), os(o), arch(a) {}
    };

    // Compiler error
    struct CompilerError {
        size_t line;
        size_t column;
        std::string message;

        CompilerError(size_t l, size_t c, const std::string &msg) : line(l), column(c), message(msg) {}
    };

    // Code generator class - implements ASTVisitor
    class CodeGenerator : public ASTVisitor {
      public:
        CodeGenerator(const CodeGenOptions &options = CodeGenOptions(), const TargetPlatform &platform = TargetPlatform());
        ~CodeGenerator() = default;

        // Generate code from AST
        std::string generate(const Program &program);

        // Get generated code
        const std::string &get_code() const {
            return code_;
        }

        // Get errors
        const std::vector<CompilerError> &get_errors() const {
            return errors_;
        }

        // Clear state
        void clear();

        // Friend class for variable collection
        friend class VariableCollector;

        // AST Visitor interface
        void visit(IntegerLiteral &node) override;
        void visit(FloatLiteral &node) override;
        void visit(StringLiteral &node) override;
        void visit(Variable &node) override;
        void visit(MemberAccess &node) override;
        void visit(ArrayAccess &node) override;
        void visit(BinaryOp &node) override;
        void visit(UnaryOp &node) override;
        void visit(FunctionCall &node) override;
        void visit(Assignment &node) override;
        void visit(PrintStatement &node) override;
        void visit(WriteStatement &node) override;
        void visit(ViewPrintStatement &node) override;
        void visit(LineInputStatement &node) override;
        void visit(InputStatement &node) override;
        void visit(IfStatement &node) override;
        void visit(ForStatement &node) override;
        void visit(DoStatement &node) override;
        void visit(WhileStatement &node) override;
        void visit(SelectCaseStatement &node) override;
        void visit(GotoStatement &node) override;
        void visit(GosubStatement &node) override;
        void visit(ReturnStatement &node) override;
        void visit(ChainStatement &node) override;
        void visit(RunStatement &node) override;
        void visit(ExitStatement &node) override;
        void visit(ResumeStatement &node) override;
        void visit(OnGotoStatement &node) override;
        void visit(EndStatement &node) override;
        void visit(StopStatement &node) override;
        void visit(SystemStatement &node) override;
        void visit(ShellStatement &node) override;
        void visit(ErrorStatement &node) override;
        void visit(ExpressionStatement &node) override;
        void visit(DimStatement &node) override;
        void visit(RedimStatement &node) override;
        void visit(ConstStatement &node) override;
        void visit(TypeDefinition &node) override;
        void visit(DeclareStatement &node) override;
        void visit(SubDefinition &node) override;
        void visit(FunctionDefinition &node) override;
        void visit(CallStatement &node) override;
        void visit(ClsStatement &node) override;
        void visit(ClearStatement &node) override;
        void visit(EraseStatement &node) override;
        void visit(BeepStatement &node) override;
        void visit(BeepSwitchStatement &node) override;
        void visit(SoundStatement &node) override;
        void visit(Sound3Statement &node) override;
        void visit(SoundSwitchStatement &node) override;
        void visit(NoiseStatement &node) override;
        void visit(PlayStatement &node) override;
        void visit(PlayFunction &node) override;
        void visit(PlaySwitchStatement &node) override;
        void visit(SleepStatement &node) override;
        void visit(RandomizeStatement &node) override;
        void visit(KillStatement &node) override;
        void visit(LsetStatement &node) override;
        void visit(MidStatement &node) override;
        void visit(RsetStatement &node) override;
        void visit(MkdirStatement &node) override;
        void visit(RmdirStatement &node) override;
        void visit(FilesStatement &node) override;
        void visit(ChdirStatement &node) override;
        void visit(NameStatement &node) override;
        void visit(LocateStatement &node) override;
        void visit(ColorStatement &node) override;
        void visit(PsetStatement &node) override;
        void visit(PresetStatement &node) override;
        void visit(LineStatement &node) override;
        void visit(CircleStatement &node) override;
        void visit(PaintStatement &node) override;
        void visit(ScreenStatement &node) override;
        void visit(GetStatement &node) override;
        void visit(PutStatement &node) override;
        void visit(PaletteStatement &node) override;
        void visit(PCopyStatement &node) override;
        void visit(OnErrorStatement &node) override;
        void visit(PrintUsingStatement &node) override;
        void visit(WidthStatement &node) override;
        void visit(KeyStatement &node) override;
        void visit(ViewStatement &node) override;
        void visit(SwapStatement &node) override;
        void visit(OpenStatement &node) override;
        void visit(CloseStatement &node) override;
        void visit(SeekStatement &node) override;
        void visit(Label &node) override;
        void visit(DataStatement &node) override;
        void visit(DefTypeStatement &node) override;
        void visit(OptionBaseStatement &node) override;
        void visit(EnvironStatement &node) override;
        void visit(ReadStatement &node) override;
        void visit(RestoreStatement &node) override;
        void visit(Program &node) override;

      private:
        CodeGenOptions options_;
        TargetPlatform platform_;
        std::string code_;
        std::vector<CompilerError> errors_;

        // Current expression being generated
        std::string current_expr_;

        // Label generation for control flow
        unsigned label_counter_;
        unsigned gosub_return_id_counter_;
        std::string make_label(const std::string &prefix = "label");

        // Two-pass codegen for GOSUB/RETURN
        bool in_pass1_;  // True during first pass (collecting GOSUB return points)
        std::unordered_map<int, std::string> gosub_return_points_;  // return_id -> return_label
        std::vector<int> on_gosub_return_ids_;  // Store return IDs for ON GOSUB cases

        // Loop context for EXIT statements
        struct LoopContext {
            std::string end_label;
            std::string type;  // "for", "do", "while"
        };
        std::vector<LoopContext> loop_stack_;

        // Temporary variable counter for SWAP statements
        unsigned temp_swap_counter_;

        // Variable tracking
        struct VariableInfo {
            BasicType type;
            bool is_array;
            std::vector<size_t> dimensions;
            bool is_global;
            bool is_user_type = false;
            std::string user_type_name;
        };

        std::unordered_map<std::string, VariableInfo> variables_;

        // Array tracking for cleanup
        std::vector<std::string> global_arrays_;
        std::vector<std::string> local_arrays_;

        // Current scope tracking
        std::string current_function_;
        bool in_function_;
        size_t local_arrays_start_;

        // Generate C code
        void generate_c(const Program &program);

        // Generate header
        void generate_header();

        // Generate includes
        void generate_includes();

        // Generate global variable declarations
        void generate_globals(const Program &program);

        // Generate function declarations
        void generate_function_declarations(const Program &program);

        // Generate main function
        void generate_main(const Program &program);

        // Generate sub
        void generate_sub(const SubDefinition &node);

        // Generate function
        void generate_function(const FunctionDefinition &node);

        // Type conversion helpers
        std::string basic_type_to_c_type(BasicType type);
        std::string mangle_name(const std::string &name) const;

        // Helper functions
        void emit(const std::string &line);
        void emit_indent(const std::string &line, int indent = 1);
        void emit_comment(const std::string &comment);

        // Register variable
        void register_variable(const std::string &name, BasicType type, bool is_array = false, bool is_user_type = false, const std::string &user_type_name = "");

        // Check if variable is registered
        bool is_variable_registered(const std::string &name) const;

        // Get variable info
        const VariableInfo *get_variable_info(const std::string &name) const;

        // DATA statement support
        std::vector<std::string> data_values_;
        void collect_data_values(const Program &program);

        // Array cleanup helper
        void generate_local_array_cleanup(size_t start_index);
    };

} // namespace compiler

#endif // QBCOMPILER_CODEGEN_H
