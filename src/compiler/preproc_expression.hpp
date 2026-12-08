// QBX64 Compiler
// Copyright (c) 2026, QB64 Phoenix Edition Team

#pragma once

// Preprocessor expression evaluator for $LET and $IF conditions.
// Supports integer arithmetic, string literals, boolean operators (AND/OR/NOT),
// comparisons, and parentheses.

#include "diagnostics.hpp"
#include "keywords.hpp"
#include "preproc_presets.hpp"
#include "util.hpp"
#include "version.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <compare>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <variant>
#include <vector>

namespace QBC {

    struct PreprocVersion {
        std::string text;
    };

    struct PreprocValue {
        std::variant<int32_t, std::string, PreprocVersion> value;

        PreprocValue() : value(int32_t{0}) {}

        PreprocValue(int32_t i) : value(i) {}

        PreprocValue(std::string s) : value(std::move(s)) {}

        PreprocValue(PreprocVersion version) : value(std::move(version)) {}

        [[nodiscard]] bool IsInt() const {
            return std::holds_alternative<int32_t>(value);
        }

        [[nodiscard]] bool IsString() const {
            return !IsInt();
        }

        [[nodiscard]] bool IsVersion() const {
            return std::holds_alternative<PreprocVersion>(value);
        }

        [[nodiscard]] int32_t AsInt() const {
            return IsInt() ? std::get<int32_t>(value) : 0;
        }

        [[nodiscard]] const std::string &AsString() const {
            if (const auto *text = std::get_if<std::string>(&value)) {
                return *text;
            }
            if (const auto *version = std::get_if<PreprocVersion>(&value)) {
                return version->text;
            }
            static const std::string empty;
            return empty;
        }
    };

    class PreprocSymbols {
      public:
        void Reset() {
            userNames.clear();
            for (std::size_t i = 0; i < PreprocPresets.size(); ++i) {
                const auto &preset = PreprocPresets[i];
                if (preset.kind == PreprocPresetKind::Version) {
                    presetValues[i] = PreprocVersion{VersionString};
                } else {
                    presetValues[i] = preset.initialInteger;
                }
            }
        }

        void SetBoolean(PreprocPreset preset, bool value) {
            const auto index = static_cast<std::size_t>(preset);
            assert(PreprocPresets[index].kind == PreprocPresetKind::Boolean);
            presetValues[index] = PreprocBoolean(value);
        }

        void SetMode(PreprocConsoleMode mode) {
            presetValues[static_cast<std::size_t>(PreprocPreset::ConsoleMode)] = static_cast<int32_t>(mode);
        }

        void SetMode(PreprocResizeMode mode) {
            presetValues[static_cast<std::size_t>(PreprocPreset::ResizeMode)] = static_cast<int32_t>(mode);
            SetBoolean(PreprocPreset::Resize, mode != PreprocResizeMode::Off);
        }

        [[nodiscard]] int32_t GetInteger(PreprocPreset preset) const {
            const auto index = static_cast<std::size_t>(preset);
            assert(PreprocPresets[index].kind != PreprocPresetKind::Version);
            return presetValues[index].AsInt();
        }

        [[nodiscard]] const PreprocValue *Find(const std::string &upperName) const {
            if (const auto preset = FindPreprocPreset(upperName)) {
                return &presetValues[static_cast<std::size_t>(*preset)];
            }
            const auto it = userNames.find(upperName);
            return it == userNames.end() ? nullptr : &it->second;
        }

        void SetUserName(std::string upperName, PreprocValue value) {
            assert(!FindPreprocPreset(upperName));
            userNames.insert_or_assign(std::move(upperName), std::move(value));
        }

      private:
        std::array<PreprocValue, PreprocPresets.size()> presetValues;
        std::unordered_map<std::string, PreprocValue> userNames;
    };

    class PreprocExpressionEvaluator {
      public:
        PreprocExpressionEvaluator(const PreprocSymbols &symbols, DiagnosticSink &sink, SourceLocation loc)
            : symbols_(symbols), sink_(sink), loc_(std::move(loc)) {}

        [[nodiscard]] PreprocValue Evaluate(const std::string &expr) {
            tokens_ = Tokenize(expr);
            pos_ = 0;
            PreprocValue result = ParseExpression();
            if (!error_ && Current().kind != TokenKind::End) {
                Error("unexpected token after expression");
            }
            return result;
        }

