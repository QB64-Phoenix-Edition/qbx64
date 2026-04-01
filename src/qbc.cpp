// qbc CLI driver — thin wrapper around the C++ Compiler class.
//
// The standalone compiler entry point lives at src/qbc.cpp (next to qbx64.bas)
// while the compiler pipeline remains header-only under src/compiler/.
//
// Supported flags (subset matching QB64-PE for compatibility):
//   -x                  Compile only (no run)
//   -w                  Treat warnings as errors
//   -EE                 Emit generated C++ to stdout, then exit
//   -fkeep-cpp          Keep the generated .cpp file
//   -o <output>         Output binary path
//   -O                  Enable optimisation (-O2)
//   -g                  Enable debug info
//   -cxx <compiler>     Override C++ compiler (default: c++)
//   -q                  Quiet mode (suppress informational messages)
//   --version           Print version and exit
//   --help              Print usage and exit

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "compiler.hpp"

namespace {

constexpr const char* kVersion = "0.1.0";

void PrintUsage(const char* argv0) {
    std::fprintf(stderr,
        "Usage: %s [options] <source.bas>\n"
        "Options:\n"
        "  -o <output>     Output binary path (default: source basename)\n"
        "  -x              Compile to binary (default behaviour; kept for QB64-PE compat)\n"
        "  -w              Treat warnings as errors\n"
        "  -EE             Emit generated C++ to stdout and exit\n"
        "  -fkeep-cpp      Keep the generated .cpp file\n"
        "  -O              Enable optimisation\n"
        "  -g              Enable debug info\n"
        "  -cxx <compiler> Override C++ compiler\n"
        "  -q              Quiet mode\n"
        "  --version       Print version and exit\n"
        "  --help          Print this message and exit\n",
        argv0);
}

// Strip directory and extension from a path, returning just the stem.
std::string PathStem(std::string_view path) {
    std::size_t slash = path.rfind('/');
#ifdef _WIN32
    std::size_t bslash = path.rfind('\\');
    if (bslash != std::string_view::npos &&
        (slash == std::string_view::npos || bslash > slash))
        slash = bslash;
#endif
    std::string_view name = (slash == std::string_view::npos)
                          ? path
                          : path.substr(slash + 1);
    std::size_t dot = name.rfind('.');
    return std::string(dot == std::string_view::npos ? name : name.substr(0, dot));
}

} // anonymous namespace

int main(int argc, char* argv[]) {
    if (argc < 2) {
        PrintUsage(argv[0]);
        return 1;
    }

    qbx64::CompilerOptions opts;
    std::string inputPath;
    std::string outputPath;
    bool        emitCppOnly      = false;
    bool        warningsAsErrors = false;

    for (int i = 1; i < argc; ++i) {
        std::string_view arg(argv[i]);

        if (arg == "--help" || arg == "-h") {
            PrintUsage(argv[0]);
            return 0;
        }
        if (arg == "--version") {
            std::fprintf(stdout, "qbc %s\n", kVersion);
            return 0;
        }
        if (arg == "-x") {
            // Compile-only mode; already default — accepted for compatibility.
        } else if (arg == "-w") {
            warningsAsErrors = true;
        } else if (arg == "-EE") {
            emitCppOnly = true;
        } else if (arg == "-fkeep-cpp") {
            opts.keepCpp = true;
        } else if (arg == "-O") {
            opts.optimise = true;
        } else if (arg == "-g") {
            opts.debugInfo = true;
        } else if (arg == "-q") {
            opts.quiet = true;
        } else if (arg == "-o" && i + 1 < argc) {
            outputPath = argv[++i];
        } else if (arg == "-cxx" && i + 1 < argc) {
            opts.cxxCompiler = argv[++i];
        } else if (arg[0] != '-') {
            if (!inputPath.empty()) {
                std::fprintf(stderr, "error: multiple input files not supported\n");
                return 1;
            }
            inputPath = std::string(arg);
        } else {
            std::fprintf(stderr, "warning: unknown option '%.*s' ignored\n",
                         (int)arg.size(), arg.data());
        }
    }

    if (inputPath.empty()) {
        std::fprintf(stderr, "error: no input file\n");
        PrintUsage(argv[0]);
        return 1;
    }

    if (outputPath.empty()) {
        outputPath = PathStem(inputPath);
#ifdef _WIN32
        outputPath += ".exe";
#endif
    }

    if (emitCppOnly) {
        opts.keepCpp = true;
    }

    qbx64::Compiler compiler(opts);

    qbx64::CompileResult result = compiler.CompileFile(inputPath, outputPath);

    if (result.ok && emitCppOnly) {
        std::ifstream generated(result.cppPath);
        if (!generated) {
            std::fprintf(stderr, "error: failed to open generated C++ file: %s\n", result.cppPath.c_str());
            return 1;
        }
        std::string line;
        while (std::getline(generated, line)) {
            std::fputs(line.c_str(), stdout);
            std::fputc('\n', stdout);
        }
        return 0;
    }

    if (result.ok) {
        std::string compileErr;
        int compileRc = compiler.CompileGeneratedCpp(result.cppPath, outputPath, &compileErr);
        if (compileRc != 0) {
            std::fprintf(stderr, "error: native compile failed (%d)%s%s\n", compileRc,
                         compileErr.empty() ? "" : ": ", compileErr.c_str());
            result.ok = false;
            result.errorCount = 1;
        } else {
            result.outputPath = outputPath;
            if (!opts.keepCpp) {
                std::error_code ec;
                std::filesystem::remove(result.cppPath, ec);
            }
        }
    }

    if (warningsAsErrors && result.warningCount > 0 && result.ok) {
        std::fprintf(stderr, "error: %d warning(s) treated as errors\n",
                     result.warningCount);
        result.ok = false;
    }

    if (!result.ok) {
        std::fprintf(stderr, "compilation failed with %d error(s)\n",
                     result.errorCount);
        return result.errorCount > 0 ? result.errorCount : 1;
    }

    if (!opts.quiet) {
        std::fprintf(stdout, "compiled: %s\n", result.outputPath.c_str());
    }

    return 0;
}
