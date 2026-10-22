#include "codegen.h"
#include "ast.h"
#include "parser.h"
#include <algorithm>
#include <sstream>

namespace compiler {

    // Helper class to collect variables from AST
    class VariableCollector : public ASTVisitor {
      public:
        VariableCollector(CodeGenerator &gen) : generator_(gen) {}

        void collect_from_statement(Statement *stmt) {
            if (stmt) {
                stmt->accept(*this);
            }
        }

        void collect_from_expression(Expression *expr) {
            if (expr) {
                expr->accept(*this);
            }
        }

      private:
        CodeGenerator &generator_;

        // Infer type from variable name suffix
        BasicType infer_type_from_suffix(const std::string &name) {
            if (name.empty())
                return BasicType::SINGLE;
            char suffix = name.back();
            switch (suffix) {
            case '%':
                return BasicType::INTEGER;
            case '&':
                return BasicType::LONG;
            case '!':
                return BasicType::SINGLE;
            case '#':
                return BasicType::DOUBLE;
            case '$':
                return BasicType::STRING;
            default:
                return BasicType::SINGLE;
            }
        }

        // Expression visitors
        void visit(IntegerLiteral &node) override {
            (void)node;
        }

        void visit(FloatLiteral &node) override {
            (void)node;
        }

        void visit(StringLiteral &node) override {
            (void)node;
        }

        void visit(Variable &node) override {
            // Skip if already registered
            if (generator_.is_variable_registered(node.name)) {
                return;
            }

            // Infer type from suffix if node.type is UNKNOWN
            BasicType type = node.type;
            if (type == BasicType::UNKNOWN) {
                type = infer_type_from_suffix(node.name);
            }

            // Register the variable
            generator_.register_variable(node.name, type, false);
        }

        void visit(MemberAccess &node) override {
            collect_from_expression(node.object.get());
        }

        void visit(ArrayAccess &node) override {
            // Skip if already registered
            if (generator_.is_variable_registered(node.array_name)) {
                return;
            }

            // Infer type from suffix if element_type is UNKNOWN
            BasicType type = node.element_type;
            if (type == BasicType::UNKNOWN) {
                type = infer_type_from_suffix(node.array_name);
            }

            // Register the array
            generator_.register_variable(node.array_name, type, true);

            // Recursively collect from indices
            for (const auto &index : node.indices) {
                collect_from_expression(index.get());
            }
        }

        void visit(BinaryOp &node) override {
            collect_from_expression(node.left.get());
            collect_from_expression(node.right.get());
        }

        void visit(UnaryOp &node) override {
            collect_from_expression(node.operand.get());
        }

        void visit(FunctionCall &node) override {
            for (const auto &arg : node.arguments) {
                collect_from_expression(arg.get());
            }
        }

        // Statement visitors
        void visit(Assignment &node) override {
            collect_from_expression(node.target.get());
            collect_from_expression(node.value.get());
        }

        void visit(PrintStatement &node) override {
            for (const auto &item : node.items) {
                if (item.expr) {
                    collect_from_expression(item.expr.get());
                }
            }
        }

        void visit(WriteStatement &node) override {
            for (const auto &expr : node.expressions) {
                collect_from_expression(expr.get());
            }
        }

        void visit(ViewPrintStatement &node) override {
            collect_from_expression(node.top.get());
            collect_from_expression(node.bottom.get());
        }

        void visit(LineInputStatement &node) override {
            // LINE INPUT uses a single variable, register it
            if (!generator_.is_variable_registered(node.variable)) {
                generator_.register_variable(node.variable, BasicType::STRING);
            }
        }

        void visit(InputStatement &node) override {
            for (const auto &var : node.variables) {
                // Skip if already registered
                if (generator_.is_variable_registered(var)) {
                    continue;
                }

                // Infer type from suffix
                BasicType type = infer_type_from_suffix(var);
                generator_.register_variable(var, type, false);
            }
        }

        void visit(ExpressionStatement &node) override {
            collect_from_expression(node.expr.get());
        }

        void visit(IfStatement &node) override {
            collect_from_expression(node.condition.get());
            for (const auto &stmt : node.then_block) {
                collect_from_statement(stmt.get());
            }
            for (const auto &elseif : node.elseif_blocks) {
                collect_from_expression(elseif.condition.get());
                for (const auto &stmt : elseif.statements) {
                    collect_from_statement(stmt.get());
                }
            }
            for (const auto &stmt : node.else_block) {
                collect_from_statement(stmt.get());
            }
        }

        void visit(ForStatement &node) override {
            // Register loop variable
            if (!generator_.is_variable_registered(node.loop_var)) {
                BasicType type = infer_type_from_suffix(node.loop_var);
                generator_.register_variable(node.loop_var, type, false);
            }

            collect_from_expression(node.start.get());
            collect_from_expression(node.end.get());
            collect_from_expression(node.step.get());
            for (const auto &stmt : node.body) {
                collect_from_statement(stmt.get());
            }
        }

        void visit(DoStatement &node) override {
            collect_from_expression(node.condition.get());
            for (const auto &stmt : node.body) {
                collect_from_statement(stmt.get());
            }
        }

        void visit(WhileStatement &node) override {
            collect_from_expression(node.condition.get());
            for (const auto &stmt : node.body) {
                collect_from_statement(stmt.get());
            }
        }

        void visit(SelectCaseStatement &node) override {
            collect_from_expression(node.test_expr.get());
            for (const auto &case_block : node.cases) {
                for (const auto &cond : case_block.conditions) {
                    collect_from_expression(cond.get());
                }
                for (const auto &stmt : case_block.statements) {
                    collect_from_statement(stmt.get());
                }
            }
            for (const auto &stmt : node.case_else) {
                collect_from_statement(stmt.get());
            }
        }

        void visit(GotoStatement &node) override {
            (void)node;
        }

        void visit(GosubStatement &node) override {
            (void)node;
        }

        void visit(ReturnStatement &node) override {
            (void)node;
        }

        void visit(ChainStatement &node) override {
            collect_from_expression(node.program_name.get());
        }

        void visit(RunStatement &node) override {
            collect_from_expression(node.program_name.get());
        }

        void visit(ExitStatement &node) override {
            (void)node;
        }

        void visit(ResumeStatement &node) override {
            (void)node;
        }

        void visit(OnGotoStatement &node) override {
            collect_from_expression(node.expression.get());
        }

        void visit(EndStatement &node) override {
            (void)node;
        }

        void visit(StopStatement &node) override {
            (void)node;
        }

        void visit(SystemStatement &node) override {
            if (node.exit_code) {
                collect_from_expression(node.exit_code.get());
            }
        }

        void visit(ShellStatement &node) override {
            collect_from_expression(node.command.get());
        }

        void visit(ErrorStatement &node) override {
            collect_from_expression(node.error_code.get());
        }

        void visit(RedimStatement &node) override {
            for (const auto &var : node.arrays) {
                if (!generator_.is_variable_registered(var.name)) {
                    generator_.register_variable(var.name, var.type, true, var.is_user_type, var.user_type_name);
                }
            }
        }

        void visit(DimStatement &node) override {
            // DIM statements are handled separately in generate_globals
            (void)node;
        }

        void visit(ConstStatement &node) override {
            for (const auto &constant : node.constants) {
                if (!generator_.is_variable_registered(constant.name)) {
                    generator_.register_variable(constant.name, constant.type, false);
                }
                collect_from_expression(constant.value.get());
            }
        }

        void visit(TypeDefinition &node) override {
            (void)node;
        }

        void visit(DeclareStatement &node) override {
            (void)node;
        }

        void visit(SubDefinition &node) override {
            (void)node;
        }

        void visit(FunctionDefinition &node) override {
            (void)node;
        }

        void visit(CallStatement &node) override {
            for (const auto &arg : node.arguments) {
                collect_from_expression(arg.get());
            }
        }

        void visit(ClsStatement &node) override {
            (void)node;
        }

        void visit(ClearStatement &node) override {
            (void)node;
        }

        void visit(EraseStatement &node) override {
            (void)node;
        }

        void visit(BeepStatement &node) override {
            (void)node;
        }

        void visit(BeepSwitchStatement &node) override {
            (void)node;
        }

        void visit(SoundStatement &node) override {
            collect_from_expression(node.frequency.get());
            collect_from_expression(node.duration.get());
            if (node.volume) {
                collect_from_expression(node.volume.get());
            }
        }

        void visit(Sound3Statement &node) override {
            collect_from_expression(node.frequency.get());
            collect_from_expression(node.duration.get());
            collect_from_expression(node.volume.get());
            collect_from_expression(node.voice.get());
        }

        void visit(SoundSwitchStatement &node) override {
            (void)node;
        }

        void visit(NoiseStatement &node) override {
            collect_from_expression(node.source.get());
            collect_from_expression(node.volume.get());
            collect_from_expression(node.duration.get());
        }

        void visit(PlayStatement &node) override {
            for (const auto &str : node.music_strings) {
                collect_from_expression(str.get());
            }
        }

        void visit(PlayFunction &node) override {
            (void)node;
        }

        void visit(PlaySwitchStatement &node) override {
            (void)node;
        }

        void visit(SleepStatement &node) override {
            collect_from_expression(node.duration.get());
        }

        void visit(RandomizeStatement &node) override {
            if (node.seed) {
                collect_from_expression(node.seed.get());
            }
        }

        void visit(KillStatement &node) override {
            collect_from_expression(node.filename.get());
        }

        void visit(LsetStatement &node) override {
            collect_from_expression(node.destination.get());
            collect_from_expression(node.source.get());
        }

        void visit(MidStatement &node) override {
            collect_from_expression(node.target.get());
            collect_from_expression(node.start.get());
            if (node.length) {
                collect_from_expression(node.length.get());
            }
            collect_from_expression(node.replacement.get());
        }

        void visit(RsetStatement &node) override {
            collect_from_expression(node.destination.get());
            collect_from_expression(node.source.get());
        }

        void visit(GetStatement &node) override {
            collect_from_expression(node.x1.get());
            collect_from_expression(node.y1.get());
            collect_from_expression(node.x2.get());
            collect_from_expression(node.y2.get());
            collect_from_expression(node.array.get());
        }

        void visit(PutStatement &node) override {
            collect_from_expression(node.x.get());
            collect_from_expression(node.y.get());
            collect_from_expression(node.array.get());
        }

        void visit(PaletteStatement &node) override {
            collect_from_expression(node.attribute.get());
            collect_from_expression(node.color.get());
        }

        void visit(OnErrorStatement &node) override {
            (void)node; // No variables to collect
        }

        void visit(PrintUsingStatement &node) override {
            collect_from_expression(node.format_string.get());
            for (const auto &expr : node.expressions) {
                collect_from_expression(expr.get());
            }
        }

