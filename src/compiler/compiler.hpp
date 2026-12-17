// QBX64 Compiler
// Copyright (c) 2026, QB64 Phoenix Edition Team

#pragma once

#include "ast.hpp"
#include "ast_dumper.hpp"
#include "code_generator.hpp"
#include "common_layout.hpp"
#include "formatter.hpp"
#include "parser.hpp"
#include "preprocessor.hpp"
#include "process.hpp"
#include "semantic_analyzer.hpp"
#include "source_reader.hpp"
#include "symbol_table.hpp"
#include "type_system.hpp"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <vector>

#if defined(__APPLE__)
#    include <mach-o/dyld.h>
#elif defined(__linux__)
#    include <limits.h>
#    include <unistd.h>
#endif

namespace QBC {

    struct CompileResult {
        bool ok = false;
        int32_t errorCount = 0;
        int32_t warningCount = 0;
        std::string outputPath; // Path to the produced native binary (if ok)
        std::string cppPath;    // Path to the generated .cpp (if kept)
        PreprocessMetadata metadata;
        std::vector<std::string> extraLinkerFlags; // Collected from DECLARE STATIC LIBRARY
        std::vector<CommonDeclaration> commonDeclarations;
    };

    struct FormatResult {
        bool ok = false;
        std::string formatted;
    };

    struct CompilerOptions {
        bool showWarnings = false; // Print warnings to stderr
        std::string cxxStd = "gnu++20";
        bool keepCpp = false;            // Keep generated .cpp file
        bool optimise = false;           // Pass -O2
        int32_t optimizationLevel = -1;  // 0, 1, 2, 3 (-1 = not explicitly set)
        bool debugInfo = false;          // Pass -g
        bool absoluteDebugPaths = false; // Emit absolute #line paths instead of relative to main source
        bool stripDebugSymbols = false;  // Pass -s
        bool enableLto = false;          // Pass -flto
        bool quiet = false;              // Suppress informational messages
        bool monochrome = false;         // Disable colorization in diagnostics
        bool requireExplicitVariables = false;
        bool syntaxCheckOnly = false;
        bool dumpTokens = false;
        bool dumpAst = false;
        bool dumpSymbols = false;
        bool isMainModule = true;
        int32_t mainModuleExplicit = -1; // -1 = auto-detect, 0 = secondary, 1 = main
        std::string compilerExePath;
        bool autoIndent = true;
        int32_t indentSize = 4;
        bool indentSubs = true;
        bool autoLayout = true;
        bool keywordCapitals = true;
        bool keywordLowercase = false;
        bool hasKeywordCapitals = false;
        bool hasKeywordLowercase = false;
        std::vector<std::string> extraCxxFlags;
        std::vector<std::string> extraLinkerFlags;
        std::vector<std::string> libraryPaths;
    };

    [[nodiscard]] inline KeywordCaseStyle ResolveKeywordCase(const CompilerOptions &opts) {
        if (opts.hasKeywordCapitals && opts.hasKeywordLowercase) {
            if (opts.keywordCapitals == opts.keywordLowercase) {
                return KeywordCaseStyle::Camel;
            }
            return opts.keywordCapitals ? KeywordCaseStyle::Upper : KeywordCaseStyle::Lower;
        }
        if (opts.hasKeywordCapitals) {
            return opts.keywordCapitals ? KeywordCaseStyle::Upper : KeywordCaseStyle::Camel;
        }
        if (opts.hasKeywordLowercase) {
            return opts.keywordLowercase ? KeywordCaseStyle::Lower : KeywordCaseStyle::Upper;
        }
        if (opts.keywordCapitals == opts.keywordLowercase) {
            return KeywordCaseStyle::Camel;
        }
        return opts.keywordCapitals ? KeywordCaseStyle::Upper : KeywordCaseStyle::Lower;
    }

