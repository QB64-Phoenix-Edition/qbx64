// QBX64 Compiler
// Copyright (c) 2026 Samuel Gomes

#include "compiler/compiler.hpp"
#include "compiler/qbc_api.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

namespace {

    void PrintUsage() {
        std::printf("Usage: qbc [options] <main.bas> [modules...] [-o <output>]\n"
                    "\n"
                    "Options:\n"
                    "  -?, -h, --help  Show help text\n"
                    "  -v, --version   Show version information\n"
                    "  -x, -c          Compile-only mode (default for qbc)\n"
                    "  -o <output>     Specify output executable name\n"
                    "  -e              Enforce variable declaration (compilation-scoped)\n"
                    "  -w              Show warnings\n"
                    "  -q              Quiet mode\n"
                    "  -m              Monochrome output (disable colorization)\n"
                    "  -y              Format BASIC source instead of compiling (-o required)\n"
                    "  -k              Syntax-check only\n"
                    "  -z, -z0         Generate C++ only (no native link)\n"
                    "  -z1             Compile and keep generated C++\n"
                    "  -f:<name>=<v>   Compiler/formatter setting\n"
                    "  --dump-tokens   Dump lexer tokens to stdout\n"
                    "  --dump-ast      Dump the abstract syntax tree to stdout\n"
                    "  --dump-symbols  Dump the symbol table to stdout\n"
                    "\n"
                    "Compiler/formatter settings (-f:<name>=<v>):\n"
                    "  -f:DebugInfo=[true|false]           Embed C++ debug info (default: true)\n"
                    "  -f:StripDebugSymbols=[true|false]   Strip C++ symbols (default: false)\n"
                    "  -f:OptimizationLevel=[0|1|2|3]      Optimization level (default: none)\n"
                    "  -f:OptimizeCppProgram=[true|false]  Enable high-level optimization (default: false)\n"
                    "  -f:EnableLTO=[true|false]           Enable link-time optimization (default: false)\n"
                    "  -f:ExtraCppFlags=[string]           Extra C++ compiler flags\n"
                    "  -f:ExtraLinkerFlags=[string]        Extra linker flags\n"
                    "  -f:Format=[true|false]              Enable/disable source formatting\n"
                    "  -f:AutoIndentSize=[integer]         Formatter indent width (default: 4)\n"
                    "  -f:AutoLayout=[true|false]          Formatter auto single-spacing (default: true)\n"
                    "  -f:KeywordCapitals=[true|false]     Upper-case keywords (default: true)\n"
                    "  -f:KeywordLowercase=[true|false]    Lower-case keywords (default: false)\n");
    }

    std::string DefaultOutputPath(const std::string &inputPath) {
        std::filesystem::path in(inputPath);
        std::filesystem::path out = in.parent_path() / in.stem();
#ifdef _WIN32
        out += ".exe";
#endif
        return out.string();
    }

} // anonymous namespace