        void visit(WidthStatement &node) override {
            collect_from_expression(node.columns.get());
            if (node.rows) {
                collect_from_expression(node.rows.get());
            }
        }

        void visit(KeyStatement &node) override {
            if (node.key_string) {
                collect_from_expression(node.key_string.get());
            }
        }

        void visit(ViewStatement &node) override {
            collect_from_expression(node.x1.get());
            collect_from_expression(node.y1.get());
            collect_from_expression(node.x2.get());
            collect_from_expression(node.y2.get());
            if (node.fill) {
                collect_from_expression(node.fill.get());
            }
            if (node.border) {
                collect_from_expression(node.border.get());
            }
        }

        void visit(MkdirStatement &node) override {
            collect_from_expression(node.pathname.get());
        }

        void visit(RmdirStatement &node) override {
            collect_from_expression(node.pathname.get());
        }

        void visit(FilesStatement &node) override {
            if (node.pattern) {
                collect_from_expression(node.pattern.get());
            }
        }

        void visit(ChdirStatement &node) override {
            collect_from_expression(node.pathname.get());
        }

        void visit(NameStatement &node) override {
            collect_from_expression(node.old_name.get());
            collect_from_expression(node.new_name.get());
        }

        void visit(LocateStatement &node) override {
            collect_from_expression(node.row.get());
            collect_from_expression(node.col.get());
            collect_from_expression(node.c_vis.get());
            collect_from_expression(node.c_start.get());
            collect_from_expression(node.c_stop.get());
        }

        void visit(ColorStatement &node) override {
            collect_from_expression(node.foreground.get());
            collect_from_expression(node.background.get());
            collect_from_expression(node.border.get());
        }

        void visit(PsetStatement &node) override {
            collect_from_expression(node.x.get());
            collect_from_expression(node.y.get());
            collect_from_expression(node.color.get());
        }

        void visit(PresetStatement &node) override {
            collect_from_expression(node.x.get());
            collect_from_expression(node.y.get());
            collect_from_expression(node.color.get());
        }

        void visit(LineStatement &node) override {
            collect_from_expression(node.x1.get());
            collect_from_expression(node.y1.get());
            collect_from_expression(node.x2.get());
            collect_from_expression(node.y2.get());
            collect_from_expression(node.color.get());
            collect_from_expression(node.style.get());
        }

        void visit(CircleStatement &node) override {
            collect_from_expression(node.x.get());
            collect_from_expression(node.y.get());
            collect_from_expression(node.radius.get());
            collect_from_expression(node.color.get());
            collect_from_expression(node.start_angle.get());
            collect_from_expression(node.end_angle.get());
            collect_from_expression(node.aspect.get());
        }

        void visit(PaintStatement &node) override {
            collect_from_expression(node.x.get());
            collect_from_expression(node.y.get());
            collect_from_expression(node.paint_color.get());
            collect_from_expression(node.border_color.get());
            // Ignore background parameter for now (string pattern support deferred)
        }

        void visit(ScreenStatement &node) override {
            collect_from_expression(node.mode.get());
            if (node.colorswitch)
                collect_from_expression(node.colorswitch.get());
            if (node.apage)
                collect_from_expression(node.apage.get());
            if (node.vpage)
                collect_from_expression(node.vpage.get());
        }

        void visit(SwapStatement &node) override {
            collect_from_expression(node.left.get());
            collect_from_expression(node.right.get());
        }

        void visit(PCopyStatement &node) override {
            collect_from_expression(node.source_page.get());
            collect_from_expression(node.dest_page.get());
        }

        void visit(OpenStatement &node) override {
            collect_from_expression(node.filename.get());
            collect_from_expression(node.file_number.get());
            collect_from_expression(node.reclen.get());
        }

        void visit(CloseStatement &node) override {
            for (const auto &file_num : node.file_numbers) {
                collect_from_expression(file_num.get());
            }
        }

        void visit(SeekStatement &node) override {
            collect_from_expression(node.file_number.get());
            collect_from_expression(node.position.get());
        }

        void visit(Label &node) override {
            (void)node;
        }

        void visit(DataStatement &node) override {
            (void)node;
        }

        void visit(ReadStatement &node) override {
            for (const auto &var : node.variables) {
                if (!generator_.is_variable_registered(var)) {
                    BasicType type = infer_type_from_suffix(var);
                    generator_.register_variable(var, type, false);
                }
            }
        }

        void visit(RestoreStatement &node) override {
            (void)node;
        }

        void visit(DefTypeStatement &node) override {
            (void)node;
        }

        void visit(OptionBaseStatement &node) override {
            (void)node;
        }

        void visit(EnvironStatement &node) override {
            (void)node;
        }

        void visit(Program &node) override {
            for (const auto &stmt : node.statements) {
                collect_from_statement(stmt.get());
            }
        }
    };

    CodeGenerator::CodeGenerator(const CodeGenOptions &options, const TargetPlatform &platform)
        : options_(options), platform_(platform), label_counter_(0), gosub_return_id_counter_(0), in_pass1_(false), temp_swap_counter_(0), in_function_(false), local_arrays_start_(0) {}

    void CodeGenerator::clear() {
        code_.clear();
        errors_.clear();
        variables_.clear();
        global_arrays_.clear();
        local_arrays_.clear();
        label_counter_ = 0;
        gosub_return_id_counter_ = 0;
        gosub_return_points_.clear();
        on_gosub_return_ids_.clear();
        in_pass1_ = false;
        loop_stack_.clear();
        temp_swap_counter_ = 0;
        current_function_.clear();
        in_function_ = false;
        local_arrays_start_ = 0;
        data_values_.clear();
    }

    std::string CodeGenerator::generate(const Program &program) {
        clear();

        if (options_.target == CodeGenTarget::C) {
            // Pass 1: Collect GOSUB return points
            in_pass1_ = true;
            gosub_return_id_counter_ = 0;
            label_counter_ = 0;  // Reset label counter for consistent label generation
            gosub_return_points_.clear();
            on_gosub_return_ids_.clear();
            for (const auto &stmt : program.statements) {
                stmt->accept(*this);
            }
            
            // Pass 2: Generate actual code
            in_pass1_ = false;
            gosub_return_id_counter_ = 0;
            label_counter_ = 0;  // Reset label counter for consistent label generation
            generate_c(program);
        } else {
            errors_.push_back(CompilerError(0, 0, "Unsupported code generation target"));
        }

        return code_;
    }

    std::string CodeGenerator::make_label(const std::string &prefix) {
        return prefix + "_" + std::to_string(label_counter_++);
    }

    void CodeGenerator::emit(const std::string &line) {
        code_ += line + "\n";
    }

    void CodeGenerator::emit_indent(const std::string &line, int indent) {
        for (int i = 0; i < indent; ++i) {
            code_ += "    ";
        }
        code_ += line + "\n";
    }

    void CodeGenerator::emit_comment(const std::string &comment) {
        code_ += "// " + comment + "\n";
    }

    std::string CodeGenerator::basic_type_to_c_type(BasicType type) {
        switch (type) {
        case BasicType::INTEGER:
            return "int16_t";
        case BasicType::LONG:
            return "int32_t";
        case BasicType::SINGLE:
            return "float";
        case BasicType::DOUBLE:
            return "double";
        case BasicType::STRING:
            return "std::string";
        case BasicType::USER_DEFINED:
            return "int32_t"; // Fallback - should use user_type_name instead
        default:
            return "int32_t";
        }
    }

    std::string CodeGenerator::mangle_name(const std::string &name) const {
        // Convert BASIC variable name to C-compatible name
        std::string result = name;
        // Remove type suffixes
        if (!result.empty() && (result.back() == '%' || result.back() == '&' || result.back() == '!' || result.back() == '#' || result.back() == '$')) {
            result.pop_back();
        }
        // Convert to lowercase and prefix with qb_
        std::transform(result.begin(), result.end(), result.begin(), ::tolower);
        return "qb_" + result;
    }

    void CodeGenerator::register_variable(const std::string &name, BasicType type, bool is_array, bool is_user_type, const std::string &user_type_name) {
        std::string mangled = mangle_name(name);
        VariableInfo info;
        info.type = type;
        info.is_array = is_array;
        info.is_global = !in_function_;
        info.is_user_type = is_user_type;
        info.user_type_name = user_type_name;
        variables_[mangled] = info;
    }

    bool CodeGenerator::is_variable_registered(const std::string &name) const {
        std::string mangled = mangle_name(name);
        return variables_.find(mangled) != variables_.end();
    }

    const CodeGenerator::VariableInfo *CodeGenerator::get_variable_info(const std::string &name) const {
        std::string mangled = mangle_name(name);
        auto it = variables_.find(mangled);
        if (it != variables_.end()) {
            return &it->second;
        }
        return nullptr;
    }

    void CodeGenerator::collect_data_values(const Program &program) {
        data_values_.clear();
        for (const auto &stmt : program.statements) {
            if (auto data = dynamic_cast<const DataStatement *>(stmt.get())) {
                for (const auto &value : data->values) {
                    data_values_.push_back(value);
                }
            }
        }
    }

    void CodeGenerator::generate_c(const Program &program) {
        generate_header();
        emit("");
        generate_includes();
        emit("");
        emit_comment("Type definitions");
        for (const auto &type : program.types) {
            type->accept(*this);
            emit("");
        }
        emit_comment("Global variable declarations");
        generate_globals(program);
        emit("");
        emit_comment("Function declarations");
        generate_function_declarations(program);
        emit("");
        emit_comment("Subroutine implementations");
        for (const auto &sub : program.subs) {
            generate_sub(*sub);
            emit("");
        }
        emit_comment("Function implementations");
        for (const auto &func : program.functions) {
            generate_function(*func);
            emit("");
        }
        emit_comment("Main program");
        generate_main(program);
    }

    void CodeGenerator::generate_header() {
        emit_comment("Generated by QB64 Compiler");
        emit_comment("Target: " + platform_.name + " (" + platform_.os + " " + platform_.arch + ")");
    }

    void CodeGenerator::generate_includes() {
        emit("#include <stdio.h>");
        emit("#include <stdlib.h>");
        emit("#include <string.h>");
        emit("#include <stdint.h>");
        emit("#include <stdbool.h>");
        emit("#include <math.h>");
        emit("#include <new>");
        emit("#include <algorithm>");
        emit("");
        emit("#include \"libqb/libqb.h\"");
    }

