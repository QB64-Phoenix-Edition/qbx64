// QBX64 Compiler
// Copyright (c) 2026, QB64 Phoenix Edition Team

#pragma once

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "../runtime/string/qbx_string_util.hpp"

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

} // namespace Util