        [[nodiscard]] bool EvaluateToBool(const std::string &expr) {
            return ToBool(Evaluate(expr));
        }

      private:
        enum class TokenKind {
            End,
            Integer,
            String,
            Version,
            Identifier,
            Plus,
            Minus,
            Mul,
            Div,
            IntDiv,
            Mod,
            Pow,
            Eq,
            NotEq,
            Lt,
            Le,
            Gt,
            Ge,
            LParen,
            RParen,
            And,
            Or,
            Xor,
            Not,
            Defined,
            Undefined,
        };

        struct Token {
            TokenKind kind = TokenKind::End;
            int32_t intValue = 0;
            std::string text;
        };

        const PreprocSymbols &symbols_;
        DiagnosticSink &sink_;
        SourceLocation loc_;
        std::vector<Token> tokens_;
        std::size_t pos_ = 0;
        bool error_ = false;

        static bool IsIdentifierChar(char c) {
            return QBX::String::IsAlphanumeric(c) || c == '_' || c == '$' || c == '%' || c == '&' || c == '!' || c == '#';
        }

        static Token MakeToken(TokenKind kind) {
            Token t;
            t.kind = kind;
            return t;
        }

        static Token MakeInt(int32_t value) {
            Token t;
            t.kind = TokenKind::Integer;
            t.intValue = value;
            return t;
        }

        static Token MakeString(std::string value, TokenKind kind = TokenKind::String) {
            Token t;
            t.kind = kind;
            t.text = std::move(value);
            return t;
        }

        static Token MakeIdentifier(std::string value) {
            Token t;
            t.kind = TokenKind::Identifier;
            t.text = std::move(value);
            return t;
        }

        [[nodiscard]] std::vector<Token> Tokenize(const std::string &expr) const {
            std::vector<Token> tokens;
            const std::size_t n = expr.size();
            std::size_t i = 0;

            while (i < n) {
                char c = expr[i];

                if (QBX::String::IsWhitespace(c)) {
                    ++i;
                    continue;
                }

                if (c == '"' || c == '\'') {
                    const char quote = c;
                    std::string s;
                    ++i;
                    while (i < n && expr[i] != quote) {
                        if (expr[i] == quote && i + 1 < n && expr[i + 1] == quote) {
                            s += quote;
                            i += 2;
                        } else {
                            s += expr[i];
                            ++i;
                        }
                    }
                    if (i >= n) {
                        tokens.push_back(MakeString(std::move(s)));
                        // Diagnostic is emitted by the evaluator when it reaches the unclosed string.
                        break;
                    }
                    ++i;
                    tokens.push_back(MakeString(std::move(s)));
                    continue;
                }

                if (c == '(') {
                    tokens.push_back(MakeToken(TokenKind::LParen));
                    ++i;
                    continue;
                }
                if (c == ')') {
                    tokens.push_back(MakeToken(TokenKind::RParen));
                    ++i;
                    continue;
                }
                if (c == '+') {
                    tokens.push_back(MakeToken(TokenKind::Plus));
                    ++i;
                    continue;
                }
                if (c == '-') {
                    tokens.push_back(MakeToken(TokenKind::Minus));
                    ++i;
                    continue;
                }
                if (c == '*') {
                    tokens.push_back(MakeToken(TokenKind::Mul));
                    ++i;
                    continue;
                }
                if (c == '/') {
                    tokens.push_back(MakeToken(TokenKind::Div));
                    ++i;
                    continue;
                }
                if (c == '\\') {
                    tokens.push_back(MakeToken(TokenKind::IntDiv));
                    ++i;
                    continue;
                }
                if (c == '^') {
                    tokens.push_back(MakeToken(TokenKind::Pow));
                    ++i;
                    continue;
                }
                if (c == '=') {
                    tokens.push_back(MakeToken(TokenKind::Eq));
                    ++i;
                    continue;
                }
                if (c == '<') {
                    if (i + 1 < n && expr[i + 1] == '>') {
                        tokens.push_back(MakeToken(TokenKind::NotEq));
                        i += 2;
                    } else if (i + 1 < n && expr[i + 1] == '=') {
                        tokens.push_back(MakeToken(TokenKind::Le));
                        i += 2;
                    } else {
                        tokens.push_back(MakeToken(TokenKind::Lt));
                        ++i;
                    }
                    continue;
                }
                if (c == '>') {
                    if (i + 1 < n && expr[i + 1] == '=') {
                        tokens.push_back(MakeToken(TokenKind::Ge));
                        i += 2;
                    } else {
                        tokens.push_back(MakeToken(TokenKind::Gt));
                        ++i;
                    }
                    continue;
                }

                if (IsIdentifierChar(c) || (c == '.' && i + 1 < n && (QBX::String::IsAlphanumeric(expr[i + 1]) || expr[i + 1] == '_'))) {
                    std::size_t start = i;
                    while (i < n && (IsIdentifierChar(expr[i]) || expr[i] == '.')) {
                        ++i;
                    }
                    std::string rawWord = expr.substr(start, i - start);
                    std::string word = QBX::String::ToUpper(rawWord);
                    if (word == Keyword::K_AND) {
                        tokens.push_back(MakeToken(TokenKind::And));
                    } else if (word == Keyword::K_OR) {
                        tokens.push_back(MakeToken(TokenKind::Or));
                    } else if (word == Keyword::K_XOR) {
                        tokens.push_back(MakeToken(TokenKind::Xor));
                    } else if (word == Keyword::K_NOT) {
                        tokens.push_back(MakeToken(TokenKind::Not));
                    } else if (word == Keyword::K_MOD) {
                        tokens.push_back(MakeToken(TokenKind::Mod));
                    } else if (word == "DEFINED") {
                        tokens.push_back(MakeToken(TokenKind::Defined));
                    } else if (word == "UNDEFINED") {
                        tokens.push_back(MakeToken(TokenKind::Undefined));
                    } else {
                        int32_t parsed = 0;
                        if (QBX::String::ParseInt32(word, parsed)) {
                            tokens.push_back(MakeInt(parsed));
                        } else if (rawWord.find('.') != std::string::npos) {
                            const TokenKind kind = ForEachVersionComponent(rawWord, [](std::string_view) {}) ? TokenKind::Version : TokenKind::String;
                            tokens.push_back(MakeString(std::move(rawWord), kind));
                        } else {
                            tokens.push_back(MakeIdentifier(std::move(word)));
                        }
                    }
                    continue;
                }

                // Unknown character -- skip it and let the parser report an error.
                ++i;
            }

            tokens.push_back(MakeToken(TokenKind::End));
            return tokens;
        }

