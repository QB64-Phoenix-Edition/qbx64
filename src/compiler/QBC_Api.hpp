#pragma once

#include "compiler.hpp"

#include <algorithm>
#include <cstring>
#include <memory>
#include <string>
#include <string_view>

namespace qbx64_api_detail {

inline std::unique_ptr<qbx64::Compiler>& CompilerInstance() {
    static std::unique_ptr<qbx64::Compiler> compiler;
    return compiler;
}

// Generate help text for a driver with optional extra options
inline std::string GenerateHelpText(const char* driverName, const char* extraOptions) {
    std::string help;
    help += "Usage: ";
    help += driverName;
    help += " [options] <source.bas>\n";
    help += "Options:\n";
    help += "  -?, -h, --help  Show help text\n";
    help += "  -v, --version   Show version information\n";
    help += "  -o <output>     Specify output executable name\n";
    help += "  -e              Enforce variable declaration (compilation-scoped)\n";
    help += "  -w              Show warnings\n";
    help += "  -q              Quiet mode\n";
    help += "  -m              Monochrome output (disable colorization)\n";
    help += "  -y              Format BASIC source instead of compiling (-o required)\n";
    help += "  -k              Syntax-check only\n";
    help += "  -z, -z0         Generate C++ only (no native link)\n";
    help += "  -z1             Compile and keep generated C++\n";
    help += "  -x, -c          Compile-only mode (default for qbc)\n";
    help += "  -f:<name>=<v>   Compiler/formatter setting\n";
    help += "\n";
    help += "Compiler/formatter settings (-f:<name>=<v>):\n";
    help += "  -f:DebugInfo=[true|false]           Embed C++ debug info (default: true)\n";
    help += "  -f:StripDebugSymbols=[true|false]   Strip C++ symbols (default: false)\n";
    help += "  -f:OptimizationLevel=[0|1|2|3]      Optimization level (default: none)\n";
    help += "  -f:OptimizeCppProgram=[true|false]  Enable high-level optimization (default: false)\n";
    help += "  -f:EnableLTO=[true|false]           Enable link-time optimization (default: false)\n";
    help += "  -f:ExtraCppFlags=[string]           Extra C++ compiler flags\n";
    help += "  -f:ExtraLinkerFlags=[string]        Extra linker flags\n";
    help += "  -f:OverrideCppCompiler=[name|path]  Override C++ compiler\n";
    help += "  -f:AutoIndentSize=[integer]         Formatter indent width (default: 4)\n";
    help += "  -f:AutoLayout=[true|false]          Formatter auto single-spacing (default: true)\n";
    help += "  -f:KeywordCapitals=[true|false]     Upper-case keywords (default: true)\n";
    help += "  -f:KeywordLowercase=[true|false]    Lower-case keywords (default: false)\n";

    if (extraOptions && std::strlen(extraOptions) > 0) {
        help += "\n";
        help += extraOptions;
    }

    return help;
}

} // namespace qbx64_api_detail

// ── Compiler Service API (CamelCase) ───────────────────────────────────────

inline int QBC_Initialize(void) {
    qbx64_api_detail::CompilerInstance() = std::make_unique<qbx64::Compiler>();
    return 0;
}

inline void QBC_Shutdown(void) {
    qbx64_api_detail::CompilerInstance().reset();
}

inline int QBC_GetHelpText(const char* driverName, const char* extraOptions,
                           char* outBuffer, int outBufferMax) {
    if (!driverName || !outBuffer || outBufferMax <= 0) return -1;

    std::string help = qbx64_api_detail::GenerateHelpText(driverName, extraOptions);
    int written = std::min(static_cast<int>(help.size()), outBufferMax - 1);
    std::memcpy(outBuffer, help.c_str(), static_cast<std::size_t>(written));
    outBuffer[written] = '\0';

    return written;
}

inline int QBC_CheckSyntax(const char* source, int sourceLen,
                           char* diagOut, int diagOutMax) {
    if (!source || sourceLen <= 0 || !diagOut || diagOutMax <= 0) return -1;
    if (!qbx64_api_detail::CompilerInstance()) return -1;

    std::string_view src(source, static_cast<std::size_t>(sourceLen));
    qbx64::SyntaxCheckResult res = qbx64_api_detail::CompilerInstance()->CheckSyntax(src, "<ide>");

    const std::string& json = res.json;
    int written = std::min(static_cast<int>(json.size()), diagOutMax - 1);
    std::memcpy(diagOut, json.c_str(), static_cast<std::size_t>(written));
    diagOut[written] = '\0';

    return res.ok ? 0 : static_cast<int>(res.diagnostics.size());
}

inline int QBC_Format(const char* source, int sourceLen,
                      char* outText, int outMax) {
    if (!source || sourceLen <= 0 || !outText || outMax <= 0) return -1;
    if (!qbx64_api_detail::CompilerInstance()) return -1;

    std::string_view src(source, static_cast<std::size_t>(sourceLen));
    qbx64::FormatResult res = qbx64_api_detail::CompilerInstance()->FormatSource(src, "<ide>");
    if (!res.ok) return -1;

    int written = std::min(static_cast<int>(res.formatted.size()), outMax - 1);
    std::memcpy(outText, res.formatted.c_str(), static_cast<std::size_t>(written));
    outText[written] = '\0';
    return written;
}

inline int QBC_CompileFileEx(const char* inputPath, int inputPathLen,
                             const char* outputPath, int outputPathLen,
                             char* errOut, int errOutMax);

