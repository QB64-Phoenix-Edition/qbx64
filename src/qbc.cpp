// qbc CLI driver — thin wrapper around the C++ Compiler class.
//
// The standalone compiler entry point lives at src/qbc.cpp (next to qbx64.bas)
// while the compiler pipeline remains header-only under src/compiler/.
//
// Supported flags (standardized CLI contract):
//   -?, -h, --help              Show help text
//   -v, --version               Show version information
//   -o <output>                 Output binary path
//   -e                          Enforce variable declaration
//   -w                          Show warnings
//   -q                          Quiet mode
//   -m                          Monochrome mode
//   -y                          Format mode (-o required)
//   -k                          Syntax-check only
//   -z, -z0                     Generate C++ only (no native link)
//   -z1                         Compile and keep generated C++
//   -EE                         Emit generated C++ to stdout and exit
//   -fkeep-cpp                  Keep the generated .cpp file
//   -f:<name>=<v>               Compiler/formatter setting
//   -cxx <compiler>             Override C++ compiler
//   -x, -c                      Accepted and ignored (qbc is always compile-only)

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>

#include "compiler.hpp"

namespace {

constexpr const char* kVersion = "0.1.0";

void PrintUsage(const char* argv0) {
    std::fprintf(stdout,
        "Usage: %s [options] <source.bas>\n"
        "Options:\n"
        "  -?, -h, --help  Show help text\n"
        "  -v, --version   Show version information\n"
        "  -o <output>     Output binary path (default: source directory + source basename)\n"
        "  -e              Enforce variable declaration (compilation-scoped)\n"
        "  -w              Show warnings\n"
        "  -q              Quiet mode\n"
        "  -m              Monochrome output (disable colorization)\n"
        "  -k              Syntax-check only\n"
        "  -y              Format BASIC source instead of compiling (-o required)\n"
        "  -z, -z0         Generate C++ only (no native link)\n"
        "  -z1             Compile and keep generated C++\n"
        "  -EE             Emit generated C++ to stdout and exit\n"
        "  -fkeep-cpp      Keep the generated .cpp file\n"
        "  -f:<name>=<v>   Compiler/formatter setting\n"
        "  -cxx <compiler> Override C++ compiler\n"
        "  -x, -c          Accepted; compile-only is the qbc default\n",
        argv0);
}

static std::string ToUpper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::toupper(c));
    });
    return s;
}

static std::string DefaultOutputPath(const std::string& inputPath) {
    std::filesystem::path in(inputPath);
    std::filesystem::path out = in.parent_path() / in.stem();
#ifdef _WIN32
    out += ".exe";
#endif
    return out.string();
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
    bool        emitCppOnly     = false;
    bool        generateCppOnly = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        std::string argUpper = ToUpper(arg);

        if (argUpper == "--HELP" || argUpper == "-H" || argUpper == "-?") {
            PrintUsage(argv[0]);
            return 0;
        }
        if (argUpper == "--VERSION" || argUpper == "-V") {
            std::fprintf(stdout, "qbc %s\n", kVersion);
            return 0;
        }

        if (argUpper == "-X" || argUpper == "-C") {
            // qbc is compile-only by nature; these are no-ops for compatibility.
        } else if (argUpper == "-W") {
            opts.showWarnings = true;
        } else if (argUpper == "-EE") {
            emitCppOnly = true;
        } else if (argUpper == "-Z" || argUpper == "-Z0") {
            opts.keepCpp = true;
            generateCppOnly = true;
        } else if (argUpper == "-Z1") {
            opts.keepCpp = true;
        } else if (argUpper == "-FKEEP-CPP") {
            opts.keepCpp = true;
        } else if (argUpper == "-Q") {
            opts.quiet = true;
        } else if (argUpper == "-M" || argUpper == "-E" || argUpper == "-K" || argUpper == "-Y") {
            // Accepted for CLI compatibility; phased behavior will be implemented.
        } else if (argUpper == "-O" && i + 1 < argc) {
            outputPath = argv[++i];
        } else if (argUpper == "-CXX" && i + 1 < argc) {
            opts.cxxCompiler = argv[++i];
        } else if (argUpper.rfind("-F:", 0) == 0) {
            // Accept compiler/formatter settings for compatibility. Implementation is phased.
            if (argUpper.find("OVERRIDECPPCOMPILER=") == 3) {
                std::size_t eqPos = arg.find('=');
                if (eqPos != std::string::npos && eqPos + 1 < arg.size()) {
                    opts.cxxCompiler = arg.substr(eqPos + 1);
                }
            } else if (argUpper.find("DEBUGINFO=") == 3) {
                opts.debugInfo = (argUpper.find("=TRUE") != std::string::npos || argUpper.find("=1") != std::string::npos);
            } else if (argUpper.find("OPTIMIZECPPPROGRAM=") == 3) {
                opts.optimise = (argUpper.find("=TRUE") != std::string::npos || argUpper.find("=1") != std::string::npos);
            }
        } else if (!arg.empty() && arg[0] != '-') {
            if (!inputPath.empty()) {
                std::fprintf(stderr, "error: multiple input files not supported\n");
                return 1;
            }
            inputPath = arg;
        } else {
            std::fprintf(stderr, "warning: unknown option '%s' ignored\n", arg.c_str());
        }
    }

    if (inputPath.empty()) {
        std::fprintf(stderr, "error: no input file\n");
        PrintUsage(argv[0]);
        return 1;
    }

    if (outputPath.empty()) {
        outputPath = DefaultOutputPath(inputPath);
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

    if (result.ok && !generateCppOnly) {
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

    if (result.ok && generateCppOnly) {
        result.outputPath = result.cppPath;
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
