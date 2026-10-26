// QBX64 Compiler
// Copyright (c) 2026 Samuel Gomes

#pragma once

#include "ast.hpp"
#include "ast_dumper.hpp"
#include "code_generator.hpp"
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
    };

    struct SyntaxCheckResult {
        bool ok = false;
        std::vector<Diagnostic> diagnostics;
        // JSON serialisation (for qbx64_check_syntax C API)
        std::string json;
    };

    struct FormatResult {
        bool ok = false;
        std::string formatted;
    };

    struct HoverResult {
        bool ok = false;
        std::string text; // Markdown text for hover tooltip
        std::string typeInfo;
    };

    struct CompletionResult {
        struct Item {
            std::string label;
            std::string detail;
            std::string kind; // "keyword" / "variable" / "function" / "type"
        };

        bool ok = false;
        std::vector<Item> items;
    };

    struct CompilerOptions {
        bool showWarnings = false; // Print warnings to stderr
        std::string cxxStd = "gnu++20";
        bool keepCpp = false;           // Keep generated .cpp file
        bool optimise = false;          // Pass -O2
        int32_t optimizationLevel = -1; // 0, 1, 2, 3 (-1 = not explicitly set)
        bool debugInfo = false;         // Pass -g
        bool stripDebugSymbols = false; // Pass -s
        bool enableLto = false;         // Pass -flto
        bool quiet = false;             // Suppress informational messages
        bool requireExplicitVariables = false;
        bool syntaxCheckOnly = false;
        bool dumpTokens = false;
        bool dumpAst = false;
        bool dumpSymbols = false;
        bool isMainModule = true;
        int32_t mainModuleExplicit = -1; // -1 = auto-detect, 0 = secondary, 1 = main
        std::string compilerExePath;
        int32_t indentSize = 4;
        std::vector<std::string> extraCxxFlags;
        std::vector<std::string> extraLinkerFlags;
        std::vector<std::string> libraryPaths;
        FormatPolicy formatPolicy = FormatPolicy::Default;
    };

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

            CollectingDiagnosticSink quietSink;
            StderrDiagnosticSink stderrSink;
            DiagnosticSink &sink = opts.quiet ? static_cast<DiagnosticSink &>(quietSink) : static_cast<DiagnosticSink &>(stderrSink);

            auto flushQuietDiagnostics = [&]() {
                if (!opts.quiet) {
                    return;
                }
                for (const Diagnostic &d : quietSink.Diagnostics()) {
                    if (d.IsError()) {
                        const char *sev = (d.severity == DiagnosticSeverity::FatalError) ? "fatal error" : "error";
                        if (d.location.IsValid()) {
                            std::fprintf(stderr, "%s:%d:%d: %s: %s\n", d.location.file.empty() ? "<stdin>" : d.location.file.c_str(), d.location.line,
                                         d.location.col, sev, d.message.c_str());
                        } else {
                            std::fprintf(stderr, "%s: %s\n", sev, d.message.c_str());
                        }
                    }
                }
            };

            SourceReader sourceReader;
            SourceReadResult sourceResult = sourceReader.ReadFile(inputPath);
            if (!sourceResult.ok) {
                sink.Error(sourceResult.error.empty() ? "unable to read input file" : sourceResult.error, SourceLocation{std::string(inputPath), 1, 1});
                flushQuietDiagnostics();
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
            PreprocessResult ppRes = preprocessor.Process(sourceText, inputPath);
            forwardDiagnostics(pipelineSink);
            if (!ppRes.ok || sink.HasErrors()) {
                flushQuietDiagnostics();
                res.errorCount = sink.ErrorCount();
                res.ok = false;
                return res;
            }

            pipelineSink.Clear();
            ParsePhaseResult parseRes = RunParsePhase(ppRes.source, std::string(inputPath), pipelineSink);
            forwardDiagnostics(pipelineSink);
            if (!parseRes.ok || sink.HasErrors()) {
                flushQuietDiagnostics();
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
            if (!RunSemanticPhase(parseRes.tu, pipelineSink, symbols, types, ppRes.metadata, opts.requireExplicitVariables)) {
                forwardDiagnostics(pipelineSink);
                flushQuietDiagnostics();
                res.errorCount = sink.ErrorCount();
                res.ok = false;
                return res;
            }
            forwardDiagnostics(pipelineSink);

            if (opts.dumpSymbols && !opts.quiet) {
                symbols.Dump();
            }
            if (sink.HasErrors()) {
                flushQuietDiagnostics();
                res.errorCount = sink.ErrorCount();
                res.ok = false;
                return res;
            }
            res.metadata = ppRes.metadata;
            res.warningCount = sink.WarningCount();

            if (opts.syntaxCheckOnly) {
                res.ok = !sink.HasErrors();
                res.errorCount = sink.ErrorCount();
                res.outputPath = std::string(outputPath);
                flushQuietDiagnostics();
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
                flushQuietDiagnostics();
                res.errorCount = sink.ErrorCount();
                res.ok = false;
                return res;
            }

            CodeGenOptions codeGenOpts;
            codeGenOpts.emitLineDirectives = true;
            codeGenOpts.keepCppFile = opts.keepCpp;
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
                flushQuietDiagnostics();
                res.errorCount = sink.ErrorCount();
                res.ok = false;
                return res;
            }

            out.close();
            res.ok = true;
            res.outputPath = std::string(outputPath);
            res.cppPath = std::move(cppPath);
            res.extraLinkerFlags = std::move(gen.extraLinkerFlags);
            return res;
        }

        bool ShouldFormat(std::string_view source, std::string_view filename = "<stdin>") const {
            CollectingDiagnosticSink sink;
            Preprocessor preprocessor(sink, FindRepoRoot());
            PreprocessResult result = preprocessor.Process(source, filename);
            if (!result.ok) {
                return true;
            }
            if (result.metadata.formatPolicy == FormatPolicy::Disabled) {
                return false;
            }
            if (opts.formatPolicy == FormatPolicy::Disabled) {
                return false;
            }
            return true;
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
                bool keepRc = false;

                ~ResourceCleanup() {
                    std::error_code ec;
                    if (!resObj.empty()) {
                        std::filesystem::remove(resObj, ec);
                    }
                    if (!keepRc && !rcPath.empty()) {
                        std::filesystem::remove(rcPath, ec);
                    }
                }
            } resourceCleanup;

            resourceCleanup.keepRc = opts.keepCpp;

            std::filesystem::path resourceObject;