int main(int argc, char *argv[]) {
    if (argc < 2) {
        PrintUsage();
        return 1;
    }

    QBC::CompilerOptions opts;
    opts.compilerExePath = argv[0];
    std::vector<std::string> inputPaths;
    std::string outputPath;
    bool generateCppOnly = false;
    bool formatOnly = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        std::string argUpper = QBX::String::ToUpper(arg);

        if (argUpper == "--HELP" || argUpper == "-H" || argUpper == "-?") {
            PrintUsage();
            return 0;
        }
        if (argUpper == "--VERSION" || argUpper == "-V") {
            uint32_t versionMajor = 0;
            uint32_t versionMinor = 0;
            uint32_t versionRevision = 0;
            auto needed = QBC::ApiGetVersion(nullptr, 0, &versionMajor, &versionMinor, &versionRevision);
            if (needed > 0) {
                std::string versionText(static_cast<std::size_t>(needed) + 1, '\0');
                QBC::ApiGetVersion(versionText.data(), needed + 1, &versionMajor, &versionMinor, &versionRevision);
                std::printf("QBC version %s\n", versionText.c_str());
            }
            return 0;
        }

        if (argUpper == "-X" || argUpper == "-C") {
            // qbc is compile-only by nature; these are no-ops for compatibility.
        } else if (argUpper == "-W") {
            opts.showWarnings = true;
        } else if (argUpper == "-Z" || argUpper == "-Z0") {
            opts.keepCpp = true;
            generateCppOnly = true;
        } else if (argUpper == "-Z1") {
            opts.keepCpp = true;
        } else if (argUpper == "-Q") {
            opts.quiet = true;
        } else if (argUpper == "-Y") {
            formatOnly = true;
        } else if (argUpper == "-M") {
            opts.quiet = true; // Monochrome (no-color) - accepted but not yet implemented
        } else if (argUpper == "-E") {
            opts.requireExplicitVariables = true;
        } else if (argUpper == "-K") {
            opts.syntaxCheckOnly = true;
        } else if (argUpper == "-O" && i + 1 < argc) {
            outputPath = argv[++i];
        } else if (QBX::String::BeginsWith(argUpper, "-F:")) {
            // Parse -f:<name>=<value> compiler/formatter settings.
            std::size_t eqPos = arg.find('=');
            if (eqPos == std::string::npos || eqPos + 1 >= arg.size()) {
                continue; // Malformed; skip.
            }
            std::string setting = QBX::String::ToUpper(arg.substr(3, eqPos - 3)); // Extract name
            std::string value = arg.substr(eqPos + 1);                            // Extract value (preserve case)
            std::string valueUpper = QBX::String::ToUpper(value);

            if (setting == "DEBUGINFO") {
                opts.debugInfo = (valueUpper == "TRUE" || valueUpper == "1");
            } else if (setting == "FORMAT") {
                if (valueUpper == "OFF" || valueUpper == "NONE" || valueUpper == "DISABLE" || valueUpper == "DISABLED" || valueUpper == "FALSE" ||
                    valueUpper == "0") {
                    opts.formatPolicy = QBC::FormatPolicy::Disabled;
                } else {
                    opts.formatPolicy = QBC::FormatPolicy::Enabled;
                }
            } else if (setting == "STRIPDEBUGSYMBOLS") {
                // Phased: accepted but not yet implemented
            } else if (setting == "OPTIMIZATIONLEVEL") {
                // Phased: accepted but not yet implemented
                // Would map 0|1|2|3 to compiler flags
            } else if (setting == "OPTIMIZECPPPROGRAM") {
                opts.optimise = (valueUpper == "TRUE" || valueUpper == "1");
            } else if (setting == "ENABLELTO") {
                // Phased: accepted but not yet implemented
            } else if (setting == "EXTRACPPFLAGS") {
                opts.extraCxxFlags.push_back(value);
            } else if (setting == "EXTRALINKERFLAGS") {
                std::istringstream iss(value);
                std::string flag;
                while (iss >> flag) {
                    opts.extraLinkerFlags.push_back(flag);
                }
            } else if (setting == "AUTOINDENTSIZE" || setting == "AUTOLAYOUT" || setting == "KEYWORDCAPITALS" || setting == "KEYWORDLOWERCASE") {
                // Formatter-only settings; qbc accepts but ignores
            }
        } else if (argUpper == "--DUMP-TOKENS") {
            opts.dumpTokens = true;
        } else if (argUpper == "--DUMP-AST") {
            opts.dumpAst = true;
        } else if (argUpper == "--DUMP-SYMBOLS") {
            opts.dumpSymbols = true;
        } else if (!arg.empty() && arg[0] != '-') {
            inputPaths.push_back(arg);
        } else {
            std::fprintf(stderr, "warning: unknown option '%s' ignored\n", arg.c_str());
        }
    }

    if (inputPaths.empty()) {
        std::fprintf(stderr, "error: no input file\n");
        PrintUsage();
        return 1;
    }

    if (formatOnly) {
        if (outputPath.empty()) {
            std::fprintf(stderr, "error: -y requires -o <output file>\n");
            return 1;
        }
        if (inputPaths.size() > 1) {
            std::fprintf(stderr, "error: -y format mode only supports a single input file\n");
            return 1;
        }
        QBC::SourceReader sourceReader;
        QBC::SourceReadResult sourceResult = sourceReader.ReadFile(inputPaths[0]);
        if (!sourceResult.ok) {
            std::fprintf(stderr, "%s\n", sourceResult.error.empty() ? "error: unable to read input file" : sourceResult.error.c_str());
            return 1;
        }
        QBC::Compiler compiler(opts);
        QBC::FormatResult formatResult = compiler.FormatSource(sourceResult.text, inputPaths[0]);
        std::ofstream outFile(outputPath, std::ios::binary | std::ios::trunc);
        if (!outFile) {
            std::fprintf(stderr, "error: cannot write output file '%s'\n", outputPath.c_str());
            return 1;
        }
        outFile << formatResult.formatted;
        if (!opts.quiet) {
            std::printf("formatted: %s\n", outputPath.c_str());
        }
        return 0;
    }

    if (outputPath.empty()) {
        outputPath = DefaultOutputPath(inputPaths[0]);
    }

    std::vector<std::string> generatedCppPaths;
    QBC::PreprocessMetadata mainMetadata;
    std::vector<std::string> extraLinkerFlags;
    int totalErrorCount = 0;
    bool allOk = true;

    for (std::size_t i = 0; i < inputPaths.size(); ++i) {
        opts.isMainModule = (i == 0);
        QBC::Compiler compiler(opts);
        QBC::CompileResult result = compiler.CompileFile(inputPaths[i], outputPath);

        if (!result.ok) {
            allOk = false;
            totalErrorCount += result.errorCount;
        } else {
            generatedCppPaths.push_back(result.cppPath);
            if (i == 0) {
                mainMetadata = result.metadata;
            }
            for (const auto &flag : result.extraLinkerFlags) {
                extraLinkerFlags.push_back(flag);
            }
        }
    }

    if (allOk && !generateCppOnly && !opts.syntaxCheckOnly) {
        QBC::Compiler compiler(opts);
        std::string compileErr;
        int compileRc = compiler.CompileGeneratedCpp(generatedCppPaths, outputPath, mainMetadata, &compileErr, extraLinkerFlags);
        if (compileRc != 0) {
            std::fprintf(stderr, "error: native compile failed (%d)%s%s\n", compileRc, compileErr.empty() ? "" : ": ", compileErr.c_str());
            allOk = false;
            totalErrorCount += 1;
        } else {
            if (!opts.keepCpp) {
                for (const auto &cppPath : generatedCppPaths) {
                    std::error_code ec;
                    std::filesystem::remove(cppPath, ec);
                }
            }
        }
    }

    if (!allOk) {
        if (!opts.quiet) {
            std::fprintf(stderr, "compilation failed with %d error(s)\n", totalErrorCount);
        }
        return totalErrorCount > 0 ? totalErrorCount : 1;
    }

    if (!opts.quiet) {
        std::printf("compiled: %s\n", outputPath.c_str());
    }

    return 0;
}