    void CodeGenerator::generate_globals(const Program &program) {
        // Collect DATA values before generating code
        collect_data_values(program);

        // First pass: collect all variable declarations from DIM statements
        for (const auto &stmt : program.statements) {
            if (auto dim = dynamic_cast<const DimStatement *>(stmt.get())) {
                for (const auto &var : dim->arrays) {
                    register_variable(var.name, var.type, !var.dimensions.empty(), var.is_user_type, var.user_type_name);
                }
            }
        }

        // Second pass: collect variables from all statements (implicit declarations)
        VariableCollector collector(*this);
        for (const auto &stmt : program.statements) {
            collector.collect_from_statement(stmt.get());
        }

        // Generate DATA table if there are DATA statements
        if (!data_values_.empty()) {
            emit_comment("DATA table");
            emit("#define DATA_COUNT " + std::to_string(data_values_.size()));
            emit("const char* const DATA_TABLE[DATA_COUNT] = {");
            for (size_t i = 0; i < data_values_.size(); ++i) {
                emit("    \"" + data_values_[i] + "\"" + (i < data_values_.size() - 1 ? "," : ""));
            }
            emit("};");
            emit("size_t B_DataPtr = 0;");
            emit("");
        }

        // Generate declarations
        for (const auto &pair : variables_) {
            if (pair.second.is_global) {
                std::string c_type;
                if (pair.second.is_user_type) {
                    c_type = mangle_name(pair.second.user_type_name);
                } else {
                    c_type = basic_type_to_c_type(pair.second.type);
                }
                if (pair.second.is_array) {
                    // For arrays, we'll use dynamic allocation
                    emit(c_type + "* " + pair.first + " = NULL;");
                } else {
                    emit(c_type + " " + pair.first + ";");
                }
            }
        }
    }

    void CodeGenerator::generate_function_declarations(const Program &program) {
        // Forward declarations for user-defined functions
        for (const auto &func : program.functions) {
            std::string return_type = basic_type_to_c_type(func->return_type);
            std::string mangled_name = mangle_name(func->name);
            emit(return_type + " " + mangled_name + "();");
        }
    }

    void CodeGenerator::generate_main(const Program &program) {
        emit("int main(int argc, char* argv[]) {");
        emit_indent("// Initialize runtime");
        emit_indent("if (QB_Initialize() != 0) {");
        emit_indent("    fprintf(stderr, \"Failed to initialize runtime\\n\");");
        emit_indent("    return 1;");
        emit_indent("}");
        emit("");
        emit_indent("// Set command line");
        emit_indent("if (argc > 1) {");
        emit_indent("    size_t cmdline_len = 0;");
        emit_indent("    for (int i = 1; i < argc; i++) {");
        emit_indent("        cmdline_len += strlen(argv[i]) + 1;");
        emit_indent("    }");
        emit_indent("    char* cmdline = (char*)malloc(cmdline_len);");
        emit_indent("    if (cmdline) {");
        emit_indent("        cmdline[0] = '\\0';");
        emit_indent("        for (int i = 1; i < argc; i++) {");
        emit_indent("        strcat(cmdline, argv[i]);");
        emit_indent("        if (i < argc - 1) strcat(cmdline, \" \");");
        emit_indent("        }");
        emit_indent("        QB_SetCommandLine(cmdline);");
        emit_indent("        free(cmdline);");
        emit_indent("    }");
        emit_indent("}");
        emit("");
        emit_indent("// Main program statements");
        for (const auto &stmt : program.statements) {
            stmt->accept(*this);
        }
        emit("");
        emit_indent("// Cleanup global arrays");
        for (const auto &arr : global_arrays_) {
            emit_indent("if (" + arr + " != NULL) {");
            emit_indent("    delete[] " + arr + ";");
            emit_indent("    " + arr + " = NULL;");
            emit_indent("}");
        }
        emit("");
        emit_indent("// Shutdown runtime");
        emit_indent("QB_Shutdown();");
        emit_indent("return 0;");
        emit("}");
    }

    // AST Visitor implementations
    void CodeGenerator::visit(IntegerLiteral &node) {
        current_expr_ = std::to_string(node.value);
    }

    void CodeGenerator::visit(FloatLiteral &node) {
        std::ostringstream oss;
        oss << node.value;
        current_expr_ = oss.str();
    }

    void CodeGenerator::visit(StringLiteral &node) {
        current_expr_ = "\"" + node.value + "\"";
    }

    void CodeGenerator::visit(Variable &node) {
        std::string mangled = mangle_name(node.name);
        current_expr_ = mangled;
    }

    void CodeGenerator::visit(MemberAccess &node) {
        node.object->accept(*this);
        std::string obj_expr = current_expr_;
        current_expr_ = obj_expr + "." + mangle_name(node.field_name);
    }

    void CodeGenerator::visit(ArrayAccess &node) {
        std::string mangled = mangle_name(node.array_name);
        std::string result = mangled + "[";
        for (size_t i = 0; i < node.indices.size(); ++i) {
            if (i > 0)
                result += "][";
            node.indices[i]->accept(*this);
            result += current_expr_;
        }
        result += "]";
        current_expr_ = result;
    }

    void CodeGenerator::visit(BinaryOp &node) {
        node.left->accept(*this);
        std::string left = current_expr_;
        node.right->accept(*this);
        std::string right = current_expr_;

        std::string op;
        switch (node.op) {
        case BinaryOp::Op::ADD:
            op = "+";
            break;
        case BinaryOp::Op::SUB:
            op = "-";
            break;
        case BinaryOp::Op::MUL:
            op = "*";
            break;
        case BinaryOp::Op::DIV:
            op = "/";
            break;
        case BinaryOp::Op::INT_DIV:
            op = "/";
            break;
        case BinaryOp::Op::MOD:
            op = "%";
            break;
        case BinaryOp::Op::POWER:
            op = "pow";
            break;
        case BinaryOp::Op::EQ:
            op = "==";
            break;
        case BinaryOp::Op::NE:
            op = "!=";
            break;
        case BinaryOp::Op::LT:
            op = "<";
            break;
        case BinaryOp::Op::GT:
            op = ">";
            break;
        case BinaryOp::Op::LE:
            op = "<=";
            break;
        case BinaryOp::Op::GE:
            op = ">=";
            break;
        case BinaryOp::Op::AND:
            op = "&&";
            break;
        case BinaryOp::Op::OR:
            op = "||";
            break;
        case BinaryOp::Op::XOR:
            op = "^";
            break;
        default:
            op = "+";
            break;
        }

        if (node.op == BinaryOp::Op::POWER) {
            current_expr_ = op + "(" + left + ", " + right + ")";
        } else {
            current_expr_ = "(" + left + " " + op + " " + right + ")";
        }
    }

    void CodeGenerator::visit(UnaryOp &node) {
        node.operand->accept(*this);
        std::string operand = current_expr_;

        std::string op;
        switch (node.op) {
        case UnaryOp::Op::NEG:
            op = "-";
            break;
        case UnaryOp::Op::NOT:
            op = "!";
            break;
        case UnaryOp::Op::PLUS:
            op = "+";
            break;
        }

        current_expr_ = op + operand;
    }

    void CodeGenerator::visit(FunctionCall &node) {
        std::string args = "";
        for (size_t i = 0; i < node.arguments.size(); ++i) {
            if (i > 0)
                args += ", ";
            node.arguments[i]->accept(*this);
            args += current_expr_;
        }

        // Map BASIC functions to C functions
        std::string name = node.function_name;
        std::transform(name.begin(), name.end(), name.begin(), ::toupper);

        if (name == "ABS")
            current_expr_ = "QB_ABS(" + args + ")";
        else if (name == "SIN")
            current_expr_ = "QB_SIN(" + args + ")";
        else if (name == "COS")
            current_expr_ = "QB_COS(" + args + ")";
        else if (name == "TAN")
            current_expr_ = "QB_TAN(" + args + ")";
        else if (name == "SQR")
            current_expr_ = "QB_SQR(" + args + ")";
        else if (name == "INT")
            current_expr_ = "(int)(" + args + ")";
        else if (name == "CINT")
            current_expr_ = "QB_CINT(" + args + ")";
        else if (name == "CLNG")
            current_expr_ = "QB_CLNG(" + args + ")";
        else if (name == "CSNG")
            current_expr_ = "QB_CSNG(" + args + ")";
        else if (name == "CDBL")
            current_expr_ = "QB_CDBL(" + args + ")";
        else if (name == "RND")
            current_expr_ = "(double)rand() / RAND_MAX";
        else if (name == "HEX")
            current_expr_ = "QB_HEX(" + args + ")";
        else if (name == "OCT")
            current_expr_ = "QB_OCT(" + args + ")";
        else if (name == "BIN")
            current_expr_ = "QB_BIN(" + args + ")";
        else if (name == "COMMAND")
            current_expr_ = "QB_GetCommandLine()";
        else if (name == "LTRIM")
            current_expr_ = "QB_LTRIM(" + args + ")";
        else if (name == "RTRIM")
            current_expr_ = "QB_RTRIM(" + args + ")";
        else if (name == "LEFT") {
            current_expr_ = "QB_LEFT(" + args + ")";
        } else if (name == "RIGHT") {
            current_expr_ = "QB_RIGHT(" + args + ")";
        } else if (name == "MID") {
            current_expr_ = "QB_MID(" + args + ")";
        } else if (name == "INSTR") {
            current_expr_ = "QB_INSTR(" + args + ")";
        } else if (name == "LEN") {
            current_expr_ = "QB_LEN(" + args + ")";
        } else if (name == "INKEY") {
            current_expr_ = "QB_INKEY()";
        } else if (name == "INPUT") {
            current_expr_ = "QB_INPUT(" + args + ")";
        } else if (name == "ASC") {
            current_expr_ = "QB_ASC(" + args + ")";
        } else if (name == "CHR") {
            current_expr_ = "QB_CHR(" + args + ")";
        } else if (name == "SCREEN") {
            current_expr_ = "QB_SCREEN(" + args + ")";
        } else if (name == "ATN") {
            current_expr_ = "atan(" + args + ")";
        } else if (name == "LOG") {
            current_expr_ = "log(" + args + ")";
        } else if (name == "EXP") {
            current_expr_ = "exp(" + args + ")";
        } else if (name == "SGN") {
            current_expr_ = "QB_SGN(" + args + ")";
        } else if (name == "FIX") {
            current_expr_ = "QB_FIX(" + args + ")";
        } else if (name == "CSRLIN") {
            current_expr_ = "QB_CSRLIN()";
        } else if (name == "POS") {
            current_expr_ = "QB_POS()";
        } else if (name == "VAL") {
            current_expr_ = "QB_VAL(" + args + ")";
        } else if (name == "TIMER") {
            current_expr_ = "QB_TIMER()";
        } else if (name == "RND") {
            current_expr_ = "QB_RND(" + args + ")";
        } else if (name == "DATE") {
            current_expr_ = "QB_DATE()";
        } else if (name == "TIME") {
            current_expr_ = "QB_TIME()";
        } else if (name == "ENVIRON") {
            current_expr_ = "QB_ENVIRON(" + args + ")";
        } else if (name == "SPACE") {
            current_expr_ = "QB_SPACE(" + args + ")";
        } else if (name == "UCASE") {
            current_expr_ = "QB_UCASE(" + args + ")";
        } else if (name == "LCASE") {
            current_expr_ = "QB_LCASE(" + args + ")";
        } else if (name == "STR") {
            current_expr_ = "QB_STR(" + args + ")";
        } else if (name == "STRING") {
            current_expr_ = "QB_STRING(" + args + ")";
        } else if (name == "COMMAND") {
            current_expr_ = "QB_GetCommandLine()";
        } else if (name == "LBOUND") {
            // LBOUND returns an integer
            current_expr_ = "QB_LBOUND(" + args + ")";
        } else if (name == "UBOUND") {
            // UBOUND returns an integer
            current_expr_ = "QB_UBOUND(" + args + ")";
        } else if (name == "POINT") {
            current_expr_ = "QB_POINT(" + args + ")";
        } else if (name == "FREEFILE") {
            current_expr_ = "QB_FreeFile()";
        } else if (name == "LOF") {
            current_expr_ = "QB_LOF(" + args + ")";
        } else if (name == "LOC") {
            current_expr_ = "QB_LOC(" + args + ")";
        } else if (name == "SEEK") {
            current_expr_ = "QB_SEEK(" + args + ")";
        } else if (name == "EOF") {
            current_expr_ = "QB_EOF(" + args + ")";
        } else if (name == "FRE") {
            current_expr_ = "QB_FRE(" + args + ")";
        } else if (name == "ERR") {
            current_expr_ = "QB_Err()";
        } else if (name == "ERL") {
            current_expr_ = "QB_Erl()";
        } else {
            std::string mangled = mangle_name(node.function_name);
            current_expr_ = mangled + "(" + args + ")";
        }
    }