inline int QBC_CompileFile(const char* inputPath, const char* outputPath,
                           char* errOut, int errOutMax) {
    if (!inputPath || !outputPath) return -1;
    return QBC_CompileFileEx(inputPath, static_cast<int>(std::strlen(inputPath)),
                             outputPath, static_cast<int>(std::strlen(outputPath)),
                             errOut, errOutMax);
}

inline int QBC_CompileFileEx(const char* inputPath, int inputPathLen,
                             const char* outputPath, int outputPathLen,
                             char* errOut, int errOutMax) {
    if (!inputPath || !outputPath || inputPathLen <= 0 || outputPathLen <= 0) return -1;
    if (!qbx64_api_detail::CompilerInstance()) return -1;

    std::string inPath(inputPath, static_cast<std::size_t>(inputPathLen));
    std::string outPath(outputPath, static_cast<std::size_t>(outputPathLen));

    // QB64 strings can carry padding/embedded NUL; keep only real C text prefix.
    std::size_t nulPos = inPath.find('\0');
    if (nulPos != std::string::npos) inPath.resize(nulPos);
    nulPos = outPath.find('\0');
    if (nulPos != std::string::npos) outPath.resize(nulPos);

    qbx64::CompileResult res = qbx64_api_detail::CompilerInstance()->CompileFile(inPath, outPath);
    if (res.ok) {
        std::string nativeErr;
        int nativeRc = qbx64_api_detail::CompilerInstance()->CompileGeneratedCpp(res.cppPath, outPath, &nativeErr);
        if (nativeRc != 0) {
            res.ok = false;
            res.errorCount = nativeRc;
            if (errOut && errOutMax > 0) {
                int written = std::min(static_cast<int>(nativeErr.size()), errOutMax - 1);
                std::memcpy(errOut, nativeErr.c_str(), static_cast<std::size_t>(written));
                errOut[written] = '\0';
            }
            return res.errorCount;
        }
    }
    if (!res.ok && errOut && errOutMax > 0) {
        const char* msg = "compilation failed";
        int written = std::min(static_cast<int>(std::strlen(msg)), errOutMax - 1);
        std::memcpy(errOut, msg, static_cast<std::size_t>(written));
        errOut[written] = '\0';
    }

    return res.ok ? 0 : res.errorCount;
}

inline int QBC_Complete(const char* source, int sourceLen,
                        int lineNo, int colNo,
                        char* outText, int outMax) {
    if (!source || sourceLen <= 0 || !outText || outMax <= 0) return -1;
    if (!qbx64_api_detail::CompilerInstance()) return -1;

    std::string_view src(source, static_cast<std::size_t>(sourceLen));
    qbx64::CompletionResult res = qbx64_api_detail::CompilerInstance()->Complete(src, "<ide>", lineNo, colNo);

    std::string json = "[";
    for (std::size_t i = 0; i < res.items.size(); ++i) {
        const qbx64::CompletionResult::Item& item = res.items[i];
        if (i > 0) json += ',';
        json += "{\"label\":\"" + item.label + "\",";
        json += "\"detail\":\"" + item.detail + "\",";
        json += "\"kind\":\"" + item.kind + "\"}";
    }
    json += "]";

    int written = std::min(static_cast<int>(json.size()), outMax - 1);
    std::memcpy(outText, json.c_str(), static_cast<std::size_t>(written));
    outText[written] = '\0';
    return static_cast<int>(res.items.size());
}

inline int QBC_Hover(const char* source, int sourceLen,
                     int lineNo, int colNo,
                     char* outText, int outMax) {
    if (!source || sourceLen <= 0 || !outText || outMax <= 0) return -1;
    if (!qbx64_api_detail::CompilerInstance()) return -1;

    std::string_view src(source, static_cast<std::size_t>(sourceLen));
    qbx64::HoverResult res = qbx64_api_detail::CompilerInstance()->Hover(src, "<ide>", lineNo, colNo);

    int written = std::min(static_cast<int>(res.text.size()), outMax - 1);
    std::memcpy(outText, res.text.c_str(), static_cast<std::size_t>(written));
    outText[written] = '\0';
    return written;
}

// ── Backward compatibility aliases (deprecated) ──────────────────────────────

inline int qbx64_init(void) { return QBC_Initialize(); }
inline void qbx64_shutdown(void) { QBC_Shutdown(); }
inline int qbx64_check_syntax(const char* source, int sourceLen,
                              char* diagOut, int diagOutMax) {
    return QBC_CheckSyntax(source, sourceLen, diagOut, diagOutMax);
}
inline int qbx64_format(const char* source, int sourceLen,
                        char* outText, int outMax) {
    return QBC_Format(source, sourceLen, outText, outMax);
}
inline int qbx64_compile_file(const char* inputPath, const char* outputPath,
                              char* errOut, int errOutMax) {
    return QBC_CompileFile(inputPath, outputPath, errOut, errOutMax);
}
inline int qbx64_compile_file_ex(const char* inputPath, int inputPathLen,
                                 const char* outputPath, int outputPathLen,
                                 char* errOut, int errOutMax) {
    return QBC_CompileFileEx(inputPath, inputPathLen, outputPath, outputPathLen, errOut, errOutMax);
}
inline int qbx64_complete(const char* source, int sourceLen,
                          int lineNo, int colNo,
                          char* outText, int outMax) {
    return QBC_Complete(source, sourceLen, lineNo, colNo, outText, outMax);
}
inline int qbx64_hover(const char* source, int sourceLen,
                       int lineNo, int colNo,
                       char* outText, int outMax) {
    return QBC_Hover(source, sourceLen, lineNo, colNo, outText, outMax);
}
