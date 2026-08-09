// QBX64 Compiler
// Copyright (c) 2026 Samuel Gomes

#pragma once

#include <algorithm>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace Util {
    // Safety notes:
    // Most of these functions return a string_view. So, make copies to std::string when you are unsure about the lifetime of the original string.

#ifdef _WIN32
    static inline constexpr auto NativeLineEnding = "\r\n";
#else
    static inline constexpr auto NativeLineEnding = "\n";
#endif

    static inline constexpr auto Empty = "";
    static inline constexpr auto NullTerminator = '\0';

    [[nodiscard]] static constexpr bool IsAlphanumeric(char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
    }

    [[nodiscard]] static constexpr bool IsAlphabetic(char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
    }

    [[nodiscard]] static constexpr bool IsLowercase(char c) {
        return c >= 'a' && c <= 'z';
    }

    [[nodiscard]] static constexpr bool IsUppercase(char c) {
        return c >= 'A' && c <= 'Z';
    }

    [[nodiscard]] static constexpr bool IsDecimalDigit(char c) {
        return c >= '0' && c <= '9';
    }

    [[nodiscard]] static constexpr bool IsBinaryDigit(char c) {
        return c == '0' || c == '1';
    }

    [[nodiscard]] static constexpr bool IsOctalDigit(char c) {
        return c >= '0' && c <= '7';
    }

    [[nodiscard]] static constexpr bool IsHexadecimalDigit(char c) {
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
    }

    [[nodiscard]] static constexpr bool IsNewline(char c) {
        return c == '\r' || c == '\n';
    }

    [[nodiscard]] static constexpr bool IsWhitespace(char c) {
        return c == ' ' || c == '\t';
    }

    [[nodiscard]] static constexpr char ToLower(char c) {
        return IsLowercase(c) ? c : (IsUppercase(c) ? static_cast<char>(c + 32) : c);
    }

    [[nodiscard]] static constexpr char ToUpper(char c) {
        return IsUppercase(c) ? c : (IsLowercase(c) ? static_cast<char>(c - 32) : c);
    }

    static inline void LeftTrimInPlace(std::string &s) {
        s.erase(s.begin(), std::find_if_not(s.begin(), s.end(), IsWhitespace));
    }

    static inline void LeftTrimInPlace(std::string_view &sv) noexcept {
        sv.remove_prefix(static_cast<size_t>(std::find_if_not(sv.begin(), sv.end(), IsWhitespace) - sv.begin()));
    }

    [[nodiscard]] static inline std::string_view LeftTrim(const std::string &s) {
        return std::string_view(s).substr(static_cast<size_t>(std::find_if_not(s.begin(), s.end(), IsWhitespace) - s.begin()));
    }

    [[nodiscard]] static inline std::string_view LeftTrim(const std::string_view &sv) noexcept {
        return sv.substr(static_cast<size_t>(std::find_if_not(sv.begin(), sv.end(), IsWhitespace) - sv.begin()));
    }

    static inline void RightTrimInPlace(std::string &s) {
        s.erase(std::find_if_not(s.rbegin(), s.rend(), IsWhitespace).base(), s.end());
    }

    static inline void RightTrimInPlace(std::string_view &sv) noexcept {
        sv.remove_suffix(static_cast<size_t>(sv.end() - std::find_if_not(sv.rbegin(), sv.rend(), IsWhitespace).base()));
    }

    [[nodiscard]] static inline std::string_view RightTrim(const std::string &s) {
        return std::string_view(s.data(), std::distance(s.begin(), std::find_if_not(s.rbegin(), s.rend(), IsWhitespace).base()));
    }

    [[nodiscard]] static inline std::string_view RightTrim(const std::string_view &sv) noexcept {
        return std::string_view(sv.data(), std::distance(sv.begin(), std::find_if_not(sv.rbegin(), sv.rend(), IsWhitespace).base()));
    }

    static inline void TrimInPlace(std::string &s) {
        auto first = std::find_if_not(s.begin(), s.end(), IsWhitespace);
        auto last = std::find_if_not(s.rbegin(), s.rend(), IsWhitespace).base();

        if (first < last) {
            s.erase(last, s.end());
            s.erase(s.begin(), first);
        } else {
            s.clear();
        }
    }

    static inline void TrimInPlace(std::string_view &sv) noexcept {
        auto first = std::find_if_not(sv.begin(), sv.end(), IsWhitespace);
        auto last = std::find_if_not(sv.rbegin(), sv.rend(), IsWhitespace).base();

        sv = (first < last) ? std::string_view(first, static_cast<size_t>(last - first)) : std::string_view{};
    }

    [[nodiscard]] static inline std::string_view Trim(const std::string &s) {
        auto first = std::find_if_not(s.begin(), s.end(), IsWhitespace);
        auto last = std::find_if_not(s.rbegin(), s.rend(), IsWhitespace).base();

        return (first < last) ? std::string_view(s.data() + (first - s.begin()), static_cast<size_t>(last - first)) : std::string_view{};
    }

    [[nodiscard]] static inline std::string_view Trim(std::string_view sv) noexcept {
        auto first = std::find_if_not(sv.begin(), sv.end(), IsWhitespace);
        auto last = std::find_if_not(sv.rbegin(), sv.rend(), IsWhitespace).base();

        return (first < last) ? std::string_view(first, static_cast<size_t>(last - first)) : std::string_view{};
    }

    [[nodiscard]] static inline std::string TrimCopy(std::string_view sv) {
        std::string_view trimmed = Trim(sv);
        return std::string(trimmed.data(), trimmed.size());
    }

    [[nodiscard]] static inline std::string TrimCopy(const std::string &s) {
        return TrimCopy(std::string_view(s));
    }

    static inline void ToUpperInPlace(std::string &s) {
        std::transform(s.begin(), s.end(), s.begin(), static_cast<char (*)(char)>(ToUpper));
    }

    [[nodiscard]] static inline std::string ToUpper(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), static_cast<char (*)(char)>(ToUpper));
        return s;
    }

    [[nodiscard]] static inline std::string ToUpper(std::string_view sv) {
        std::string result(sv);
        std::transform(result.begin(), result.end(), result.begin(), static_cast<char (*)(char)>(ToUpper));
        return result;
    }

    [[nodiscard]] static inline std::string ToUpperIdentifier(std::string_view sv) {
        std::string result;
        result.reserve(sv.size());
        for (char ch : sv) {
            if (Util::IsAlphanumeric(ch) || ch == '_') {
                result.push_back(Util::ToUpper(ch));
            }
        }
        return result;
    }

    static inline void ToLowerInPlace(std::string &s) {
        std::transform(s.begin(), s.end(), s.begin(), static_cast<char (*)(char)>(ToLower));
    }

    [[nodiscard]] static inline std::string ToLower(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), static_cast<char (*)(char)>(ToLower));
        return s;
    }

    [[nodiscard]] static inline std::string ToLower(std::string_view sv) {
        std::string result(sv);
        std::transform(result.begin(), result.end(), result.begin(), static_cast<char (*)(char)>(ToLower));
        return result;
    }

    [[nodiscard]] static inline bool ParseInt32(std::string_view text, int32_t &value) {
        std::string s;
        s.reserve(text.size());
        for (char c : text) {
            if (!IsWhitespace(c)) {
                s.push_back(ToUpper(c));
            }
        }
        if (s.empty()) {
            return false;
        }

        int sign = 1;
        if (s[0] == '+' || s[0] == '-') {
            sign = (s[0] == '-') ? -1 : 1;
            s.erase(s.begin());
        }
        if (s.empty()) {
            return false;
        }

        int base = 10;
        std::size_t pos = 0;
        if (s.rfind("&H", 0) == 0 || s.rfind("0X", 0) == 0) {
            base = 16;
            pos = 2;
        } else if (s.rfind("&O", 0) == 0) {
            base = 8;
            pos = 2;
        } else if (s.rfind("&B", 0) == 0) {
            base = 2;
            pos = 2;
        }

        if (pos >= s.size()) {
            return false;
        }

        int64_t parsed = 0;
        for (; pos < s.size(); ++pos) {
            char ch = s[pos];
            int digit = -1;
            if (ch >= '0' && ch <= '9') {
                digit = ch - '0';
            } else if (ch >= 'A' && ch <= 'F') {
                digit = 10 + (ch - 'A');
            }
            if (digit < 0 || digit >= base) {
                return false;
            }
            parsed = parsed * base + digit;
            if (parsed > static_cast<int64_t>(INT32_MAX) + 1) {
                return false;
            }
        }

        if (sign < 0) {
            parsed = -parsed;
            if (parsed < INT32_MIN) {
                return false;
            }
        } else if (parsed > INT32_MAX) {
            return false;
        }

        value = static_cast<int32_t>(parsed);
        return true;
    }

    [[nodiscard]] static constexpr std::string_view TrimSuffix(std::string_view s, std::string_view suffix) noexcept {
        return s.ends_with(suffix) ? s.substr(0, s.size() - suffix.size()) : s;
    }

    [[nodiscard]] static constexpr std::string_view TrimSuffix(const std::string &s, std::string_view suffix) noexcept {
        return s.ends_with(suffix) ? std::string_view(s.data(), s.size() - suffix.size()) : std::string_view(s);
    }

    [[nodiscard]] static constexpr std::string_view TrimSuffix(std::string_view s, char suffix) noexcept {
        return (!s.empty() && s.back() == suffix) ? s.substr(0, s.size() - 1) : s;
    }

    [[nodiscard]] static constexpr std::string_view TrimSuffix(const std::string &s, char suffix) noexcept {
        return (!s.empty() && s.back() == suffix) ? std::string_view(s.data(), s.size() - 1) : std::string_view(s);
    }

    [[nodiscard]] static inline std::string_view TrimSuffixAll(std::string_view s, char suffix) noexcept {
        while (!s.empty() && s.back() == suffix) {
            s.remove_suffix(1);
        }
        return s;
    }

    [[nodiscard]] static inline std::string_view TrimSuffixAll(const std::string &s, char suffix) noexcept {
        std::string_view sv(s);
        while (!sv.empty() && sv.back() == suffix) {
            sv.remove_suffix(1);
        }
        return sv;
    }

    [[nodiscard]] static constexpr std::string_view TrimPrefix(std::string_view s, std::string_view prefix) noexcept {
        return s.starts_with(prefix) ? s.substr(prefix.size()) : s;
    }

    [[nodiscard]] static constexpr std::string_view TrimPrefix(const std::string &s, std::string_view prefix) noexcept {
        return s.starts_with(prefix) ? std::string_view(s.data() + prefix.size(), s.size() - prefix.size()) : std::string_view(s);
    }

    [[nodiscard]] static constexpr std::string_view TrimPrefix(std::string_view s, char prefix) noexcept {
        return (!s.empty() && s.front() == prefix) ? s.substr(1) : s;
    }

    [[nodiscard]] static constexpr std::string_view TrimPrefix(const std::string &s, char prefix) noexcept {
        return (!s.empty() && s.front() == prefix) ? std::string_view(s.data() + 1, s.size() - 1) : std::string_view(s);
    }

    [[nodiscard]] static inline std::string_view TrimPrefixAll(std::string_view s, char prefix) noexcept {
        while (!s.empty() && s.front() == prefix) {
            s.remove_prefix(1);
        }
        return s;
    }

    [[nodiscard]] static inline std::string_view TrimPrefixAll(const std::string &s, char prefix) noexcept {
        std::string_view sv(s);
        while (!sv.empty() && sv.front() == prefix) {
            sv.remove_prefix(1);
        }
        return sv;
    }

    [[nodiscard]] static constexpr std::string_view RemoveEnclosing(std::string_view s, std::string_view prefix, std::string_view suffix) noexcept {
        return (s.size() >= prefix.size() + suffix.size() && s.starts_with(prefix) && s.ends_with(suffix))
                   ? s.substr(prefix.size(), s.size() - prefix.size() - suffix.size())
                   : s;
    }

    [[nodiscard]] static constexpr std::string_view RemoveEnclosing(const std::string &s, std::string_view prefix, std::string_view suffix) noexcept {
        std::string_view sv(s);
        return (sv.size() >= prefix.size() + suffix.size() && sv.starts_with(prefix) && sv.ends_with(suffix))
                   ? sv.substr(prefix.size(), sv.size() - prefix.size() - suffix.size())
                   : sv;
    }

    [[nodiscard]] static constexpr std::string_view RemoveEnclosing(std::string_view s, char open, char close) noexcept {
        return (s.size() >= 2 && s.front() == open && s.back() == close) ? s.substr(1, s.size() - 2) : s;
    }

    [[nodiscard]] static constexpr std::string_view RemoveEnclosing(const std::string &s, char open, char close) noexcept {
        std::string_view sv(s);
        return (sv.size() >= 2 && sv.front() == open && sv.back() == close) ? sv.substr(1, sv.size() - 2) : sv;
    }

    [[nodiscard]] static constexpr bool BeginsWith(std::string_view s, std::string_view prefix) noexcept {
        return s.starts_with(prefix);
    }

    [[nodiscard]] static constexpr bool BeginsWith(const std::string &s, std::string_view prefix) noexcept {
        return std::string_view(s).starts_with(prefix);
    }

    [[nodiscard]] static constexpr bool BeginsWith(std::string_view s, char prefix) noexcept {
        return !s.empty() && s.front() == prefix;
    }

    [[nodiscard]] static constexpr bool BeginsWith(const std::string &s, char prefix) noexcept {
        return !s.empty() && s.front() == prefix;
    }

    [[nodiscard]] static constexpr bool EndsWith(std::string_view s, std::string_view suffix) noexcept {
        return s.ends_with(suffix);
    }

    [[nodiscard]] static constexpr bool EndsWith(const std::string &s, std::string_view suffix) noexcept {
        return std::string_view(s).ends_with(suffix);
    }

    [[nodiscard]] static constexpr bool EndsWith(std::string_view s, char suffix) noexcept {
        return !s.empty() && s.back() == suffix;
    }

    [[nodiscard]] static constexpr bool EndsWith(const std::string &s, char suffix) noexcept {
        return !s.empty() && s.back() == suffix;
    }

    // ==========================================================================
    // File I/O Utilities
    // ==========================================================================

    /// Check if a file exists and is readable.
    [[nodiscard]] inline bool FileExists(const std::string &path) noexcept {
        return std::filesystem::exists(path) && std::filesystem::is_regular_file(path);
    }

    /// Check if a directory exists.
    [[nodiscard]] inline bool DirectoryExists(const std::string &path) noexcept {
        return std::filesystem::exists(path) && std::filesystem::is_directory(path);
    }

    /// Read entire file into a string. Returns empty string on error.
    [[nodiscard]] inline std::string ReadFile(const std::string &path) noexcept {
        std::ifstream in(path, std::ios::binary);
        if (!in) {
            return {};
        }

        std::stringstream buffer;
        buffer << in.rdbuf();
        return buffer.str();
    }

    /// Write string to file, creating/truncating as needed.
    /// Returns true on success, false on error.
    inline bool WriteFile(const std::string &path, const std::string_view &content) noexcept {
        std::ofstream out(path, std::ios::binary);
        if (!out) {
            return false;
        }

        out.write(content.data(), static_cast<std::streamsize>(content.size()));
        return out.good();
    }

    /// Append string to file.
    /// Returns true on success, false on error.
    inline bool AppendFile(const std::string &path, const std::string_view &content) noexcept {
        std::ofstream out(path, std::ios::binary | std::ios::app);
        if (!out) {
            return false;
        }

        out.write(content.data(), static_cast<std::streamsize>(content.size()));
        return out.good();
    }

    /// Get file size in bytes. Returns 0 if file doesn't exist.
    [[nodiscard]] inline uint64_t GetFileSize(const std::string &path) noexcept {
        try {
            return std::filesystem::file_size(path);
        } catch (...) {
            return 0;
        }
    }

    /// Get directory name of a path (e.g., "/path/to/file.txt" → "/path/to")
    [[nodiscard]] inline std::string GetDirectory(const std::string_view &path) noexcept {
        auto result = std::filesystem::path(path).parent_path();
        return result.empty() ? "." : result.string();
    }

    /// Get filename from path (e.g., "/path/to/file.txt" → "file.txt")
    [[nodiscard]] inline std::string GetFilename(const std::string_view &path) noexcept {
        return std::filesystem::path(path).filename().string();
    }

    /// Get stem (filename without extension) (e.g., "file.txt" → "file")
    [[nodiscard]] inline std::string GetStem(const std::string_view &path) noexcept {
        return std::filesystem::path(path).stem().string();
    }

    /// Get file extension (e.g., "file.txt" → ".txt")
    [[nodiscard]] inline std::string GetExtension(const std::string_view &path) noexcept {
        return std::filesystem::path(path).extension().string();
    }

    /// Replace or add file extension (e.g., "file.txt", ".bas" → "file.bas")
    [[nodiscard]] inline std::string ReplaceExtension(const std::string_view &path, const std::string_view &newExt) noexcept {
        return std::filesystem::path(path).replace_extension(newExt).string();
    }

    /// Canonicalize and normalize a path.
    [[nodiscard]] inline std::string NormalizePath(const std::string_view &path) noexcept {
        try {
            return std::filesystem::absolute(path).lexically_normal().string();
        } catch (...) {
            return std::string(path);
        }
    }

    /// Canonicalize and normalize a filesystem path with weakly_canonical fallback.
    [[nodiscard]] inline std::string NormalizePath(const std::filesystem::path &path) noexcept {
        std::error_code ec;
        std::filesystem::path normalized = std::filesystem::weakly_canonical(path, ec);
        if (ec) {
            normalized = path.lexically_normal();
        }
        return normalized.string();
    }

    /// Resolve in-memory/relative inputs to a stable absolute virtual source path.
    [[nodiscard]] inline std::filesystem::path ResolveVirtualPath(std::string_view filename) noexcept {
        std::filesystem::path path = std::filesystem::path(std::string(filename));
        if (path.empty() || path == "<stdin>") {
            return std::filesystem::current_path() / "__memory__.bas";
        }
        if (path.is_absolute()) {
            return path.lexically_normal();
        }
        return (std::filesystem::current_path() / path).lexically_normal();
    }

    // ==========================================================================
    // String Parsing & Formatting Utilities
    // ==========================================================================

    /// Parse a decimal integer from string. Returns value and success status.
    [[nodiscard]] inline std::pair<int64_t, bool> ParseInteger(const std::string_view &str) noexcept {
        if (str.empty()) {
            return {0, false};
        }

        const char *start = str.data();
        const char *end = start + str.size();
        char *parseEnd = nullptr;

        errno = 0;
        int64_t value = std::strtoll(start, &parseEnd, 10);

        if (errno != 0 || parseEnd != end) {
            return {0, false};
        }

        return {value, true};
    }

    /// Parse a hexadecimal integer from string (with or without "0x" prefix).
    /// Returns value and success status.
    [[nodiscard]] inline std::pair<uint64_t, bool> ParseHexInteger(const std::string_view &str) noexcept {
        if (str.empty()) {
            return {0, false};
        }

        std::string_view cleaned = Trim(str);
        if (cleaned.starts_with("0x") || cleaned.starts_with("0X")) {
            cleaned = cleaned.substr(2);
        }

        for (char c : cleaned) {
            if (!IsHexadecimalDigit(c)) {
                return {0, false};
            }
        }

        if (cleaned.empty()) {
            return {0, false};
        }

        errno = 0;
        uint64_t value = std::strtoull(cleaned.data(), nullptr, 16);

        if (errno != 0) {
            return {0, false};
        }

        return {value, true};
    }

    /// Format integer to hexadecimal string (without "0x" prefix).
    [[nodiscard]] inline std::string FormatHexInteger(uint64_t value, int minWidth = 0) noexcept {
        char buffer[32];
        int written = std::snprintf(buffer, sizeof(buffer), "%0*llX", minWidth, static_cast<unsigned long long>(value));
        return (written > 0) ? std::string(buffer, static_cast<std::size_t>(written)) : std::string();
    }

    /// Format integer to binary string (without "0b" prefix).
    [[nodiscard]] inline std::string FormatBinaryInteger(uint64_t value, int minWidth = 0) noexcept {
        if (value == 0) {
            return minWidth > 0 ? std::string(static_cast<std::size_t>(minWidth), '0') : "0";
        }

        std::string result;
        while (value > 0) {
            result = (char)('0' + (value & 1)) + result;
            value >>= 1;
        }

        if (static_cast<int>(result.size()) < minWidth) {
            result = std::string(static_cast<std::size_t>(minWidth - result.size()), '0') + result;
        }

        return result;
    }

    /// Join strings with separator.
    [[nodiscard]] inline std::string Join(const std::vector<std::string_view> &parts, const std::string_view &sep) noexcept {
        if (parts.empty()) {
            return {};
        }

        std::string result;
        for (std::size_t i = 0; i < parts.size(); ++i) {
            if (i > 0) {
                result.append(sep);
            }
            result.append(parts[i]);
        }

        return result;
    }

    /// Split string by delimiter (no empty strings included).
    [[nodiscard]] inline std::vector<std::string_view> Split(const std::string_view &str, char delimiter) noexcept {
        std::vector<std::string_view> result;
        std::size_t start = 0;

        while (start < str.size()) {
            std::size_t end = str.find(delimiter, start);
            if (end == std::string_view::npos) {
                end = str.size();
            }

            if (start < end) {
                result.push_back(str.substr(start, end - start));
            }

            start = end + 1;
        }

        return result;
    }

    /// Split string by whitespace (skips empty strings).
    [[nodiscard]] inline std::vector<std::string_view> SplitWhitespace(const std::string_view &str) noexcept {
        std::vector<std::string_view> result;
        std::size_t start = 0;

        while (start < str.size()) {
            // Skip leading whitespace
            while (start < str.size() && IsWhitespace(str[start])) {
                ++start;
            }

            if (start >= str.size()) {
                break;
            }

            // Find end of token
            std::size_t end = start;
            while (end < str.size() && !IsWhitespace(str[end])) {
                ++end;
            }

            result.push_back(str.substr(start, end - start));
            start = end;
        }

        return result;
    }

    /// Replace all occurrences of 'from' with 'to' in string.
    [[nodiscard]] inline std::string Replace(const std::string_view &str, const std::string_view &from, const std::string_view &to) noexcept {
        if (from.empty()) {
            return std::string(str);
        }

        std::string result;
        result.reserve(str.size());

        std::size_t start = 0;
        std::size_t pos = 0;

        while ((pos = str.find(from, start)) != std::string_view::npos) {
            result.append(str.substr(start, pos - start));
            result.append(to);
            start = pos + from.size();
        }

        result.append(str.substr(start));
        return result;
    }

    /// Check if string contains substring.
    [[nodiscard]] inline bool Contains(const std::string_view &str, const std::string_view &needle) noexcept {
        return str.find(needle) != std::string_view::npos;
    }

    /// Count occurrences of substring in string.
    [[nodiscard]] inline std::size_t Count(const std::string_view &str, const std::string_view &needle) noexcept {
        if (needle.empty()) {
            return 0;
        }

        std::size_t count = 0;
        std::size_t pos = 0;

        while ((pos = str.find(needle, pos)) != std::string_view::npos) {
            ++count;
            pos += needle.size();
        }

        return count;
    }

    // ==========================================================================
    // String Escaping & Encoding Utilities
    // ==========================================================================

    /// Escape C-string special characters (newline, tab, quote, backslash, etc.)
    [[nodiscard]] inline std::string EscapeCString(const std::string_view &str) noexcept {
        std::string result;
        result.reserve(str.size() * 1.1); // Pessimistic estimate

        for (unsigned char c : str) {
            switch (c) {
            case '\n':
                result.append("\\n");
                break;
            case '\r':
                result.append("\\r");
                break;
            case '\t':
                result.append("\\t");
                break;
            case '\b':
                result.append("\\b");
                break;
            case '\f':
                result.append("\\f");
                break;
            case '"':
                result.append("\\\"");
                break;
            case '\\':
                result.append("\\\\");
                break;
            default:
                if (c < 32 || c >= 127) {
                    char hex[5];
                    std::snprintf(hex, sizeof(hex), "\\x%02X", c);
                    result.append(hex);
                } else {
                    result += static_cast<char>(c);
                }
            }
        }

        return result;
    }

    /// Unescape C-string escape sequences.
    [[nodiscard]] inline std::string UnescapeCString(const std::string_view &str) noexcept {
        std::string result;
        result.reserve(str.size());

        for (std::size_t i = 0; i < str.size(); ++i) {
            if (str[i] == '\\' && i + 1 < str.size()) {
                char next = str[i + 1];
                switch (next) {
                case 'n':
                    result += '\n';
                    ++i;
                    break;
                case 'r':
                    result += '\r';
                    ++i;
                    break;
                case 't':
                    result += '\t';
                    ++i;
                    break;
                case 'b':
                    result += '\b';
                    ++i;
                    break;
                case 'f':
                    result += '\f';
                    ++i;
                    break;
                case '\'':
                    result += '\'';
                    ++i;
                    break;
                case '"':
                    result += '"';
                    ++i;
                    break;
                case '\\':
                    result += '\\';
                    ++i;
                    break;
                case 'x':
                    if (i + 3 < str.size() && IsHexadecimalDigit(str[i + 2]) && IsHexadecimalDigit(str[i + 3])) {
                        std::string hex(str.substr(i + 2, 2));
                        auto [val, ok] = ParseHexInteger(hex);
                        if (ok) {
                            result += static_cast<char>(val);
                            i += 3;
                        } else {
                            result += '\\';
                        }
                    } else {
                        result += '\\';
                    }
                    break;
                default:
                    result += '\\';
                }
            } else {
                result += str[i];
            }
        }

        return result;
    }

} // namespace Util