    void CodeGenerator::visit(Assignment &node) {
        node.target->accept(*this);
        std::string target = current_expr_;
        node.value->accept(*this);
        std::string value = current_expr_;
        emit_indent(target + " = " + value + ";");
    }

    void CodeGenerator::visit(PrintStatement &node) {
        for (const auto &item : node.items) {
            if (item.expr) {
                item.expr->accept(*this);
                std::string expr = current_expr_;
                BasicType type = item.expr->get_type();

                // Check if this is a TAB function
                if (item.tab) {
                    // TAB function - move cursor to specified column
                    emit_indent("QB_PrintTab(" + expr + ");");
                } else if (item.spc) {
                    // SPC function - print spaces
                    emit_indent("QB_PrintSpace(" + expr + ");");
                } else {
                    // Regular expression - use appropriate QB_Print function based on type
                    switch (type) {
                    case BasicType::INTEGER:
                    case BasicType::LONG:
                        emit_indent("QB_PrintInt(" + expr + ");");
                        break;
                    case BasicType::SINGLE:
                    case BasicType::DOUBLE:
                        emit_indent("QB_PrintDouble(" + expr + ");");
                        break;
                    case BasicType::STRING:
                        emit_indent("QB_PrintString(" + expr + ");");
                        break;
                    default:
                        emit_indent("QB_Print(" + expr + ");");
                        break;
                    }
                }
            } else if (item.tab) {
                // Comma separator - tab to next print zone (14 characters)
                emit_indent("QB_PrintTab(14);");
            }
            // If item.tab is false and item.expr is null, it's a semicolon (no newline)
            // We handle the newline at the end
        }
        emit_indent("QB_PrintNewline();");
    }

    void CodeGenerator::visit(WriteStatement &node) {
        // WRITE outputs data in a format compatible with INPUT
        // Format: expression, expression, ...
        // Strings are quoted, numbers are output as-is
        // Comma separators are output as commas
        for (size_t i = 0; i < node.expressions.size(); i++) {
            node.expressions[i]->accept(*this);
            std::string expr = current_expr_;
            BasicType type = node.expressions[i]->get_type();

            // Output based on type
            switch (type) {
            case BasicType::STRING:
                // Strings are quoted
                emit_indent("QB_PrintString(\"\\042\");"); // Double quote
                emit_indent("QB_PrintString(" + expr + ");");
                emit_indent("QB_PrintString(\"\\042\");"); // Double quote
                break;
            case BasicType::INTEGER:
            case BasicType::LONG:
                emit_indent("QB_PrintInt(" + expr + ");");
                break;
            case BasicType::SINGLE:
            case BasicType::DOUBLE:
                emit_indent("QB_PrintDouble(" + expr + ");");
                break;
            default:
                emit_indent("QB_Print(" + expr + ");");
                break;
            }

            // Add comma separator if not last
            if (i < node.expressions.size() - 1) {
                emit_indent("QB_PrintString(\",\");");
            }
        }
        emit_indent("QB_PrintNewline();");
    }

    void CodeGenerator::visit(ViewPrintStatement &node) {
        node.top->accept(*this);
        std::string top_expr = current_expr_;
        node.bottom->accept(*this);
        std::string bottom_expr = current_expr_;

        emit_indent("QB_ViewPrint(" + top_expr + ", " + bottom_expr + ");");
    }

    void CodeGenerator::visit(LineInputStatement &node) {
        std::string prompt_str = "\"" + node.prompt + "\"";
        std::string mangled = mangle_name(node.variable);

        emit_indent("QB_LineInput(" + prompt_str + ", " + mangled + ");");
    }

    void CodeGenerator::visit(InputStatement &node) {
        for (const auto &var : node.variables) {
            std::string mangled = mangle_name(var);

            // Infer type from variable name suffix
            BasicType type = BasicType::SINGLE; // Default
            if (!var.empty()) {
                char suffix = var.back();
                switch (suffix) {
                case '%':
                    type = BasicType::INTEGER;
                    break;
                case '&':
                    type = BasicType::LONG;
                    break;
                case '!':
                    type = BasicType::SINGLE;
                    break;
                case '#':
                    type = BasicType::DOUBLE;
                    break;
                case '$':
                    type = BasicType::STRING;
                    break;
                default:
                    type = BasicType::SINGLE;
                    break;
                }
            }

            // Use appropriate QB_Input function based on type
            switch (type) {
            case BasicType::INTEGER:
            case BasicType::LONG:
                emit_indent(mangled + " = QB_InputInt(\"" + node.prompt + "\");");
                break;
            case BasicType::SINGLE:
            case BasicType::DOUBLE:
                emit_indent(mangled + " = QB_InputDouble(\"" + node.prompt + "\");");
                break;
            case BasicType::STRING:
                emit_indent(mangled + " = QB_InputString(\"" + node.prompt + "\");");
                break;
            default:
                emit_indent(mangled + " = QB_InputInt(\"" + node.prompt + "\");");
                break;
            }
        }
    }

    void CodeGenerator::visit(IfStatement &node) {
        node.condition->accept(*this);
        std::string cond = current_expr_;
        emit_indent("if (" + cond + ") {");

        for (const auto &stmt : node.then_block) {
            stmt->accept(*this);
        }

        for (const auto &elseif : node.elseif_blocks) {
            elseif.condition->accept(*this);
            std::string elseif_cond = current_expr_;
            emit("} else if (" + elseif_cond + ") {");
            for (const auto &stmt : elseif.statements) {
                stmt->accept(*this);
            }
        }

        if (!node.else_block.empty()) {
            emit("} else {");
            for (const auto &stmt : node.else_block) {
                stmt->accept(*this);
            }
        }

        emit_indent("}");
    }

    void CodeGenerator::visit(ForStatement &node) {
        std::string var = mangle_name(node.loop_var);

        if (node.start) {
            node.start->accept(*this);
            emit_indent(var + " = " + current_expr_ + ";");
        }

        std::string loop_label = make_label("for");
        std::string end_label = make_label("for_end");

        // Push loop context for EXIT statements
        if (!in_pass1_) {
            loop_stack_.push_back({end_label, "for"});
        }

        if (node.end) {
            node.end->accept(*this);
            std::string end = current_expr_;
            emit(loop_label + ":");
            emit_indent("if (" + var + " > " + end + ") goto " + end_label + ";");
        }

        for (const auto &stmt : node.body) {
            stmt->accept(*this);
        }

        if (node.step) {
            node.step->accept(*this);
            emit_indent(var + " += " + current_expr_ + ";");
        } else {
            emit_indent(var + " += 1;");
        }

        emit_indent("goto " + loop_label + ";");
        emit(end_label + ":");

        // Pop loop context
        if (!in_pass1_) {
            loop_stack_.pop_back();
        }
    }

    void CodeGenerator::visit(DoStatement &node) {
        std::string loop_label = make_label("do");
        std::string end_label = make_label("do_end");

        // Push loop context for EXIT statements
        if (!in_pass1_) {
            loop_stack_.push_back({end_label, "do"});
        }

        emit(loop_label + ":");

        for (const auto &stmt : node.body) {
            stmt->accept(*this);
        }

        if (node.condition) {
            node.condition->accept(*this);
            std::string cond = current_expr_;

            if (node.type == DoStatement::Type::LOOP_WHILE) {
                emit_indent("if (" + cond + ") goto " + loop_label + ";");
            } else if (node.type == DoStatement::Type::LOOP_UNTIL) {
                emit_indent("if (!(" + cond + ")) goto " + loop_label + ";");
            }
        }

        emit(end_label + ":");

        // Pop loop context
        if (!in_pass1_) {
            loop_stack_.pop_back();
        }
    }

    void CodeGenerator::visit(WhileStatement &node) {
        std::string loop_label = make_label("while");
        std::string end_label = make_label("while_end");

        // Push loop context for EXIT statements
        if (!in_pass1_) {
            loop_stack_.push_back({end_label, "while"});
        }

        node.condition->accept(*this);
        std::string cond = current_expr_;

        emit(loop_label + ":");
        emit_indent("if (!(" + cond + ")) goto " + end_label + ";");

        for (const auto &stmt : node.body) {
            stmt->accept(*this);
        }

        emit_indent("goto " + loop_label + ";");
        emit(end_label + ":");

        // Pop loop context
        if (!in_pass1_) {
            loop_stack_.pop_back();
        }
    }

    void CodeGenerator::visit(SelectCaseStatement &node) {
        node.test_expr->accept(*this);
        std::string test_expr = current_expr_;
        std::string end_label = make_label("select_end");

        // Generate if-else chain for SELECT CASE
        for (const auto &case_block : node.cases) {
            for (const auto &cond : case_block.conditions) {
                cond->accept(*this);
                std::string value = current_expr_;
                emit_indent("if (" + test_expr + " == " + value + ") {");

                for (const auto &stmt : case_block.statements) {
                    stmt->accept(*this);
                }

                emit_indent("    goto " + end_label + ";");
                emit_indent("}");
            }
        }

        if (!node.case_else.empty()) {
            emit_indent("else {");
            for (const auto &stmt : node.case_else) {
                stmt->accept(*this);
            }
            emit_indent("}");
        }

        emit(end_label + ":");
    }