        void Error(const std::string &msg) {
            if (!error_) {
                sink_.Error(msg, loc_);
                error_ = true;
            }
        }

        [[nodiscard]] const Token &Current() const {
            return pos_ < tokens_.size() ? tokens_[pos_] : tokens_.back();
        }

        bool Match(TokenKind kind) {
            if (Current().kind == kind) {
                ++pos_;
                return true;
            }
            return false;
        }

        [[nodiscard]] bool ToBool(const PreprocValue &value) const {
            if (value.IsString()) {
                return !value.AsString().empty();
            }
            return value.AsInt() != 0;
        }

        [[nodiscard]] PreprocValue ParseExpression() {
            return ParseOr();
        }

        [[nodiscard]] PreprocValue ParseOr() {
            PreprocValue left = ParseXor();
            while (!error_ && Current().kind == TokenKind::Or) {
                ++pos_;
                PreprocValue right = ParseXor();
                left = BitwiseOr(left, right);
            }
            return left;
        }

        [[nodiscard]] PreprocValue ParseXor() {
            PreprocValue left = ParseAnd();
            while (!error_ && Current().kind == TokenKind::Xor) {
                ++pos_;
                PreprocValue right = ParseAnd();
                left = BitwiseXor(left, right);
            }
            return left;
        }

        [[nodiscard]] PreprocValue ParseAnd() {
            PreprocValue left = ParseNot();
            while (!error_ && Current().kind == TokenKind::And) {
                ++pos_;
                PreprocValue right = ParseNot();
                left = BitwiseAnd(left, right);
            }
            return left;
        }

        [[nodiscard]] PreprocValue ParseNot() {
            if (!error_ && Current().kind == TokenKind::Not) {
                ++pos_;
                PreprocValue value = ParseNot();
                return BitwiseNot(value);
            }
            return ParseRelational();
        }

