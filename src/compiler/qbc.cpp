// QBX64 Compiler
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "compiler.hpp"
#include "version.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace {

    void PrintUsage() {
        std::printf("Usage: qbc [options] <source.bas> [modules/objects/libs...] [-o <output>]\n"
                    "\n"
                    "Options:\n"
                    "  -?, -h, --help  Show help text\n"
                    "  -v, --version   Show version information\n"
                    "  -x              Compile to executable (default)\n"
                    "  -c              Compile to object file(s) only (no link)\n"
                    "  -o <output>     Specify output filename\n"
                    "  -e              Enforce variable declaration (compilation-scoped)\n"
                    "  -w              Show warnings\n"
                    "  -q              Quiet mode (no progress, but warnings/errors, if any)\n"
                    "  -m              Monochrome output (disable colorization)\n"
                    "  -y              Format BASIC source instead of compiling (-o required)\n"
                    "  -k              Syntax-check only\n"
                    "  -z              Generate C++ only (no native compile/link)\n"
                    "  -f:<name>=<v>   Compiler/formatter setting\n"
                    "  --dump-tokens   Dump lexer tokens to stdout\n"
                    "  --dump-ast      Dump the abstract syntax tree to stdout\n"
                    "  --dump-symbols  Dump the symbol table to stdout\n"
                    "\n"
                    "Compiler/formatter settings (-f:<name>=<v>):"
                    "\n"
                    "  -f:MainModule=[auto|true|false]       Set main module role (default: auto)\n"
                    "  -f:LibraryPath=[dir]                  Add library search directory (repeatable)\n"
                    "  -f:DebugInfo=[true|false]             Embed C++ debug info (default: false)\n"
                    "  -f:AbsoluteDebugPaths=[true|false]    Use absolute #line debug paths (default: false)\n"
                    "  -f:StripDebugSymbols=[true|false]     Strip debug symbols from output (default: false)\n"
                    "  -f:KeepCpp=[true|false]               Keep generated C++/RC files (default: false)\n"
                    "  -f:OptimizationLevel=[none|0|1|2|3]   Native optimization level (default: none)\n"
                    "  -f:OptimizeCppProgram=[true|false]    Enable -O2 C++ optimization (default: false)\n"
                    "  -f:EnableLTO=[true|false]             Enable link-time optimization (default: false)\n"
                    "  -f:ExtraCppFlags=[string]             Extra C++ compiler flags (repeatable)\n"
                    "  -f:ExtraLinkerFlags=[string]          Extra linker flags (repeatable)\n"
                    "  -f:AutoIndent=[true|false]            Auto-indent lines (default: true)\n"
                    "  -f:AutoIndentSize=[integer]           Formatter indent width (0-16, default: 4)\n"
                    "  -f:IndentSubs=[true|false]            Indent SUBs and FUNCTIONs (default: true)\n"
                    "  -f:AutoLayout=[true|false]            Formatter auto single-spacing (default: true)\n"
                    "  -f:KeywordCapitals=[true|false]       Upper-case keywords (default: true)\n"
                    "  -f:KeywordLowercase=[true|false]      Lower-case keywords (default: false)\n"
                    "  Note: Equal KeywordCapitals/KeywordLowercase values select CamelCase.\n");
    }

    bool ParseBoolSetting(const char *settingName, const std::string &value, bool &outValue, QBC::DiagnosticSink &sink) {
        const std::string valueUpper = QBX::String::ToUpper(value);
        if (valueUpper == "TRUE" || valueUpper == "1") {
            outValue = true;
            return true;
        }
        if (valueUpper == "FALSE" || valueUpper == "0") {
            outValue = false;
            return true;
        }
        sink.Error(std::string("invalid value for -f:") + settingName + ": '" + value + "'; expected true or false", {});
        return false;
    }

    bool ParseNonNegativeInt(const std::string &value, int32_t minVal, int32_t maxVal, int32_t &outVal) {
        if (value.empty()) {
            return false;
        }
        int64_t acc = 0;
        for (char c : value) {
            if (c < '0' || c > '9') {
                return false;
            }
            acc = acc * 10 + (c - '0');
            if (acc > maxVal) {
                return false;
            }
        }
        if (acc < minVal) {
            return false;
        }
        outVal = static_cast<int32_t>(acc);
        return true;
    }

    // Split whitespace-delimited compiler/linker flags while honoring single and double quotes.
    bool SplitCommandFlags(std::string_view input, std::vector<std::string> &outFlags, const char *settingName, QBC::DiagnosticSink &sink) {
        std::size_t i = 0;
        const std::size_t n = input.size();
        auto isWs = [](char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; };

        while (i < n) {
            while (i < n && isWs(input[i])) {
                ++i;
            }
            if (i >= n) {
                break;
            }

            std::string token;
            char quoteChar = '\0';
            while (i < n) {
                const char c = input[i];
                if (quoteChar != '\0') {
                    if (c == '\\' && i + 1 < n && input[i + 1] == quoteChar) {
                        token.push_back(quoteChar);
                        i += 2;
                        continue;
                    }
                    if (c == quoteChar) {
                        quoteChar = '\0';
                        ++i;
                        continue;
                    }
                    token.push_back(c);
                    ++i;
                } else {
                    if (isWs(c)) {
                        break;
                    }
                    if (c == '"' || c == '\'') {
                        quoteChar = c;
                        ++i;
                        continue;
                    }
                    if (c == '\\' && i + 1 < n && (input[i + 1] == '"' || input[i + 1] == '\'')) {
                        token.push_back(input[i + 1]);
                        i += 2;
                        continue;
                    }
                    token.push_back(c);
                    ++i;
                }
            }

            if (quoteChar != '\0') {
                sink.Error(std::string("unterminated quote in -f:") + settingName, {});
                return false;
            }
            if (!token.empty()) {
                outFlags.push_back(std::move(token));
            }
        }

        return true;
    }

    bool ParseCompilerSetting(const std::string &arg, QBC::CompilerOptions &opts, bool &keepCppExplicit, QBC::DiagnosticSink &sink) {
        const std::size_t eqPos = arg.find('=');
        if (eqPos == std::string::npos || eqPos <= 3 || eqPos + 1 >= arg.size()) {
            sink.Warning("malformed compiler setting '" + arg + "' ignored", {});
            return true;
        }

        const std::string setting = QBX::String::ToUpper(arg.substr(3, eqPos - 3)); // Extract name
        const std::string value = arg.substr(eqPos + 1);                            // Extract value (preserve case)

        if (setting == "MAINMODULE") {
            const std::string valueUpper = QBX::String::ToUpper(value);
            if (valueUpper == "AUTO") {
                opts.mainModuleExplicit = -1;
                return true;
            }
            if (valueUpper == "TRUE" || valueUpper == "1") {
                opts.mainModuleExplicit = 1;
                return true;
            }
            if (valueUpper == "FALSE" || valueUpper == "0") {
                opts.mainModuleExplicit = 0;
                return true;
            }
            sink.Error("invalid value for -f:MainModule: '" + value + "'; expected auto, true, or false", {});
            return false;
        }

        if (setting == "OPTIMIZECPPPROGRAM") {
            bool flag = false;
            if (!ParseBoolSetting("OptimizeCppProgram", value, flag, sink)) {
                return false;
            }
            opts.optimise = flag;
            opts.optimizationLevel = flag ? 2 : -1;
            return true;
        }

        if (setting == "KEEPCPP") {
            bool flag = false;
            if (!ParseBoolSetting("KeepCpp", value, flag, sink)) {
                return false;
            }
            opts.keepCpp = flag;
            keepCppExplicit = true;
            return true;
        }

        if (setting == "KEYWORDCAPITALS") {
            bool flag = false;
            if (!ParseBoolSetting("KeywordCapitals", value, flag, sink)) {
                return false;
            }
            opts.keywordCapitals = flag;
            opts.hasKeywordCapitals = true;
            return true;
        }

        if (setting == "KEYWORDLOWERCASE") {
            bool flag = false;
            if (!ParseBoolSetting("KeywordLowercase", value, flag, sink)) {
                return false;
            }
            opts.keywordLowercase = flag;
            opts.hasKeywordLowercase = true;
            return true;
        }

        struct BoolSettingEntry {
            const char *upperKey;
            const char *displayName;
            bool *target;
        };

        const std::array<BoolSettingEntry, 7> boolSettings = {{
            {"DEBUGINFO", "DebugInfo", &opts.debugInfo},
            {"ABSOLUTEDEBUGPATHS", "AbsoluteDebugPaths", &opts.absoluteDebugPaths},
            {"STRIPDEBUGSYMBOLS", "StripDebugSymbols", &opts.stripDebugSymbols},
            {"ENABLELTO", "EnableLTO", &opts.enableLto},
            {"AUTOINDENT", "AutoIndent", &opts.autoIndent},
            {"INDENTSUBS", "IndentSubs", &opts.indentSubs},
            {"AUTOLAYOUT", "AutoLayout", &opts.autoLayout},
        }};
        for (const auto &entry : boolSettings) {
            if (setting == entry.upperKey) {
                return ParseBoolSetting(entry.displayName, value, *entry.target, sink);
            }
        }

        if (setting == "LIBRARYPATH") {
            opts.libraryPaths.push_back(value);
        } else if (setting == "OPTIMIZATIONLEVEL") {
            const std::string valueUpper = QBX::String::ToUpper(value);
            if (valueUpper == "NONE") {
                opts.optimizationLevel = -1;
                opts.optimise = false;
            } else if (value == "0" || value == "1" || value == "2" || value == "3") {
                const int32_t level = std::stoi(value);
                opts.optimizationLevel = level;
                opts.optimise = (level > 0);
            } else {
                sink.Error("invalid value for -f:OptimizationLevel: '" + value + "'; expected none, 0, 1, 2, or 3", {});
                return false;
            }
        } else if (setting == "AUTOINDENTSIZE") {
            int32_t width = 4;
            if (!ParseNonNegativeInt(value, 0, 16, width)) {
                sink.Error("invalid value for -f:AutoIndentSize: '" + value + "'; expected integer between 0 and 16", {});
                return false;
            }
            opts.indentSize = width;
        } else if (setting == "EXTRACPPFLAGS") {
            return SplitCommandFlags(value, opts.extraCxxFlags, "ExtraCppFlags", sink);
        } else if (setting == "EXTRALINKERFLAGS") {
            return SplitCommandFlags(value, opts.extraLinkerFlags, "ExtraLinkerFlags", sink);
        } else {
            sink.Warning("unknown compiler setting '" + arg + "' ignored", {});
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
    for (int i = 1; i < argc; ++i) {
        if (QBX::String::ToUpper(std::string_view(argv[i])) == "-M") {
            opts.monochrome = true;
            break;
        }
    }
    QBC::StderrDiagnosticSink cliSink(opts.monochrome);

    std::vector<std::string> inputPaths;
    std::string outputPath;
    bool compileToObjectOnly = false;
    bool generateCppOnly = false;
    bool keepCppExplicit = false;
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
        } else if (argUpper == "-Z") {
            generateCppOnly = true;
        } else if (argUpper == "-Q") {
            opts.quiet = true;
        } else if (argUpper == "-Y") {
            formatOnly = true;
        } else if (argUpper == "-M") {
            opts.monochrome = true;
        } else if (argUpper == "-E") {
            opts.requireExplicitVariables = true;
        } else if (argUpper == "-K") {
            opts.syntaxCheckOnly = true;
        } else if (argUpper == "-O") {
            if (i + 1 >= argc) {
                cliSink.Error("missing filename after '-o'", {});
                return 1;
            }
            outputPath = argv[++i];
        } else if (QBX::String::BeginsWith(argUpper, "-F:")) {
            if (!ParseCompilerSetting(arg, opts, keepCppExplicit, cliSink)) {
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
            cliSink.Warning("unknown option '" + arg + "' ignored", {});
        }
    }

    if (inputPaths.empty()) {
        cliSink.Error("no input file", {});
        PrintUsage();
        return 1;
    }

    if (generateCppOnly && !opts.syntaxCheckOnly && keepCppExplicit && !opts.keepCpp) {
        cliSink.Warning("'-f:KeepCpp=false' ignored with '-z' (C++ generation mode)", {});
    }

    if (formatOnly) {
        if (outputPath.empty()) {
            cliSink.Error("-y requires -o <output file>", {});
            return 1;
        }
        if (inputPaths.size() > 1) {
            cliSink.Error("-y format mode only supports a single input file", {});
            return 1;
        }
        QBC::SourceReader sourceReader;
        QBC::SourceReadResult sourceResult = sourceReader.ReadFile(inputPaths[0]);
        if (!sourceResult.ok) {
            cliSink.Error(sourceResult.error.empty() ? "unable to read input file" : sourceResult.error, {inputPaths[0], 1, 1});
            return 1;
        }
        QBC::Compiler compiler(opts);
        QBC::FormatResult formatResult = compiler.FormatSource(sourceResult.text, inputPaths[0]);
        if (!formatResult.ok) {
            return 1;
        }
        std::ofstream outFile(outputPath, std::ios::binary | std::ios::trunc);
        if (!outFile) {
            cliSink.Error("cannot write output file '" + outputPath + "'", {});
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
            cliSink.Error("no source files specified for object compilation (-c)", {});
            return 1;
        }
        if (totalSourceInputs > 1 && !outputPath.empty()) {
            cliSink.Error("cannot specify '-o' with '-c' when compiling multiple files", {});
            return 1;
        }
        for (const auto &obj : objectInputs) {
            cliSink.Warning("'" + obj + "' unused because linking is disabled (-c)", {});
        }
        for (const auto &lib : archiveInputs) {
            cliSink.Warning("'" + lib + "' unused because linking is disabled (-c)", {});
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

        auto compileOneToObject = [&](const std::string &srcPath, const std::string &targetObj, bool removeTempCpp, bool metadataDebug = false) {
            QBC::Compiler objCompiler(opts);
            std::string compileErr;
            int rc = objCompiler.CompileCppToObject(srcPath, targetObj, &compileErr, metadataDebug);
            if (rc != 0) {
                cliSink.Error("native compile to object failed (" + std::to_string(rc) + ")" + (compileErr.empty() ? "" : ": ") + compileErr, {});
                allOk = false;
                totalErrorCount += 1;
                std::error_code ec;
                std::filesystem::remove(targetObj, ec);
                if (removeTempCpp && !opts.keepCpp) {
                    std::filesystem::remove(srcPath, ec);
                }
                return;
            }
            if (removeTempCpp && !opts.keepCpp) {
                std::error_code ec;
                std::filesystem::remove(srcPath, ec);
            }
            if (!opts.quiet) {
                std::printf("compiled: %s\n", targetObj.c_str());
            }
        };

        for (const auto &basicPath : basicInputs) {
            std::string targetObj = computeObjectTarget(basicPath);
            QBC::Compiler compiler(opts);
            QBC::CompileResult result = compiler.CompileFile(basicPath, targetObj);
            if (!result.ok) {
                allOk = false;
                totalErrorCount += result.errorCount;
            } else if (!generateCppOnly && !opts.syntaxCheckOnly) {
                compileOneToObject(result.cppPath, targetObj, true, result.metadata.debugInfo);
            } else if (!opts.quiet && generateCppOnly && !opts.syntaxCheckOnly) {
                std::printf("generated: %s\n", result.cppPath.c_str());
            }
        }

        if (!opts.syntaxCheckOnly && !generateCppOnly) {
            for (const auto &cPath : cInputs) {
                compileOneToObject(cPath, computeObjectTarget(cPath), false);
            }
            for (const auto &cxxPath : cxxInputs) {
                compileOneToObject(cxxPath, computeObjectTarget(cxxPath), false);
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
    std::vector<QBC::CommonDeclaration> commonDeclarations;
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
            if (i == 0) {
                mainMetadata = result.metadata;
            } else {
                if (result.metadata.consoleMode != 0) {
                    mainMetadata.consoleMode = result.metadata.consoleMode;
                }
                if (result.metadata.screenHidden) {
                    mainMetadata.screenHidden = true;
                }
                if (result.metadata.resizeMode >= 0 && mainMetadata.resizeMode < 0) {
                    mainMetadata.resizeMode = result.metadata.resizeMode;
                }
                if (result.metadata.debugInfo) {
                    mainMetadata.debugInfo = true;
                }
                if (result.metadata.assertsEnabled) {
                    mainMetadata.assertsEnabled = true;
                }
                if (result.metadata.assertsConsole) {
                    mainMetadata.assertsConsole = true;
                }
                if (result.metadata.errorLocationEnabled) {
                    mainMetadata.errorLocationEnabled = true;
                }
                if (result.metadata.hasExeIcon && !mainMetadata.hasExeIcon) {
                    mainMetadata.hasExeIcon = true;
                    mainMetadata.exeIconPath = result.metadata.exeIconPath;
                }
                for (const auto &vi : result.metadata.versionInfo) {
                    bool updated = false;
                    for (auto &existing : mainMetadata.versionInfo) {
                        if (existing.key == vi.key) {
                            existing = vi;
                            updated = true;
                            break;
                        }
                    }
                    if (!updated) {
                        mainMetadata.versionInfo.push_back(vi);
                    }
                }
                for (const auto &asset : result.metadata.embeddedAssets) {
                    mainMetadata.embeddedAssets.push_back(asset);
                }
                for (const auto &lib : result.metadata.useLibraries) {
                    mainMetadata.useLibraries.push_back(lib);
                }
            }
            for (const auto &flag : result.extraLinkerFlags) {
                extraLinkerFlags.push_back(flag);
            }
            for (auto &slot : result.commonDeclarations) {
                commonDeclarations.push_back(std::move(slot));
            }
        }
    }

    {
        std::vector<QBX::Common::SlotLayout> layouts;
        layouts.reserve(commonDeclarations.size());
        QBX::Common::LayoutValidator validator;
        for (const auto &declaration : commonDeclarations) {
            layouts.push_back(declaration.Layout());
            if (const auto *other = validator.Add(layouts.back())) {
                cliSink.Error(QBX::Common::DescribeMismatch(layouts.back(), *other), declaration.slot.location);
                cliSink.Note("Other COMMON declaration", QBC::SourceLocation(std::string(other->file), other->line, other->column));
                allOk = false;
                ++totalErrorCount;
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
            cliSink.Error("native compile of '" + cPath + "' failed (" + std::to_string(rc) + ")" + (compileErr.empty() ? "" : ": ") + compileErr, {});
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
            cliSink.Error("no input code to link", {});
            return 1;
        }

        QBC::Compiler compiler(opts);
        std::string compileErr;
        int compileRc = compiler.CompileGeneratedCpp(allCppPaths, outputPath, mainMetadata, &compileErr, extraLinkerFlags, objectInputs, archiveInputs);
        if (compileRc != 0) {
            cliSink.Error("native compile failed (" + std::to_string(compileRc) + ")" + (compileErr.empty() ? "" : ": ") + compileErr, {});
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