    void CodeGenerator::visit(GotoStatement &node) {
        if (node.is_label) {
            emit_indent("goto " + mangle_name(node.label) + ";");
        } else {
            emit_indent("goto line_" + std::to_string(node.line_number) + ";");
        }
    }

    void CodeGenerator::visit(GosubStatement &node) {
        if (node.is_label) {
            if (!in_pass1_) {
                emit_indent("// GOSUB " + node.label + " - using function call");
                emit_indent(mangle_name(node.label) + "();");
            }
        } else {
            // GOSUB with line number - use GOSUB stack with numeric IDs
            int return_id = gosub_return_id_counter_++;
            std::string return_label = make_label("gosub_return_" + std::to_string(return_id));
            
            if (in_pass1_) {
                // Pass 1: Record the return point
                gosub_return_points_[return_id] = return_label;
            } else {
                // Pass 2: Generate the actual code
                emit_indent("QB_GosubPush(" + std::to_string(return_id) + ");");
                emit_indent("goto line_" + std::to_string(node.line_number) + ";");
                emit_indent(return_label + ":");
            }
        }
    }

    void CodeGenerator::visit(ReturnStatement &node) {
        if (node.has_target) {
            // RETURN with line number or label
            if (!node.target_label.empty()) {
                if (!in_pass1_) {
                    emit_indent("goto " + mangle_name(node.target_label) + ";");
                }
            } else {
                if (!in_pass1_) {
                    emit_indent("goto line_" + std::to_string(node.target_line) + ";");
                }
            }
        } else {
            // RETURN without target - pop from GOSUB stack and dispatch
            if (in_function_) {
                if (!in_pass1_) {
                    generate_local_array_cleanup(local_arrays_start_);
                    emit_indent("return;");
                }
            } else {
                if (!in_pass1_) {
                    emit_indent("// RETURN - pop from GOSUB stack and dispatch");
                    emit_indent("int _QB_return_id = QB_GosubPop();");
                    emit_indent("switch (_QB_return_id) {");
                    // Generate cases for all collected GOSUB return points
                    for (const auto &entry : gosub_return_points_) {
                        emit_indent("    case " + std::to_string(entry.first) + ": goto " + entry.second + ";");
                    }
                    emit_indent("    default: QB_Error(QB_ERR_RETURN_NO_GOSUB); break;");
                    emit_indent("}");
                }
            }
        }
    }

    void CodeGenerator::visit(OnGotoStatement &node) {
        // ON expression GOTO line1, line2, ...
        // ON expression GOSUB line1, line2, ...
        // Generate: switch (expression) { case 1: goto line1; case 2: goto line2; ...
        // default: break; }
        std::string stmt_type = node.is_gosub ? "GOSUB" : "GOTO";
        
        if (node.is_gosub) {
            // ON GOSUB - collect return points during pass 1
            if (in_pass1_) {
                for (size_t i = 0; i < node.line_numbers.size(); i++) {
                    int return_id = gosub_return_id_counter_++;
                    std::string return_label = make_label("on_gosub_return_" + std::to_string(return_id));
                    gosub_return_points_[return_id] = return_label;
                    on_gosub_return_ids_.push_back(return_id);
                }
            }
        }
        
        if (!in_pass1_) {
            emit_indent("// ON " + stmt_type + " statement");
            emit_indent("switch (QB_INT(");
            node.expression->accept(*this);
            emit(")) {");
            size_t id_index = 0;
            for (size_t i = 0; i < node.line_numbers.size(); i++) {
                emit_indent("case " + std::to_string(i + 1) + ": ");
                if (node.is_gosub) {
                    // ON GOSUB - use GOSUB stack
                    // Use the same return_id and label that was collected in pass 1
                    int return_id = on_gosub_return_ids_[id_index++];
                    std::string return_label = gosub_return_points_[return_id];
                    emit_indent("QB_GosubPush(" + std::to_string(return_id) + ");");
                    // Jump to line number or label
                    if (!node.labels[i].empty()) {
                        emit_indent("goto " + mangle_name(node.labels[i]) + ";");
                    } else {
                        emit_indent("goto line_" + std::to_string(node.line_numbers[i]) + ";");
                    }
                    emit_indent(return_label + ":");
                } else {
                    // ON GOTO
                    if (!node.labels[i].empty()) {
                        emit_indent("goto " + mangle_name(node.labels[i]) + ";");
                    } else {
                        emit_indent("goto line_" + std::to_string(node.line_numbers[i]) + ";");
                    }
                }
            }
            emit_indent("default: break;");
            emit_indent("}");
        }
    }

    void CodeGenerator::visit(ChainStatement &node) {
        if (!in_pass1_) {
            // CHAIN statement - transfer control to another program
            emit_indent("// CHAIN statement");
            node.program_name->accept(*this);
            std::string prog_name = current_expr_;
            emit_indent("QB_Chain(" + prog_name + ".c_str());");
        }
    }

    void CodeGenerator::visit(RunStatement &node) {
        if (!in_pass1_) {
            // RUN statement - run another program
            emit_indent("// RUN statement");
            node.program_name->accept(*this);
            std::string prog_name = current_expr_;
            emit_indent("QB_Run(" + prog_name + ".c_str());");
        }
    }

    void CodeGenerator::visit(ExitStatement &node) {
        if (!in_pass1_) {
            switch (node.exit_type) {
            case ExitStatement::ExitType::FOR:
                if (!loop_stack_.empty() && loop_stack_.back().type == "for") {
                    emit_indent("goto " + loop_stack_.back().end_label + ";");
                } else {
                    errors_.push_back(CompilerError(0, 0, "EXIT FOR not in a FOR loop"));
                }
                break;
            case ExitStatement::ExitType::DO:
                if (!loop_stack_.empty() && loop_stack_.back().type == "do") {
                    emit_indent("goto " + loop_stack_.back().end_label + ";");
                } else {
                    errors_.push_back(CompilerError(0, 0, "EXIT DO not in a DO loop"));
                }
                break;
            case ExitStatement::ExitType::WHILE:
                if (!loop_stack_.empty() && loop_stack_.back().type == "while") {
                    emit_indent("goto " + loop_stack_.back().end_label + ";");
                } else {
                    errors_.push_back(CompilerError(0, 0, "EXIT WHILE not in a WHILE loop"));
                }
                break;
            case ExitStatement::ExitType::FUNCTION:
                if (in_function_) {
                    generate_local_array_cleanup(local_arrays_start_);
                    emit_indent("return 0;");
                } else {
                    errors_.push_back(CompilerError(0, 0, "EXIT FUNCTION not in a FUNCTION"));
                }
                break;
            case ExitStatement::ExitType::SUB:
                if (in_function_) {
                    generate_local_array_cleanup(local_arrays_start_);
                    emit_indent("return;");
                } else {
                    errors_.push_back(CompilerError(0, 0, "EXIT SUB not in a SUB"));
                }
                break;
            default:
                emit_indent("// EXIT not fully implemented");
                break;
            }
        }
    }

    void CodeGenerator::visit(ResumeStatement &node) {
        if (!in_pass1_) {
            emit_indent("// RESUME statement");
            switch (node.type) {
            case ResumeStatement::RESUME_0:
                emit_indent("// RESUME 0 - resume from error (stub implementation)");
                break;
            case ResumeStatement::RESUME_NEXT:
                emit_indent("// RESUME NEXT - resume from error at next line (stub implementation)");
                break;
            case ResumeStatement::RESUME_LABEL:
                if (!node.target_label.empty()) {
                    emit_indent("goto " + mangle_name(node.target_label) + ";");
                } else {
                    emit_indent("goto line_" + std::to_string(node.target_line) + ";");
                }
                break;
            }
        }
    }

    void CodeGenerator::visit(EndStatement &node) {
        (void)node;
        if (in_function_) {
            generate_local_array_cleanup(local_arrays_start_);
        }
        emit_indent("QB_Shutdown();");
        emit_indent("exit(0);");
    }

    void CodeGenerator::visit(StopStatement &node) {
        (void)node;
        if (in_function_) {
            generate_local_array_cleanup(local_arrays_start_);
        }
        emit_indent("fprintf(stderr, \"Program stopped\\n\");");
        emit_indent("QB_Shutdown();");
        emit_indent("exit(1);");
    }

    void CodeGenerator::visit(SystemStatement &node) {
        if (node.exit_code) {
            node.exit_code->accept(*this);
            std::string code = current_expr_;
            emit_indent("QB_System(" + code + ");");
        } else {
            emit_indent("QB_System(0);");
        }
    }

    void CodeGenerator::visit(ShellStatement &node) {
        node.command->accept(*this);
        std::string cmd = current_expr_;
        emit_indent("std::system(" + cmd + ".c_str());");
    }

    void CodeGenerator::visit(ErrorStatement &node) {
        node.error_code->accept(*this);
        std::string code = current_expr_;
        emit_indent("QB_Error(" + code + ");");
    }

    void CodeGenerator::visit(ExpressionStatement &node) {
        node.expr->accept(*this);
        // Expression statements don't need to generate anything special
        // The expression itself will generate the code
    }

    void CodeGenerator::visit(DimStatement &node) {
        for (const auto &var : node.arrays) {
            std::string mangled = mangle_name(var.name);
            std::string c_type;
            if (var.is_user_type) {
                c_type = mangle_name(var.user_type_name);
            } else {
                c_type = basic_type_to_c_type(var.type);
            }

            if (var.dimensions.empty()) {
                // Simple variable
                emit_indent(c_type + " " + mangled + ";");
            } else {
                // Array - emit pointer declaration only for local arrays
                if (in_function_) {
                    emit_indent(c_type + "* " + mangled + " = NULL;");
                }
                // Allocate dynamically
                emit_indent("// Array: " + var.name);
                std::string size_expr = "1";
                for (const auto &dim : var.dimensions) {
                    dim->accept(*this);
                    size_expr += " * (" + current_expr_ + ")";
                }
                emit_indent(mangled + " = new (std::nothrow) " + c_type + "[" + size_expr + "];");
                emit_indent("if (" + mangled + " == NULL) {");
                emit_indent("    fprintf(stderr, \"Out of memory\\n\");");
                emit_indent("    exit(1);");
                emit_indent("}");
                // Track array for cleanup based on scope
                if (in_function_) {
                    local_arrays_.push_back(mangled);
                } else {
                    global_arrays_.push_back(mangled);
                }
            }
        }
    }

