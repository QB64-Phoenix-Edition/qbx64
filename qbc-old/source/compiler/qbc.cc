// QBC - QB64 Compiler Command-Line Interface
// This is the main entry point for the QB64 compiler

#include "codegen.h"
#include "compiler.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace compiler;

// Compiler configuration
struct CompilerConfig {
    std::string input_file;
    std::string output_file;
    bool optimize;
    bool debug;
    bool compile_to_executable;
    bool show_help;
    bool show_version;

    CompilerConfig() : optimize(false), debug(false), compile_to_executable(false), show_help(false), show_version(false) {}
};

// Print usage information
void print_help(const char *program_name) {
    std::cout << "Usage: " << program_name << " [options] <input.bas>\n";
    std::cout << "\nOptions:\n";
    std::cout << "  -o <file>       Specify output file (default: output.c)\n";
    std::cout << "  -O              Enable optimization\n";
    std::cout << "  -g              Generate debug information\n";
    std::cout << "  -c              Compile to executable (invokes C compiler)\n";
    std::cout << "  -h, --help      Show this help message\n";
    std::cout << "  -v, --version   Show version information\n";
    std::cout << "\nExamples:\n";
    std::cout << "  " << program_name << " program.bas\n";
    std::cout << "  " << program_name << " -o mycode.c program.bas\n";
    std::cout << "  " << program_name << " -O -c program.bas\n";
    std::cout << "  " << program_name << " -g -o debug.c program.bas\n";
}

// Print version information
void print_version() {
    std::cout << "QBC - QB64 Compiler v1.0.0\n";
    std::cout << "Modern QB64 split architecture compiler\n";
}

// Parse command-line arguments
bool parse_arguments(int argc, char *argv[], CompilerConfig &config) {
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];

        if (arg == "-h" || arg == "--help") {
            config.show_help = true;
            return true;
        } else if (arg == "-v" || arg == "--version") {
            config.show_version = true;
            return true;
        } else if (arg == "-o") {
            if (i + 1 >= argc) {
                std::cerr << "Error: -o requires an output file argument\n";
                return false;
            }
            config.output_file = argv[++i];
        } else if (arg == "-O") {
            config.optimize = true;
        } else if (arg == "-g") {
            config.debug = true;
        } else if (arg == "-c") {
            config.compile_to_executable = true;
        } else if (arg[0] == '-') {
            std::cerr << "Error: Unknown option '" << arg << "'\n";
            std::cerr << "Use -h for help\n";
            return false;
        } else {
            // Input file
            if (!config.input_file.empty()) {
                std::cerr << "Error: Multiple input files specified\n";
                return false;
            }
            config.input_file = arg;
        }
    }

    // Validate required input file
    if (config.input_file.empty() && !config.show_help && !config.show_version) {
        std::cerr << "Error: No input file specified\n";
        std::cerr << "Use -h for help\n";
        return false;
    }

    return true;
}

// Display compiler errors
void display_errors(const std::vector<CompilerError> &errors, const std::string &source_file) {
    if (errors.empty()) {
        return;
    }

    std::cerr << "\nCompilation errors:\n";
    for (const auto &error : errors) {
        std::cerr << source_file << ":" << error.line << ":" << error.column << ": ";
        std::cerr << "error: " << error.message << "\n";
    }
    std::cerr << "\n";
}

// Check if a C compiler is available
std::string find_c_compiler() {
    // Check for clang
    if (system("which clang > /dev/null 2>&1") == 0) {
        return "clang";
    }
    // Check for gcc
    if (system("which gcc > /dev/null 2>&1") == 0) {
        return "gcc";
    }
    // Check for cc
    if (system("which cc > /dev/null 2>&1") == 0) {
        return "cc";
    }
    return "";
}