        [[nodiscard]] PreprocValue ParseRelational() {
            const std::size_t start = pos_;
            PreprocValue left = ParseAdditive();
            const Token *name = (pos_ == start + 1 && tokens_[start].kind == TokenKind::Identifier) ? &tokens_[start] : nullptr;
            while (!error_ && IsComparison(Current().kind)) {
                TokenKind op = Current().kind;
                if ((op == TokenKind::Eq || op == TokenKind::NotEq) && pos_ + 2 < tokens_.size() &&
                    (tokens_[pos_ + 1].kind == TokenKind::Defined || tokens_[pos_ + 1].kind == TokenKind::Undefined) &&
                    tokens_[pos_ + 2].kind != TokenKind::LParen) {
                    if (!name) {
                        Error("Expected a symbol name before 'DEFINED' or 'UNDEFINED'");
                        return {};
                    }
                    ++pos_;
                    TokenKind special = Current().kind;
                    ++pos_;
                    const bool isDefined = symbols_.Find(name->text) != nullptr;
                    const bool matches = isDefined == (special == TokenKind::Defined);
                    left = PreprocBoolean(op == TokenKind::Eq ? matches : !matches);
                    name = nullptr;
                    continue;
                }
                ++pos_;
                PreprocValue right = ParseAdditive();
                left = Compare(left, right, op);
                name = nullptr;
            }
            return left;
        }

        [[nodiscard]] static bool IsComparison(TokenKind kind) {
            return kind == TokenKind::Eq || kind == TokenKind::NotEq || kind == TokenKind::Lt || kind == TokenKind::Le || kind == TokenKind::Gt ||
                   kind == TokenKind::Ge;
        }

        [[nodiscard]] PreprocValue ParseAdditive() {
            PreprocValue left = ParseMultiplicative();
            while (!error_) {
                if (Current().kind == TokenKind::Plus) {
                    ++pos_;
                    PreprocValue right = ParseMultiplicative();
                    left = Add(left, right);
                } else if (Current().kind == TokenKind::Minus) {
                    ++pos_;
                    PreprocValue right = ParseMultiplicative();
                    left = Subtract(left, right);
                } else {
                    break;
                }
            }
            return left;
        }

        [[nodiscard]] PreprocValue ParseMultiplicative() {
            PreprocValue left = ParsePower();
            while (!error_) {
                if (Current().kind == TokenKind::Mul) {
                    ++pos_;
                    PreprocValue right = ParsePower();
                    left = Multiply(left, right);
                } else if (Current().kind == TokenKind::Div) {
                    ++pos_;
                    PreprocValue right = ParsePower();
                    left = Divide(left, right);
                } else if (Current().kind == TokenKind::IntDiv) {
                    ++pos_;
                    PreprocValue right = ParsePower();
                    left = IntDivide(left, right);
                } else if (Current().kind == TokenKind::Mod) {
                    ++pos_;
                    PreprocValue right = ParsePower();
                    left = Modulo(left, right);
                } else {
                    break;
                }
            }
            return left;
        }

        [[nodiscard]] PreprocValue ParsePower() {
            PreprocValue left = ParseUnary();
            if (!error_ && Current().kind == TokenKind::Pow) {
                ++pos_;
                PreprocValue right = ParsePower();
                return Power(left, right);
            }
            return left;
        }

        [[nodiscard]] PreprocValue ParseUnary() {
            if (Current().kind == TokenKind::Plus) {
                ++pos_;
                return ParseUnary();
            }
            if (Current().kind == TokenKind::Minus) {
                ++pos_;
                PreprocValue value = ParseUnary();
                if (error_) {
                    return PreprocValue{};
                }
                if (!value.IsInt()) {
                    Error("unary '-' requires a numeric operand");
                    return PreprocValue{};
                }
                return PreprocValue{-value.AsInt()};
            }
            return ParsePrimary();
        }