    void CodeGenerator::visit(RedimStatement &node) {
        for (const auto &var : node.arrays) {
            std::string mangled = mangle_name(var.name);

            // Free old array if exists
            emit_indent("if (" + mangled + " != NULL) {");
            emit_indent("    delete[] " + mangled + ";");
            emit_indent("    " + mangled + " = NULL;");
            emit_indent("}");

            // Allocate new array
            std::string size_expr = "1";
            for (const auto &dim : var.dimensions) {
                dim->accept(*this);
                size_expr += " * (" + current_expr_ + ")";
            }
            emit_indent(mangled + " = new (std::nothrow) " + basic_type_to_c_type(var.type) + "[" + size_expr + "];");
            emit_indent("if (" + mangled + " == NULL) {");
            emit_indent("    fprintf(stderr, \"Out of memory\\n\");");
            emit_indent("    exit(1);");
            emit_indent("}");
            // Track array for cleanup if not already tracked
            if (in_function_) {
                if (std::find(local_arrays_.begin(), local_arrays_.end(), mangled) == local_arrays_.end()) {
                    local_arrays_.push_back(mangled);
                }
            } else {
                if (std::find(global_arrays_.begin(), global_arrays_.end(), mangled) == global_arrays_.end()) {
                    global_arrays_.push_back(mangled);
                }
            }
        }
    }

    void CodeGenerator::visit(ConstStatement &node) {
        for (const auto &constant : node.constants) {
            std::string mangled = mangle_name(constant.name);
            std::string c_type = basic_type_to_c_type(constant.type);
            constant.value->accept(*this);
            emit_indent(c_type + " " + mangled + " = " + current_expr_ + ";");
        }
    }

    void CodeGenerator::visit(TypeDefinition &node) {
        emit_comment("User-defined type: " + node.type_name);
        emit("typedef struct {");
        for (const auto &field : node.fields) {
            std::string c_type;
            if (field.type == BasicType::USER_DEFINED) {
                c_type = mangle_name(field.user_type_name);
            } else {
                c_type = basic_type_to_c_type(field.type);
            }
            
            std::string field_decl = c_type + " " + mangle_name(field.name);
            
            // Add array dimensions if present
            if (!field.array_dimensions.empty()) {
                field_decl += "[";
                for (size_t i = 0; i < field.array_dimensions.size(); ++i) {
                    if (i > 0) field_decl += "][";
                    field_decl += std::to_string(field.array_dimensions[i]);
                }
                field_decl += "]";
            }
            
            emit_indent(field_decl + ";");
        }
        emit("} " + mangle_name(node.type_name) + ";");
    }

    void CodeGenerator::visit(DeclareStatement &node) {
        std::string return_type = basic_type_to_c_type(node.return_type);
        std::string mangled_name = mangle_name(node.name);

        emit(return_type + " " + mangled_name + "(");
        for (size_t i = 0; i < node.parameters.size(); ++i) {
            if (i > 0)
                emit(", ");
            std::string c_type = basic_type_to_c_type(node.parameters[i].second);
            emit(c_type + " " + mangle_name(node.parameters[i].first));
        }
        emit(");");
    }

    void CodeGenerator::visit(SubDefinition &node) {
        std::string mangled_name = mangle_name(node.name);

        emit("void " + mangled_name + "(");
        for (size_t i = 0; i < node.parameters.size(); ++i) {
            if (i > 0)
                emit(", ");
            std::string c_type = basic_type_to_c_type(node.parameters[i].type);
            emit(c_type + " " + mangle_name(node.parameters[i].name));
        }
        emit(") {");

        in_function_ = true;
        current_function_ = node.name;

        for (const auto &stmt : node.body) {
            stmt->accept(*this);
        }

        in_function_ = false;
        current_function_.clear();

        emit("}");
    }

    void CodeGenerator::visit(FunctionDefinition &node) {
        std::string return_type = basic_type_to_c_type(node.return_type);
        std::string mangled_name = mangle_name(node.name);

        emit(return_type + " " + mangled_name + "(");
        for (size_t i = 0; i < node.parameters.size(); ++i) {
            if (i > 0)
                emit(", ");
            std::string c_type = basic_type_to_c_type(node.parameters[i].type);
            emit(c_type + " " + mangle_name(node.parameters[i].name));
        }
        emit(") {");

        in_function_ = true;
        current_function_ = node.name;

        // Add return variable
        std::string ret_var = mangle_name(node.name + "_ret");
        emit_indent(return_type + " " + ret_var + ";");

        for (const auto &stmt : node.body) {
            stmt->accept(*this);
        }

        emit_indent("return " + ret_var + ";");

        in_function_ = false;
        current_function_.clear();

        emit("}");
    }

    void CodeGenerator::visit(CallStatement &node) {
        std::string mangled_name = mangle_name(node.sub_name);
        std::string args = "";

        for (size_t i = 0; i < node.arguments.size(); ++i) {
            if (i > 0)
                args += ", ";
            node.arguments[i]->accept(*this);
            args += current_expr_;
        }

        emit_indent(mangled_name + "(" + args + ");");
    }

    void CodeGenerator::visit(ClsStatement &node) {
        std::string type_str = std::to_string(node.type);
        emit_indent("QB_Cls(" + type_str + ");");
    }

    void CodeGenerator::visit(ClearStatement &node) {
        (void)node;
        emit_indent("QB_Clear();");
    }

    void CodeGenerator::visit(EraseStatement &node) {
        for (const auto &array_name : node.array_names) {
            emit_indent("QB_Erase(\"" + array_name + "\");");
        }
    }

    void CodeGenerator::visit(BeepStatement &node) {
        (void)node;
        emit_indent("QB_Beep();"); // BEEP uses internal speaker (Tandy/PCjr)
    }

    void CodeGenerator::visit(BeepSwitchStatement &node) {
        emit_indent("QB_BeepSwitch(\"" + node.state + "\");");
    }

    void CodeGenerator::visit(SoundStatement &node) {
        node.frequency->accept(*this);
        std::string freq = current_expr_;
        node.duration->accept(*this);
        std::string dur = current_expr_;
        std::string vol = "15"; // Default volume
        if (node.volume) {
            node.volume->accept(*this);
            vol = current_expr_;
        }
        emit_indent("QB_Sound(" + freq + ", " + dur + ", " + vol + ");");
    }

    void CodeGenerator::visit(Sound3Statement &node) {
        node.frequency->accept(*this);
        std::string freq = current_expr_;
        node.duration->accept(*this);
        std::string dur = current_expr_;
        node.volume->accept(*this);
        std::string vol = current_expr_;
        node.voice->accept(*this);
        std::string voice = current_expr_;
        emit_indent("QB_Sound3(" + freq + ", " + dur + ", " + vol + ", " + voice + ");");
    }

    void CodeGenerator::visit(SoundSwitchStatement &node) {
        emit_indent("QB_SoundSwitch(\"" + node.state + "\");");
    }

    void CodeGenerator::visit(NoiseStatement &node) {
        node.source->accept(*this);
        std::string src = current_expr_;
        node.volume->accept(*this);
        std::string vol = current_expr_;
        node.duration->accept(*this);
        std::string dur = current_expr_;
        emit_indent("QB_Noise(" + src + ", " + vol + ", " + dur + ");");
    }

    void CodeGenerator::visit(PlayStatement &node) {
        // Generate code for PLAY statement
        if (node.music_strings.size() == 1) {
            // Single string - use QB_Play
            node.music_strings[0]->accept(*this);
            std::string str = current_expr_;
            emit_indent("QB_Play(" + str + ".c_str());");
        } else if (node.music_strings.size() == 2) {
            // Two strings - use QB_PlayMulti with third parameter as empty
            node.music_strings[0]->accept(*this);
            std::string str1 = current_expr_;
            node.music_strings[1]->accept(*this);
            std::string str2 = current_expr_;
            emit_indent("QB_PlayMulti(" + str1 + ".c_str(), " + str2 + ".c_str(), \"\");");
        } else if (node.music_strings.size() == 3) {
            // Three strings - use QB_PlayMulti
            node.music_strings[0]->accept(*this);
            std::string str1 = current_expr_;
            node.music_strings[1]->accept(*this);
            std::string str2 = current_expr_;
            node.music_strings[2]->accept(*this);
            std::string str3 = current_expr_;
            emit_indent("QB_PlayMulti(" + str1 + ".c_str(), " + str2 + ".c_str(), " + str3 + ".c_str());");
        }
    }

    void CodeGenerator::visit(PlayFunction &node) {
        (void)node;
        current_expr_ = "QB_PlayFunction()";
    }

    void CodeGenerator::visit(PlaySwitchStatement &node) {
        emit_indent("QB_PlaySwitch(\"" + node.state + "\");");
    }

    void CodeGenerator::visit(SleepStatement &node) {
        node.duration->accept(*this);
        emit_indent("QB_Sleep(" + current_expr_ + ");");
    }

    void CodeGenerator::visit(RandomizeStatement &node) {
        if (node.seed) {
            node.seed->accept(*this);
            std::string seed = current_expr_;
            emit_indent("QB_RANDOMIZE(" + seed + ");");
        } else {
            // If no seed provided, use TIMER (simplified from legacy's interactive
            // prompt)
            emit_indent("QB_RANDOMIZE(QB_TIMER());");
        }
    }

    void CodeGenerator::visit(KillStatement &node) {
        node.filename->accept(*this);
        emit_indent("QB_Kill(" + current_expr_ + ");");
    }

    void CodeGenerator::visit(LsetStatement &node) {
        node.destination->accept(*this);
        std::string dest = current_expr_;
        node.source->accept(*this);
        std::string src = current_expr_;
        // LSET modifies the destination variable in place
        emit_indent("QB_LSET(" + dest + ", " + src + ");");
    }

    void CodeGenerator::visit(MidStatement &node) {
        node.target->accept(*this);
        std::string target = current_expr_;
        node.start->accept(*this);
        std::string start = current_expr_;

        std::string length = "0";
        if (node.length) {
            node.length->accept(*this);
            length = current_expr_;
        }

        node.replacement->accept(*this);
        std::string replacement = current_expr_;

        // MID$ modifies the target variable in place
        emit_indent("QB_MID_Statement(" + target + ", " + start + ", " + length + ", " + replacement + ");");
    }

    void CodeGenerator::visit(RsetStatement &node) {
        node.destination->accept(*this);
        std::string dest = current_expr_;
        node.source->accept(*this);
        std::string src = current_expr_;
        // RSET modifies the destination variable in place
        emit_indent("QB_RSET(" + dest + ", " + src + ");");
    }

