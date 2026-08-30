// QBX64 Compiler
// Copyright (c) 2026 Samuel Gomes

#pragma once

// Formatter — pretty-prints BASIC source from the AST.
//
// Used for IDE "format on save". Reconstructs the source following a
// canonical style:
//  - Keywords in UPPER CASE
//  - Consistent indentation (4 spaces per level)
//  - Blank lines between SUB/FUNCTION definitions
//  - Spaces around binary operators
//  - No trailing whitespace

#include "ast.hpp"
#include "diagnostics.hpp"
#include "parser.hpp"
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>

namespace QBC {

    struct FormatterOptions {
        int32_t indentSize = 4;
        bool uppercaseKeys = true; // Emit keywords in UPPER CASE
    };

    class Formatter {
      public:
        Formatter(DiagnosticSink &sink, FormatterOptions opts = {}) : sink(sink), opts(opts) {}

        // Format a translation unit and write the result to 'out'.
        // Returns false if a fatal error was emitted.
        bool Format(const TranslationUnit &tu, std::ostream &out) {
            (void)tu;
            (void)out;
            // TODO: implement full AST-to-source formatting
            // Currently a passthrough - returns source unchanged
            return true;
        }

        // Convenience: format source text in memory, returning the result.
        // Parses the source internally; returns an empty string on parse error.
        std::string FormatSource(std::string_view source, std::string_view filename) {
            (void)filename;
            // TODO: implement full AST-to-source formatting
            // Currently a passthrough - returns source unchanged
            return std::string(source);
        }

      private:
        [[maybe_unused]] DiagnosticSink &sink;
        FormatterOptions opts;
    };

} // namespace QBC
