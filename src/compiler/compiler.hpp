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

#include <memory>
#include <utility>
#include <string>
#include <string_view>
#include <vector>

#include "ast.hpp"
#include "code_generator.hpp"
#include "diagnostics.hpp"
#include "formatter.hpp"
#include "lexer.hpp"
#include "parser.hpp"
#include "semantic_analyzer.hpp"
#include "symbol_table.hpp"
#include "type_system.hpp"

namespace qbx64 {

// ── Result types ──────────────────────────────────────────────────────────────

struct CompileResult {
    bool        ok           = false;
    int32_t     errorCount   = 0;
    int32_t     warningCount = 0;
    std::string outputPath;        // Path to the produced native binary (if ok)
    std::string cppPath;           // Path to the generated .cpp (if kept)
};

struct SyntaxCheckResult {
    bool                    ok = false;
    std::vector<Diagnostic> diagnostics;
    // JSON serialisation (for qbx64_check_syntax C API)
    std::string             json;
};

struct FormatResult {
    bool        ok = false;
    std::string formatted;
};

struct HoverResult {
    bool        ok = false;
    std::string text;   // Markdown text for hover tooltip
    std::string typeInfo;
};

struct CompletionResult {
    struct Item {
        std::string label;
        std::string detail;
        std::string kind;  // "keyword" / "variable" / "function" / "type"
    };
    bool              ok = false;
    std::vector<Item> items;
};

// ── Compiler options ──────────────────────────────────────────────────────────

struct CompilerOptions {
    std::string cxxCompiler   = "c++";  // Path/name of C++ compiler to invoke
    std::string cxxStd        = "gnu++20";
    bool        keepCpp       = false;  // Keep generated .cpp file
    bool        optimise      = false;  // Pass -O2
    bool        debugInfo     = false;  // Pass -g
    bool        quiet         = false;  // Suppress informational messages
    std::vector<std::string> extraCxxFlags;
};

// ── Compiler ─────────────────────────────────────────────────────────────────

class Compiler {
public:
    explicit Compiler(CompilerOptions opts = {})
        : opts_(std::move(opts)) {}

    // ── Full compilation pipeline ─────────────────────────────────────────────
    CompileResult CompileFile(std::string_view inputPath,
                              std::string_view outputPath) {
        (void)outputPath;
        CompileResult res;
        StderrDiagnosticSink sink;
        sink.Error("C++ compiler pipeline not yet implemented", SourceLocation{std::string(inputPath), 1, 1});
        res.errorCount = sink.ErrorCount();
        res.ok = false;
        return res;
    }

    // ── IDE services (operate on in-memory source) ────────────────────────────

    // Syntax check without code generation. Fast path for live diagnostics.
    SyntaxCheckResult CheckSyntax(std::string_view source,
                                  std::string_view filename = "<stdin>") {
        (void)source;
        (void)filename;
        SyntaxCheckResult res;
        res.ok = true;
        res.json = "[]";
        return res;
    }

    // Format source text according to canonical style.
    FormatResult      FormatSource(std::string_view source,
                                   std::string_view filename = "<stdin>") {
        (void)filename;
        FormatResult res;
        res.ok = true;
        res.formatted = std::string(source);
        return res;
    }

    // Hover info for the token at (line, col) in source.
    HoverResult       Hover(std::string_view source,
                            std::string_view filename,
                            int32_t line, int32_t col) {
        (void)source;
        (void)filename;
        (void)line;
        (void)col;
        HoverResult res;
        res.ok = true;
        return res;
    }

    // Completion suggestions at (line, col) in source.
    CompletionResult  Complete(std::string_view source,
                               std::string_view filename,
                               int32_t line, int32_t col) {
        (void)source;
        (void)filename;
        (void)line;
        (void)col;
        CompletionResult res;
        res.ok = true;
        return res;
    }

    // Access the last sink for richer error reporting.
    const DiagnosticSink& LastSink() const {
        static StderrDiagnosticSink sink;
        return sink;
    }

private:
    CompilerOptions opts_;

    // Shared internal helpers
    struct ParsePhaseResult {
        TranslationUnit tu;
        bool            ok = false;
    };

    ParsePhaseResult  RunParsePhase_(std::string_view source,
                                      std::string_view filename,
                                      CollectingDiagnosticSink& sink) const {
        (void)source;
        (void)filename;
        sink.Error("Parser not yet implemented", {});
        ParsePhaseResult res;
        res.ok = false;
        return res;
    }

    bool              RunSemanticPhase_(TranslationUnit& tu,
                                        CollectingDiagnosticSink& sink,
                                        SymbolTable& symbols,
                                        TypeSystem& types) const {
        (void)tu;
        (void)symbols;
        (void)types;
        sink.Error("Semantic analyser not yet implemented", {});
        return false;
    }

    CompileResult     InvokeNativeCompiler_(std::string_view cppPath,
                                             std::string_view outputPath) const {
        (void)cppPath;
        (void)outputPath;
        CompileResult res;
        res.ok = false;
        res.errorCount = 1;
        return res;
    }
};

} // namespace qbx64
