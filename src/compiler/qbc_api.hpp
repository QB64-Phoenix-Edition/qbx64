// QBX64 Compiler
// Copyright (c) 2026 Samuel Gomes

#pragma once

#include "compiler.hpp"
#include "lexer.hpp"
#include "version.hpp"
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <string_view>

namespace QBC {
    static inline std::unique_ptr<QBC::Compiler> &CompilerInstance() {
        static std::unique_ptr<QBC::Compiler> compiler;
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
} // namespace QBC

int QBC_Initialize(void) {
    QBC::CompilerInstance() = std::make_unique<QBC::Compiler>();
    return 0;
}

void QBC_Shutdown(void) {
    QBC::CompilerInstance().reset();
}

int QBC_GetHelpText(const char *driverName, const char *extraOptions, char *outBuffer, int outBufferMax) {
    if (!driverName)
        return -1;

    std::string help = QBC::GenerateHelpText(driverName, extraOptions);
    int needed = static_cast<int>(help.size());

    // Return needed character count (excluding NUL) when caller is probing.
    if (outBuffer == nullptr || outBufferMax == 0)
        return needed;

    int written = std::min(needed, static_cast<int>(outBufferMax) - 1);
    std::memcpy(outBuffer, help.c_str(), static_cast<std::size_t>(written));
    outBuffer[written] = '\0';
    return written;
}

int QBC_IsKeyword(const char *word, int wordLen) {
    if (!word || wordLen <= 0) {
        return 0;
    }

    std::string text(word, static_cast<std::size_t>(wordLen));
    std::size_t nulPos = text.find('\0');
    if (nulPos != std::string::npos) {
        text.resize(nulPos);
    }

    return static_cast<int>(QBC::Lexer::ClassifyWord(text));
}

int32_t QBC_GetVersion(char *outBuffer, uint32_t outBufferMax, uint32_t *majorOut, uint32_t *minorOut, uint32_t *revisionOut) {
    if (majorOut)
        *majorOut = QBC::VersionMajor;

    if (minorOut)
        *minorOut = QBC::VersionMinor;

    if (revisionOut)
        *revisionOut = QBC::VersionRevision;

    auto needed = static_cast<int32_t>(std::strlen(QBC::VersionString));
    if (outBuffer == nullptr || outBufferMax == 0)
        return needed;

    auto written = std::min(needed, static_cast<int32_t>(outBufferMax - 1));
    std::memcpy(outBuffer, QBC::VersionString, static_cast<std::size_t>(written));
    outBuffer[written] = '\0';
    return written;
}

int QBC_CheckSyntax(const char *source, int sourceLen, char *diagOut, int diagOutMax) {
    if (!source || sourceLen <= 0 || !diagOut || diagOutMax <= 0)
        return -1;
    if (!QBC::CompilerInstance())
        return -1;

    std::string_view src(source, static_cast<std::size_t>(sourceLen));
    QBC::SyntaxCheckResult res = QBC::CompilerInstance()->CheckSyntax(src, "<ide>");

    const std::string &json = res.json;
    int written = std::min(static_cast<int>(json.size()), diagOutMax - 1);
    std::memcpy(diagOut, json.c_str(), static_cast<std::size_t>(written));
    diagOut[written] = '\0';

    return res.ok ? 0 : static_cast<int>(res.diagnostics.size());
}

int QBC_Format(const char *source, int sourceLen, char *outText, int outMax) {
    if (!source || sourceLen <= 0 || !outText || outMax <= 0)
        return -1;
    if (!QBC::CompilerInstance())
        return -1;

    std::string_view src(source, static_cast<std::size_t>(sourceLen));
    QBC::FormatResult res = QBC::CompilerInstance()->FormatSource(src, "<ide>");
    if (!res.ok)
        return -1;

    int written = std::min(static_cast<int>(res.formatted.size()), outMax - 1);
    std::memcpy(outText, res.formatted.c_str(), static_cast<std::size_t>(written));
    outText[written] = '\0';
    return written;
}

int QBC_ShouldFormat(const char *source, int sourceLen) {
    if (!source || sourceLen < 0)
        return -1;
    if (!QBC::CompilerInstance())
        return -1;

    std::string_view src(source, static_cast<std::size_t>(sourceLen));
    return QBC::CompilerInstance()->ShouldFormat(src, "<ide>") ? 1 : 0;
}

int QBC_CompileFileEx(const char *inputPath, int inputPathLen, const char *outputPath, int outputPathLen, char *errOut, int errOutMax) {
    if (!inputPath || !outputPath || inputPathLen <= 0 || outputPathLen <= 0)
        return -1;
    if (!QBC::CompilerInstance())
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

    QBC::CompileResult res = QBC::CompilerInstance()->CompileFile(inPath, outPath);
    if (res.ok) {
        std::string nativeErr;
        int nativeRc = QBC::CompilerInstance()->CompileGeneratedCpp(res.cppPath, outPath, res.metadata, &nativeErr);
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

int QBC_ReadSourceFileEx(const char *inputPath, int inputPathLen, char *outText, int outMax, int *formatOut, char *errOut, int errOutMax) {
    if (!inputPath || inputPathLen <= 0)
        return -1;

    std::string path(inputPath, static_cast<std::size_t>(inputPathLen));
    std::size_t nulPos = path.find('\0');
    if (nulPos != std::string::npos)
        path.resize(nulPos);

    QBC::SourceReader reader;
    QBC::SourceReadResult res = reader.ReadFile(path);
    if (!res.ok) {
        if (formatOut) {
            *formatOut = static_cast<int>(res.format);
        }
        if (errOut && errOutMax > 0) {
            const std::string &msg = res.error.empty() ? std::string("unable to read source") : res.error;
            int errWritten = std::min(static_cast<int>(msg.size()), errOutMax - 1);
            std::memcpy(errOut, msg.c_str(), static_cast<std::size_t>(errWritten));
            errOut[errWritten] = '\0';
        }
        return -1;
    }

    if (formatOut) {
        *formatOut = static_cast<int>(res.format);
    }

    int needed = static_cast<int>(res.text.size());
    if (!outText || outMax <= 0) {
        return needed;
    }

    int written = std::min(needed, outMax - 1);
    std::memcpy(outText, res.text.c_str(), static_cast<std::size_t>(written));
    outText[written] = '\0';
    return written;
}

int QBC_ReadSourceFile(const char *inputPath, char *outText, int outMax, int *formatOut, char *errOut, int errOutMax) {
    if (!inputPath)
        return -1;
    return QBC_ReadSourceFileEx(inputPath, static_cast<int>(std::strlen(inputPath)), outText, outMax, formatOut, errOut, errOutMax);
}

int QBC_Complete(const char *source, int sourceLen, int lineNo, int colNo, char *outText, int outMax) {
    if (!source || sourceLen <= 0 || !outText || outMax <= 0)
        return -1;
    if (!QBC::CompilerInstance())
        return -1;

    std::string_view src(source, static_cast<std::size_t>(sourceLen));
    QBC::CompletionResult res = QBC::CompilerInstance()->Complete(src, "<ide>", lineNo, colNo);

    std::string json = "[";
    for (std::size_t i = 0; i < res.items.size(); ++i) {
        const QBC::CompletionResult::Item &item = res.items[i];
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
    if (!QBC::CompilerInstance())
        return -1;

    std::string_view src(source, static_cast<std::size_t>(sourceLen));
    QBC::HoverResult res = QBC::CompilerInstance()->Hover(src, "<ide>", lineNo, colNo);

    int written = std::min(static_cast<int>(res.text.size()), outMax - 1);
    std::memcpy(outText, res.text.c_str(), static_cast<std::size_t>(written));
    outText[written] = '\0';
    return written;
}