#ifdef _WIN32
            if (metadata.hasExeIcon || !metadata.versionInfo.empty()) {
                std::filesystem::path rcBase;
                if (!cppPaths.empty()) {
                    const std::filesystem::path mainCpp(cppPaths[0]);
                    if (mainCpp.extension() == ".cpp") {
                        rcBase = mainCpp.parent_path() / mainCpp.stem();
                    } else {
                        rcBase = mainCpp;
                    }
                } else {
                    const std::filesystem::path outputBase = std::filesystem::path(std::string(outputPath));
                    rcBase = outputBase.parent_path() / outputBase.stem();
                }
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

                [[maybe_unused]] auto findVersion = [&](const char *key, const char *fallback) {
                    for (const VersionInfoEntry &entry : metadata.versionInfo) {
                        if (entry.key == key) {
                            return entry.value;
                        }
                    }
                    return std::string(fallback);
                };

                auto findNumericVersion = [&](const char *key) {
                    for (const VersionInfoEntry &entry : metadata.versionInfo) {
                        if (entry.key == key) {
                            return entry.value;
                        }
                    }
                    return std::string("1,0,0,0");
                };

                if (metadata.hasExeIcon) {
                    rcOut << "1 ICON \"" << escapeRc(metadata.exeIconPath) << "\"\n";
                }
                if (!metadata.versionInfo.empty()) {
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
                        rcOut << "      VALUE \"" << escapeRc(entry.key) << "\", \"" << escapeRc(entry.value) << "\"\n";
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
                int rc = QBC::Process::Run(rcCommand, errText);
                if (rc != 0) {
                    if (errText && errText->empty()) {
                        *errText = "failed to compile Windows resource file";
                    }
                    return rc;
                }
            }
#else
            (void)metadata;
#endif

            std::vector<std::string> args;
            args.push_back("clang++");
            args.push_back("-std=" + opts.cxxStd);
            args.push_back("-I" + (repoRoot / "src" / "runtime").string());
            if (opts.optimizationLevel >= 0)
                args.push_back("-O" + std::to_string(opts.optimizationLevel));
            else if (opts.optimise)
                args.push_back("-O2");
            if (opts.debugInfo || metadata.debugInfo)
                args.push_back("-g");
            if (opts.stripDebugSymbols)
                args.push_back("-s");
            if (opts.enableLto)
                args.push_back("-flto");
            // Disable UBSan for generated code to avoid false positives
            args.push_back("-fno-sanitize=all");
            for (const std::string &f : opts.extraCxxFlags) {
                args.push_back(f);
            }
            for (const std::string &path : cppPaths) {
                args.push_back(path);
            }
            for (const std::string &obj : userObjects) {
                args.push_back(obj);
            }
            if (!resourceObject.empty()) {
                args.push_back(resourceObject.string());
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

        int CompileCppToObject(const std::string &cppPath, std::string_view outputPath, std::string *errText = nullptr) const {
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
            if (opts.optimizationLevel >= 0) {
                args.push_back("-O" + std::to_string(opts.optimizationLevel));
            } else if (opts.optimise) {
                args.push_back("-O2");
            }
            if (opts.debugInfo) {
                args.push_back("-g");
            }
            if (opts.enableLto) {
                args.push_back("-flto");
            }
            args.push_back("-fno-sanitize=all");
            for (const std::string &f : opts.extraCxxFlags) {
                args.push_back(f);
            }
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

        // Syntax check without code generation. Fast path for live diagnostics.
        SyntaxCheckResult CheckSyntax(std::string_view source, std::string_view filename = "<stdin>") {
            SyntaxCheckResult res;
            CollectingDiagnosticSink pipelineSink;

            Preprocessor preprocessor(pipelineSink, FindRepoRoot());
            auto ppResult = preprocessor.Process(source, filename);
            if (!ppResult.ok) {
                res.diagnostics = pipelineSink.Diagnostics();
                res.json = pipelineSink.ToJson();
                res.ok = !pipelineSink.HasErrors();
                return res;
            }

            CollectingDiagnosticSink parseSink;
            Parser parser(ppResult.source, std::string(filename), parseSink);
            auto tu = parser.Parse();
            tu.fileName = std::string(filename);
            if (parseSink.HasErrors()) {
                res.diagnostics = parseSink.Diagnostics();
                res.json = parseSink.ToJson();
                res.ok = false;
                return res;
            }

            if (opts.mainModuleExplicit >= 0) {
                opts.isMainModule = (opts.mainModuleExplicit != 0);
            } else {
                opts.isMainModule = HasModuleLevelExecutableStatements(tu);
            }

            SymbolTable symbols;
            TypeSystem types;
            CollectingDiagnosticSink semSink;
            if (!RunSemanticPhase(tu, semSink, symbols, types, ppResult.metadata, opts.requireExplicitVariables)) {
                res.diagnostics = semSink.Diagnostics();
                res.json = semSink.ToJson();
                res.ok = false;
                return res;
            }
            res.diagnostics = semSink.Diagnostics();
            res.json = semSink.ToJson();
            res.ok = !semSink.HasErrors();
            return res;
        }

        // Format source text according to canonical style.
        FormatResult FormatSource(std::string_view source, std::string_view filename = "<stdin>") {
            FormatResult res;
            if (!ShouldFormat(source, filename)) {
                res.ok = true;
                res.formatted = std::string(source);
                return res;
            }
            CollectingDiagnosticSink fmtSink;
            Formatter fmt(fmtSink, FormatterOptions{opts.indentSize, opts.formatPolicy != FormatPolicy::Disabled});
            res.formatted = fmt.FormatSource(source, filename);
            res.ok = !fmtSink.HasErrors();
            return res;
        }

        // Hover info for the token at (line, col) in source.
        HoverResult Hover(std::string_view source, std::string_view filename, int32_t line, int32_t col) {
            (void)source;
            (void)filename;
            (void)line;
            (void)col;
            HoverResult res;
            res.ok = true;
            return res;
        }

        // Completion suggestions at (line, col) in source.
        CompletionResult Complete(std::string_view source, std::string_view filename, int32_t line, int32_t col) {
            (void)source;
            (void)filename;
            (void)line;
            (void)col;
            CompletionResult res;
            res.ok = true;
            return res;
        }

        // Access the last sink for richer error reporting.
        const DiagnosticSink &LastSink() const {
            static StderrDiagnosticSink sink;
            return sink;
        }

      private:
        CompilerOptions opts;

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

        bool RunSemanticPhase(TranslationUnit &tu, CollectingDiagnosticSink &sink, SymbolTable &symbols, TypeSystem &types, const PreprocessMetadata &metadata,
                              bool cliRequireExplicit = false) const {
            SemanticAnalyzerOptions semOpts;
            semOpts.defaultArraysDynamic = metadata.defaultArraysDynamic;
            semOpts.requireExplicitVariables = metadata.requireExplicitVariables || cliRequireExplicit;
            // The -e command-line switch is equivalent to OPTION _EXPLICIT, which implies
            // OPTION _EXPLICITARRAY, so arrays must also be explicitly declared (by DIM or REDIM).
            semOpts.requireExplicitArrays = metadata.requireExplicitArrays || cliRequireExplicit;
            semOpts.arrayModeChanges = metadata.arrayModeChanges;
            semOpts.alignChanges = metadata.alignChanges;
            semOpts.isMainModule = opts.isMainModule;
            semOpts.showWarnings = opts.showWarnings;
            SemanticAnalyzer analyzer(sink, symbols, types, semOpts);
            return analyzer.Analyze(tu);
        }

        CompileResult InvokeNativeCompiler(std::string_view cppPath, std::string_view outputPath) const {
            (void)cppPath;
            (void)outputPath;
            CompileResult res;
            res.ok = false;
            res.errorCount = 1;
            return res;
        }
    };

} // namespace QBC
