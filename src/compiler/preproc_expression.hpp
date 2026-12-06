// QBX64 Compiler
// Copyright (c) 2026, QB64 Phoenix Edition Team

#pragma once

// Preprocessor expression evaluator for $LET and $IF conditions.
// Supports integer arithmetic, string literals, boolean operators (AND/OR/NOT),
// comparisons, and parentheses.

#include "diagnostics.hpp"
#include "keywords.hpp"
#include "util.hpp"
#include <cmath>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

namespace QBC {

    inline constexpr std::string_view PreprocTrue = "TRUE";
    inline constexpr std::string_view PreprocFalse = "FALSE";

    struct PreprocValue {
        std::variant<int32_t, std::string> value;

        PreprocValue() : value(int32_t{0}) {}

        PreprocValue(int32_t i) : value(i) {}

        PreprocValue(std::string s) : value(std::move(s)) {}

        PreprocValue(const char *s) : value(std::string(s)) {}

        [[nodiscard]] bool IsInt() const {
            return std::holds_alternative<int32_t>(value);
        }

        [[nodiscard]] bool IsString() const {
            return std::holds_alternative<std::string>(value);
        }

        [[nodiscard]] int32_t AsInt() const {
            return IsInt() ? std::get<int32_t>(value) : 0;
        }

        [[nodiscard]] const std::string &AsString() const {
            static const std::string empty;
            return IsString() ? std::get<std::string>(value) : empty;
        }
    };

    class PreprocExpressionEvaluator {
      public:
        PreprocExpressionEvaluator(const std::unordered_map<std::string, PreprocValue> &defines, DiagnosticSink &sink, SourceLocation loc)
            : defines_(defines), sink_(sink), loc_(std::move(loc)) {}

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

        const std::unordered_map<std::string, PreprocValue> &defines_;
        DiagnosticSink &sink_;
        SourceLocation loc_;
        std::vector<Token> tokens_;
        std::size_t pos_ = 0;
        bool error_ = false;
        mutable std::string lastIdentifier_;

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

