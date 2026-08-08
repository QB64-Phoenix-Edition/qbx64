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
#include <vector>

namespace QBC {
    static inline std::unique_ptr<Compiler> &CompilerInstance() {
        static std::unique_ptr<Compiler> compiler;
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

    // Internal C++ API used by the qbc driver and the DECLARE LIBRARY bridge.
    inline int ApiInitialize(void) {
        CompilerInstance() = std::make_unique<Compiler>();
        return 0;
    }

    inline void ApiShutdown(void) {
        CompilerInstance().reset();
    }

    inline int ApiGetHelpText(const char *driverName, const char *extraOptions, char *outBuffer, int outBufferMax) {
        if (!driverName)
            return -1;

        std::string help = GenerateHelpText(driverName, extraOptions);
        int needed = static_cast<int>(help.size());

        // Return needed character count (excluding NUL) when caller is probing.
        if (outBuffer == nullptr || outBufferMax == 0)
            return needed;

        int written = std::min(needed, static_cast<int>(outBufferMax) - 1);
        std::memcpy(outBuffer, help.c_str(), static_cast<std::size_t>(written));
        outBuffer[written] = '\0';
        return written;
    }

    inline int ApiIsKeyword(const char *word, int wordLen) {
        if (!word || wordLen <= 0) {
            return 0;
        }

        std::string text(word, static_cast<std::size_t>(wordLen));
        std::size_t nulPos = text.find('\0');
        if (nulPos != std::string::npos) {
            text.resize(nulPos);
        }

        return static_cast<int>(Lexer::ClassifyWord(text));
    }

    inline int32_t ApiGetVersion(char *outBuffer, uint32_t outBufferMax, uint32_t *majorOut, uint32_t *minorOut, uint32_t *revisionOut) {
        if (majorOut)
            *majorOut = VersionMajor;

        if (minorOut)
            *minorOut = VersionMinor;

        if (revisionOut)
            *revisionOut = VersionRevision;

        auto needed = static_cast<int32_t>(std::strlen(VersionString));
        if (outBuffer == nullptr || outBufferMax == 0)
            return needed;

        auto written = std::min(needed, static_cast<int32_t>(outBufferMax - 1));
        std::memcpy(outBuffer, VersionString, static_cast<std::size_t>(written));
        outBuffer[written] = '\0';
        return written;
    }

    inline int ApiCheckSyntax(const char *source, int sourceLen, char *diagOut, int diagOutMax) {
        if (!source || sourceLen <= 0 || !diagOut || diagOutMax <= 0)
            return -1;
        if (!CompilerInstance())
            return -1;

        std::string_view src(source, static_cast<std::size_t>(sourceLen));
        SyntaxCheckResult res = CompilerInstance()->CheckSyntax(src, "<ide>");

        const std::string &json = res.json;
        int written = std::min(static_cast<int>(json.size()), diagOutMax - 1);
        std::memcpy(diagOut, json.c_str(), static_cast<std::size_t>(written));
        diagOut[written] = '\0';

        return res.ok ? 0 : static_cast<int>(res.diagnostics.size());
    }

    inline int ApiFormat(const char *source, int sourceLen, char *outText, int outMax) {
        if (!source || sourceLen <= 0 || !outText || outMax <= 0)
            return -1;
        if (!CompilerInstance())
            return -1;

        std::string_view src(source, static_cast<std::size_t>(sourceLen));
        FormatResult res = CompilerInstance()->FormatSource(src, "<ide>");
        if (!res.ok)
            return -1;

        int written = std::min(static_cast<int>(res.formatted.size()), outMax - 1);
        std::memcpy(outText, res.formatted.c_str(), static_cast<std::size_t>(written));
        outText[written] = '\0';
        return written;
    }

    inline int ApiShouldFormat(const char *source, int sourceLen) {
        if (!source || sourceLen < 0)
            return -1;
        if (!CompilerInstance())
            return -1;

        std::string_view src(source, static_cast<std::size_t>(sourceLen));
        return CompilerInstance()->ShouldFormat(src, "<ide>") ? 1 : 0;
    }

    inline int ApiCompileFileEx(const char *inputPath, int inputPathLen, const char *outputPath, int outputPathLen, char *errOut, int errOutMax) {
        if (!inputPath || !outputPath || inputPathLen <= 0 || outputPathLen <= 0)
            return -1;
        if (!CompilerInstance())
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

        CompileResult res = CompilerInstance()->CompileFile(inPath, outPath);
        if (res.ok) {
            std::string nativeErr;
            int nativeRc = CompilerInstance()->CompileGeneratedCpp(res.cppPath, outPath, res.metadata, &nativeErr, res.extraLinkerFlags);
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

    inline int ApiCompileFile(const char *inputPath, const char *outputPath, char *errOut, int errOutMax) {
        if (!inputPath || !outputPath)
            return -1;
        return ApiCompileFileEx(inputPath, static_cast<int>(std::strlen(inputPath)), outputPath, static_cast<int>(std::strlen(outputPath)), errOut, errOutMax);
    }

    inline int ApiReadSourceFileEx(const char *inputPath, int inputPathLen, char *outText, int outMax, int *formatOut, char *errOut, int errOutMax) {
        if (!inputPath || inputPathLen <= 0)
            return -1;

        std::string path(inputPath, static_cast<std::size_t>(inputPathLen));
        std::size_t nulPos = path.find('\0');
        if (nulPos != std::string::npos)
            path.resize(nulPos);

        SourceReader reader;
        SourceReadResult res = reader.ReadFile(path);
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

    inline int ApiReadSourceFile(const char *inputPath, char *outText, int outMax, int *formatOut, char *errOut, int errOutMax) {
        if (!inputPath)
            return -1;
        return ApiReadSourceFileEx(inputPath, static_cast<int>(std::strlen(inputPath)), outText, outMax, formatOut, errOut, errOutMax);
    }

    inline int ApiComplete(const char *source, int sourceLen, int lineNo, int colNo, char *outText, int outMax) {
        if (!source || sourceLen <= 0 || !outText || outMax <= 0)
            return -1;
        if (!CompilerInstance())
            return -1;

        std::string_view src(source, static_cast<std::size_t>(sourceLen));
        CompletionResult res = CompilerInstance()->Complete(src, "<ide>", lineNo, colNo);

        std::string json = "[";
        for (std::size_t i = 0; i < res.items.size(); ++i) {
            const CompletionResult::Item &item = res.items[i];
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

    inline int ApiHover(const char *source, int sourceLen, int lineNo, int colNo, char *outText, int outMax) {
        if (!source || sourceLen <= 0 || !outText || outMax <= 0)
            return -1;
        if (!CompilerInstance())
            return -1;

        std::string_view src(source, static_cast<std::size_t>(sourceLen));
        HoverResult res = CompilerInstance()->Hover(src, "<ide>", lineNo, colNo);

        int written = std::min(static_cast<int>(res.text.size()), outMax - 1);
        std::memcpy(outText, res.text.c_str(), static_cast<std::size_t>(written));
        outText[written] = '\0';
        return written;
    }

    // Helpers for the DECLARE LIBRARY wrappers below.
    namespace {
        inline int ClampedLength(const QBX::DString &s, int32_t requested) {
            if (requested <= 0) {
                return 0;
            }
            int64_t available = s.Length();
            if (available < requested) {
                requested = static_cast<int32_t>(available);
            }
            return static_cast<int>(requested);
        }

        inline void AssignFromBuffer(QBX::DString &out, const std::vector<char> &buf) {
            out = QBX::DString(buf.data());
        }
    } // namespace

    // Public DECLARE LIBRARY API. These are inlined here so the entire compiler
    // can be embedded into the IDE simply by including this header.
    inline int32_t Initialize(void) {
        return static_cast<int32_t>(ApiInitialize());
    }

    inline void Shutdown(void) {
        ApiShutdown();
    }

    inline int32_t GetVersion(QBX::DString &outBuffer, uint32_t outBufferMax, uint32_t &majorOut, uint32_t &minorOut, uint32_t &revisionOut) {
        std::vector<char> buf(static_cast<std::size_t>(outBufferMax), '\0');
        int32_t rc = ApiGetVersion(buf.data(), outBufferMax, &majorOut, &minorOut, &revisionOut);
        AssignFromBuffer(outBuffer, buf);
        return rc;
    }

    inline int32_t GetHelpText(QBX::DString &driverName, QBX::DString &extraOptions, QBX::DString &outBuffer, int32_t outBufferMax) {
        std::vector<char> buf(static_cast<std::size_t>(outBufferMax), '\0');
        int32_t rc = ApiGetHelpText(driverName.Data(), extraOptions.Data(), buf.data(), outBufferMax);
        AssignFromBuffer(outBuffer, buf);
        return rc;
    }

    inline int32_t IsKeyword(QBX::DString &word, int32_t wordLen) {
        return static_cast<int32_t>(ApiIsKeyword(word.Data(), ClampedLength(word, wordLen)));
    }

    inline int32_t CheckSyntax(QBX::DString &source, int32_t sourceLen, QBX::DString &diagOut, int32_t diagOutMax) {
        std::vector<char> buf(static_cast<std::size_t>(diagOutMax), '\0');
        int32_t rc = ApiCheckSyntax(source.Data(), ClampedLength(source, sourceLen), buf.data(), diagOutMax);
        AssignFromBuffer(diagOut, buf);
        return rc;
    }

    inline int32_t Format(QBX::DString &source, int32_t sourceLen, QBX::DString &outText, int32_t outMax) {
        std::vector<char> buf(static_cast<std::size_t>(outMax), '\0');
        int32_t rc = ApiFormat(source.Data(), ClampedLength(source, sourceLen), buf.data(), outMax);
        AssignFromBuffer(outText, buf);
        return rc;
    }

    inline int32_t ShouldFormat(QBX::DString &source, int32_t sourceLen) {
        return static_cast<int32_t>(ApiShouldFormat(source.Data(), ClampedLength(source, sourceLen)));
    }

    inline int32_t CompileFile(QBX::DString &inputPath, QBX::DString &outputPath, QBX::DString &errOut, int32_t errOutMax) {
        std::vector<char> errBuf(static_cast<std::size_t>(errOutMax), '\0');
        int32_t rc = ApiCompileFile(inputPath.Data(), outputPath.Data(), errBuf.data(), errOutMax);
        AssignFromBuffer(errOut, errBuf);
        return rc;
    }

    inline int32_t CompileFileEx(QBX::DString &inputPath, int32_t inputPathLen, QBX::DString &outputPath, int32_t outputPathLen, QBX::DString &errOut,
                                 int32_t errOutMax) {
        std::vector<char> errBuf(static_cast<std::size_t>(errOutMax), '\0');
        int32_t rc = ApiCompileFileEx(inputPath.Data(), ClampedLength(inputPath, inputPathLen), outputPath.Data(), ClampedLength(outputPath, outputPathLen),
                                      errBuf.data(), errOutMax);
        AssignFromBuffer(errOut, errBuf);
        return rc;
    }

    inline int32_t ReadSourceFile(QBX::DString &inputPath, QBX::DString &outText, int32_t outMax, int32_t &formatOut, QBX::DString &errOut, int32_t errOutMax) {
        std::vector<char> outBuf(static_cast<std::size_t>(outMax), '\0');
        std::vector<char> errBuf(static_cast<std::size_t>(errOutMax), '\0');
        int32_t rc = ApiReadSourceFile(inputPath.Data(), outBuf.data(), outMax, &formatOut, errBuf.data(), errOutMax);
        AssignFromBuffer(outText, outBuf);
        AssignFromBuffer(errOut, errBuf);
        return rc;
    }

    inline int32_t ReadSourceFileEx(QBX::DString &inputPath, int32_t inputPathLen, QBX::DString &outText, int32_t outMax, int32_t &formatOut,
                                    QBX::DString &errOut, int32_t errOutMax) {
        std::vector<char> outBuf(static_cast<std::size_t>(outMax), '\0');
        std::vector<char> errBuf(static_cast<std::size_t>(errOutMax), '\0');
        int32_t rc = ApiReadSourceFileEx(inputPath.Data(), ClampedLength(inputPath, inputPathLen), outBuf.data(), outMax, &formatOut, errBuf.data(), errOutMax);
        AssignFromBuffer(outText, outBuf);
        AssignFromBuffer(errOut, errBuf);
        return rc;
    }

    inline int32_t Complete(QBX::DString &source, int32_t sourceLen, int32_t lineNo, int32_t colNo, QBX::DString &outText, int32_t outMax) {
        std::vector<char> buf(static_cast<std::size_t>(outMax), '\0');
        int32_t rc = ApiComplete(source.Data(), ClampedLength(source, sourceLen), lineNo, colNo, buf.data(), outMax);
        AssignFromBuffer(outText, buf);
        return rc;
    }

    inline int32_t Hover(QBX::DString &source, int32_t sourceLen, int32_t lineNo, int32_t colNo, QBX::DString &outText, int32_t outMax) {
        std::vector<char> buf(static_cast<std::size_t>(outMax), '\0');
        int32_t rc = ApiHover(source.Data(), ClampedLength(source, sourceLen), lineNo, colNo, buf.data(), outMax);
        AssignFromBuffer(outText, buf);
        return rc;
    }

    // QB64-PE compatible overloads that work with its generated char*/int call
    // convention for STRING parameters. These are used when qbx64.bas is
    // compiled with QB64-PE instead of qbc; qbc continues to use the DString
    // overloads above.
    inline int32_t GetVersion(char *outBuffer, uint32_t outBufferMax, uint32_t *majorOut, uint32_t *minorOut, uint32_t *revisionOut) {
        return ApiGetVersion(outBuffer, outBufferMax, majorOut, minorOut, revisionOut);
    }

    inline int32_t GetHelpText(char *driverName, char *extraOptions, char *outBuffer, int32_t outBufferMax) {
        return static_cast<int32_t>(ApiGetHelpText(driverName, extraOptions, outBuffer, outBufferMax));
    }

    inline int32_t IsKeyword(char *word, int32_t wordLen) {
        return static_cast<int32_t>(ApiIsKeyword(word, wordLen));
    }

    inline int32_t CheckSyntax(char *source, int32_t sourceLen, char *diagOut, int32_t diagOutMax) {
        return static_cast<int32_t>(ApiCheckSyntax(source, sourceLen, diagOut, diagOutMax));
    }

    inline int32_t Format(char *source, int32_t sourceLen, char *outText, int32_t outMax) {
        return static_cast<int32_t>(ApiFormat(source, sourceLen, outText, outMax));
    }

    inline int32_t ShouldFormat(char *source, int32_t sourceLen) {
        return static_cast<int32_t>(ApiShouldFormat(source, sourceLen));
    }

    inline int32_t CompileFile(char *inputPath, char *outputPath, char *errOut, int32_t errOutMax) {
        return static_cast<int32_t>(ApiCompileFile(inputPath, outputPath, errOut, errOutMax));
    }

    inline int32_t CompileFileEx(char *inputPath, int32_t inputPathLen, char *outputPath, int32_t outputPathLen, char *errOut, int32_t errOutMax) {
        return static_cast<int32_t>(ApiCompileFileEx(inputPath, inputPathLen, outputPath, outputPathLen, errOut, errOutMax));
    }

    inline int32_t ReadSourceFile(char *inputPath, char *outText, int32_t outMax, int32_t *formatOut, char *errOut, int32_t errOutMax) {
        return static_cast<int32_t>(ApiReadSourceFile(inputPath, outText, outMax, formatOut, errOut, errOutMax));
    }

    inline int32_t ReadSourceFileEx(char *inputPath, int32_t inputPathLen, char *outText, int32_t outMax, int32_t *formatOut, char *errOut, int32_t errOutMax) {
        return static_cast<int32_t>(ApiReadSourceFileEx(inputPath, inputPathLen, outText, outMax, formatOut, errOut, errOutMax));
    }

    inline int32_t Complete(char *source, int32_t sourceLen, int32_t lineNo, int32_t colNo, char *outText, int32_t outMax) {
        return static_cast<int32_t>(ApiComplete(source, sourceLen, lineNo, colNo, outText, outMax));
    }

    inline int32_t Hover(char *source, int32_t sourceLen, int32_t lineNo, int32_t colNo, char *outText, int32_t outMax) {
        return static_cast<int32_t>(ApiHover(source, sourceLen, lineNo, colNo, outText, outMax));
    }

} // namespace QBC
