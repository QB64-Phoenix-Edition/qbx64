// QBX64 Compiler
// Copyright (c) 2026, QB64 Phoenix Edition Team

#pragma once

#include "token.hpp"
#include <cstddef>
#include <optional>
#include <string_view>

namespace QBC {

    struct CompoundComparison {
        TokenKind kind;
        std::string_view spelling;
        std::size_t end;
    };

    [[nodiscard]] inline std::optional<CompoundComparison> MatchCompoundComparison(std::string_view text, std::size_t start) {
        if (start >= text.size()) {
            return std::nullopt;
        }
        const char first = text[start];
        if (first != '<' && first != '>' && first != '=') {
            return std::nullopt;
        }

        // QuickBASIC accepts spaces and tabs within the operator on one physical line.
        std::size_t second = start + 1;
        while (second < text.size() && (text[second] == ' ' || text[second] == '\t')) {
            ++second;
        }
        if (second == text.size()) {
            return std::nullopt;
        }

        const char next = text[second];
        if ((first == '<' && next == '=') || (first == '=' && next == '<')) {
            return CompoundComparison{TokenKind::LtEq, "<=", second + 1};
        }
        if ((first == '>' && next == '=') || (first == '=' && next == '>')) {
            return CompoundComparison{TokenKind::GtEq, ">=", second + 1};
        }
        if ((first == '<' && next == '>') || (first == '>' && next == '<')) {
            return CompoundComparison{TokenKind::NotEq, "<>", second + 1};
        }
        return std::nullopt;
    }

} // namespace QBC
