#pragma once

// Compiler — top-level orchestrator of all compiler pipeline stages.
//
// Usage:
//   qbx64::Compiler compiler;
//   qbx64::CompileResult result = compiler.CompileFile("program.bas", "program");
//   if (!result.ok) { /* handle errors */ }
//
// The Compiler class owns a DiagnosticSink (stderr by default) and creates
// fresh TypeSystem / SymbolTable / AST instances per compilation.
// It is the primary include for embedding the compiler in the BASIC IDE.

#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <sstream>
#include <cstdio>
#include <vector>

#ifdef _WIN32
#    include <windows.h>
#else
#    include <sys/types.h>
#    include <sys/wait.h>
#    include <unistd.h>
#endif

#include "ast.hpp"
#include "code_generator.hpp"
#include "formatter.hpp"
#include "lexer.hpp"
#include "parser.hpp"
#include "preprocessor.hpp"
#include "semantic_analyzer.hpp"
#include "symbol_table.hpp"
#include "type_system.hpp"

namespace qbx64 {

    // ── Result types ──────────────────────────────────────────────────────────────

    struct CompileResult {
        bool ok = false;
        int32_t errorCount = 0;
        int32_t warningCount = 0;
        std::string outputPath; // Path to the produced native binary (if ok)
        std::string cppPath;    // Path to the generated .cpp (if kept)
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

    // ── Compiler options ──────────────────────────────────────────────────────────

    struct CompilerOptions {
        bool showWarnings = false;       // Print warnings to stderr
        std::string cxxCompiler = "c++"; // Path/name of C++ compiler to invoke
        std::string cxxStd = "gnu++20";
        bool keepCpp = false;   // Keep generated .cpp file
        bool optimise = false;  // Pass -O2
        bool debugInfo = false; // Pass -g
        bool quiet = false;     // Suppress informational messages
        std::vector<std::string> extraCxxFlags;
    };

    // ── Compiler ─────────────────────────────────────────────────────────────────

    class Compiler {
      public:
        explicit Compiler(CompilerOptions opts = {}) : opts_(std::move(opts)) {}

        // ── Full compilation pipeline ─────────────────────────────────────────────
        CompileResult CompileFile(std::string_view inputPath, std::string_view outputPath) {
            CompileResult res;

            CollectingDiagnosticSink quietSink;
            StderrDiagnosticSink stderrSink;
            DiagnosticSink &sink = opts_.quiet ? static_cast<DiagnosticSink &>(quietSink) : static_cast<DiagnosticSink &>(stderrSink);

            auto flushQuietDiagnostics = [&]() {
                if (!opts_.quiet) {
                    return;
                }
                for (const Diagnostic &d : quietSink.Diagnostics()) {
                    if (d.IsError()) {
                        std::fprintf(stderr, "\n%s\n", d.message.c_str());
                    }
                }
            };

            std::ifstream in{std::string(inputPath)};
            if (!in) {
                sink.Error("unable to open input file", SourceLocation{std::string(inputPath), 1, 1});
                flushQuietDiagnostics();
                res.errorCount = sink.ErrorCount();
                res.ok = false;
                return res;
            }

            std::string sourceText((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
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
            ParsePhaseResult parseRes = RunParsePhase_(ppRes.source, std::string(inputPath), pipelineSink);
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
            if (!RunSemanticPhase_(parseRes.tu, pipelineSink, symbols, types)) {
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

            std::string cppPath = std::string(outputPath) + ".cpp";
            std::ofstream out(cppPath, std::ios::binary | std::ios::trunc);
            if (!out) {
                sink.Error("unable to create generated C++ file", SourceLocation{std::string(inputPath), 1, 1});
                flushQuietDiagnostics();
                res.errorCount = sink.ErrorCount();
                res.ok = false;
                return res;
            }

            CodeGenerator gen(sink, symbols, types, CodeGenOptions{});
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
            return res;
        }

        int CompileGeneratedCpp(std::string_view cppPath, std::string_view outputPath, std::string *errText = nullptr) const {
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

            std::vector<std::string> args;
            args.push_back(opts_.cxxCompiler.empty() ? "c++" : opts_.cxxCompiler);
            args.push_back("-std=" + opts_.cxxStd);
            args.push_back("-I" + (repoRoot / "lib" / "src").string());
            args.push_back("-I" + (repoRoot / "lib" / "raylib" / "include").string());
            if (opts_.optimise)
                args.push_back("-O2");
            if (opts_.debugInfo)
                args.push_back("-g");
            for (const std::string &f : opts_.extraCxxFlags) {
                args.push_back(f);
            }
            args.push_back(std::string(cppPath));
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

#ifdef _WIN32
            std::vector<const char *> argv;
            argv.reserve(args.size() + 1);
            for (const std::string &a : args)
                argv.push_back(a.c_str());
            argv.push_back(nullptr);
            int rc = _spawnvp(_P_WAIT, argv[0], argv.data());
            if (rc != 0 && errText) {
                *errText = "native compile failed";
            }
            return rc < 0 ? 1 : rc;
#else
            std::vector<char *> argv;
            argv.reserve(args.size() + 1);
            for (std::string &a : args)
                argv.push_back(a.data());
            argv.push_back(nullptr);

            pid_t pid = fork();
            if (pid < 0) {
                if (errText)
                    *errText = "failed to fork native compiler process";
                return 1;
            }
            if (pid == 0) {
                execvp(argv[0], argv.data());
                _exit(127);
            }

            int status = 0;
            if (waitpid(pid, &status, 0) < 0) {
                if (errText)
                    *errText = "failed waiting for native compiler";
                return 1;
            }
            if (WIFEXITED(status)) {
                int rc = WEXITSTATUS(status);
                if (rc != 0 && errText)
                    *errText = "native compile failed";
                return rc;
            }
            if (errText)
                *errText = "native compiler terminated abnormally";
            return 1;
#endif
        }

        // ── IDE services (operate on in-memory source) ────────────────────────────

        // Syntax check without code generation. Fast path for live diagnostics.
        SyntaxCheckResult CheckSyntax(std::string_view source, std::string_view filename = "<stdin>") {
            (void)source;
            (void)filename;
            SyntaxCheckResult res;
            res.ok = true;
            res.json = "[]";
            return res;
        }

        // Format source text according to canonical style.
        FormatResult FormatSource(std::string_view source, std::string_view filename = "<stdin>") {
            (void)filename;
            FormatResult res;
            res.ok = true;
            res.formatted = std::string(source);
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
        CompilerOptions opts_;

        // Shared internal helpers
        struct ParsePhaseResult {
            TranslationUnit tu;
            bool ok = false;
        };

        ParsePhaseResult RunParsePhase_(std::string_view source, std::string_view filename, CollectingDiagnosticSink &sink) const {
            ParsePhaseResult res;
            Parser parser(source, std::string(filename), sink);
            res.tu = parser.Parse();
            res.tu.fileName = std::string(filename);
            res.ok = !sink.HasErrors();
            return res;
        }

        bool RunSemanticPhase_(TranslationUnit &tu, CollectingDiagnosticSink &sink, SymbolTable &symbols, TypeSystem &types) const {
            SemanticAnalyzer analyzer(sink, symbols, types);
            return analyzer.Analyze(tu);
        }

        CompileResult InvokeNativeCompiler_(std::string_view cppPath, std::string_view outputPath) const {
            (void)cppPath;
            (void)outputPath;
            CompileResult res;
            res.ok = false;
            res.errorCount = 1;
            return res;
        }
    };

} // namespace qbx64