    // Query pkg-config for network/HTTP link flags, with per-platform fallbacks.
    // Used when linking generated programs against libqbx64.a, which now uses
    // libcurl on Linux/macOS and WinHTTP on Windows.
    inline std::vector<std::string> GetNetworkLinkFlags() {
        std::vector<std::string> result;
        auto now = std::chrono::steady_clock::now().time_since_epoch().count();
        std::filesystem::path tmp = std::filesystem::temp_directory_path() / ("qbc_network_libs_" + std::to_string(now) + ".txt");

#if defined(_WIN32)
        std::string command = "pkg-config --libs libcurl > \"" + tmp.string() + "\" 2>NUL";
#else
        std::string command = "pkg-config --libs libcurl > " + tmp.string() + " 2>/dev/null";
#endif

        int32_t exitCode = 0;
        int32_t rc = QBX::Process::RunShellCommand(command, true, true, &exitCode, nullptr);
        if (std::filesystem::exists(tmp)) {
            if (rc == 0 && exitCode == 0) {
                std::ifstream in(tmp);
                std::string token;
                while (in >> token) {
                    result.push_back(token);
                }
            }
            std::error_code ec;
            std::filesystem::remove(tmp, ec);
        }

        if (result.empty()) {
#if defined(_WIN32)
            result = {"-lwinhttp", "-lws2_32", "-lwinmm"};
#elif defined(__APPLE__)
            result = {"-lcurl", "-framework", "Security", "-framework", "CoreFoundation"};
#else
            result = {"-lcurl"};
#endif
        }

        return result;
    }

    // Query pkg-config for GTK3 link flags on Linux, with per-platform fallbacks
    // for the native dialog APIs used by QBX::Gui.
    inline std::vector<std::string> GetGuiLinkFlags() {
        std::vector<std::string> result;

#if defined(__linux__)
        auto now = std::chrono::steady_clock::now().time_since_epoch().count();
        std::filesystem::path tmp = std::filesystem::temp_directory_path() / ("qbc_gui_libs_" + std::to_string(now) + ".txt");
        std::string command = "pkg-config --libs gtk+-3.0 > " + tmp.string() + " 2>/dev/null";

        int32_t exitCode = 0;
        int32_t rc = QBX::Process::RunShellCommand(command, true, true, &exitCode, nullptr);
        if (std::filesystem::exists(tmp)) {
            if (rc == 0 && exitCode == 0) {
                std::ifstream in(tmp);
                std::string token;
                while (in >> token) {
                    result.push_back(token);
                }
            }
            std::error_code ec;
            std::filesystem::remove(tmp, ec);
        }

        // If pkg-config cannot find GTK3, assume this build was compiled without
        // GUI dialog support and do not force-link the libraries.
#elif defined(_WIN32)
        result = {"-lcomdlg32", "-luser32", "-lshell32", "-lole32"};
#elif defined(__APPLE__)
        result = {"-framework", "Cocoa"};
#endif

        return result;
    }

    // Query pkg-config for audio link flags, with per-platform fallbacks.
    // Used when linking generated programs against the native audio backends.
    inline std::vector<std::string> GetAudioLinkFlags() {
        std::vector<std::string> result;

#if defined(__linux__)
        auto now = std::chrono::steady_clock::now().time_since_epoch().count();
        std::filesystem::path tmp = std::filesystem::temp_directory_path() / ("qbc_audio_libs_" + std::to_string(now) + ".txt");
        std::string command = "pkg-config --libs alsa > " + tmp.string() + " 2>/dev/null";

        int32_t exitCode = 0;
        int32_t rc = QBX::Process::RunShellCommand(command, true, true, &exitCode, nullptr);
        if (std::filesystem::exists(tmp)) {
            if (rc == 0 && exitCode == 0) {
                std::ifstream in(tmp);
                std::string token;
                while (in >> token) {
                    result.push_back(token);
                }
            }
            std::error_code ec;
            std::filesystem::remove(tmp, ec);
        }

        if (result.empty()) {
            result = {"-lasound"};
        }
#elif defined(_WIN32)
        result = {"-lwinmm"};
#elif defined(__APPLE__)
        result = {"-framework", "AudioToolbox", "-framework", "CoreAudio", "-framework", "CoreFoundation"};
#endif

        return result;
    }

    class Compiler {
      public:
        static bool IsModuleLevelExecutable(const Stmt &stmt) {
            if (const auto *block = dynamic_cast<const BlockStmt *>(&stmt)) {
                for (const auto &s : block->body) {
                    if (s && IsModuleLevelExecutable(*s)) {
                        return true;
                    }
                }
                return false;
            }
            std::string_view kind = stmt.NodeKind();
            return kind != "Dim" && kind != "Const" && kind != "DefType" && kind != "OptionBase" && kind != "SubDef" && kind != "FunctionDef" &&
                   kind != "Declare" && kind != "TypeDef" && kind != "EnumDef" && kind != "Define" && kind != "Common" && kind != "Shared" && kind != "Data" &&
                   kind != "Meta";
        }

        static bool HasModuleLevelExecutableStatements(const TranslationUnit &tu) {
            for (const auto &stmt : tu.statements) {
                if (stmt && IsModuleLevelExecutable(*stmt)) {
                    return true;
                }
            }
            return false;
        }

