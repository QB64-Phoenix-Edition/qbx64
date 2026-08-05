// QBX64 Compiler C API bridge for DECLARE LIBRARY bindings.
// This file provides extern "C" wrappers around the C++ functions in
// src/compiler/qbc_api.hpp so that generated BASIC code can link them directly.

#include "../../src/compiler/qbc_api.hpp"
#include "qbx_string.hpp"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace {
    int clampedLength(const QBC::DString &s, int32_t requested) {
        if (requested <= 0) {
            return 0;
        }
        int64_t available = s.Length();
        if (available < requested) {
            requested = static_cast<int32_t>(available);
        }
        return static_cast<int>(requested);
    }

    void assignFromBuffer(QBC::DString &out, const std::vector<char> &buf) {
        out = QBC::DString(buf.data());
    }
} // namespace

extern "C" {

int32_t qbc_initialize() {
    return static_cast<int32_t>(QBC_Initialize());
}

void qbc_shutdown() {
    QBC_Shutdown();
}

int32_t qbc_getversion(QBC::DString &outBuffer, uint32_t outBufferMax, uint32_t &majorOut, uint32_t &minorOut, uint32_t &revisionOut) {
    std::vector<char> buf(static_cast<std::size_t>(outBufferMax), '\0');
    int32_t rc = QBC_GetVersion(buf.data(), outBufferMax, &majorOut, &minorOut, &revisionOut);
    assignFromBuffer(outBuffer, buf);
    return rc;
}

int32_t qbc_gethelptext(QBC::DString &driverName, QBC::DString &extraOptions, QBC::DString &outBuffer, int32_t outBufferMax) {
    std::vector<char> buf(static_cast<std::size_t>(outBufferMax), '\0');
    int32_t rc = QBC_GetHelpText(driverName.Data(), extraOptions.Data(), buf.data(), outBufferMax);
    assignFromBuffer(outBuffer, buf);
    return rc;
}

int32_t qbc_iskeyword(QBC::DString &word, int32_t wordLen) {
    return static_cast<int32_t>(QBC_IsKeyword(word.Data(), clampedLength(word, wordLen)));
}

int32_t qbc_checksyntax(QBC::DString &source, int32_t sourceLen, QBC::DString &diagOut, int32_t diagOutMax) {
    std::vector<char> buf(static_cast<std::size_t>(diagOutMax), '\0');
    int32_t rc = QBC_CheckSyntax(source.Data(), clampedLength(source, sourceLen), buf.data(), diagOutMax);
    assignFromBuffer(diagOut, buf);
    return rc;
}

int32_t qbc_format(QBC::DString &source, int32_t sourceLen, QBC::DString &outText, int32_t outMax) {
    std::vector<char> buf(static_cast<std::size_t>(outMax), '\0');
    int32_t rc = QBC_Format(source.Data(), clampedLength(source, sourceLen), buf.data(), outMax);
    assignFromBuffer(outText, buf);
    return rc;
}

int32_t qbc_shouldformat(QBC::DString &source, int32_t sourceLen) {
    return static_cast<int32_t>(QBC_ShouldFormat(source.Data(), clampedLength(source, sourceLen)));
}

int32_t qbc_compilefile(QBC::DString &inputPath, QBC::DString &outputPath, QBC::DString &errOut, int32_t errOutMax) {
    std::vector<char> errBuf(static_cast<std::size_t>(errOutMax), '\0');
    int32_t rc = QBC_CompileFile(inputPath.Data(), outputPath.Data(), errBuf.data(), errOutMax);
    assignFromBuffer(errOut, errBuf);
    return rc;
}

int32_t qbc_compilefileex(QBC::DString &inputPath, int32_t inputPathLen, QBC::DString &outputPath, int32_t outputPathLen, QBC::DString &errOut,
                          int32_t errOutMax) {
    std::vector<char> errBuf(static_cast<std::size_t>(errOutMax), '\0');
    int32_t rc = QBC_CompileFileEx(inputPath.Data(), clampedLength(inputPath, inputPathLen), outputPath.Data(), clampedLength(outputPath, outputPathLen),
                                   errBuf.data(), errOutMax);
    assignFromBuffer(errOut, errBuf);
    return rc;
}

int32_t qbc_readsourcefile(QBC::DString &inputPath, QBC::DString &outText, int32_t outMax, int32_t &formatOut, QBC::DString &errOut, int32_t errOutMax) {
    std::vector<char> outBuf(static_cast<std::size_t>(outMax), '\0');
    std::vector<char> errBuf(static_cast<std::size_t>(errOutMax), '\0');
    int32_t rc = QBC_ReadSourceFile(inputPath.Data(), outBuf.data(), outMax, &formatOut, errBuf.data(), errOutMax);
    assignFromBuffer(outText, outBuf);
    assignFromBuffer(errOut, errBuf);
    return rc;
}

int32_t qbc_readsourcefileex(QBC::DString &inputPath, int32_t inputPathLen, QBC::DString &outText, int32_t outMax, int32_t &formatOut, QBC::DString &errOut,
                             int32_t errOutMax) {
    std::vector<char> outBuf(static_cast<std::size_t>(outMax), '\0');
    std::vector<char> errBuf(static_cast<std::size_t>(errOutMax), '\0');
    int32_t rc = QBC_ReadSourceFileEx(inputPath.Data(), clampedLength(inputPath, inputPathLen), outBuf.data(), outMax, &formatOut, errBuf.data(), errOutMax);
    assignFromBuffer(outText, outBuf);
    assignFromBuffer(errOut, errBuf);
    return rc;
}

int32_t qbc_complete(QBC::DString &source, int32_t sourceLen, int32_t lineNo, int32_t colNo, QBC::DString &outText, int32_t outMax) {
    std::vector<char> buf(static_cast<std::size_t>(outMax), '\0');
    int32_t rc = QBC_Complete(source.Data(), clampedLength(source, sourceLen), lineNo, colNo, buf.data(), outMax);
    assignFromBuffer(outText, buf);
    return rc;
}

int32_t qbc_hover(QBC::DString &source, int32_t sourceLen, int32_t lineNo, int32_t colNo, QBC::DString &outText, int32_t outMax) {
    std::vector<char> buf(static_cast<std::size_t>(outMax), '\0');
    int32_t rc = QBC_Hover(source.Data(), clampedLength(source, sourceLen), lineNo, colNo, buf.data(), outMax);
    assignFromBuffer(outText, buf);
    return rc;
}

} // extern "C"