        [[nodiscard]] PreprocValue ParsePrimary() {
            const Token &tok = Current();
            if (tok.kind == TokenKind::Integer) {
                ++pos_;
                return PreprocValue{tok.intValue};
            }
            if (tok.kind == TokenKind::String) {
                ++pos_;
                return PreprocValue{tok.text};
            }
            if (tok.kind == TokenKind::Version) {
                ++pos_;
                return PreprocVersion{tok.text};
            }
            if (tok.kind == TokenKind::Identifier) {
                ++pos_;
                if (const auto *defined = symbols_.Find(tok.text)) {
                    return *defined;
                }
                if (QBX::String::IsDecimalDigit(tok.text[0]) || tok.text[0] == '&') {
                    Error("invalid numeric literal");
                    return PreprocValue{};
                }
                return PreprocValue{0};
            }
            if (tok.kind == TokenKind::Defined || tok.kind == TokenKind::Undefined) {
                TokenKind special = tok.kind;
                ++pos_;
                if (Match(TokenKind::LParen)) {
                    if (Current().kind != TokenKind::Identifier) {
                        Error("expected identifier in DEFINED/UNDEFINED");
                        return PreprocValue{};
                    }
                    const std::string &name = Current().text;
                    ++pos_;
                    if (!Match(TokenKind::RParen)) {
                        Error("expected ')'");
                        return PreprocValue{};
                    }
                    const bool isDefined = symbols_.Find(name) != nullptr;
                    return PreprocBoolean(isDefined == (special == TokenKind::Defined));
                }
                Error("unexpected DEFINED/UNDEFINED");
                return PreprocValue{};
            }
            if (tok.kind == TokenKind::LParen) {
                ++pos_;
                PreprocValue value = ParseExpression();
                if (error_) {
                    return PreprocValue{};
                }
                if (!Match(TokenKind::RParen)) {
                    Error("expected ')'");
                    return PreprocValue{};
                }
                return value;
            }
            Error("expected expression");
            return PreprocValue{};
        }

        [[nodiscard]] PreprocValue Add(const PreprocValue &left, const PreprocValue &right) {
            if (left.IsString() || right.IsString()) {
                if (!left.IsString() || !right.IsString()) {
                    Error("'+' cannot mix string and numeric operands");
                    return PreprocValue{};
                }
                return PreprocValue{left.AsString() + right.AsString()};
            }
            return PreprocValue{left.AsInt() + right.AsInt()};
        }

        [[nodiscard]] PreprocValue Subtract(const PreprocValue &left, const PreprocValue &right) {
            if (!left.IsInt() || !right.IsInt()) {
                Error("'-' requires numeric operands");
                return PreprocValue{};
            }
            return PreprocValue{left.AsInt() - right.AsInt()};
        }

        [[nodiscard]] PreprocValue Multiply(const PreprocValue &left, const PreprocValue &right) {
            if (!left.IsInt() || !right.IsInt()) {
                Error("'*' requires numeric operands");
                return PreprocValue{};
            }
            return PreprocValue{left.AsInt() * right.AsInt()};
        }

        [[nodiscard]] PreprocValue Divide(const PreprocValue &left, const PreprocValue &right) {
            if (!left.IsInt() || !right.IsInt()) {
                Error("'/' requires numeric operands");
                return PreprocValue{};
            }
            if (right.AsInt() == 0) {
                Error("division by zero");
                return PreprocValue{};
            }
            return PreprocValue{static_cast<int32_t>(static_cast<double>(left.AsInt()) / right.AsInt())};
        }

        [[nodiscard]] PreprocValue IntDivide(const PreprocValue &left, const PreprocValue &right) {
            if (!left.IsInt() || !right.IsInt()) {
                Error("'\\' requires numeric operands");
                return PreprocValue{};
            }
            if (right.AsInt() == 0) {
                Error("division by zero");
                return PreprocValue{};
            }
            return PreprocValue{left.AsInt() / right.AsInt()};
        }

        [[nodiscard]] PreprocValue Modulo(const PreprocValue &left, const PreprocValue &right) {
            if (!left.IsInt() || !right.IsInt()) {
                Error("MOD requires numeric operands");
                return PreprocValue{};
            }
            if (right.AsInt() == 0) {
                Error("division by zero");
                return PreprocValue{};
            }
            return PreprocValue{left.AsInt() % right.AsInt()};
        }

        [[nodiscard]] PreprocValue Power(const PreprocValue &left, const PreprocValue &right) {
            if (!left.IsInt() || !right.IsInt()) {
                Error("'^' requires numeric operands");
                return PreprocValue{};
            }
            return PreprocValue{static_cast<int32_t>(std::pow(static_cast<double>(left.AsInt()), static_cast<double>(right.AsInt())))};
        }

        [[nodiscard]] PreprocValue BitwiseAnd(const PreprocValue &left, const PreprocValue &right) {
            if (!left.IsInt() || !right.IsInt()) {
                Error("AND requires numeric operands");
                return PreprocValue{};
            }
            return PreprocValue{left.AsInt() & right.AsInt()};
        }