        std::filesystem::path FindRepoRoot() const {
            return Preprocessor::AutoDetectCompilerRoot(opts.compilerExePath);
        }

        explicit Compiler(CompilerOptions opts = {}) : opts(std::move(opts)) {}

        CompileResult CompileFile(std::string_view inputPath, std::string_view outputPath) {
            CompileResult res;

            StderrDiagnosticSink sink(opts.monochrome, /*suppressNotes=*/opts.quiet);

            SourceReader sourceReader;
            SourceReadResult sourceResult = sourceReader.ReadFile(inputPath);
            if (!sourceResult.ok) {
                sink.Error(sourceResult.error.empty() ? "unable to read input file" : sourceResult.error, SourceLocation{std::string(inputPath), 1, 1});
                res.errorCount = sink.ErrorCount();
                res.ok = false;
                return res;
            }

            std::string sourceText = std::move(sourceResult.text);
            CollectingDiagnosticSink pipelineSink;
            auto forwardDiagnostics = [&](const CollectingDiagnosticSink &from) {
                for (const Diagnostic &diag : from.Diagnostics()) {
                    sink.Emit(diag);
                }
            };

            Preprocessor preprocessor(pipelineSink, FindRepoRoot());
            PreprocessResult ppRes =
                preprocessor.Process(sourceText, inputPath, {.requireExplicit = opts.requireExplicitVariables, .debugInfo = opts.debugInfo});
            forwardDiagnostics(pipelineSink);
            if (!ppRes.ok || sink.HasErrors()) {
                res.errorCount = sink.ErrorCount();
                res.ok = false;
                return res;
            }

            pipelineSink.Clear();
            ParsePhaseResult parseRes = RunParsePhase(ppRes.source, std::string(inputPath), pipelineSink);
            forwardDiagnostics(pipelineSink);
            if (!parseRes.ok || sink.HasErrors()) {
                res.errorCount = sink.ErrorCount();
                res.ok = false;
                return res;
            }

            if (opts.mainModuleExplicit >= 0) {
                opts.isMainModule = (opts.mainModuleExplicit != 0);
            } else {
                opts.isMainModule = HasModuleLevelExecutableStatements(parseRes.tu);
            }

            SymbolTable symbols;
            TypeSystem types;
            pipelineSink.Clear();
            if (!RunSemanticPhase(parseRes.tu, pipelineSink, symbols, types, ppRes.metadata)) {
                forwardDiagnostics(pipelineSink);
                res.errorCount = sink.ErrorCount();
                res.ok = false;
                return res;
            }
            forwardDiagnostics(pipelineSink);

            if (opts.dumpSymbols && !opts.quiet) {
                symbols.Dump();
            }
            if (sink.HasErrors()) {
                res.errorCount = sink.ErrorCount();
                res.ok = false;
                return res;
            }
            res.metadata = ppRes.metadata;
            for (const Symbol *symbol : CollectCommonSymbols(symbols)) {
                if (symbol->type->commonFixedArray && !CommonArraySize(*symbol->type)) {
                    sink.Error("COMMON array '" + symbol->name + "' exceeds the supported native array size", symbol->commonSlot->location);
                } else {
                    res.commonDeclarations.push_back(DescribeCommon(*symbol, types));
                }
            }
            if (sink.HasErrors()) {
                res.errorCount = sink.ErrorCount();
                return res;
            }
            res.warningCount = sink.WarningCount();

            if (opts.syntaxCheckOnly) {
                res.ok = !sink.HasErrors();
                res.errorCount = sink.ErrorCount();
                res.outputPath = std::string(outputPath);
                return res;
            }

            // Keep the source extension in the generated C++ filename, e.g. myapp.bas -> myapp.bas.cpp.
            // The C++ file is placed next to the requested output executable.
            std::filesystem::path outputDir = std::filesystem::path(std::string(outputPath)).parent_path();
            std::filesystem::path sourceName = std::filesystem::path(std::string(inputPath)).filename();
            std::string cppPath = (outputDir / sourceName).string() + ".cpp";
            std::ofstream out(cppPath, std::ios::binary | std::ios::trunc);
            if (!out) {
                sink.Error("unable to create generated C++ file", SourceLocation{std::string(inputPath), 1, 1});
                res.errorCount = sink.ErrorCount();
                res.ok = false;
                return res;
            }

            CodeGenOptions codeGenOpts;
            codeGenOpts.emitLineDirectives = true;
            codeGenOpts.absoluteDebugPaths = opts.absoluteDebugPaths;
            codeGenOpts.debugMode = false;
            codeGenOpts.isMainModule = opts.isMainModule;
            codeGenOpts.metadata = &res.metadata;
            CodeGenerator gen(sink, symbols, types, codeGenOpts);
            if (!gen.Generate(parseRes.tu, out) || sink.HasErrors()) {
                out.close();
                if (!opts.keepCpp) {
                    std::error_code ec;
                    std::filesystem::remove(cppPath, ec);
                }
                res.errorCount = sink.ErrorCount();
                res.ok = false;
                return res;
            }

            out.close();
            res.ok = true;
            res.outputPath = std::string(outputPath);
            res.cppPath = std::move(cppPath);
            res.extraLinkerFlags = std::move(gen.extraLinkerFlags);
            res.warningCount = sink.WarningCount();
            return res;
        }

