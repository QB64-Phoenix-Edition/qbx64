// QBX64 Compiler
// Copyright (c) 2026, QB64 Phoenix Edition Team

#pragma once

#include <cstdint>
#include <string>

namespace QBC {

    // Pinpoints a position in a source file.
    struct SourceLocation {
        std::string file;
        int32_t line = 0;
        int32_t col = 0;
        std::size_t offset = 0; // Byte offset into the source buffer.
        std::size_t length = 0; // Byte length of the token/span in the source buffer.

        SourceLocation() = default;

        SourceLocation(std::string f, int32_t l, int32_t c, std::size_t off = 0, std::size_t len = 0)
            : file(std::move(f)), line(l), col(c), offset(off), length(len) {}

        // Returns "file:line:col" for use in diagnostics.
        [[nodiscard]] std::string Format() const {
            if (file.empty())
                return "<unknown>";
            return file + ":" + std::to_string(line) + ":" + std::to_string(col);
        }

        // Emits a #line directive for the generated C++ source.
        [[nodiscard]] std::string MakeCppLine() const {
            return "#line " + std::to_string(line) + " \"" + file + "\"";
        }

        [[nodiscard]] bool IsValid() const {
            return line > 0;
        }
    };

} // namespace QBC
