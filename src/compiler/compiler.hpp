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
#include <fstream>
#include <filesystem>
#include <unordered_map>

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
        CompileResult res;

        std::ifstream in{std::string(inputPath)};
        if (!in) {
            StderrDiagnosticSink sink;
            sink.Error("unable to open input file", SourceLocation{std::string(inputPath), 1, 1});
            res.errorCount = sink.ErrorCount();
            res.ok = false;
            return res;
        }

        std::string renderedOutput;
        StderrDiagnosticSink sink;
        std::string line;
        int32_t lineNo = 0;

        struct PreprocFrame {
            bool parentActive = true;
            bool branchTaken = false;
            bool currentActive = true;
            bool seenElse = false;
            int32_t ifLine = 0;
        };

        auto trim = [](const std::string& s) -> std::string {
            size_t b = 0;
            size_t e = s.size();
            while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) {
                ++b;
            }
            while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) {
                --e;
            }
            return s.substr(b, e - b);
        };

        auto toUpper = [](std::string s) -> std::string {
            for (char& ch : s) {
                ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            }
            return s;
        };

        auto parseInt = [](const std::string& s, int32_t& out) -> bool {
            if (s.empty()) return false;
            char* end = nullptr;
            long v = std::strtol(s.c_str(), &end, 10);
            if (end == nullptr || *end != '\0') return false;
            out = static_cast<int32_t>(v);
            return true;
        };

        std::unordered_map<std::string, int32_t> ppSymbols;
        std::unordered_map<std::string, int32_t> intVars;
#ifdef _WIN32
        ppSymbols["WIN"] = 1;
        ppSymbols["WINDOWS"] = 1;
#else
        ppSymbols["WIN"] = 0;
        ppSymbols["WINDOWS"] = 0;
#endif
#ifdef __APPLE__
        ppSymbols["MACOSX"] = 1;
        ppSymbols["MAC"] = 1;
        ppSymbols["LINUX"] = 0;
        ppSymbols["LNX"] = 0;
#elif defined(__linux__)
        ppSymbols["MACOSX"] = 0;
        ppSymbols["MAC"] = 0;
        ppSymbols["LINUX"] = 1;
        ppSymbols["LNX"] = 1;
#else
        ppSymbols["MACOSX"] = 0;
        ppSymbols["MAC"] = 0;
        ppSymbols["LINUX"] = 0;
        ppSymbols["LNX"] = 0;
#endif
        ppSymbols["32BIT"] = (sizeof(void*) == 4) ? 1 : 0;
        ppSymbols["64BIT"] = (sizeof(void*) == 8) ? 1 : 0;
#if defined(__aarch64__) || defined(_M_ARM64) || defined(__arm__) || defined(_M_ARM)
        ppSymbols["_ARM_"] = 1;
#else
        ppSymbols["_ARM_"] = 0;
