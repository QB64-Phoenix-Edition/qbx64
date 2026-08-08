// QBX64 Compiler
// Copyright (c) 2026 Samuel Gomes

#pragma once

#include "ast.hpp"
#include "code_generator.hpp"
#include "formatter.hpp"
#include "parser.hpp"
#include "preprocessor.hpp"
#include "semantic_analyzer.hpp"
#include "source_reader.hpp"
#include "symbol_table.hpp"
#include "type_system.hpp"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <sys/types.h>
#include <unistd.h>
#include <vector>
#ifdef _WIN32
#    include <process.h>
#else
#    include <sys/wait.h>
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
        bool showWarnings = false;       // Print warnings to stderr
        std::string cxxCompiler = "c++"; // Path/name of C++ compiler to invoke
        std::string cxxStd = "gnu++20";
        bool keepCpp = false;   // Keep generated .cpp file
        bool optimise = false;  // Pass -O2
        bool debugInfo = false; // Pass -g
        bool quiet = false;     // Suppress informational messages
        bool requireExplicitVariables = false;
        bool syntaxCheckOnly = false;
        int32_t indentSize = 4;
        std::vector<std::string> extraCxxFlags;
        std::vector<std::string> extraLinkerFlags;
        FormatPolicy formatPolicy = FormatPolicy::Default;
    };

    class Compiler {
      public:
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

            Preprocessor preprocessor(pipelineSink);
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
            codeGenOpts.metadata = &res.metadata;
            CodeGenerator gen(sink, symbols, types, codeGenOpts);
            if (!gen.Generate(parseRes.tu, out) || sink.HasErrors()) {
                out.close();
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
            Preprocessor preprocessor(sink);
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

        int CompileGeneratedCpp(std::string_view cppPath, std::string_view outputPath, const PreprocessMetadata &metadata, std::string *errText = nullptr,
                                const std::vector<std::string> &extraLinkLibs = {}) const {
            auto findRepoRoot = []() -> std::filesystem::path {
                std::filesystem::path cur = std::filesystem::current_path();
                for (int i = 0; i < 12; ++i) {
                    if (std::filesystem::exists(cur / "lib" / "rtl") && std::filesystem::exists(cur / "lib" / "raylib")) {
                        return cur;
                    }
                    if (!cur.has_parent_path())
                        break;
                    std::filesystem::path parent = cur.parent_path();
                    if (parent == cur)
                        break;
                    cur = parent;
                }
                return std::filesystem::current_path();
            };

            std::filesystem::path repoRoot = findRepoRoot();

#if defined(_WIN32)
            const char *osDir = "windows";
#elif defined(__APPLE__)
            const char *osDir = "macos";
#else
            const char *osDir = "linux";
#endif

#if defined(__x86_64__) || defined(_M_X64) || defined(_M_AMD64)
            const char *archDir = "x86-64";
#elif defined(__aarch64__) || defined(_M_ARM64)
            const char *archDir = "aarch64";
#else
            const char *archDir = "x86-64";
#endif

            std::filesystem::path runtimeLib = repoRoot / "lib" / "rtl" / archDir / osDir / "libqbx64.a";
            std::filesystem::path raylibLib = repoRoot / "lib" / "raylib" / "lib" / archDir / osDir / "libraylib.a";

            if (!std::filesystem::exists(runtimeLib) || !std::filesystem::exists(raylibLib)) {
                if (errText) {
                    *errText = "runtime libraries not found; run 'make runtime'";
                }
                return 1;
            }

            auto runProcess = [&](const std::vector<std::string> &command, const char *failureMessage) -> int {
#ifdef _WIN32
                std::vector<const char *> argv;
                argv.reserve(command.size() + 1);
                for (const std::string &a : command)
                    argv.push_back(a.c_str());
                argv.push_back(nullptr);
                int rc = _spawnvp(_P_WAIT, argv[0], argv.data());
                if (rc != 0 && errText) {
                    *errText = failureMessage;
                }
                return rc < 0 ? 1 : rc;
#else
                std::vector<std::string> mutableCommand = command;
                std::vector<char *> argv;
                argv.reserve(mutableCommand.size() + 1);
                for (std::string &a : mutableCommand)
                    argv.push_back(a.data());
                argv.push_back(nullptr);

                pid_t pid = fork();
                if (pid < 0) {
                    if (errText)
                        *errText = failureMessage;
                    return 1;
                }
                if (pid == 0) {
                    execvp(argv[0], argv.data());
                    _exit(127);
                }

                int status = 0;
                if (waitpid(pid, &status, 0) < 0) {
                    if (errText)
                        *errText = failureMessage;
                    return 1;
                }
                if (WIFEXITED(status)) {
                    const int rc = WEXITSTATUS(status);
                    if (rc != 0 && errText) {
                        *errText = failureMessage;
                    }
                    return rc;
                }
                if (errText)
                    *errText = failureMessage;
                return 1;
#endif
            };

            std::filesystem::path resourceObject;
#ifdef _WIN32
            if (metadata.hasExeIcon || !metadata.versionInfo.empty()) {
                const std::filesystem::path outputBase = std::filesystem::path(std::string(outputPath));
                const std::filesystem::path rcPath = outputBase.string() + ".rc";
                resourceObject = outputBase.string() + ".res.o";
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

                auto findVersion = [&](const char *key, const char *fallback) {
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
                int rc = runProcess(rcCommand, "failed to compile Windows resource file");
                if (rc != 0) {
                    return rc;
                }
            }
#else
            (void)metadata;
#endif

            std::vector<std::string> args;
            args.push_back(opts.cxxCompiler.empty() ? "c++" : opts.cxxCompiler);
            args.push_back("-std=" + opts.cxxStd);
            args.push_back("-I" + (repoRoot / "lib" / "src").string());
            args.push_back("-I" + (repoRoot / "lib" / "raylib" / "include").string());
            if (opts.optimise)
                args.push_back("-O2");
            if (opts.debugInfo)
                args.push_back("-g");
            // Disable UBSan for generated code to avoid false positives
            args.push_back("-fno-sanitize=all");
            for (const std::string &f : opts.extraCxxFlags) {
                args.push_back(f);
            }
            args.push_back(std::string(cppPath));
            if (!resourceObject.empty()) {
                args.push_back(resourceObject.string());
            }
            for (const std::string &f : opts.extraLinkerFlags) {
                args.push_back(f);
            }
            if (!extraLinkLibs.empty()) {
#if defined(__linux__) || defined(__APPLE__)
                // Static libraries linked for DECLARE STATIC LIBRARY need to export their
                // symbols so the runtime dlsym() lookup can resolve them. --whole-archive
                // forces the linker to include every object from the archive.
                args.push_back("-rdynamic");
                args.push_back("-Wl,--whole-archive");
                for (const std::string &lib : extraLinkLibs) {
                    args.push_back(lib);
                }
                args.push_back("-Wl,--no-whole-archive");
#endif
            }
            args.push_back(runtimeLib.string());
            args.push_back(raylibLib.string());
#if defined(__linux__)
            args.push_back("-lGL");
            args.push_back("-lGLU");
            args.push_back("-lX11");
            args.push_back("-lpthread");
            args.push_back("-ldl");
            args.push_back("-lrt");
            args.push_back("-lxcb");
            args.push_back("-lpng");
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
#elif defined(_WIN32)
            args.push_back("-lopengl32");
            args.push_back("-lgdi32");
            args.push_back("-lwinmm");
#endif
            args.push_back("-o");
            args.push_back(std::string(outputPath));
            return runProcess(args, "native compile failed");
        }

        // Syntax check without code generation. Fast path for live diagnostics.
        SyntaxCheckResult CheckSyntax(std::string_view source, std::string_view filename = "<stdin>") {
            SyntaxCheckResult res;
            CollectingDiagnosticSink pipelineSink;

            Preprocessor preprocessor(pipelineSink);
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
            ParsePhaseResult res;
            Parser parser(source, std::string(filename), sink);
            res.tu = parser.Parse();
            res.tu.fileName = std::string(filename);
            res.ok = !sink.HasErrors();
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
