// qbx64_api.cpp — extern "C" wrapper implementations for the shared library.
//
// This file is compiled into libqbx64_compiler.{so,dylib,dll} and is also
// linked into the standalone CLI binary.  It translates the C API calls into
// Compiler class method calls.

#include "qbx64_api.h"
#include "compiler.hpp"

#include <cstring>
#include <memory>

namespace {

std::unique_ptr<qbx64::Compiler> gCompiler;

} // anonymous namespace

extern "C" {

int qbx64_init(void) {
    gCompiler = std::make_unique<qbx64::Compiler>();
    return 0;
}

void qbx64_shutdown(void) {
    gCompiler.reset();
}

int qbx64_check_syntax(const char* source, int sourceLen,
                        char*       diagOut, int diagOutMax) {
    if (!source || sourceLen <= 0 || !diagOut || diagOutMax <= 0) return -1;
    if (!gCompiler) return -1;

    std::string_view src(source, static_cast<std::size_t>(sourceLen));
    qbx64::SyntaxCheckResult res = gCompiler->CheckSyntax(src, "<ide>");

    const std::string& json = res.json;
    int written = std::min(static_cast<int>(json.size()), diagOutMax - 1);
    std::memcpy(diagOut, json.c_str(), static_cast<std::size_t>(written));
    diagOut[written] = '\0';

    return res.ok ? 0 : res.diagnostics.size();
}

int qbx64_format(const char* source, int sourceLen,
                 char*       out,    int outMax) {
    if (!source || sourceLen <= 0 || !out || outMax <= 0) return -1;
    if (!gCompiler) return -1;

    std::string_view src(source, static_cast<std::size_t>(sourceLen));
    qbx64::FormatResult res = gCompiler->FormatSource(src, "<ide>");
    if (!res.ok) return -1;

    int written = std::min(static_cast<int>(res.formatted.size()), outMax - 1);
    std::memcpy(out, res.formatted.c_str(), static_cast<std::size_t>(written));
    out[written] = '\0';
    return written;
}

int qbx64_compile_file(const char* inputPath,  const char* outputPath,
                        char*       errOut,      int         errOutMax) {
    if (!inputPath || !outputPath) return -1;
    if (!gCompiler) return -1;

    qbx64::CompileResult res = gCompiler->CompileFile(inputPath, outputPath);
    if (!res.ok && errOut && errOutMax > 0) {
        const char* msg = "compilation failed";
        int written = std::min(static_cast<int>(std::strlen(msg)), errOutMax - 1);
        std::memcpy(errOut, msg, static_cast<std::size_t>(written));
        errOut[written] = '\0';
    }
    return res.ok ? 0 : res.errorCount;
}

int qbx64_complete(const char* source, int sourceLen,
                   int line, int col,
                   char* out, int outMax) {
    if (!source || sourceLen <= 0 || !out || outMax <= 0) return -1;
    if (!gCompiler) return -1;

    std::string_view src(source, static_cast<std::size_t>(sourceLen));
    qbx64::CompletionResult res = gCompiler->Complete(src, "<ide>", line, col);

    // Serialise to JSON array
    std::string json = "[";
    for (std::size_t i = 0; i < res.items.size(); ++i) {
        const auto& item = res.items[i];
        if (i > 0) json += ',';
        json += "{\"label\":\"" + item.label + "\","
                 "\"detail\":\"" + item.detail + "\","
                 "\"kind\":\""   + item.kind   + "\"}";
    }
    json += "]";

    int written = std::min(static_cast<int>(json.size()), outMax - 1);
    std::memcpy(out, json.c_str(), static_cast<std::size_t>(written));
    out[written] = '\0';
    return static_cast<int>(res.items.size());
}

int qbx64_hover(const char* source, int sourceLen,
                int line, int col,
                char* out, int outMax) {
    if (!source || sourceLen <= 0 || !out || outMax <= 0) return -1;
    if (!gCompiler) return -1;

    std::string_view src(source, static_cast<std::size_t>(sourceLen));
    qbx64::HoverResult res = gCompiler->Hover(src, "<ide>", line, col);

    const std::string& text = res.text;
    int written = std::min(static_cast<int>(text.size()), outMax - 1);
    std::memcpy(out, text.c_str(), static_cast<std::size_t>(written));
    out[written] = '\0';
    return written;
}

} // extern "C"
