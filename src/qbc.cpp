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

    void PrintUsage(const char *argv0) {
        (void)argv0; // Unused parameter
        int needed = QBC::ApiGetHelpText("qbc", nullptr, nullptr, 0);
        if (needed <= 0)
            return;
        std::string helpBuffer(static_cast<std::size_t>(needed) + 1, '\0');
        QBC::ApiGetHelpText("qbc", nullptr, helpBuffer.data(), needed + 1);
        std::printf("%s\n", helpBuffer.c_str());
    }

    static std::string DefaultOutputPath(const std::string &inputPath) {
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
        PrintUsage(argv[0]);
        return 1;
    }

    QBC::CompilerOptions opts;
    opts.compilerExePath = argv[0];
    std::string inputPath;
    std::string outputPath;
    bool generateCppOnly = false;
    bool formatOnly = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        std::string argUpper = QBX::String::ToUpper(arg);

        if (argUpper == "--HELP" || argUpper == "-H" || argUpper == "-?") {
            PrintUsage(argv[0]);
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
            } else if (setting == "OVERRIDECPPCOMPILER") {
                opts.cxxCompiler = value;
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

    if (formatOnly) {
        if (outputPath.empty()) {
            std::fprintf(stderr, "error: -y requires -o <output file>\n");
            return 1;
        }
        QBC::SourceReader sourceReader;
        QBC::SourceReadResult sourceResult = sourceReader.ReadFile(inputPath);
        if (!sourceResult.ok) {
            std::fprintf(stderr, "%s\n", sourceResult.error.empty() ? "error: unable to read input file" : sourceResult.error.c_str());
            return 1;
        }
        QBC::Compiler compiler(opts);
        QBC::FormatResult formatResult = compiler.FormatSource(sourceResult.text, inputPath);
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
        outputPath = DefaultOutputPath(inputPath);
    }

    QBC::Compiler compiler(opts);

    QBC::CompileResult result = compiler.CompileFile(inputPath, outputPath);

    if (result.ok && !generateCppOnly && !opts.syntaxCheckOnly) {
        std::string compileErr;
        int compileRc = compiler.CompileGeneratedCpp(result.cppPath, outputPath, result.metadata, &compileErr, result.extraLinkerFlags);
        if (compileRc != 0) {
            std::fprintf(stderr, "error: native compile failed (%d)%s%s\n", compileRc, compileErr.empty() ? "" : ": ", compileErr.c_str());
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
        if (!opts.quiet) {
            std::fprintf(stderr, "compilation failed with %d error(s)\n", result.errorCount);
        }
        return result.errorCount > 0 ? result.errorCount : 1;
    }

    if (!opts.quiet) {
        std::printf("compiled: %s\n", result.outputPath.c_str());
    }

    return 0;
}