        bool ShouldFormat(std::string_view source, std::string_view filename = "<stdin>") const {
            CollectingDiagnosticSink sink;
            Preprocessor preprocessor(sink, FindRepoRoot());
            PreprocessResult result = preprocessor.Process(source, filename, {.requireExplicit = opts.requireExplicitVariables, .debugInfo = opts.debugInfo});
            if (!result.ok) {
                return true;
            }
            return result.metadata.formatPolicy != FormatPolicy::Disabled;
        }

        int CompileGeneratedCpp(const std::vector<std::string> &cppPaths, std::string_view outputPath, const PreprocessMetadata &metadata,
                                std::string *errText = nullptr, const std::vector<std::string> &extraLinkLibs = {},
                                const std::vector<std::string> &userObjects = {}, const std::vector<std::string> &userArchives = {}) const {
            std::filesystem::path repoRoot = FindRepoRoot();

            std::filesystem::path runtimeLib = repoRoot / "lib" / "libqbx64.a";

            if (!std::filesystem::exists(runtimeLib)) {
                if (errText) {
                    *errText = "runtime libraries not found; run 'make runtime'";
                }
                return 1;
            }

            struct ResourceCleanup {
                std::filesystem::path rcPath;
                std::filesystem::path resObj;
                std::filesystem::path manifestPath;
                std::filesystem::path plistPath;
                bool keepRc = false;

                ~ResourceCleanup() {
                    std::error_code ec;
                    if (!resObj.empty()) {
                        std::filesystem::remove(resObj, ec);
                    }
                    if (!keepRc && !rcPath.empty()) {
                        std::filesystem::remove(rcPath, ec);
                    }
                    if (!keepRc && !manifestPath.empty()) {
                        std::filesystem::remove(manifestPath, ec);
                    }
                    if (!keepRc && !plistPath.empty()) {
                        std::filesystem::remove(plistPath, ec);
                    }
                }
            } resourceCleanup;

            resourceCleanup.keepRc = opts.keepCpp;

            auto computeMetaBasePath = [&]() {
                std::filesystem::path base;
                if (!cppPaths.empty()) {
                    const std::filesystem::path mainCpp(cppPaths[0]);
                    if (mainCpp.extension() == ".cpp") {
                        base = mainCpp.parent_path() / mainCpp.stem();
                    } else {
                        base = mainCpp;
                    }
                } else {
                    const std::filesystem::path outputBase = std::filesystem::path(std::string(outputPath));
                    base = outputBase.parent_path() / outputBase.stem();
                }
                return base;
            };

            auto findMetaVersionEntry = [&](const char *upperKey) -> const VersionInfoEntry * {
                for (const VersionInfoEntry &entry : metadata.versionInfo) {
                    if (entry.key == upperKey) {
                        return &entry;
                    }
                }
                return nullptr;
            };

            auto normalizeNumericToDots = [](std::string raw) {
                std::string out;
                for (char ch : raw) {
                    if (ch == ',') {
                        out.push_back('.');
                    } else if (ch != ' ' && ch != '\t') {
                        out.push_back(ch);
                    }
                }
                return out.empty() ? std::string("1.0.0.0") : out;
            };

            std::filesystem::path resourceObject;
            std::string macPlistLinkerFlag;
#ifdef _WIN32
            if (metadata.hasExeIcon || !metadata.versionInfo.empty()) {
                const std::filesystem::path rcBase = computeMetaBasePath();
                const std::filesystem::path rcPath = rcBase.string() + ".rc";
                resourceObject = rcBase.string() + ".res.o";
                resourceCleanup.rcPath = rcPath;
                resourceCleanup.resObj = resourceObject;
                std::ofstream rcOut(rcPath, std::ios::binary | std::ios::trunc);
                if (!rcOut) {
                    if (errText) {
                        *errText = "failed to create Windows resource script";
                    }
                    return 1;
                }

                auto escapeRc = [](std::string value) {
                    std::string out;
                    out.reserve(value.size());
                    for (char ch : value) {
                        if (ch == '\\' || ch == '"') {
                            out.push_back('\\');
                        }
                        out.push_back(ch);
                    }
                    return out;
                };

                auto canonicalRcKey = [](const std::string &upperKey) -> std::string {
                    if (upperKey == "COMMENTS")
                        return "Comments";
                    if (upperKey == "COMPANYNAME")
                        return "CompanyName";
                    if (upperKey == "FILEDESCRIPTION")
                        return "FileDescription";
                    if (upperKey == "FILEVERSION")
                        return "FileVersion";
                    if (upperKey == "INTERNALNAME")
                        return "InternalName";
                    if (upperKey == "LEGALCOPYRIGHT")
                        return "LegalCopyright";
                    if (upperKey == "LEGALTRADEMARKS")
                        return "LegalTrademarks";
                    if (upperKey == "ORIGINALFILENAME")
                        return "OriginalFilename";
                    if (upperKey == "PRODUCTNAME")
                        return "ProductName";
                    if (upperKey == "PRODUCTVERSION")
                        return "ProductVersion";
                    if (upperKey == "WEB")
                        return "Web";
                    return upperKey;
                };

                auto findNumericVersion = [&](const char *key) {
                    if (const VersionInfoEntry *entry = findMetaVersionEntry(key)) {
                        return entry->value;
                    }
                    return std::string("1,0,0,0");
                };

                if (metadata.hasExeIcon) {
                    rcOut << "1 ICON \"" << escapeRc(metadata.exeIconPath) << "\"\n";
                }
                if (!metadata.versionInfo.empty()) {
                    const std::filesystem::path manifestPath = rcBase.string() + ".manifest";
                    resourceCleanup.manifestPath = manifestPath;
                    std::ofstream manifestOut(manifestPath, std::ios::binary | std::ios::trunc);
                    if (manifestOut) {
                        const VersionInfoEntry *fvNum = findMetaVersionEntry("FILEVERSION#");
                        const std::string manifestVer = normalizeNumericToDots(fvNum ? fvNum->value : std::string("1,0,0,0"));
                        manifestOut << "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
                                    << "<assembly xmlns=\"urn:schemas-microsoft-com:asm.v1\" manifestVersion=\"1.0\">\n"
                                    << "  <assemblyIdentity version=\"" << manifestVer
                                    << "\" processorArchitecture=\"*\" name=\"QBX64.Application\" type=\"win32\"/>\n"
                                    << "  <dependency>\n"
                                    << "    <dependentAssembly>\n"
                                    << "      <assemblyIdentity type=\"win32\" name=\"Microsoft.Windows.Common-Controls\" version=\"6.0.0.0\" "
                                    << "processorArchitecture=\"*\" publicKeyToken=\"6595b64144ccf1df\" language=\"*\"/>\n"
                                    << "    </dependentAssembly>\n"
                                    << "  </dependency>\n"
                                    << "</assembly>\n";
                        manifestOut.close();
                        rcOut << "1 24 \"" << escapeRc(manifestPath.string()) << "\"\n";
                    }

                    rcOut << "1 VERSIONINFO\n";
                    rcOut << "FILEVERSION " << findNumericVersion("FILEVERSION#") << "\n";
                    rcOut << "PRODUCTVERSION " << findNumericVersion("PRODUCTVERSION#") << "\n";
                    rcOut << "BEGIN\n";
                    rcOut << "  BLOCK \"StringFileInfo\"\n";
                    rcOut << "  BEGIN\n";
                    rcOut << "    BLOCK \"040904E4\"\n";
                    rcOut << "    BEGIN\n";
                    for (const VersionInfoEntry &entry : metadata.versionInfo) {
                        if (entry.numeric) {
                            continue;
                        }
                        rcOut << "      VALUE \"" << escapeRc(canonicalRcKey(entry.key)) << "\", \"" << escapeRc(entry.value) << "\"\n";
                    }
                    if (findMetaVersionEntry("FILEVERSION") == nullptr) {
                        if (const VersionInfoEntry *fvNum = findMetaVersionEntry("FILEVERSION#")) {
                            rcOut << "      VALUE \"FileVersion\", \"" << escapeRc(normalizeNumericToDots(fvNum->value)) << "\"\n";
                        }
                    }
                    if (findMetaVersionEntry("PRODUCTVERSION") == nullptr) {
                        if (const VersionInfoEntry *pvNum = findMetaVersionEntry("PRODUCTVERSION#")) {
                            rcOut << "      VALUE \"ProductVersion\", \"" << escapeRc(normalizeNumericToDots(pvNum->value)) << "\"\n";
                        }
                    }
                    rcOut << "    END\n";
                    rcOut << "  END\n";
                    rcOut << "  BLOCK \"VarFileInfo\"\n";
                    rcOut << "  BEGIN\n";
                    rcOut << "    VALUE \"Translation\", 0x409, 1252\n";
                    rcOut << "  END\n";
                    rcOut << "END\n";
                }
                rcOut.close();

                std::vector<std::string> rcCommand = {"windres", rcPath.string(), "-O", "coff", "-o", resourceObject.string()};
                std::string rcErr;
                int rc = QBC::Process::Run(rcCommand, &rcErr);
                if (rc != 0) {
                    std::string llvmRcErr;
                    std::vector<std::string> llvmRcCommand = {"llvm-windres", rcPath.string(), "-O", "coff", "-o", resourceObject.string()};
                    int llvmRc = QBC::Process::Run(llvmRcCommand, &llvmRcErr);
                    if (llvmRc == 0) {
                        rc = 0;
                    } else if (errText) {
                        *errText = !rcErr.empty() ? rcErr : (!llvmRcErr.empty() ? llvmRcErr : "failed to compile Windows resource file");
                    }
                }
                if (rc != 0) {
                    return rc;
                }
            }
#elif defined(__APPLE__)
            if (metadata.hasExeIcon || !metadata.versionInfo.empty()) {
                const std::filesystem::path rcBase = computeMetaBasePath();
                const std::filesystem::path plistPath = rcBase.string() + ".Info.plist";
                resourceCleanup.plistPath = plistPath;
                std::ofstream plistOut(plistPath, std::ios::binary | std::ios::trunc);
                if (!plistOut) {
                    if (errText) {
                        *errText = "failed to create macOS Info.plist file";
                    }
                    return 1;
                }

                auto escapeXml = [](std::string_view s) {
                    std::string out;
                    out.reserve(s.size());
                    for (char ch : s) {
                        switch (ch) {
                        case '&':
                            out += "&amp;";
                            break;
                        case '<':
                            out += "&lt;";
                            break;
                        case '>':
                            out += "&gt;";
                            break;
                        case '"':
                            out += "&quot;";
                            break;
                        default:
                            out.push_back(ch);
                            break;
                        }
                    }
                    return out;
                };

                const std::string exeName = std::filesystem::path(std::string(outputPath)).filename().string();
                const VersionInfoEntry *prodName = findMetaVersionEntry("PRODUCTNAME");
                const VersionInfoEntry *fileDesc = findMetaVersionEntry("FILEDESCRIPTION");
                const VersionInfoEntry *fileVer = findMetaVersionEntry("FILEVERSION");
                const VersionInfoEntry *fileVerNum = findMetaVersionEntry("FILEVERSION#");
                const VersionInfoEntry *prodVer = findMetaVersionEntry("PRODUCTVERSION");
                const VersionInfoEntry *prodVerNum = findMetaVersionEntry("PRODUCTVERSION#");
                const VersionInfoEntry *copyright = findMetaVersionEntry("LEGALCOPYRIGHT");

                const std::string bundleName = prodName ? prodName->value : (fileDesc ? fileDesc->value : exeName);
                const std::string bundleVer = fileVer ? fileVer->value : (fileVerNum ? normalizeNumericToDots(fileVerNum->value) : "1.0.0");
                const std::string shortVer = prodVer ? prodVer->value : (prodVerNum ? normalizeNumericToDots(prodVerNum->value) : bundleVer);

                plistOut << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                         << "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
                         << "<plist version=\"1.0\">\n<dict>\n"
                         << "  <key>CFBundleExecutable</key>\n  <string>" << escapeXml(exeName) << "</string>\n"
                         << "  <key>CFBundleName</key>\n  <string>" << escapeXml(bundleName) << "</string>\n"
                         << "  <key>CFBundleDisplayName</key>\n  <string>" << escapeXml(fileDesc ? fileDesc->value : bundleName) << "</string>\n"
                         << "  <key>CFBundleIdentifier</key>\n  <string>org.qbx64." << escapeXml(exeName) << "</string>\n"
                         << "  <key>CFBundleVersion</key>\n  <string>" << escapeXml(bundleVer) << "</string>\n"
                         << "  <key>CFBundleShortVersionString</key>\n  <string>" << escapeXml(shortVer) << "</string>\n"
                         << "  <key>NSHighResolutionCapable</key>\n  <true/>\n";
                if (copyright) {
                    plistOut << "  <key>NSHumanReadableCopyright</key>\n  <string>" << escapeXml(copyright->value) << "</string>\n";
                }
                plistOut << "</dict>\n</plist>\n";
                plistOut.close();

                macPlistLinkerFlag = "-Wl,-sectcreate,__TEXT,__info_plist," + plistPath.string();
            }
#else
            (void)metadata;
#endif

            std::vector<std::string> args;
            args.push_back("clang++");
            args.push_back("-std=" + opts.cxxStd);
            args.push_back("-I" + (repoRoot / "src" / "runtime").string());
            AppendCommonCxxFlags(args, true, metadata.debugInfo, true);
            for (const std::string &path : cppPaths) {
                args.push_back(path);
            }
            for (const std::string &obj : userObjects) {
                args.push_back(obj);
            }
            if (!resourceObject.empty()) {
                args.push_back(resourceObject.string());
            }
            if (!macPlistLinkerFlag.empty()) {
                args.push_back(macPlistLinkerFlag);
            }
            for (const std::string &libDir : opts.libraryPaths) {
                args.push_back("-L" + libDir);
            }
            for (const std::string &f : opts.extraLinkerFlags) {
                args.push_back(f);
            }
            for (const std::string &archive : userArchives) {
                args.push_back(archive);
            }
            if (!extraLinkLibs.empty()) {
#if defined(__APPLE__)
                // Static libraries linked for DECLARE STATIC LIBRARY need to export their
                // symbols so the runtime dlsym() lookup can resolve them.
                args.push_back("-rdynamic");
                for (const std::string &lib : extraLinkLibs) {
                    args.push_back("-Wl,-force_load");
                    args.push_back(lib);
                }
#elif defined(__linux__)
                // Static libraries linked for DECLARE STATIC LIBRARY need to export their
                // symbols so the runtime dlsym() lookup can resolve them. --whole-archive
                // forces the linker to include every object from the archive.
                args.push_back("-rdynamic");
                args.push_back("-Wl,--whole-archive");
                for (const std::string &lib : extraLinkLibs) {
                    args.push_back(lib);
                }
                args.push_back("-Wl,--no-whole-archive");
#elif defined(_WIN32)
                for (const std::string &lib : extraLinkLibs) {
                    args.push_back(lib);
                }
#else
                for (const std::string &lib : extraLinkLibs) {
                    args.push_back(lib);
                }
#endif
            }
            args.push_back(runtimeLib.string());

            for (const std::string &guiFlag : GetGuiLinkFlags()) {
                args.push_back(guiFlag);
            }

            for (const std::string &networkFlag : GetNetworkLinkFlags()) {
                args.push_back(networkFlag);
            }

            for (const std::string &audioFlag : GetAudioLinkFlags()) {
                args.push_back(audioFlag);
            }

#if defined(__linux__)
            args.push_back("-lGL");
            args.push_back("-lGLU");
            args.push_back("-lX11");
            args.push_back("-lpthread");
            args.push_back("-ldl");
            args.push_back("-lrt");
            args.push_back("-lxcb");
            args.push_back("-lm");
#elif defined(__APPLE__)
            args.push_back("-framework");
            args.push_back("OpenGL");
            args.push_back("-framework");
            args.push_back("Cocoa");
            args.push_back("-framework");
            args.push_back("IOKit");
            args.push_back("-framework");
            args.push_back("CoreVideo");
            args.push_back("-framework");
            args.push_back("ScreenCaptureKit");
#elif defined(_WIN32)
            args.push_back("-lopengl32");
            args.push_back("-lglu32");
            args.push_back("-lgdi32");
            args.push_back("-lwinmm");
            args.push_back("-lcomdlg32");
            args.push_back("-lole32");
            args.push_back("-lshell32");
            args.push_back("-luser32");
            args.push_back("-lwinspool");
            args.push_back("-lws2_32");
#endif
            args.push_back("-o");
            args.push_back(std::string(outputPath));
            int rc = QBC::Process::Run(args, errText);
            if (rc != 0) {
                if (errText && errText->empty()) {
                    *errText = "native compile failed";
                }
                std::error_code ec;
                std::filesystem::remove(outputPath, ec);
            }
            return rc;
        }