// Compile generated C code to executable
bool compile_c_to_executable(const std::string &c_file, const std::string &exe_file, bool optimize, bool debug) {
    std::string compiler = find_c_compiler();
    if (compiler.empty()) {
        std::cerr << "Error: No C compiler found (gcc/clang/cc required for -c option)\n";
        return false;
    }

    // Get raylib flags (no pkg-config needed, use static library)
    std::string raylib_cflags = "-I./external/raylib/include";
    std::string raylib_libs = "./external/raylib/lib/x86-64/linux/libraylib.a "
                              "-ldl -lpthread -lX11 -lGL";

// Detect platform for raylib library path
#ifdef __APPLE__
    raylib_libs = "./external/raylib/lib/aarch64/macos/libraylib.a -framework "
                  "CoreVideo -framework IOKit -framework Cocoa -framework GLUT";
#elif _WIN32
    raylib_libs = "./external/raylib/lib/x86-64/windows/libraylib.a -lgdi32 -lwinmm";
#endif

    // Build compile command
    std::ostringstream cmd;
    cmd << compiler;

    if (optimize) {
        cmd << " -O2";
    }

    if (debug) {
        cmd << " -g";
    }

    // Add include path for libqb headers
    cmd << " " << raylib_cflags;

    // Link with libqb and raylib
    cmd << " -o " << exe_file << " " << c_file;
    cmd << " -L. -lqb";
    cmd << " -lm"; // Link math library
    cmd << " " << raylib_libs;

    std::string cmd_str = cmd.str();

    std::cout << "Invoking C compiler: " << cmd_str << "\n";

    int result = system(cmd_str.c_str());
    if (result != 0) {
        std::cerr << "Error: C compiler failed with exit code " << result << "\n";
        return false;
    }

    return true;
}

// Generate default output filename from input filename
std::string generate_output_filename(const std::string &input_file, bool to_executable) {
    // Remove directory path
    size_t last_slash = input_file.find_last_of("/\\");
    std::string basename = (last_slash != std::string::npos) ? input_file.substr(last_slash + 1) : input_file;

    // Remove extension
    size_t last_dot = basename.find_last_of('.');
    std::string name = (last_dot != std::string::npos) ? basename.substr(0, last_dot) : basename;

    // Add new extension
    if (to_executable) {
        return name; // No extension for executable on Unix
    } else {
        return name + ".c";
    }
}

// Main entry point
int main(int argc, char *argv[]) {
    CompilerConfig config;

    // Parse command-line arguments
    if (!parse_arguments(argc, argv, config)) {
        return 1;
    }

    // Handle help and version
    if (config.show_help) {
        print_help(argv[0]);
        return 0;
    }

    if (config.show_version) {
        print_version();
        return 0;
    }

    // Check if input file exists
    std::ifstream input_check(config.input_file);
    if (!input_check.good()) {
        std::cerr << "Error: Cannot open input file '" << config.input_file << "'\n";
        return 1;
    }
    input_check.close();

    // Determine intermediate C file name and final output
    std::string c_file;
    std::string final_output;

    if (config.compile_to_executable) {
        // When compiling to executable, we need an intermediate C file
        if (config.output_file.empty()) {
            final_output = generate_output_filename(config.input_file, true);
        } else {
            final_output = config.output_file;
        }
        // Generate a temporary C file name
        c_file = final_output + ".temp.c";
    } else {
        // Just generating C code
        if (config.output_file.empty()) {
            c_file = generate_output_filename(config.input_file, false);
        } else {
            c_file = config.output_file;
        }
        final_output = c_file;
    }

    std::cout << "QBC - QB64 Compiler\n";
    std::cout << "Input:  " << config.input_file << "\n";
    std::cout << "Output: " << final_output << "\n";
    std::cout << "Optimize: " << (config.optimize ? "Yes" : "No") << "\n";
    std::cout << "Debug: " << (config.debug ? "Yes" : "No") << "\n";
    std::cout << "\n";

    // Set up code generation options
    CodeGenOptions options;
    options.optimize = config.optimize;
    options.debug_info = config.debug;
    options.target = CodeGenTarget::C;

    // Create compiler instance
    Compiler compiler;

    // Compile the file to C code
    std::cout << "Compiling...\n";
    CompilerResult result = compiler.compile_file(config.input_file, c_file, options);

    // Display errors if any
    if (!result.errors.empty()) {
        display_errors(result.errors, config.input_file);
    }

    // Check compilation result
    if (!result.success) {
        std::cerr << "Compilation failed\n";
        return 1;
    }

    std::cout << "Compilation successful\n";
    std::cout << "Generated C code: " << c_file << "\n";

    // Optionally compile to executable
    if (config.compile_to_executable) {
        std::cout << "\nCompiling to executable...\n";

        if (compile_c_to_executable(c_file, final_output, config.optimize, config.debug)) {
            std::cout << "Executable created: " << final_output << "\n";

            // Clean up temporary C file
            std::remove(c_file.c_str());
        } else {
            std::cerr << "Failed to create executable\n";
            return 1;
        }
    }

    std::cout << "\nDone.\n";
    return 0;
}