    void CodeGenerator::visit(GetStatement &node) {
        node.x1->accept(*this);
        std::string x1 = current_expr_;
        node.y1->accept(*this);
        std::string y1 = current_expr_;
        node.x2->accept(*this);
        std::string x2 = current_expr_;
        node.y2->accept(*this);
        std::string y2 = current_expr_;
        node.array->accept(*this);
        std::string array = current_expr_;
        emit_indent("QB_GET(" + x1 + ", " + y1 + ", " + x2 + ", " + y2 + ", " + array + ");");
    }

    void CodeGenerator::visit(PutStatement &node) {
        node.x->accept(*this);
        std::string x = current_expr_;
        node.y->accept(*this);
        std::string y = current_expr_;
        node.array->accept(*this);
        std::string array = current_expr_;
        /* Default to PSET operation for now */
        emit_indent("QB_PUT(" + x + ", " + y + ", " + array + ", \"PSET\");");
    }

    void CodeGenerator::visit(PaletteStatement &node) {
        node.attribute->accept(*this);
        std::string attribute = current_expr_;
        node.color->accept(*this);
        std::string color = current_expr_;
        emit_indent("QB_PALETTE(" + attribute + ", " + color + ");");
    }

    void CodeGenerator::visit(OnErrorStatement &node) {
        if (node.action == OnErrorStatement::ErrorAction::GOTO) {
            emit_indent("QB_ON_ERROR_GOTO(\"" + node.label + "\");");
        } else if (node.action == OnErrorStatement::ErrorAction::RESUME_NEXT) {
            emit_indent("QB_ON_ERROR_RESUME_NEXT();");
        }
    }

    void CodeGenerator::visit(PrintUsingStatement &node) {
        // PRINT USING - formatted output
        // Basic implementation: pass format string and first expression
        // Full implementation would parse format string and apply each specifier to corresponding expression
        node.format_string->accept(*this);
        std::string format = current_expr_;

        if (!node.expressions.empty()) {
            node.expressions[0]->accept(*this);
            std::string value = current_expr_;
            emit_indent("QB_PrintUsing(" + format + ", " + value + ");");
        }
    }

    void CodeGenerator::visit(WidthStatement &node) {
        node.columns->accept(*this);
        std::string columns = current_expr_;

        if (node.rows) {
            node.rows->accept(*this);
            std::string rows = current_expr_;
            emit_indent("QB_WIDTH(" + columns + ", " + rows + ");");
        } else {
            emit_indent("QB_WIDTH(" + columns + ", 0);");
        }
    }

    void CodeGenerator::visit(KeyStatement &node) {
        // KEY statement - function key soft-key assignments
        switch (node.action) {
            case KeyStatement::KeyAction::ON:
                emit_indent("QB_Key(0, 0, \"\");");
                break;
            case KeyStatement::KeyAction::OFF:
                emit_indent("QB_Key(1, 0, \"\");");
                break;
            case KeyStatement::KeyAction::LIST:
                emit_indent("QB_Key(2, 0, \"\");");
                break;
            case KeyStatement::KeyAction::ASSIGN:
                if (node.key_string) {
                    node.key_string->accept(*this);
                    std::string key_str = current_expr_;
                    emit_indent("QB_Key(3, " + std::to_string(node.key_number) + ", " + key_str + ");");
                }
                break;
        }
    }

    void CodeGenerator::visit(ViewStatement &node) {
        // VIEW with no arguments - reset viewport to full screen
        if (!node.x1) {
            emit_indent("QB_SetViewport(0, 0, 639, 479, " + std::string(node.screen ? "1" : "0") + ", 0, 0);");
            return;
        }

        node.x1->accept(*this);
        std::string x1 = current_expr_;
        node.y1->accept(*this);
        std::string y1 = current_expr_;
        node.x2->accept(*this);
        std::string x2 = current_expr_;
        node.y2->accept(*this);
        std::string y2 = current_expr_;

        std::string screen_flag = node.screen ? "1" : "0";

        if (node.fill && node.border) {
            node.fill->accept(*this);
            std::string fill = current_expr_;
            node.border->accept(*this);
            std::string border = current_expr_;
            emit_indent("QB_SetViewport(" + x1 + ", " + y1 + ", " + x2 + ", " + y2 + ", " + screen_flag + ", " + fill + ", " + border + ");");
        } else if (node.fill) {
            node.fill->accept(*this);
            std::string fill = current_expr_;
            emit_indent("QB_SetViewport(" + x1 + ", " + y1 + ", " + x2 + ", " + y2 + ", " + screen_flag + ", " + fill + ", 0);");
        } else {
            emit_indent("QB_SetViewport(" + x1 + ", " + y1 + ", " + x2 + ", " + y2 + ", " + screen_flag + ", 0, 0);");
        }
    }

    void CodeGenerator::visit(MkdirStatement &node) {
        node.pathname->accept(*this);
        emit_indent("QB_MKDir(" + current_expr_ + ");");
    }

    void CodeGenerator::visit(RmdirStatement &node) {
        node.pathname->accept(*this);
        emit_indent("QB_RMDir(" + current_expr_ + ");");
    }

    void CodeGenerator::visit(FilesStatement &node) {
        if (node.pattern) {
            node.pattern->accept(*this);
            emit_indent("QB_Files(" + current_expr_ + ");");
        } else {
            emit_indent("QB_Files(\"*\");"); // Default to all files
        }
    }

    void CodeGenerator::visit(ChdirStatement &node) {
        node.pathname->accept(*this);
        emit_indent("QB_ChDir(" + current_expr_ + ");");
    }

    void CodeGenerator::visit(NameStatement &node) {
        node.old_name->accept(*this);
        std::string old = current_expr_;
        node.new_name->accept(*this);
        std::string newn = current_expr_;
        emit_indent("QB_Name(" + old + ", " + newn + ");");
    }

    void CodeGenerator::visit(LocateStatement &node) {
        std::string row_str = "0";
        std::string col_str = "0";
        std::string c_vis_str = "0";
        std::string c_start_str = "0";
        std::string c_stop_str = "0";

        if (node.row) {
            node.row->accept(*this);
            row_str = current_expr_;
        }
        if (node.col) {
            node.col->accept(*this);
            col_str = current_expr_;
        }
        if (node.c_vis) {
            node.c_vis->accept(*this);
            c_vis_str = current_expr_;
        }
        if (node.c_start) {
            node.c_start->accept(*this);
            c_start_str = current_expr_;
        }
        if (node.c_stop) {
            node.c_stop->accept(*this);
            c_stop_str = current_expr_;
        }

        emit_indent("QB_Locate(" + row_str + ", " + col_str + ", " + c_vis_str + ", " + c_start_str + ", " + c_stop_str + ");");
    }

    void CodeGenerator::visit(ColorStatement &node) {
        std::string fg_str = "7";     // Default white
        std::string bg_str = "0";     // Default black
        std::string border_str = "0"; // Default black

        if (node.foreground) {
            node.foreground->accept(*this);
            fg_str = current_expr_;
        }
        if (node.background) {
            node.background->accept(*this);
            bg_str = current_expr_;
        }
        if (node.border) {
            node.border->accept(*this);
            border_str = current_expr_;
        }

        emit_indent("QB_Color(" + fg_str + ", " + bg_str + ", " + border_str + ");");
    }

    void CodeGenerator::visit(PsetStatement &node) {
        std::string x_str;
        std::string y_str;
        std::string color_str = "QB_GetCurrentColor()"; // Default to current color

        node.x->accept(*this);
        x_str = current_expr_;

        node.y->accept(*this);
        y_str = current_expr_;

        if (node.color) {
            node.color->accept(*this);
            color_str = current_expr_;
        }

        std::string step_str = node.step ? "1" : "0";
        emit_indent("QB_PSet(" + x_str + ", " + y_str + ", " + color_str + ", " + step_str + ");");
    }

    void CodeGenerator::visit(PresetStatement &node) {
        std::string x_str;
        std::string y_str;
        std::string color_str = "QB_GetCurrentColor()"; // Default to current color

        node.x->accept(*this);
        x_str = current_expr_;

        node.y->accept(*this);
        y_str = current_expr_;

        if (node.color) {
            node.color->accept(*this);
            color_str = current_expr_;
        }

        std::string step_str = node.step ? "1" : "0";
        emit_indent("QB_PReset(" + x_str + ", " + y_str + ", " + color_str + ", " + step_str + ");");
    }

    void CodeGenerator::visit(LineStatement &node) {
        std::string x1_str;
        std::string y1_str;
        std::string x2_str, y2_str;
        std::string color_str = "QB_GetCurrentColor()"; // Default to current color

        // Generate x1, y1
        node.x1->accept(*this);
        x1_str = current_expr_;

        node.y1->accept(*this);
        y1_str = current_expr_;

        // Generate x2, y2 (optional)
        if (node.x2 && node.y2) {
            node.x2->accept(*this);
            x2_str = current_expr_;

            node.y2->accept(*this);
            y2_str = current_expr_;
        } else {
            // If x2/y2 not provided, use last graphics position
            x2_str = "g_rt.last_x";
            y2_str = "g_rt.last_y";
        }

        // Generate color (optional)
        if (node.color) {
            node.color->accept(*this);
            color_str = current_expr_;
        }

        // Generate step flags
        std::string step1_str = node.step1 ? "1" : "0";
        std::string step2_str = node.step2 ? "1" : "0";

        // Generate fill_mode
        std::string fill_mode_str = std::to_string(node.fill_mode);

        // Generate QB_Line call
        emit_indent("QB_Line(" + x1_str + ", " + y1_str + ", " + x2_str + ", " + y2_str + ", " + color_str + ", " + fill_mode_str + ", " + step1_str + ", " +
                    step2_str + ");");
    }

    void CodeGenerator::visit(CircleStatement &node) {
        // Generate expressions for coordinates and parameters
        std::string x_str, y_str, radius_str;

        node.x->accept(*this);
        x_str = current_expr_;

        node.y->accept(*this);
        y_str = current_expr_;

        node.radius->accept(*this);
        radius_str = current_expr_;

        // Color parameter (default to current foreground color if not specified)
        std::string color_str = "g_rt.text_foreground"; // Use current foreground color
        if (node.color) {
            node.color->accept(*this);
            color_str = current_expr_;
        }

        // Optional parameters (use -1.0f as sentinel for "not specified")
        std::string start_angle_str = "-1.0f";
        std::string end_angle_str = "-1.0f";
        std::string aspect_str = "-1.0f";

        if (node.start_angle) {
            node.start_angle->accept(*this);
            start_angle_str = "(float)(" + current_expr_ + ")";
        }
        if (node.end_angle) {
            node.end_angle->accept(*this);
            end_angle_str = "(float)(" + current_expr_ + ")";
        }
        if (node.aspect) {
            node.aspect->accept(*this);
            aspect_str = "(float)(" + current_expr_ + ")";
        }

        // Step flag
        std::string step_str = node.step ? "1" : "0";

        // Generate QB_Circle call
        emit_indent("QB_Circle(" + x_str + ", " + y_str + ", " + radius_str + ", " + color_str + ", " + start_angle_str + ", " + end_angle_str + ", " +
                    aspect_str + ", " + step_str + ");");
    }

