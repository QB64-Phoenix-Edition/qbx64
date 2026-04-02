#pragma once

#include "compiler.hpp"
#include "version.hpp"

#include <algorithm>
#include <cstring>
#include <memory>
#include <string>
#include <string_view>

namespace QBCAPIDetail {
    static inline std::unique_ptr<qbx64::Compiler> &CompilerInstance() {
        static std::unique_ptr<qbx64::Compiler> compiler;
        return compiler;
    }

    // Generate help text for a driver with optional extra options
    static inline std::string GenerateHelpText(const char *driverName, const char *extraOptions) {
        std::string help;
        help += "Usage: ";
        help += driverName;
        help += " [options] <source.bas>\n";
        help += "Options:\n";
        help += "  -?, -h, --help  Show help text\n";
        help += "  -v, --version   Show version information\n";
        if (extraOptions && std::strlen(extraOptions) > 0) {
            help += extraOptions;
            help += "\n";
        }
        help += "  -x, -c          Compile-only mode (default for qbc)\n";
        help += "  -o <output>     Specify output executable name\n";
        help += "  -e              Enforce variable declaration (compilation-scoped)\n";
        help += "  -w              Show warnings\n";
        help += "  -q              Quiet mode\n";
        help += "  -m              Monochrome output (disable colorization)\n";
        help += "  -y              Format BASIC source instead of compiling (-o required)\n";
        help += "  -k              Syntax-check only\n";
        help += "  -z, -z0         Generate C++ only (no native link)\n";
        help += "  -z1             Compile and keep generated C++\n";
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

        return help;
    }
} // namespace QBCAPIDetail

int QBC_Initialize(void) {
    QBCAPIDetail::CompilerInstance() = std::make_unique<qbx64::Compiler>();
    return 0;
}

void QBC_Shutdown(void) {
    QBCAPIDetail::CompilerInstance().reset();
}

int QBC_GetHelpText(const char *driverName, const char *extraOptions, char *outBuffer, int outBufferMax) {
    if (!driverName)
        return -1;

    std::string help = QBCAPIDetail::GenerateHelpText(driverName, extraOptions);
    int needed = static_cast<int>(help.size());

    // Return needed character count (excluding NUL) when caller is probing.
    if (outBuffer == nullptr || outBufferMax == 0)
        return needed;

    int written = std::min(needed, outBufferMax - 1);
    std::memcpy(outBuffer, help.c_str(), static_cast<std::size_t>(written));
    outBuffer[written] = '\0';
    return written;
}

int QBC_GetVersion(char *outBuffer, int outBufferMax, int *majorOut, int *minorOut, int *revisionOut) {
    if (majorOut)
        *majorOut = qbx64::VersionMajor;
    if (minorOut)
        *minorOut = qbx64::VersionMinor;
    if (revisionOut)
        *revisionOut = qbx64::VersionRevision;

    int needed = static_cast<int>(std::strlen(qbx64::VersionString));
    if (outBuffer == nullptr || outBufferMax == 0)
        return needed;

    int written = std::min(needed, outBufferMax - 1);
    std::memcpy(outBuffer, qbx64::VersionString, static_cast<std::size_t>(written));
    outBuffer[written] = '\0';
    return written;
}

int QBC_CheckSyntax(const char *source, int sourceLen, char *diagOut, int diagOutMax) {
    if (!source || sourceLen <= 0 || !diagOut || diagOutMax <= 0)
        return -1;
    if (!QBCAPIDetail::CompilerInstance())
        return -1;

    std::string_view src(source, static_cast<std::size_t>(sourceLen));
    qbx64::SyntaxCheckResult res = QBCAPIDetail::CompilerInstance()->CheckSyntax(src, "<ide>");

    const std::string &json = res.json;
    int written = std::min(static_cast<int>(json.size()), diagOutMax - 1);
    std::memcpy(diagOut, json.c_str(), static_cast<std::size_t>(written));
    diagOut[written] = '\0';

    return res.ok ? 0 : static_cast<int>(res.diagnostics.size());
}