        [[nodiscard]] PreprocValue BitwiseOr(const PreprocValue &left, const PreprocValue &right) {
            if (!left.IsInt() || !right.IsInt()) {
                Error("OR requires numeric operands operands");
                return PreprocValue{};
            }
            return PreprocValue{left.AsInt() | right.AsInt()};
        }

        [[nodiscard]] PreprocValue BitwiseXor(const PreprocValue &left, const PreprocValue &right) {
            if (!left.IsInt() || !right.IsInt()) {
                Error("XOR requires numeric operands");
                return PreprocValue{};
            }
            return PreprocValue{left.AsInt() ^ right.AsInt()};
        }

        [[nodiscard]] PreprocValue BitwiseNot(const PreprocValue &value) {
            if (!value.IsInt()) {
                Error("NOT requires a numeric operand");
                return PreprocValue{};
            }
            return PreprocValue{~value.AsInt()};
        }

        template <typename Consumer> static bool ForEachVersionComponent(std::string_view text, Consumer consume) {
            if (!text.empty() && (text.front() == 'v' || text.front() == 'V')) {
                text.remove_prefix(1);
            }
            for (;;) {
                const auto dot = text.find('.');
                const auto component = text.substr(0, dot);
                if (component.empty() || !std::all_of(component.begin(), component.end(), [](char c) { return QBX::String::IsDecimalDigit(c); })) {
                    return false;
                }

                // Compare significant digits directly, including components larger than a native integer.
                const auto firstDigit = component.find_first_not_of('0');
                consume(firstDigit == std::string_view::npos ? std::string_view{} : component.substr(firstDigit));
                if (dot == std::string_view::npos) {
                    return true;
                }
                text.remove_prefix(dot + 1);
            }
        }

        [[nodiscard]] static std::strong_ordering CompareVersionComponents(const std::vector<std::string_view> &left,
                                                                           const std::vector<std::string_view> &right) {
            const auto count = std::max(left.size(), right.size());
            for (std::size_t i = 0; i < count; ++i) {
                const auto a = i < left.size() ? left[i] : std::string_view{};
                const auto b = i < right.size() ? right[i] : std::string_view{};
                if (auto length = a.size() <=> b.size(); length != 0) {
                    return length;
                }
                if (auto digits = a <=> b; digits != 0) {
                    return digits;
                }
            }
            return std::strong_ordering::equal;
        }

        [[nodiscard]] static int32_t CompareResult(std::strong_ordering order, TokenKind op) {
            switch (op) {
            case TokenKind::Eq:
                return PreprocBoolean(order == 0);
            case TokenKind::NotEq:
                return PreprocBoolean(order != 0);
            case TokenKind::Lt:
                return PreprocBoolean(order < 0);
            case TokenKind::Le:
                return PreprocBoolean(order <= 0);
            case TokenKind::Gt:
                return PreprocBoolean(order > 0);
            case TokenKind::Ge:
                return PreprocBoolean(order >= 0);
            default:
                return 0;
            }
        }

        [[nodiscard]] PreprocValue Compare(const PreprocValue &left, const PreprocValue &right, TokenKind op) {
            if (left.IsVersion() || right.IsVersion()) {
                const std::string leftText = left.IsInt() ? std::to_string(left.AsInt()) : left.AsString();
                const std::string rightText = right.IsInt() ? std::to_string(right.AsInt()) : right.AsString();
                std::vector<std::string_view> leftComponents, rightComponents;
                const bool leftValid = ForEachVersionComponent(leftText, [&](std::string_view part) { leftComponents.push_back(part); });
                const bool rightValid = ForEachVersionComponent(rightText, [&](std::string_view part) { rightComponents.push_back(part); });
                if (!leftValid || !rightValid) {
                    Error("Invalid version value '" + (leftValid ? rightText : leftText) + "'");
                    return {};
                }
                return CompareResult(CompareVersionComponents(leftComponents, rightComponents), op);
            }
            if (left.IsString() && right.IsString()) {
                return CompareResult(left.AsString() <=> right.AsString(), op);
            }
            if (left.IsInt() && right.IsInt()) {
                return CompareResult(left.AsInt() <=> right.AsInt(), op);
            }
            Error("cannot compare string and numeric values");
            return {};
        }
    };

} // namespace QBC