        int CompileCppToObject(const std::string &cppPath, std::string_view outputPath, std::string *errText = nullptr, bool metadataDebug = false) const {
            std::filesystem::path repoRoot = FindRepoRoot();
            std::vector<std::string> args;
            args.push_back("clang++");
            args.push_back("-c");
            std::filesystem::path p(cppPath);
            std::string ext = QBX::String::ToLower(p.extension().string());
            if (ext == ".c") {
                args.push_back("-x");
                args.push_back("c");
            } else {
                args.push_back("-std=" + opts.cxxStd);
            }
            args.push_back("-I" + (repoRoot / "src" / "runtime").string());
            AppendCommonCxxFlags(args, /*includeDebugMetadata=*/true, metadataDebug);
            args.push_back(cppPath);
            args.push_back("-o");
            args.push_back(std::string(outputPath));
            int rc = QBC::Process::Run(args, errText);
            if (rc != 0) {
                if (errText && errText->empty()) {
                    *errText = "native compile to object failed";
                }
                std::error_code ec;
                std::filesystem::remove(outputPath, ec);
            }
            return rc;
        }

        // Format source text according to configured style and layout flags.
        FormatResult FormatSource(std::string_view source, std::string_view filename = "<stdin>") {
            FormatResult res;
            StderrDiagnosticSink fmtSink(opts.monochrome, /*suppressNotes=*/opts.quiet);
            FormatterOptions fmtOpts;
            fmtOpts.autoIndent = opts.autoIndent;
            fmtOpts.autoIndentSize = opts.indentSize;
            fmtOpts.indentSubs = opts.indentSubs;
            fmtOpts.autoLayout = opts.autoLayout;
            fmtOpts.keywordCase = ResolveKeywordCase(opts);
            Formatter fmt(fmtSink, fmtOpts);
            res.formatted = fmt.FormatSource(source, filename);
            res.ok = !fmtSink.HasErrors();
            return res;
        }

