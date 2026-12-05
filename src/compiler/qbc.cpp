// QBX64 Compiler
// Copyright (c) 2026, Samuel Gomes

#include "compiler.hpp"
#include "version.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {

    void PrintUsage() {
        std::printf("Usage: qbc [options] <main.bas> [modules/objects/libs...] [-o <output>]\n"
                    "\n"
                    "Options:\n"
                    "  -?, -h, --help  Show help text\n"
                    "  -v, --version   Show version information\n"
                    "  -x              Compile to executable (default)\n"
                    "  -c              Compile to object file only (no link)\n"
                    "  -o <output>     Specify output filename\n"
                    "  -e              Enforce variable declaration (compilation-scoped)\n"
                    "  -w              Show warnings\n"
                    "  -q              Quiet mode\n"
                    "  -m              Monochrome output (disable colorization)\n"
                    "  -y              Format BASIC source instead of compiling (-o required)\n"
                    "  -k              Syntax-check only\n"
                    "  -z, -z0         Generate C++ only (no native compile/link)\n"
                    "  -z1             Compile and keep generated C++\n"
                    "  -f:<name>=<v>   Compiler/formatter setting\n"
                    "  --dump-tokens   Dump lexer tokens to stdout\n"
                    "  --dump-ast      Dump the abstract syntax tree to stdout\n"
                    "  --dump-symbols  Dump the symbol table to stdout\n"
                    "\n"
                    "Compiler/formatter settings (-f:<name>=<v>):\n"
                    "  -f:MainModule=[true|false]          Override main module role (default: auto)\n"
                    "  -f:LibraryPath=[dir]                Add library search directory\n"
                    "  -f:DebugInfo=[true|false]           Embed C++ debug info (default: false)\n"
                    "  -f:StripDebugSymbols=[true|false]   Strip debug symbols from output (default: false)\n"
                    "  -f:OptimizationLevel=[0|1|2|3]      Native optimization level (default: none)\n"
                    "  -f:OptimizeCppProgram=[true|false]  Enable high-level optimization (default: false)\n"
                    "  -f:EnableLTO=[true|false]           Enable link-time optimization (default: false)\n"
                    "  -f:ExtraCppFlags=[string]           Extra C++ compiler flags\n"
                    "  -f:ExtraLinkerFlags=[string]        Extra linker flags\n"
                    "  -f:AutoIndentSize=[integer]         Formatter indent width (default: 4)\n"
                    "  -f:AutoLayout=[true|false]          Formatter auto single-spacing (default: true)\n"
                    "  -f:KeywordCapitals=[true|false]     Upper-case keywords (default: true)\n"
                    "  -f:KeywordLowercase=[true|false]    Lower-case keywords (default: false)\n");
    }

    bool ParseBoolSetting(const char *settingName, const std::string &value, bool &outValue) {
        const std::string valueUpper = QBX::String::ToUpper(value);
        if (valueUpper == "TRUE" || valueUpper == "1") {
            outValue = true;
            return true;
        }
        if (valueUpper == "FALSE" || valueUpper == "0") {
            outValue = false;
            return true;
        }
        std::fprintf(stderr, "error: invalid value for -f:%s: '%s'; expected true or false\n", settingName, value.c_str());
        return false;
    }

    bool ParseCompilerSetting(const std::string &arg, QBC::CompilerOptions &opts) {
        const std::size_t eqPos = arg.find('=');
        if (eqPos == std::string::npos || eqPos <= 3 || eqPos + 1 >= arg.size()) {
            std::fprintf(stderr, "warning: malformed compiler setting '%s' ignored\n", arg.c_str());
            return true;
        }

        const std::string setting = QBX::String::ToUpper(arg.substr(3, eqPos - 3)); // Extract name
        const std::string value = arg.substr(eqPos + 1);                            // Extract value (preserve case)

        if (setting == "MAINMODULE") {
            bool flag = false;
            if (!ParseBoolSetting("MainModule", value, flag)) {
                return false;
            }
            opts.mainModuleExplicit = flag ? 1 : 0;
            return true;
        }

        struct BoolSettingEntry {
            const char *upperKey;
            const char *displayName;
            bool *target;
        };
        const std::array<BoolSettingEntry, 4> boolSettings = {{
            {"DEBUGINFO", "DebugInfo", &opts.debugInfo},
            {"STRIPDEBUGSYMBOLS", "StripDebugSymbols", &opts.stripDebugSymbols},
            {"OPTIMIZECPPPROGRAM", "OptimizeCppProgram", &opts.optimise},
            {"ENABLELTO", "EnableLTO", &opts.enableLto},
        }};
        for (const auto &entry : boolSettings) {
            if (setting == entry.upperKey) {
                return ParseBoolSetting(entry.displayName, value, *entry.target);
            }
        }

        if (setting == "LIBRARYPATH") {
            opts.libraryPaths.push_back(value);
        } else if (setting == "OPTIMIZATIONLEVEL") {
            if (value == "0" || value == "1" || value == "2" || value == "3") {
                opts.optimizationLevel = std::stoi(value);
            } else {
                std::fprintf(stderr, "error: invalid optimization level '%s'; expected 0, 1, 2, or 3\n", value.c_str());
                return false;
            }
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
        } else {
            std::fprintf(stderr, "warning: unknown compiler setting '%s' ignored\n", arg.c_str());
        }

        return true;
    }

    std::string DefaultOutputPath(const std::string &inputPath) {
        std::filesystem::path in(inputPath);
        std::filesystem::path out = in.parent_path() / in.stem();
#ifdef _WIN32
        out += ".exe";
#endif
        return out.string();
    }

    enum class InputFileType { Basic, C, Cxx, Object, Archive };

    InputFileType ClassifyInputFile(const std::string &path) {
        std::filesystem::path p(path);
        std::string ext = QBX::String::ToLower(p.extension().string());
        if (ext == ".c") {
            return InputFileType::C;
        }
        if (ext == ".cpp" || ext == ".cc" || ext == ".cxx") {
            return InputFileType::Cxx;
        }
        if (ext == ".o" || ext == ".obj") {
            return InputFileType::Object;
        }
        if (ext == ".a" || ext == ".lib") {
            return InputFileType::Archive;
        }
        return InputFileType::Basic;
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
    bool compileToObjectOnly = false;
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
            std::printf("QBC version %s\n", QBC::VersionString);
            return 0;
        }

        if (argUpper == "-C") {
            compileToObjectOnly = true;
        } else if (argUpper == "-X") {
            compileToObjectOnly = false;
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
            opts.monochrome = true; // Monochrome (no-color) - accepted (diagnostics are currently uncolored)
        } else if (argUpper == "-E") {
            opts.requireExplicitVariables = true;
        } else if (argUpper == "-K") {
            opts.syntaxCheckOnly = true;
        } else if (argUpper == "-O") {
            if (i + 1 >= argc) {
                std::fprintf(stderr, "error: missing filename after '-o'\n");
                return 1;
            }
            outputPath = argv[++i];
        } else if (QBX::String::BeginsWith(argUpper, "-F:")) {
            if (!ParseCompilerSetting(arg, opts)) {
                return 1;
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

    // Partition input files by type
    std::vector<std::string> basicInputs;
    std::vector<std::string> cInputs;
    std::vector<std::string> cxxInputs;
    std::vector<std::string> objectInputs;
    std::vector<std::string> archiveInputs;

    for (const auto &path : inputPaths) {
        switch (ClassifyInputFile(path)) {
        case InputFileType::Basic:
            basicInputs.push_back(path);
            break;
        case InputFileType::C:
            cInputs.push_back(path);
            break;
        case InputFileType::Cxx:
            cxxInputs.push_back(path);
            break;
        case InputFileType::Object:
            objectInputs.push_back(path);
            break;
        case InputFileType::Archive:
            archiveInputs.push_back(path);
            break;
        }
    }

    const std::size_t totalSourceInputs = basicInputs.size() + cInputs.size() + cxxInputs.size();

    // Mode: Compile to object only (-c)
    if (compileToObjectOnly) {
        if (totalSourceInputs == 0) {
            std::fprintf(stderr, "error: no source files specified for object compilation (-c)\n");
            return 1;
        }
        if (totalSourceInputs > 1 && !outputPath.empty()) {
            std::fprintf(stderr, "error: cannot specify '-o' with '-c' when compiling multiple files\n");
            return 1;
        }
        if (!opts.quiet) {
            for (const auto &obj : objectInputs) {
                std::fprintf(stderr, "warning: '%s' unused because linking is disabled (-c)\n", obj.c_str());
            }
            for (const auto &lib : archiveInputs) {
                std::fprintf(stderr, "warning: '%s' unused because linking is disabled (-c)\n", lib.c_str());
            }
        }

        auto computeObjectTarget = [&](const std::string &srcPath) -> std::string {
            if (!outputPath.empty()) {
                return outputPath;
            }
            std::filesystem::path in(srcPath);
            return (in.parent_path() / (in.stem().string() + ".o")).string();
        };

        int totalErrorCount = 0;
        bool allOk = true;

        for (const auto &basicPath : basicInputs) {
            std::string targetObj = computeObjectTarget(basicPath);
            QBC::Compiler compiler(opts);
            QBC::CompileResult result = compiler.CompileFile(basicPath, targetObj);
            if (!result.ok) {
                allOk = false;
                totalErrorCount += result.errorCount;
            } else if (!generateCppOnly && !opts.syntaxCheckOnly) {
                std::string compileErr;
                int rc = compiler.CompileCppToObject(result.cppPath, targetObj, &compileErr);
                if (rc != 0) {
                    std::fprintf(stderr, "error: native compile to object failed (%d)%s%s\n", rc, compileErr.empty() ? "" : ": ", compileErr.c_str());
                    allOk = false;
                    totalErrorCount += 1;
                    std::error_code ec;
                    std::filesystem::remove(targetObj, ec);
                    if (!opts.keepCpp) {
                        std::filesystem::remove(result.cppPath, ec);
                    }
                } else {
                    if (!opts.keepCpp) {
                        std::error_code ec;
                        std::filesystem::remove(result.cppPath, ec);
                    }
                    if (!opts.quiet) {
                        std::printf("compiled: %s\n", targetObj.c_str());
                    }
                }
            } else if (!opts.quiet && generateCppOnly && !opts.syntaxCheckOnly) {
                std::printf("generated: %s\n", result.cppPath.c_str());
            }
        }

        for (const auto &cPath : cInputs) {
            if (opts.syntaxCheckOnly || generateCppOnly) {
                continue;
            }
            std::string targetObj = computeObjectTarget(cPath);
            QBC::Compiler compiler(opts);
            std::string compileErr;
            int rc = compiler.CompileCppToObject(cPath, targetObj, &compileErr);
            if (rc != 0) {
                std::fprintf(stderr, "error: native compile to object failed (%d)%s%s\n", rc, compileErr.empty() ? "" : ": ", compileErr.c_str());
                allOk = false;
                totalErrorCount += 1;
                std::error_code ec;
                std::filesystem::remove(targetObj, ec);
            } else if (!opts.quiet) {
                std::printf("compiled: %s\n", targetObj.c_str());
            }
        }

        for (const auto &cxxPath : cxxInputs) {
            if (opts.syntaxCheckOnly || generateCppOnly) {
                continue;
            }
            std::string targetObj = computeObjectTarget(cxxPath);
            QBC::Compiler compiler(opts);
            std::string compileErr;
            int rc = compiler.CompileCppToObject(cxxPath, targetObj, &compileErr);
            if (rc != 0) {
                std::fprintf(stderr, "error: native compile to object failed (%d)%s%s\n", rc, compileErr.empty() ? "" : ": ", compileErr.c_str());
                allOk = false;
                totalErrorCount += 1;
                std::error_code ec;
                std::filesystem::remove(targetObj, ec);
            } else if (!opts.quiet) {
                std::printf("compiled: %s\n", targetObj.c_str());
            }
        }

        if (!allOk) {
            if (!opts.quiet) {
                std::fprintf(stderr, "compilation failed with %d error(s)\n", totalErrorCount);
            }
            return totalErrorCount > 0 ? totalErrorCount : 1;
        }

        return 0;
    }

    // Mode: Compile and link to executable
    if (outputPath.empty()) {
        if (!basicInputs.empty()) {
            outputPath = DefaultOutputPath(basicInputs[0]);
        } else if (!cxxInputs.empty()) {
            outputPath = DefaultOutputPath(cxxInputs[0]);
        } else if (!cInputs.empty()) {
            outputPath = DefaultOutputPath(cInputs[0]);
        } else if (!objectInputs.empty()) {
            outputPath = DefaultOutputPath(objectInputs[0]);
        } else {
            outputPath = DefaultOutputPath("a.out");
        }
    }

    // If there is only one BASIC source file and the main module role was not explicitly set,
    // default it to main module so an executable is always generated.
    if (basicInputs.size() == 1 && opts.mainModuleExplicit == -1) {
        opts.mainModuleExplicit = 1;
    }

    std::vector<std::string> generatedCppPaths;
    std::vector<std::string> allCppPaths;
    std::vector<std::string> tempObjectFiles;
    QBC::PreprocessMetadata mainMetadata;
    std::vector<std::string> extraLinkerFlags;
    int totalErrorCount = 0;
    bool allOk = true;

    for (std::size_t i = 0; i < basicInputs.size(); ++i) {
        QBC::Compiler compiler(opts);
        QBC::CompileResult result = compiler.CompileFile(basicInputs[i], outputPath);

        if (!result.ok) {
            allOk = false;
            totalErrorCount += result.errorCount;
        } else {
            if (!result.cppPath.empty()) {
                generatedCppPaths.push_back(result.cppPath);
                allCppPaths.push_back(result.cppPath);
            }
            if (i == 0 || result.metadata.hasExeIcon || !result.metadata.versionInfo.empty()) {
                mainMetadata = result.metadata;
            }
            for (const auto &flag : result.extraLinkerFlags) {
                extraLinkerFlags.push_back(flag);
            }
        }
    }

    for (const auto &cxxPath : cxxInputs) {
        allCppPaths.push_back(cxxPath);
    }

    for (const auto &cPath : cInputs) {
        if (!allOk || generateCppOnly || opts.syntaxCheckOnly) {
            break;
        }
        std::filesystem::path in(cPath);
        std::string tempObj = (in.parent_path() / (in.stem().string() + ".tmp.o")).string();
        QBC::Compiler compiler(opts);
        std::string compileErr;
        int rc = compiler.CompileCppToObject(cPath, tempObj, &compileErr);
        if (rc != 0) {
            std::fprintf(stderr, "error: native compile of '%s' failed (%d)%s%s\n", cPath.c_str(), rc, compileErr.empty() ? "" : ": ", compileErr.c_str());
            allOk = false;
            totalErrorCount += 1;
            std::error_code ec;
            std::filesystem::remove(tempObj, ec);
        } else {
            tempObjectFiles.push_back(tempObj);
            objectInputs.push_back(tempObj);
        }
    }

    if (allOk && !generateCppOnly && !opts.syntaxCheckOnly) {
        if (allCppPaths.empty() && objectInputs.empty()) {
            std::fprintf(stderr, "error: no input code to link\n");
            return 1;
        }

        QBC::Compiler compiler(opts);
        std::string compileErr;
        int compileRc = compiler.CompileGeneratedCpp(allCppPaths, outputPath, mainMetadata, &compileErr, extraLinkerFlags, objectInputs, archiveInputs);
        if (compileRc != 0) {
            std::fprintf(stderr, "error: native compile failed (%d)%s%s\n", compileRc, compileErr.empty() ? "" : ": ", compileErr.c_str());
            allOk = false;
            totalErrorCount += 1;
        }
    }

    if (!opts.keepCpp && !generateCppOnly) {
        for (const auto &cppPath : generatedCppPaths) {
            std::error_code ec;
            std::filesystem::remove(cppPath, ec);
        }
    }

    for (const auto &tmpObj : tempObjectFiles) {
        std::error_code ec;
        std::filesystem::remove(tmpObj, ec);
    }

    if (!allOk) {
        if (!opts.syntaxCheckOnly && !generateCppOnly) {
            std::error_code ec;
            std::filesystem::remove(outputPath, ec);
        }
        if (!opts.quiet) {
            std::fprintf(stderr, "compilation failed with %d error(s)\n", totalErrorCount);
        }
        return totalErrorCount > 0 ? totalErrorCount : 1;
    }

    if (!opts.quiet && !opts.syntaxCheckOnly) {
        if (generateCppOnly) {
            for (const auto &cppPath : generatedCppPaths) {
                std::printf("generated: %s\n", cppPath.c_str());
            }
        } else {
            std::printf("compiled: %s\n", outputPath.c_str());
        }
    }

    return 0;
}