int QBC_Format(const char *source, int sourceLen, char *outText, int outMax) {
    if (!source || sourceLen <= 0 || !outText || outMax <= 0)
        return -1;
    if (!QBCAPIDetail::CompilerInstance())
        return -1;

    std::string_view src(source, static_cast<std::size_t>(sourceLen));
    qbx64::FormatResult res = QBCAPIDetail::CompilerInstance()->FormatSource(src, "<ide>");
    if (!res.ok)
        return -1;

    int written = std::min(static_cast<int>(res.formatted.size()), outMax - 1);
    std::memcpy(outText, res.formatted.c_str(), static_cast<std::size_t>(written));
    outText[written] = '\0';
    return written;
}

int QBC_CompileFileEx(const char *inputPath, int inputPathLen, const char *outputPath, int outputPathLen, char *errOut, int errOutMax) {
    if (!inputPath || !outputPath || inputPathLen <= 0 || outputPathLen <= 0)
        return -1;
    if (!QBCAPIDetail::CompilerInstance())
        return -1;

    std::string inPath(inputPath, static_cast<std::size_t>(inputPathLen));
    std::string outPath(outputPath, static_cast<std::size_t>(outputPathLen));

    // QB64 strings can carry padding/embedded NUL; keep only real C text prefix.
    std::size_t nulPos = inPath.find('\0');
    if (nulPos != std::string::npos)
        inPath.resize(nulPos);
    nulPos = outPath.find('\0');
    if (nulPos != std::string::npos)
        outPath.resize(nulPos);

    qbx64::CompileResult res = QBCAPIDetail::CompilerInstance()->CompileFile(inPath, outPath);
    if (res.ok) {
        std::string nativeErr;
        int nativeRc = QBCAPIDetail::CompilerInstance()->CompileGeneratedCpp(res.cppPath, outPath, &nativeErr);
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
        const char *msg = "compilation failed";
        int written = std::min(static_cast<int>(std::strlen(msg)), errOutMax - 1);
        std::memcpy(errOut, msg, static_cast<std::size_t>(written));
        errOut[written] = '\0';
    }

    return res.ok ? 0 : res.errorCount;
}

int QBC_CompileFile(const char *inputPath, const char *outputPath, char *errOut, int errOutMax) {
    if (!inputPath || !outputPath)
        return -1;
    return QBC_CompileFileEx(inputPath, static_cast<int>(std::strlen(inputPath)), outputPath, static_cast<int>(std::strlen(outputPath)), errOut, errOutMax);
}

int QBC_Complete(const char *source, int sourceLen, int lineNo, int colNo, char *outText, int outMax) {
    if (!source || sourceLen <= 0 || !outText || outMax <= 0)
        return -1;
    if (!QBCAPIDetail::CompilerInstance())
        return -1;

    std::string_view src(source, static_cast<std::size_t>(sourceLen));
    qbx64::CompletionResult res = QBCAPIDetail::CompilerInstance()->Complete(src, "<ide>", lineNo, colNo);

    std::string json = "[";
    for (std::size_t i = 0; i < res.items.size(); ++i) {
        const qbx64::CompletionResult::Item &item = res.items[i];
        if (i > 0)
            json += ',';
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

int QBC_Hover(const char *source, int sourceLen, int lineNo, int colNo, char *outText, int outMax) {
    if (!source || sourceLen <= 0 || !outText || outMax <= 0)
        return -1;
    if (!QBCAPIDetail::CompilerInstance())
        return -1;

    std::string_view src(source, static_cast<std::size_t>(sourceLen));
    qbx64::HoverResult res = QBCAPIDetail::CompilerInstance()->Hover(src, "<ide>", lineNo, colNo);

    int written = std::min(static_cast<int>(res.text.size()), outMax - 1);
    std::memcpy(outText, res.text.c_str(), static_cast<std::size_t>(written));
    outText[written] = '\0';
    return written;
}
