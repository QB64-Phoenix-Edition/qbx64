#include "compiler.h"
#include "parser.h"
#include <fstream>
#include <sstream>

namespace compiler {

    Compiler::Compiler() {}

    CompilerResult Compiler::compile_file(const std::string &input_file, const std::string &output_file, const CodeGenOptions &options) {
        CompilerResult result;

        // Read input file
        std::string source = read_file(input_file);
        if (source.empty()) {
            add_error(0, 0, "Failed to read input file: " + input_file);
            result.success = false;
            result.errors = errors_;
            return result;
        }

        // Compile the source
        result = compile_string(source, output_file, options);

        return result;
    }

    CompilerResult Compiler::compile_string(const std::string &source, const std::string &output_file, const CodeGenOptions &options) {
        CompilerResult result;
        clear_errors();

        // Phase 1: Parsing
        Parser parser(source);
        auto program = parser.parse_program();

        // Check for parse errors
        if (parser.has_errors()) {
            for (const auto &err : parser.errors()) {
                add_error(err.location.line, err.location.column, err.message);
            }
            result.success = false;
            result.errors = errors_;
            return result;
        }

        // Phase 2: Code generation
        CodeGenerator codegen(options);
        std::string generated_code = codegen.generate(*program);

        if (!codegen.get_errors().empty()) {
            errors_.insert(errors_.end(), codegen.get_errors().begin(), codegen.get_errors().end());
        }

        result.generated_code = generated_code;

        // Phase 3: Write output file
        std::string out_file = output_file;
        if (out_file.empty()) {
            // Generate default output filename
            out_file = "output.c";
        }

        if (!write_file(out_file, generated_code)) {
            add_error(0, 0, "Failed to write output file: " + out_file);
            result.success = false;
            result.errors = errors_;
            return result;
        }

        result.output_file = out_file;
        result.success = errors_.empty();
        result.errors = errors_;

        return result;
    }

    std::string Compiler::read_file(const std::string &filename) {
        std::ifstream file(filename);
        if (!file.is_open()) {
            return "";
        }

        std::stringstream buffer;
        buffer << file.rdbuf();
        return buffer.str();
    }

    bool Compiler::write_file(const std::string &filename, const std::string &content) {
        std::ofstream file(filename);
        if (!file.is_open()) {
            return false;
        }

        file << content;
        return file.good();
    }

    void Compiler::add_error(size_t line, size_t column, const std::string &message) {
        errors_.push_back(CompilerError(line, column, message));
    }

} // namespace compiler