        static Token MakeString(std::string value) {
            Token t;
            t.kind = TokenKind::String;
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
                    } else if (word == PreprocTrue) {
                        tokens.push_back(MakeInt(-1));
                    } else if (word == PreprocFalse) {
                        tokens.push_back(MakeInt(0));
                    } else if (word == "DEFINED") {
                        tokens.push_back(MakeToken(TokenKind::Defined));
                    } else if (word == "UNDEFINED") {
                        tokens.push_back(MakeToken(TokenKind::Undefined));
                    } else {
                        int32_t parsed = 0;
                        if (QBX::String::ParseInt32(word, parsed)) {
                            tokens.push_back(MakeInt(parsed));
                        } else if (rawWord.find('.') != std::string::npos) {
                            tokens.push_back(MakeString(std::move(rawWord)));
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
            lastIdentifier_.clear();
            PreprocValue left = ParseAdditive();
            std::string leftId = lastIdentifier_;
            while (!error_ && IsComparison(Current().kind)) {
                TokenKind op = Current().kind;
                if ((op == TokenKind::Eq || op == TokenKind::NotEq) && pos_ + 1 < tokens_.size() &&
                    (tokens_[pos_ + 1].kind == TokenKind::Defined || tokens_[pos_ + 1].kind == TokenKind::Undefined)) {
                    ++pos_;
                    TokenKind special = Current().kind;
                    ++pos_;
                    bool isDef = (!leftId.empty() && defines_.find(leftId) != defines_.end());
                    bool wantDefined = (special == TokenKind::Defined);
                    bool match = (isDef == wantDefined);
                    bool result = (op == TokenKind::Eq) ? match : !match;
                    left = PreprocValue{result ? -1 : 0};
                    leftId.clear();
                    continue;
                }
                ++pos_;
                PreprocValue right = ParseAdditive();
                left = Compare(left, right, op);
                leftId.clear();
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
            if (tok.kind == TokenKind::Identifier) {
                lastIdentifier_ = tok.text;
                ++pos_;
                // Preprocessor symbols can be identifiers that start with a digit
                // (e.g. "32BIT").  Resolve defined names first, then integer literals.
                PreprocValue defined = LookupDefine(tok.text);
                if (!defined.IsInt() || defined.AsInt() != 0 || defines_.find(tok.text) != defines_.end()) {
                    return defined;
                }
                int32_t parsed = 0;
                if (QBX::String::ParseInt32(tok.text, parsed)) {
                    return PreprocValue{parsed};
                }
                if (tok.text.find('.') != std::string::npos) {
                    return PreprocValue{tok.text};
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
                    std::string id = Current().text;
                    ++pos_;
                    if (!Match(TokenKind::RParen)) {
                        Error("expected ')'");
                        return PreprocValue{};
                    }
                    bool isDef = (defines_.find(id) != defines_.end());
                    bool wantDefined = (special == TokenKind::Defined);
                    return PreprocValue{(isDef == wantDefined) ? -1 : 0};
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

        [[nodiscard]] PreprocValue LookupDefine(const std::string &name) const {
            auto it = defines_.find(name);
            if (it != defines_.end()) {
                return it->second;
            }
            return PreprocValue{0};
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

        static bool ToSemanticVersion(const PreprocValue &val, std::vector<int64_t> &parts) {
            if (val.IsInt()) {
                if (val.AsInt() >= 0) {
                    parts = {static_cast<int64_t>(val.AsInt())};
                    return true;
                }
                return false;
            }
            if (val.IsString()) {
                std::string_view s = val.AsString();
                if (s.empty()) {
                    return false;
                }
                if (s.front() == 'v' || s.front() == 'V') {
                    s.remove_prefix(1);
                }
                if (s.empty()) {
                    return false;
                }
                std::vector<int64_t> res;
                size_t start = 0;
                while (start < s.size()) {
                    size_t dot = s.find('.', start);
                    std::string_view seg = (dot == std::string_view::npos) ? s.substr(start) : s.substr(start, dot - start);
                    if (seg.empty()) {
                        return false;
                    }
                    int64_t n = 0;
                    for (char ch : seg) {
                        if (!QBX::String::IsDecimalDigit(ch)) {
                            return false;
                        }
                        n = n * 10 + (ch - '0');
                    }
                    res.push_back(n);
                    if (dot == std::string_view::npos) {
                        break;
                    }
                    start = dot + 1;
                }
                if (res.empty()) {
                    return false;
                }
                parts = std::move(res);
                return true;
            }
            return false;
        }

        static int CompareSemanticVersions(const std::vector<int64_t> &v1, const std::vector<int64_t> &v2) {
            const size_t count = std::max(v1.size(), v2.size());
            for (size_t i = 0; i < count; ++i) {
                const int64_t p1 = (i < v1.size()) ? v1[i] : 0;
                const int64_t p2 = (i < v2.size()) ? v2[i] : 0;
                if (p1 < p2)
                    return -1;
                if (p1 > p2)
                    return 1;
            }
            return 0;
        }

        [[nodiscard]] PreprocValue Compare(const PreprocValue &left, const PreprocValue &right, TokenKind op) {
            std::vector<int64_t> v1, v2;
            if ((left.IsString() || right.IsString()) && ToSemanticVersion(left, v1) && ToSemanticVersion(right, v2)) {
                const int cmp = CompareSemanticVersions(v1, v2);
                bool result = false;
                switch (op) {
                case TokenKind::Eq:
                    result = (cmp == 0);
                    break;
                case TokenKind::NotEq:
                    result = (cmp != 0);
                    break;
                case TokenKind::Lt:
                    result = (cmp < 0);
                    break;
                case TokenKind::Le:
                    result = (cmp <= 0);
                    break;
                case TokenKind::Gt:
                    result = (cmp > 0);
                    break;
                case TokenKind::Ge:
                    result = (cmp >= 0);
                    break;
                default:
                    break;
                }
                return PreprocValue{result ? -1 : 0};
            }
            if (left.IsString() && right.IsString()) {
                const std::string &ls = left.AsString();
                const std::string &rs = right.AsString();
                bool result = false;
                switch (op) {
                case TokenKind::Eq:
                    result = ls == rs;
                    break;
                case TokenKind::NotEq:
                    result = ls != rs;
                    break;
                case TokenKind::Lt:
                    result = ls < rs;
                    break;
                case TokenKind::Le:
                    result = ls <= rs;
                    break;
                case TokenKind::Gt:
                    result = ls > rs;
                    break;
                case TokenKind::Ge:
                    result = ls >= rs;
                    break;
                default:
                    break;
                }
                return PreprocValue{result ? -1 : 0};
            }
            if (left.IsInt() && right.IsInt()) {
                int32_t li = left.AsInt();
                int32_t ri = right.AsInt();
                bool result = false;
                switch (op) {
                case TokenKind::Eq:
                    result = li == ri;
                    break;
                case TokenKind::NotEq:
                    result = li != ri;
                    break;
                case TokenKind::Lt:
                    result = li < ri;
                    break;
                case TokenKind::Le:
                    result = li <= ri;
                    break;
                case TokenKind::Gt:
                    result = li > ri;
                    break;
                case TokenKind::Ge:
                    result = li >= ri;
                    break;
                default:
                    break;
                }
                return PreprocValue{result ? -1 : 0};
            }
            Error("cannot compare string and numeric values");
            return PreprocValue{};
        }
    };

} // namespace QBC