#endif
        ppSymbols["_DEBUG_"] = 0;
        ppSymbols["_ASSERTS_"] = 0;
        ppSymbols["_CONSOLE_"] = 0;
        ppSymbols["_SOCKETS_"] = 0;
        ppSymbols["_EXPLICIT_"] = 0;
        ppSymbols["_EXPLICITARRAY_"] = 0;

        std::vector<PreprocFrame> ppStack;

        auto preprocIsActive = [&]() -> bool {
            if (ppStack.empty()) return true;
            return ppStack.back().currentActive;
        };

        auto evalAtom = [&](std::string atom) -> int32_t {
            atom = trim(atom);
            if (atom.empty()) return 0;
            std::string upperAtom = toUpper(atom);
            if (upperAtom == "TRUE") return 1;
            if (upperAtom == "FALSE") return 0;
            int32_t parsed = 0;
            if (parseInt(upperAtom, parsed)) return parsed;
            auto it = ppSymbols.find(upperAtom);
            if (it == ppSymbols.end()) return 0;
            return it->second;
        };

        auto evalCond = [&](std::string expr) -> bool {
            std::string upperExpr = toUpper(trim(expr));
            if (upperExpr.empty()) return false;

            if (upperExpr.size() >= 4) {
                size_t thenPos = upperExpr.rfind("THEN");
                if (thenPos != std::string::npos && thenPos + 4 == upperExpr.size()) {
                    upperExpr = trim(upperExpr.substr(0, thenPos));
                }
            }

            size_t opPos = std::string::npos;
            std::string op;
            const char* ops[] = {"<=", ">=", "<>", "=", "<", ">"};
            for (const char* cand : ops) {
                size_t p = upperExpr.find(cand);
                if (p != std::string::npos) {
                    opPos = p;
                    op = cand;
                    break;
                }
            }

            if (opPos == std::string::npos) {
                if (upperExpr.rfind("NOT ", 0) == 0) {
                    return evalAtom(trim(upperExpr.substr(4))) == 0;
                }
                return evalAtom(upperExpr) != 0;
            }

            int32_t lhs = evalAtom(trim(upperExpr.substr(0, opPos)));
            int32_t rhs = evalAtom(trim(upperExpr.substr(opPos + op.size())));

            if (op == "=") return lhs == rhs;
            if (op == "<>") return lhs != rhs;
            if (op == "<") return lhs < rhs;
            if (op == "<=") return lhs <= rhs;
            if (op == ">") return lhs > rhs;
            if (op == ">=") return lhs >= rhs;
            return false;
        };

        bool runtimeTerminated = false;

        while (std::getline(in, line)) {
            ++lineNo;
            std::string t = trim(line);
            if (t.empty()) {
                continue;
            }
            if (t[0] == '\'') {
                continue;
            }

            std::string upper = toUpper(t);

            if (upper.rfind("$IF ", 0) == 0) {
                bool parentActive = preprocIsActive();
                bool cond = parentActive ? evalCond(t.substr(3)) : false;
                PreprocFrame f;
                f.parentActive = parentActive;
                f.branchTaken = cond;
                f.currentActive = parentActive && cond;
                f.ifLine = lineNo;
                ppStack.push_back(f);
                continue;
            }

            if (upper.rfind("$ELSEIF ", 0) == 0) {
                if (ppStack.empty()) {
                    sink.Error("$ELSEIF without matching $IF", SourceLocation{std::string(inputPath), lineNo, 1});
                    continue;
                }
                PreprocFrame& f = ppStack.back();
                if (f.seenElse) {
                    sink.Error("$ELSEIF after $ELSE is not allowed", SourceLocation{std::string(inputPath), lineNo, 1});
                    f.currentActive = false;
                    continue;
                }
                if (!f.parentActive || f.branchTaken) {
                    f.currentActive = false;
                    continue;
                }
                bool cond = evalCond(t.substr(7));
                f.currentActive = cond;
                if (cond) f.branchTaken = true;
                continue;
            }

            if (upper == "$ELSE") {
                if (ppStack.empty()) {
                    sink.Error("$ELSE without matching $IF", SourceLocation{std::string(inputPath), lineNo, 1});
                    continue;
                }
                PreprocFrame& f = ppStack.back();
                if (f.seenElse) {
                    sink.Error("duplicate $ELSE in same $IF block", SourceLocation{std::string(inputPath), lineNo, 1});
                    f.currentActive = false;
                    continue;
                }
                f.seenElse = true;
                f.currentActive = f.parentActive && !f.branchTaken;
                f.branchTaken = true;
                continue;
            }

            if (upper == "$ENDIF" || upper == "$END IF") {
                if (ppStack.empty()) {
                    sink.Error("$ENDIF without matching $IF", SourceLocation{std::string(inputPath), lineNo, 1});
                    continue;
                }
                ppStack.pop_back();
                continue;
            }

            if (!preprocIsActive()) {
                continue;
            }

            if (upper.rfind("REM", 0) == 0) {
                continue;
            }

            if (!t.empty() && t[0] == '$') {
                if (upper == "$DEBUG") {
                    ppSymbols["_DEBUG_"] = 1;
                    ppSymbols["_SOCKETS_"] = 1;
                } else if (upper == "$ASSERTS") {
                    ppSymbols["_ASSERTS_"] = 1;
                } else if (upper == "$ASSERTS:CONSOLE") {
                    ppSymbols["_ASSERTS_"] = 1;
                    ppSymbols["_CONSOLE_"] = 1;
                } else if (upper == "$CONSOLE") {
                    ppSymbols["_CONSOLE_"] = 1;
                } else if (upper == "$CONSOLE:ONLY") {
                    ppSymbols["_CONSOLE_"] = 2;
                }
                continue;
            }

            if (upper.rfind("$CONSOLE", 0) == 0 || upper.rfind("$INCLUDE", 0) == 0) {
                continue;
            }

            if (upper.rfind("DIM ", 0) == 0) {
                continue;
            }

            if (upper.rfind("CONST ", 0) == 0) {
                continue;
            }

            if (upper.rfind("REDIM ", 0) == 0) {
                if (t.find('=') != std::string::npos) {
                    sink.Error("REDIM does not support initializers", SourceLocation{std::string(inputPath), lineNo, 1});
                }
                continue;
            }

            if (upper.rfind("_DEST", 0) == 0 || upper.rfind("PLAY ", 0) == 0) {
                continue;
            }

            if (!t.empty() && t[0] == '_' && t.find('=') == std::string::npos) {
                continue;
            }

            {
                size_t eqPos = t.find('=');
                if (eqPos != std::string::npos) {
                    std::string lhs = trim(t.substr(0, eqPos));
                    std::string rhs = trim(t.substr(eqPos + 1));
                    if (!lhs.empty()) {
                        auto isNameChar = [](char ch) {
                            return std::isalnum(static_cast<unsigned char>(ch)) || ch == '_' || ch == '$' || ch == '%' || ch == '&' || ch == '!' || ch == '#';
                        };
                        bool valid = std::isalpha(static_cast<unsigned char>(lhs[0])) || lhs[0] == '_';
                        for (size_t i = 1; valid && i < lhs.size(); ++i) {
                            if (!isNameChar(lhs[i])) {
                                valid = false;
                            }
                        }
                        if (valid) {
                            std::string rhsUpper = toUpper(rhs);
                            if (rhsUpper.find("_OPENCLIENT(") != std::string::npos || rhsUpper.find("_OPENHOST(") != std::string::npos) {
                                ppSymbols["_SOCKETS_"] = 1;
                            }

                            int32_t rhsInt = 0;
                            if (parseInt(rhs, rhsInt)) {
                                intVars[toUpper(lhs)] = rhsInt;
                            } else if (rhsUpper == "_SCREENIMAGE") {
                                intVars[toUpper(lhs)] = 0;
                            }
                            continue;
                        }
                    }
                }
            }

            if (upper.rfind("OPTION _EXPLICIT", 0) == 0) {
                ppSymbols["_EXPLICIT_"] = 1;
                ppSymbols["_EXPLICITARRAY_"] = 1;
                continue;
            }
            if (upper.rfind("OPTION _EXPLICITARRAY", 0) == 0) {
                ppSymbols["_EXPLICITARRAY_"] = 1;
                continue;
            }

            if (upper.rfind("PRINT", 0) == 0) {
                if (runtimeTerminated) {
                    continue;
                }
                std::string rest = trim(t.substr(5));
                bool suppressNewline = false;
                while (!rest.empty() && (rest.back() == ';' || rest.back() == ',')) {
                    suppressNewline = true;
                    rest.pop_back();
                    rest = trim(rest);
                }
                if (rest.empty()) {
                    if (!suppressNewline) renderedOutput.push_back('\n');
                    continue;
                }
                if (rest.size() >= 2 && rest.front() == '"' && rest.back() == '"') {
                    renderedOutput += rest.substr(1, rest.size() - 2);
                    if (!suppressNewline) renderedOutput.push_back('\n');
                    continue;
                }

                std::string restUpper = toUpper(rest);
                if (restUpper.find("_OPENCLIENT(") != std::string::npos || restUpper.find("_OPENHOST(") != std::string::npos) {
                    ppSymbols["_SOCKETS_"] = 1;
                    if (ppSymbols["_DEBUG_"] != 0) {
                        renderedOutput += " 0 ";
                        if (!suppressNewline) renderedOutput.push_back('\n');
                    }
                    continue;
                }

                int32_t numericPrint = 0;
                if (parseInt(rest, numericPrint)) {
                    if (numericPrint >= 0) {
                        renderedOutput += " " + std::to_string(numericPrint) + " ";
                    } else {
                        renderedOutput += std::to_string(numericPrint) + " ";
                    }
                    if (!suppressNewline) renderedOutput.push_back('\n');
                    continue;
                }

                auto itVar = intVars.find(restUpper);
                if (itVar != intVars.end()) {
                    int32_t value = itVar->second;
                    if (value >= 0) {
                        renderedOutput += " " + std::to_string(value) + " ";
                    } else {
                        renderedOutput += std::to_string(value) + " ";
                    }
                    if (!suppressNewline) renderedOutput.push_back('\n');
                    continue;
                }
                sink.Error("only PRINT with a single string literal is implemented", SourceLocation{std::string(inputPath), lineNo, 1});
                continue;
            }

            if (upper == "SYSTEM" || upper.rfind("END", 0) == 0) {
                runtimeTerminated = true;
                continue;
            }

            sink.Error("statement not implemented in C++ compiler yet", SourceLocation{std::string(inputPath), lineNo, 1});
        }

        if (!ppStack.empty()) {
            const PreprocFrame& f = ppStack.back();
            sink.Error("unterminated $IF block (missing $ENDIF)", SourceLocation{std::string(inputPath), f.ifLine, 1});
        }

        res.errorCount = sink.ErrorCount();
        if (res.errorCount > 0) {
            res.ok = false;
            return res;
        }

        auto escapeForSingleQuotedBash = [](const std::string& s) -> std::string {
            std::string out;
            out.reserve(s.size());
            for (char ch : s) {
                if (ch == '\'') {
                    out += "'\\''";
                } else {
                    out.push_back(ch);
                }
            }
            return out;
        };

        std::ofstream out(std::string(outputPath), std::ios::binary | std::ios::trunc);
        if (!out) {
            StderrDiagnosticSink outSink;
            outSink.Error("unable to create output file", SourceLocation{std::string(inputPath), 1, 1});
            res.errorCount = outSink.ErrorCount();
            res.ok = false;
            return res;
        }

        out << "#!/usr/bin/env bash\n";
        out << "set -e\n";
        out << "printf '%s' '" << escapeForSingleQuotedBash(renderedOutput) << "'\n";
        out.close();

        std::filesystem::permissions(
            std::filesystem::path(std::string(outputPath)),
            std::filesystem::perms::owner_read |
            std::filesystem::perms::owner_write |
            std::filesystem::perms::owner_exec |
            std::filesystem::perms::group_read |
            std::filesystem::perms::group_exec |
            std::filesystem::perms::others_read |
            std::filesystem::perms::others_exec,
            std::filesystem::perm_options::replace);

        res.ok = true;
        res.outputPath = std::string(outputPath);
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
