#ifndef QBCOMPILER_COMPILER_H
#define QBCOMPILER_COMPILER_H

#include "ast.h"
#include "codegen.h"
#include "lexer.h"
#include "parser.h"
#include <memory>
#include <string>
#include <vector>

namespace compiler {

    // Compiler result
    struct CompilerResult {
        bool success;
        std::string generated_code;
        std::vector<CompilerError> errors;
        std::string output_file;

        CompilerResult() : success(false) {}
    };

    // Main compiler class
    class Compiler {
      public:
        Compiler();
        ~Compiler() = default;

        // Compile a BASIC source file
        CompilerResult compile_file(const std::string &input_file, const std::string &output_file = "", const CodeGenOptions &options = CodeGenOptions());

        // Compile BASIC source from string
        CompilerResult compile_string(const std::string &source, const std::string &output_file = "", const CodeGenOptions &options = CodeGenOptions());

        // Get current errors
        const std::vector<CompilerError> &get_errors() const {
            return errors_;
        }

        // Clear errors
        void clear_errors() {
            errors_.clear();
        }

      private:
        std::vector<CompilerError> errors_;

        // Read file contents
        std::string read_file(const std::string &filename);

        // Write generated code to file
        bool write_file(const std::string &filename, const std::string &content);

        // Add error
        void add_error(size_t line, size_t column, const std::string &message);
    };

} // namespace compiler

#endif // QBCOMPILER_COMPILER_H