      private:
        CompilerOptions opts;

        void AppendCommonCxxFlags(std::vector<std::string> &args, bool includeDebugMetadata = false, bool metadataDebug = false,
                                  bool allowStrip = false) const {
            if (opts.optimizationLevel >= 0) {
                args.push_back("-O" + std::to_string(opts.optimizationLevel));
            } else if (opts.optimise) {
                args.push_back("-O2");
            }
            if (opts.debugInfo || (includeDebugMetadata && metadataDebug)) {
                args.push_back("-g");
            }
            if (allowStrip && opts.stripDebugSymbols) {
                args.push_back("-s");
            }
            if (opts.enableLto) {
                args.push_back("-flto");
            }
            // Disable UBSan for generated code to avoid false positives
            args.push_back("-fno-sanitize=all");
            for (const std::string &f : opts.extraCxxFlags) {
                args.push_back(f);
            }
        }

        // Shared internal helpers
        struct ParsePhaseResult {
            TranslationUnit tu;
            bool ok = false;
        };

        ParsePhaseResult RunParsePhase(std::string_view source, std::string_view filename, CollectingDiagnosticSink &sink) const {
            if (opts.dumpTokens && !opts.quiet) {
                CollectingDiagnosticSink dummySink;
                Lexer tempLexer(source, std::string(filename), dummySink);
                while (true) {
                    Token t = tempLexer.NextToken();
                    std::printf("Token: %s (Kind: %d) at %s:%d:%zu\n", t.text.c_str(), static_cast<int>(t.kind), t.location.file.c_str(), t.location.line,
                                t.location.offset);
                    if (t.kind == TokenKind::Eof)
                        break;
                }
            }

            ParsePhaseResult res;
            Parser parser(source, std::string(filename), sink);
            res.tu = parser.Parse();
            res.tu.fileName = std::string(filename);
            res.ok = !sink.HasErrors();

            if (opts.dumpAst && !opts.quiet) {
                AstDumper::Dump(res.tu);
            }

            return res;
        }

        bool RunSemanticPhase(TranslationUnit &tu, CollectingDiagnosticSink &sink, SymbolTable &symbols, TypeSystem &types,
                              const PreprocessMetadata &metadata) const {
            SemanticAnalyzerOptions semOpts;
            semOpts.defaultArraysDynamic = metadata.defaultArraysDynamic;
            semOpts.requireExplicitVariables = metadata.requireExplicitVariables;
            semOpts.requireExplicitArrays = metadata.requireExplicitArrays;
            semOpts.arrayModeChanges = metadata.arrayModeChanges;
            semOpts.alignChanges = metadata.alignChanges;
            semOpts.isMainModule = opts.isMainModule;
            semOpts.showWarnings = opts.showWarnings;
            SemanticAnalyzer analyzer(sink, symbols, types, semOpts);
            return analyzer.Analyze(tu);
        }
    };

} // namespace QBC