    void CodeGenerator::visit(PaintStatement &node) {
        // Generate expressions for coordinates and parameters
        std::string x_str, y_str;

        node.x->accept(*this);
        x_str = current_expr_;

        node.y->accept(*this);
        y_str = current_expr_;

        // Paint color parameter (required)
        std::string paint_color_str;
        if (node.paint_color) {
            node.paint_color->accept(*this);
            paint_color_str = current_expr_;
        } else {
            paint_color_str = "g_rt.text_foreground"; // Default to current foreground color
        }

        // Border color parameter (optional)
        std::string border_color_str = "-1"; // -1 means no border
        if (node.border_color) {
            node.border_color->accept(*this);
            border_color_str = current_expr_;
        }

        // Handle step flag for relative coordinates
        if (node.step) {
            x_str = "(" + x_str + " + g_rt.last_x)";
            y_str = "(" + y_str + " + g_rt.last_y)";
        }

        // Generate QB_Paint call (ignoring background parameter for now - string
        // pattern support deferred)
        emit_indent("QB_Paint(" + x_str + ", " + y_str + ", " + paint_color_str + ", " + border_color_str + ");");
    }

    void CodeGenerator::visit(ScreenStatement &node) {
        // Generate mode expression (required)
        node.mode->accept(*this);
        std::string mode_str = current_expr_;

        // Generate colorswitch expression (optional, default to 0)
        std::string colorswitch_str = "0";
        if (node.colorswitch) {
            node.colorswitch->accept(*this);
            colorswitch_str = current_expr_;
        }

        // Generate apage expression (optional, default to 0)
        std::string apage_str = "0";
        if (node.apage) {
            node.apage->accept(*this);
            apage_str = current_expr_;
        }

        // Generate vpage expression (optional, default to 0)
        std::string vpage_str = "0";
        if (node.vpage) {
            node.vpage->accept(*this);
            vpage_str = current_expr_;
        }

        // Generate QB_Screen call
        emit_indent("QB_Screen(" + mode_str + ", " + colorswitch_str + ", " + apage_str + ", " + vpage_str + ");");
    }

    void CodeGenerator::visit(PCopyStatement &node) {
        // Generate source page expression
        node.source_page->accept(*this);
        std::string source_str = current_expr_;

        // Generate destination page expression
        node.dest_page->accept(*this);
        std::string dest_str = current_expr_;

        // Generate QB_PCopy call
        emit_indent("QB_PCopy(" + source_str + ", " + dest_str + ");");
    }

    void CodeGenerator::visit(SwapStatement &node) {
        // Generate expressions for left and right operands
        node.left->accept(*this);
        std::string left_str = current_expr_;

        node.right->accept(*this);
        std::string right_str = current_expr_;

        // Generate swap using temporary variable
        // For simplicity, we generate: temp = left; left = right; right = temp;
        std::string temp_var = "temp_swap_" + std::to_string(temp_swap_counter_++);
        emit_indent("qb_double " + temp_var + " = " + left_str + ";");
        emit_indent(left_str + " = " + right_str + ";");
        emit_indent(right_str + " = " + temp_var + ";");
    }

    void CodeGenerator::visit(OpenStatement &node) {
        // Generate filename expression
        node.filename->accept(*this);
        std::string filename = current_expr_;

        // Generate file number expression
        node.file_number->accept(*this);
        std::string file_number = current_expr_;

        // Generate QB_Open call with mode string
        // ACCESS, LOCK, and LEN clauses are ignored for now (deferred)
        emit_indent("QB_Open(" + file_number + ", " + filename + ", \"" + node.mode + "\");");
    }

    void CodeGenerator::visit(CloseStatement &node) {
        // Generate QB_Close call for each file number
        for (const auto &file_num : node.file_numbers) {
            file_num->accept(*this);
            std::string file_number = current_expr_;
            emit_indent("QB_Close(" + file_number + ");");
        }
    }

    void CodeGenerator::visit(SeekStatement &node) {
        // SEEK statement - set file position
        node.file_number->accept(*this);
        std::string file_number = current_expr_;
        node.position->accept(*this);
        std::string position = current_expr_;
        emit_indent("QB_Seek(" + file_number + ", " + position + ");");
    }

    void CodeGenerator::visit(Label &node) {
        if (node.is_number) {
            emit("line_" + std::to_string(node.line_number) + ":");
        } else {
            emit(mangle_name(node.label_name) + ":");
        }
    }

    void CodeGenerator::visit(DataStatement &node) {
        // DATA statements are collected and generated in generate_globals
        (void)node;
    }

    void CodeGenerator::visit(ReadStatement &node) {
        // Helper function to infer type from variable name suffix
        auto infer_type_from_suffix = [](const std::string &name) -> BasicType {
            if (name.empty())
                return BasicType::SINGLE;
            char suffix = name.back();
            switch (suffix) {
            case '%':
                return BasicType::INTEGER;
            case '&':
                return BasicType::LONG;
            case '!':
                return BasicType::SINGLE;
            case '#':
                return BasicType::DOUBLE;
            case '$':
                return BasicType::STRING;
            default:
                return BasicType::SINGLE;
            }
        };

        for (const auto &var : node.variables) {
            std::string mangled = mangle_name(var);
            BasicType type = infer_type_from_suffix(var);

            // Generate bounds check using QB_Error
            emit_indent("if (B_DataPtr >= DATA_COUNT) {");
            emit_indent("    QB_Error(QB_ERR_OUT_OF_DATA);");
            emit_indent("}");

            // Generate read based on type
            switch (type) {
            case BasicType::INTEGER:
            case BasicType::LONG:
                emit_indent(mangled + " = atoi(DATA_TABLE[B_DataPtr++]);");
                break;
            case BasicType::SINGLE:
            case BasicType::DOUBLE:
                emit_indent(mangled + " = atof(DATA_TABLE[B_DataPtr++]);");
                break;
            case BasicType::STRING:
                emit_indent(mangled + " = std::string(DATA_TABLE[B_DataPtr++]);");
                break;
            default:
                emit_indent(mangled + " = atoi(DATA_TABLE[B_DataPtr++]);");
                break;
            }
        }
    }

    void CodeGenerator::visit(RestoreStatement &node) {
        if (node.label.empty()) {
            // RESTORE without label: reset to beginning of DATA
            emit_indent("QB_RESTORE(0);");
        } else {
            // RESTORE with label: jump to specific DATA statement
            // TODO: Implement label support - need to track label positions in DATA
            emit_comment("RESTORE " + node.label + " - label support not yet implemented");
            emit_indent("QB_RESTORE(0);  // Temporary: reset to beginning");
        }
    }

    void CodeGenerator::visit(DefTypeStatement &node) {
        // DEF type statements are compile-time directives, not runtime statements
        // They don't generate code - they just set default variable types
        emit_comment("DEF type statement: " + node.letter_range);
    }

    void CodeGenerator::visit(OptionBaseStatement &node) {
        // OPTION BASE is a compile-time directive, not a runtime statement
        // It sets the default lower bound for array subscripts
        // Note: This is a stub implementation - the base value is not actually used
        // Full implementation would affect array parsing and code generation
        emit_comment("OPTION BASE " + std::to_string(node.base) + " (stub - not implemented)");
    }

    void CodeGenerator::visit(EnvironStatement &node) {
        // ENVIRON statement - set environment variable
        // Escape the string for C string literal
        std::string escaped = "\"";
        for (char c : node.env_string) {
            switch (c) {
                case '"':
                    escaped += "\\\"";
                    break;
                case '\\':
                    escaped += "\\\\";
                    break;
                case '\n':
                    escaped += "\\n";
                    break;
                case '\r':
                    escaped += "\\r";
                    break;
                case '\t':
                    escaped += "\\t";
                    break;
                default:
                    escaped += c;
                    break;
            }
        }
        escaped += "\"";
        emit_indent("QB_Environ(" + escaped + ");");
    }

    void CodeGenerator::visit(Program &node) {
        (void)node;
        // This is called from generate_c(), so we don't need to do anything here
    }

    void CodeGenerator::generate_sub(const SubDefinition &node) {
        std::string mangled_name = mangle_name(node.name);
        emit("void " + mangled_name + "(void) {");

        // Enter function scope
        std::string old_function = current_function_;
        current_function_ = mangled_name;
        bool old_in_function = in_function_;
        in_function_ = true;
        size_t old_local_arrays_start = local_arrays_start_;
        local_arrays_start_ = local_arrays_.size();

        // Generate body
        for (const auto &stmt : node.body) {
            stmt->accept(*this);
        }

        // Cleanup local arrays at end of function
        generate_local_array_cleanup(local_arrays_start_);

        // Remove local arrays from tracking
        local_arrays_.resize(local_arrays_start_);

        // Exit function scope
        current_function_ = old_function;
        in_function_ = old_in_function;
        local_arrays_start_ = old_local_arrays_start;

        emit("}");
    }

    void CodeGenerator::generate_function(const FunctionDefinition &node) {
        std::string return_type = basic_type_to_c_type(node.return_type);
        std::string mangled_name = mangle_name(node.name);
        emit(return_type + " " + mangled_name + "(void) {");

        // Enter function scope
        std::string old_function = current_function_;
        current_function_ = mangled_name;
        bool old_in_function = in_function_;
        in_function_ = true;
        size_t old_local_arrays_start = local_arrays_start_;
        local_arrays_start_ = local_arrays_.size();

        // Generate body
        for (const auto &stmt : node.body) {
            stmt->accept(*this);
        }

        // Cleanup local arrays at end of function
        generate_local_array_cleanup(local_arrays_start_);

        // Remove local arrays from tracking
        local_arrays_.resize(local_arrays_start_);

        // Return default value if no explicit return
        emit_indent("return 0;");

        // Exit function scope
        current_function_ = old_function;
        in_function_ = old_in_function;
        local_arrays_start_ = old_local_arrays_start;

        emit("}");
    }

    void CodeGenerator::generate_local_array_cleanup(size_t start_index) {
        if (local_arrays_.size() > start_index) {
            emit("");
            emit_indent("// Cleanup local arrays");
            for (size_t i = start_index; i < local_arrays_.size(); ++i) {
                emit_indent("if (" + local_arrays_[i] + " != NULL) {");
                emit_indent("    delete[] " + local_arrays_[i] + ";");
                emit_indent("    " + local_arrays_[i] + " = NULL;");
                emit_indent("}");
            }
        }
    }

} // namespace compiler
