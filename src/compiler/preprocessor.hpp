// QBX64 Compiler
// Copyright (c) 2026, QB64 Phoenix Edition Team

#pragma once

#include "diagnostics.hpp"
#include "keywords.hpp"
#include "lexer.hpp"
#include "preproc_expression.hpp"
#include "util.hpp"
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <vector>

#if defined(_WIN32)
struct HINSTANCE__;
extern "C" __declspec(dllimport) unsigned long __stdcall GetModuleFileNameW(struct HINSTANCE__ *hModule, wchar_t *lpFilename, unsigned long nSize);
#elif defined(__APPLE__)
#    include <mach-o/dyld.h>
#elif defined(__linux__)
#    include <limits.h>
#    include <unistd.h>
#endif

namespace QBC {

    enum class FormatPolicy : uint8_t {
        Default = 0,
        Enabled = 1,
        Disabled = 2,
        Invalid = 3,
    };

    struct EmbeddedAsset {
        std::string handle;
        std::string sourcePath;
        std::string resolvedPath;
    };

    struct VersionInfoEntry {
        std::string key;
        std::string value;
        bool numeric = false;
    };

    struct PreprocessMetadata {
        FormatPolicy formatPolicy = FormatPolicy::Default;
        bool defaultArraysDynamic = false;
        bool requireExplicitVariables = false;
        bool requireExplicitArrays = false;
        // 0 = none, 1 = $CONSOLE, 2 = $CONSOLE:ONLY
        int32_t consoleMode = 0;
        // Set by $ASSERTS; controls whether _ASSERT statements emit runtime checks.
        bool assertsEnabled = false;
        // Set by $ASSERTS:CONSOLE; controls whether failed _ASSERT messages are printed to the console.
        bool assertsConsole = false;
        // Set by the $SCREENHIDE metacommand (suppresses auto-creation of the program window).
        bool screenHidden = false;
        // Set by $RESIZE:{OFF,ON,STRETCH,SMOOTH} (-1 if unset; 0=OFF, 1=ON, 2=STRETCH, 3=SMOOTH).
        int32_t resizeMode = -1;
        // Set by $DEBUG; requests debug-info emission in the compiled binary.
        bool debugInfo = false;
        // Set by $ERRORLOCATION; requests per-statement source-line tracking.
        bool errorLocationEnabled = false;
        // Per-location array mode changes produced by $DYNAMIC/$STATIC (and REM $DYNAMIC/REM $STATIC).
        // Each pair is a source location and the new default array mode from that point onward.
        std::vector<std::pair<SourceLocation, bool>> arrayModeChanges;
        // Per-location $CHECKING changes produced by $CHECKING:OFF and $CHECKING:ON.
        // Default is ON (true); each pair records a source location and the new state from that point onward.
        std::vector<std::pair<SourceLocation, bool>> checkingChanges;
        // Per-location $ALIGN changes produced by $ALIGN:OFF and $ALIGN:ON.
        // Default is OFF (false / packed); each pair records a source location and the new default UDT alignment from that point onward.
        std::vector<std::pair<SourceLocation, bool>> alignChanges;

        [[nodiscard]] bool CheckingAt(const SourceLocation &loc) const {
            bool checking = true;
            for (const auto &change : checkingChanges) {
                if (loc.file == change.first.file && loc.line >= change.first.line) {
                    checking = change.second;
                }
            }
            return checking;
        }

        [[nodiscard]] bool AlignAt(const SourceLocation &loc) const {
            bool align = false;
            for (const auto &change : alignChanges) {
                if (loc.file == change.first.file && loc.line >= change.first.line) {
                    align = change.second;
                }
            }
            return align;
        }

        std::vector<EmbeddedAsset> embeddedAssets;
        std::vector<VersionInfoEntry> versionInfo;
        std::vector<std::string> useLibraries;
        std::string exeIconPath;
        bool hasExeIcon = false;
    };

    struct PreprocessResult {
        bool ok = false;
        std::string source;
        PreprocessMetadata metadata;
    };

    struct PreprocessOptions {
        bool requireExplicit = false;
        bool debugInfo = false;
    };

    class Preprocessor {
      public:
        static std::filesystem::path AutoDetectCompilerRoot(const std::filesystem::path &hintPath = {}) {
            std::filesystem::path startPath = std::filesystem::current_path();
#ifdef _WIN32
            std::vector<wchar_t> buffer(1024, L'\0');
            for (;;) {
                unsigned long len = GetModuleFileNameW(nullptr, buffer.data(), static_cast<unsigned long>(buffer.size()));
                if (len == 0) {
                    break;
                }
                if (len < buffer.size()) {
                    startPath = std::filesystem::path(buffer.data()).parent_path();
                    break;
                }
                if (buffer.size() > 1024 * 1024) {
                    break;
                }
                buffer.assign(buffer.size() * 2, L'\0');
            }
#elif defined(__APPLE__)
            uint32_t size = 0;
            _NSGetExecutablePath(nullptr, &size);
            if (size > 0) {
                std::vector<char> buffer(size, '\0');
                if (_NSGetExecutablePath(buffer.data(), &size) == 0) {
                    startPath = std::filesystem::path(buffer.data()).parent_path();
                }
            }
#elif defined(__linux__)
            std::vector<char> buffer(4096, '\0');
            for (;;) {
                ssize_t len = readlink("/proc/self/exe", buffer.data(), buffer.size() - 1);
                if (len <= 0) {
                    break;
                }
                if (static_cast<std::size_t>(len) < buffer.size() - 1) {
                    buffer[static_cast<std::size_t>(len)] = '\0';
                    startPath = std::filesystem::path(buffer.data()).parent_path();
                    break;
                }
                if (buffer.size() > 1024 * 1024) {
                    break;
                }
                buffer.assign(buffer.size() * 2, '\0');
            }
#endif
            if (!hintPath.empty()) {
                std::error_code ec;
                std::filesystem::path p = std::filesystem::absolute(hintPath, ec);
                if (!ec && !std::filesystem::exists(p) && p.extension().empty()) {
#ifdef _WIN32
                    p += ".exe";
#endif
                }
                if (!ec && std::filesystem::exists(p)) {
                    startPath = std::filesystem::is_directory(p) ? p : p.parent_path();
                }
            }
            std::filesystem::path cur = startPath;
            for (int i = 0; i < 12; ++i) {
                if (std::filesystem::exists(cur / "inc") &&
                    (std::filesystem::exists(cur / "src" / "runtime" / "qbx.hpp") || std::filesystem::exists(cur / "lib" / "libqbx64.a"))) {
                    return cur;
                }
                if (!cur.has_parent_path())
                    break;
                std::filesystem::path parent = cur.parent_path();
                if (parent == cur)
                    break;
                cur = parent;
            }
            return std::filesystem::current_path();
        }

        explicit Preprocessor(DiagnosticSink &sink, std::filesystem::path compilerRoot = {}) : sink(sink), compilerRoot_(std::move(compilerRoot)) {
            if (compilerRoot_.empty()) {
                compilerRoot_ = AutoDetectCompilerRoot();
            }
        }

        void SetCompilerRoot(std::filesystem::path compilerRoot) {
            compilerRoot_ = std::move(compilerRoot);
        }

        [[nodiscard]] const std::filesystem::path &CompilerRoot() const noexcept {
            return compilerRoot_;
        }

        PreprocessResult Process(std::string_view source, std::string_view filename, PreprocessOptions options = {}) {
            ResetDefines(options);
            PreprocessResult result;
            std::ostringstream out;

            const std::filesystem::path virtualPath = Util::ResolveVirtualPath(filename);
            const std::string displayInput = (filename.empty() || filename == "<stdin>") ? virtualPath.lexically_normal().string() : std::string(filename);
            ProcessSourceText(source, virtualPath, out, displayInput);

            if (ifStack.size() > 1) {
                const IfFrame &f = ifStack.back();
                sink.Error("unterminated $IF block (missing $ENDIF)", SourceLocation{f.file, f.ifLine, 1});
            }

            result.ok = !sink.HasErrors();
            metadata.defaultArraysDynamic = symbols.GetInteger(PreprocPreset::ArraysDynamic) != 0;
            metadata.requireExplicitVariables = symbols.GetInteger(PreprocPreset::Explicit) != 0;
            metadata.requireExplicitArrays = symbols.GetInteger(PreprocPreset::ExplicitArray) != 0;
            metadata.consoleMode = symbols.GetInteger(PreprocPreset::ConsoleMode);
            metadata.screenHidden = symbols.GetInteger(PreprocPreset::ScreenHide) != 0;
            metadata.assertsEnabled = symbols.GetInteger(PreprocPreset::Asserts) != 0;
            metadata.assertsConsole = symbols.GetInteger(PreprocPreset::AssertsConsole) != 0;
            metadata.debugInfo = symbols.GetInteger(PreprocPreset::Debug) != 0;
            metadata.errorLocationEnabled = symbols.GetInteger(PreprocPreset::ErrorLocation) != 0;
            result.source = out.str();
            result.metadata = metadata;
            return result;
        }

      private:
        struct IfFrame {
            bool parentActive = true;
            bool branchTaken = false;
            bool currentActive = true;
            bool seenElse = false;
            int32_t ifLine = 0;
            std::string file;
        };

        DiagnosticSink &sink;
        PreprocSymbols symbols;
        std::optional<std::size_t> socketScanStart;
        std::unordered_set<std::string> includeOnceFiles;
        std::vector<std::string> includeStack;
        std::vector<IfFrame> ifStack;
        PreprocessMetadata metadata;
        std::filesystem::path compilerRoot_;

        void ResetDefines(PreprocessOptions options) {
            symbols.Reset();
            symbols.SetBoolean(PreprocPreset::Explicit, options.requireExplicit);
            symbols.SetBoolean(PreprocPreset::ExplicitArray, options.requireExplicit);
            symbols.SetBoolean(PreprocPreset::Debug, options.debugInfo);
            socketScanStart.reset();
            ifStack.clear();
            includeOnceFiles.clear();
            includeStack.clear();
            metadata = PreprocessMetadata{};

            // Sentinel frame for root scope.
            ifStack.push_back(IfFrame{});
        }

        [[nodiscard]] bool CurrentBranchActive() const {
            return ifStack.back().currentActive;
        }

        static bool StartsWithKeyword(const std::string &lineUpper, const char *kw) {
            if (!QBX::String::BeginsWith(lineUpper, kw)) {
                return false;
            }
            const size_t n = std::strlen(kw);
            if (lineUpper.size() == n) {
                return true;
            }
            const char c = lineUpper[n];
            return QBX::String::IsWhitespace(c) || c == ':' || c == '(' || c == '#';
        }

        static bool IsValidDefineName(const std::string &name) {
            if (name.empty()) {
                return false;
            }
            if (!(QBX::String::IsAlphabetic(name[0]) || name[0] == '_')) {
                return false;
            }
            for (size_t i = 1; i < name.size(); ++i) {
                if (!(QBX::String::IsAlphanumeric(name[i]) || name[i] == '_')) {
                    return false;
                }
            }
            return true;
        }

        // Parses a $LET assignment of the form "name = expression". The expression
        // may itself contain '=' (e.g. boolean comparisons), so the split point is
        // the first '=' that follows the name.
        static std::pair<std::string, std::string> ParseLetAssignment(const std::string &text) {
            std::size_t i = 0;
            const std::size_t n = text.size();
            while (i < n && QBX::String::IsWhitespace(text[i])) {
                ++i;
            }
            const std::size_t nameStart = i;
            while (i < n && (QBX::String::IsAlphanumeric(text[i]) || text[i] == '_')) {
                ++i;
            }
            if (i == nameStart) {
                return {};
            }
            const std::string name = text.substr(nameStart, i - nameStart);
            while (i < n && QBX::String::IsWhitespace(text[i])) {
                ++i;
            }
            if (i >= n || text[i] != '=') {
                return {};
            }
            ++i;
            const std::string value = QBX::String::TrimCopy(text.substr(i));
            return {name, value};
        }

        static bool EndsWithThen(const std::string &textUpperTrimmed) {
            return QBX::String::EndsWith(textUpperTrimmed, KeywordName(TokenKind::KwThen));
        }

        static std::string ExtractConditionBeforeThen(std::string_view metaText, size_t conditionStart) {
            std::string condition = QBX::String::TrimCopy(metaText.substr(conditionStart));
            if (condition.empty()) {
                return condition;
            }

            const std::string conditionUpper = QBX::String::ToUpper(condition);
            if (EndsWithThen(conditionUpper)) {
                condition = QBX::String::TrimCopy(condition.substr(0, condition.size() - 4));
            }

            return condition;
        }

        static std::string ReadTextFile(const std::filesystem::path &path) {
            std::ifstream in(path, std::ios::binary);
            if (!in) {
                return "";
            }
            return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        }

        static std::string ParseIncludePathArgument(const std::string &arg) {
            std::string text = QBX::String::TrimCopy(arg);
            if (text.empty()) {
                return "";
            }

            // Accept optional ':' after INCLUDE.
            if (!text.empty() && text[0] == ':') {
                text = QBX::String::TrimCopy(text.substr(1));
            }
            if (text.size() < 2) {
                return "";
            }

            const char quote = text.front();
            if (quote != '\'' && quote != '"') {
                return "";
            }
            if (text.back() != quote) {
                return "";
            }
            return text.substr(1, text.size() - 2);
        }

        static bool ParseQuotedString(std::string_view text, std::string &valueOut, size_t &nextPos) {
            std::string trimmed = QBX::String::TrimCopy(text);
            if (trimmed.size() < 2) {
                return false;
            }

            const char quote = trimmed.front();
            if (quote != '\'' && quote != '"') {
                return false;
            }

            size_t endPos = 1;
            while (endPos < trimmed.size() && trimmed[endPos] != quote) {
                ++endPos;
            }
            if (endPos >= trimmed.size()) {
                return false;
            }

            valueOut = trimmed.substr(1, endPos - 1);
            nextPos = endPos + 1;
            return true;
        }

        // Returns a metacommand string argument. If the text is surrounded by
        // matching single or double quotes they are stripped, and doubled quote
        // characters are collapsed into one. Otherwise the trimmed text is
        // returned as-is.
        static std::string UnquoteMetacommandString(std::string_view text) {
            std::string trimmed = QBX::String::TrimCopy(text);
            if (trimmed.size() >= 2) {
                const char first = trimmed.front();
                const char last = trimmed.back();
                if ((first == '\'' || first == '"') && last == first) {
                    std::string result;
                    result.reserve(trimmed.size() - 2);
                    for (size_t i = 1; i + 1 < trimmed.size(); ++i) {
                        char c = trimmed[i];
                        if (c == first && trimmed[i + 1] == first) {
                            result += first;
                            ++i;
                        } else {
                            result += c;
                        }
                    }
                    return result;
                }
            }
            return trimmed;
        }

        static std::string StripOptionalColon(std::string text) {
            text = QBX::String::TrimCopy(text);
            if (!text.empty() && text.front() == ':') {
                text = QBX::String::TrimCopy(text.substr(1));
            }
            return text;
        }

        // Splits a metacommand (with the leading '$' already removed) into a
        // canonical uppercase keyword and the original-cased argument value.
        // Whitespace around an optional ':' separator is ignored, so all of
        // $CONSOLE:ONLY, $CONSOLE : ONLY, $CONSOLE ONLY, and $CONSOLE   :   ON
        // produce keyword Keyword::K_CONSOLE and value Keyword::K_ONLY.
        struct MetaCommand {
            std::string keyword;
            std::string value;
        };

        static MetaCommand ParseMetaCommand(const std::string &metaText) {
            std::string trimmed = QBX::String::TrimCopy(metaText);
            size_t i = 0;
            while (i < trimmed.size() && !QBX::String::IsWhitespace(trimmed[i]) && trimmed[i] != ':') {
                ++i;
            }
            MetaCommand result;
            result.keyword = QBX::String::ToUpper(trimmed.substr(0, i));
            while (i < trimmed.size() && QBX::String::IsWhitespace(trimmed[i])) {
                ++i;
            }
            if (i < trimmed.size() && trimmed[i] == ':') {
                ++i;
                while (i < trimmed.size() && QBX::String::IsWhitespace(trimmed[i])) {
                    ++i;
                }
            }
            result.value = QBX::String::TrimCopy(trimmed.substr(i));
            return result;
        }

        static FormatPolicy ParseFormatPolicy(const std::string &payload) {
            std::string p = QBX::String::ToUpper(QBX::String::TrimCopy(payload));
            if (p == Keyword::K_ON) {
                return FormatPolicy::Enabled;
            }
            if (p == Keyword::K_OFF) {
                return FormatPolicy::Disabled;
            }
            return FormatPolicy::Invalid;
        }

        std::filesystem::path ResolveIncludePath(const std::string &includeArg, const std::string &fromFile, bool allowRawPath = false) {
            std::string includeName = ParseIncludePathArgument(includeArg);
            if (includeName.empty() && allowRawPath) {
                std::string raw = StripOptionalColon(includeArg);
                if (raw.size() >= 2) {
                    const char first = raw.front();
                    const char last = raw.back();
                    if ((first == '\'' || first == '"') && last == first) {
                        raw = raw.substr(1, raw.size() - 2);
                    }
                }
                includeName = QBX::String::TrimCopy(raw);
            }
            if (includeName.empty()) {
                return std::filesystem::path();
            }

            std::filesystem::path includePath(includeName);
            if (includePath.is_absolute() || includePath.has_root_directory()) {
                return includePath.lexically_normal();
            }

            std::filesystem::path baseDir = std::filesystem::path(fromFile).parent_path();
            if (baseDir.empty()) {
                baseDir = std::filesystem::current_path();
            }
            std::filesystem::path candidate = (baseDir / includePath).lexically_normal();
            if (std::filesystem::exists(candidate)) {
                return candidate;
            }

            // Fall back to cwd for repository-relative includes.
            std::filesystem::path cwdCandidate = (std::filesystem::current_path() / includePath).lexically_normal();
            if (std::filesystem::exists(cwdCandidate)) {
                return cwdCandidate;
            }

            std::filesystem::path workspaceCandidate = ResolveWorkspaceRelativePath(includePath, fromFile);
            if (!workspaceCandidate.empty()) {
                return workspaceCandidate;
            }

            if (!includePath.is_absolute() && !includePath.has_root_directory()) {
                // Default compiler include location is 'inc/'
                std::filesystem::path incCandidate = ResolveWorkspaceRelativePath(std::filesystem::path("inc") / includePath, fromFile);
                if (!incCandidate.empty()) {
                    return incCandidate;
                }
            }

            return candidate;
        }

        std::filesystem::path ResolveWorkspaceRelativePath(const std::filesystem::path &relativePath, const std::string &fromFile) const {
            auto searchFrom = [&](std::filesystem::path current) -> std::filesystem::path {
                if (current.empty()) {
                    return std::filesystem::path();
                }
                std::error_code ec;
                current = std::filesystem::weakly_canonical(current, ec);
                if (ec) {
                    current = current.lexically_normal();
                }

                while (true) {
                    const std::filesystem::path candidate = (current / relativePath).lexically_normal();
                    if (std::filesystem::exists(candidate)) {
                        return candidate;
                    }
                    const std::filesystem::path parent = current.parent_path();
                    if (parent.empty() || parent == current) {
                        break;
                    }
                    current = parent;
                }

                return std::filesystem::path();
            };

            std::filesystem::path fromCandidate = searchFrom(std::filesystem::path(fromFile).parent_path());
            if (!fromCandidate.empty()) {
                return fromCandidate;
            }
            std::filesystem::path cwdCandidate = searchFrom(std::filesystem::current_path());
            if (!cwdCandidate.empty()) {
                return cwdCandidate;
            }
            if (!compilerRoot_.empty()) {
                return searchFrom(compilerRoot_);
            }
            return std::filesystem::path();
        }

        std::filesystem::path ResolveUseLibraryPath(const std::string &libraryName, const std::string &fromFile) const {
            const std::string cleanName = QBX::String::TrimCopy(libraryName);
            if (cleanName.empty()) {
                return std::filesystem::path();
            }

            static constexpr std::array<const char *, 8> kCandidates = {
                "inc/{name}.bi",        "inc/{name}.bas",       "inc/{name}.bm",         "inc/{name}/index.bi",
                "inc/{name}/index.bas", "inc/{name}/{name}.bi", "inc/{name}/{name}.bas", "inc/{name}/{name}.bm",
            };

            for (const char *pattern : kCandidates) {
                std::string rel = pattern;
                while (rel.find("{name}") != std::string::npos) {
                    rel.replace(rel.find("{name}"), 6, cleanName);
                }
                std::filesystem::path resolved = ResolveWorkspaceRelativePath(rel, fromFile);
                if (!resolved.empty()) {
                    return resolved;
                }
            }

            return std::filesystem::path();
        }

        bool RegisterEmbeddedAsset(const std::string &metaText, const std::string &filename, int32_t lineNo) {
            auto errAt = [&](const std::string &msg) { sink.Error(msg, SourceLocation{filename, lineNo, 1}); };

            std::string payload = StripOptionalColon(metaText.substr(5));
            std::string sourcePath;
            size_t nextPos = 0;
            if (!ParseQuotedString(payload, sourcePath, nextPos)) {
                errAt("invalid $EMBED syntax; expected $EMBED:'file','handle'");
                return false;
            }

            payload = QBX::String::TrimCopy(payload.substr(nextPos));
            if (payload.empty() || payload.front() != ',') {
                errAt("invalid $EMBED syntax; expected $EMBED:'file','handle'");
                return false;
            }
            payload = QBX::String::TrimCopy(payload.substr(1));

            std::string handle;
            nextPos = 0;
            if (!ParseQuotedString(payload, handle, nextPos)) {
                errAt("invalid $EMBED syntax; expected quoted handle");
                return false;
            }

            if (handle.empty() || !QBX::String::IsAlphabetic(handle.front())) {
                errAt("$EMBED handle must start with a letter");
                return false;
            }
            for (char ch : handle) {
                if (!QBX::String::IsAlphanumeric(ch)) {
                    errAt("$EMBED handle must contain only letters and digits");
                    return false;
                }
            }

            for (const EmbeddedAsset &asset : metadata.embeddedAssets) {
                if (QBX::String::ToUpper(asset.handle) == QBX::String::ToUpper(handle)) {
                    errAt("duplicate $EMBED handle: " + handle);
                    return false;
                }
            }

            std::filesystem::path resolvedPath = ResolveIncludePath(sourcePath, filename, true);
            if (resolvedPath.empty() || !std::filesystem::exists(resolvedPath)) {
                errAt("embedded file not found: " + sourcePath);
                return false;
            }

            metadata.embeddedAssets.push_back(EmbeddedAsset{handle, sourcePath, Util::NormalizePath(resolvedPath)});
            return true;
        }

        bool RegisterExeIcon(const std::string &metaText, const std::string &filename, int32_t lineNo) {
            auto errAt = [&](const std::string &msg) { sink.Error(msg, SourceLocation{filename, lineNo, 1}); };

            std::string iconArg = StripOptionalColon(metaText.substr(7));
            std::filesystem::path resolvedPath = ResolveIncludePath(iconArg, filename);
            if (resolvedPath.empty() || !std::filesystem::exists(resolvedPath)) {
                errAt("invalid $EXEICON syntax or file not found");
                return false;
            }

            metadata.exeIconPath = Util::NormalizePath(resolvedPath);
            metadata.hasExeIcon = true;
            return true;
        }

        bool RegisterVersionInfo(const std::string &metaText, const std::string &filename, int32_t lineNo) {
            auto errAt = [&](const std::string &msg) { sink.Error(msg, SourceLocation{filename, lineNo, 1}); };

            std::string payload = StripOptionalColon(metaText.substr(11));
            const size_t eqPos = payload.find('=');
            if (eqPos == std::string::npos || eqPos == 0 || eqPos + 1 >= payload.size()) {
                errAt("invalid $VERSIONINFO syntax; expected $VERSIONINFO:key=value");
                return false;
            }

            std::string key = QBX::String::ToUpper(QBX::String::TrimCopy(payload.substr(0, eqPos)));
            std::string valueText = QBX::String::TrimCopy(payload.substr(eqPos + 1));
            bool numeric = false;
            std::string value;
            if (!valueText.empty() && (valueText.front() == '\'' || valueText.front() == '"')) {
                size_t nextPos = 0;
                if (!ParseQuotedString(valueText, value, nextPos)) {
                    errAt("invalid $VERSIONINFO value");
                    return false;
                }
            } else {
                value = valueText;
                numeric = key.find('#') != std::string::npos;
            }

            bool replaced = false;
            for (VersionInfoEntry &entry : metadata.versionInfo) {
                if (entry.key == key) {
                    entry.value = value;
                    entry.numeric = numeric;
                    replaced = true;
                    break;
                }
            }
            if (!replaced) {
                metadata.versionInfo.push_back(VersionInfoEntry{key, value, numeric});
            }
            return true;
        }

        bool IncludeResolvedFile(const std::filesystem::path &includePath, const std::string &filename, int32_t lineNo, std::ostringstream &out) {
            auto errAt = [&](const std::string &msg) { sink.Error(msg, SourceLocation{filename, lineNo, 1}); };

            if (includePath.empty()) {
                errAt("invalid $INCLUDE syntax; expected quoted path");
                return false;
            }

            const std::string normalized = Util::NormalizePath(includePath);
            const std::string logicalPath = includePath.lexically_normal().string();
            if (includeOnceFiles.find(logicalPath) != includeOnceFiles.end()) {
                return true;
            }

            if (std::find(includeStack.begin(), includeStack.end(), normalized) != includeStack.end()) {
                errAt("circular include detected: " + normalized);
                return false;
            }

            if (!std::filesystem::exists(includePath)) {
                errAt("include file not found: " + includePath.generic_string());
                return false;
            }

            const std::string includeText = ReadTextFile(includePath);
            if (includeText.empty() && std::filesystem::file_size(includePath) > 0) {
                errAt("failed to read include file: " + includePath.string());
                return false;
            }

            ProcessSourceText(includeText, includePath, out);
            return true;
        }

        void ProcessSourceText(std::string_view source, const std::filesystem::path &filePath, std::ostringstream &out, std::string_view displayFile = {}) {
            const std::string normalizedFile = Util::NormalizePath(filePath);
            const std::string logicalFile =
                displayFile.empty() ? filePath.lexically_normal().string() : std::string(std::filesystem::path(displayFile).lexically_normal().string());
            includeStack.push_back(normalizedFile);

            // Emit a file-start location marker so the lexer can reset its filename/line.
            // Keep the user-facing path stable (as provided by the caller) for diagnostics.
            out << '\x01' << 1 << ' ' << '"' << logicalFile << '"' << '\n';

            std::istringstream input{std::string(source)};
            std::string line;
            int32_t lineNo = 0;

            while (std::getline(input, line)) {
                ++lineNo;
                if (!line.empty() && line.back() == '\r') {
                    line.pop_back();
                }

                const std::string meta = ExtractMetaContent(line);
                if (!meta.empty()) {
                    ObserveSocketCalls(out.view());
                    HandleMetaCommand(meta, logicalFile, lineNo, out);
                    out << '\n';
                    FinishSocketScan(out.view());
                    continue;
                }

                if (!CurrentBranchActive()) {
                    out << '\n';
                    FinishSocketScan(out.view());
                    continue;
                }

                if (IsBareFormatMeta(line)) {
                    sink.Error("Metacommand '$FORMAT' must appear in a comment", SourceLocation{logicalFile, lineNo, 1});
                    out << '\n';
                    FinishSocketScan(out.view());
                    continue;
                }

                ProcessBasicLine(line, out);
            }

            includeStack.pop_back();
        }

        [[nodiscard]] bool IsBareFormatMeta(std::string_view lineText) const {
            const std::string trimmed = QBX::String::TrimCopy(lineText);
            if (trimmed.empty() || trimmed.front() != '$') {
                return false;
            }
            const std::string meta = QBX::String::TrimCopy(trimmed.substr(1));
            return ParseMetaCommand(meta).keyword == KeywordNameNoDollar(TokenKind::MetaFormat);
        }

        std::string ExtractMetaContent(std::string_view lineText) const {
            const std::string trimmed = QBX::String::TrimCopy(lineText);
            if (trimmed.empty()) {
                return "";
            }
            if (trimmed.front() == '$') {
                const std::string meta = QBX::String::TrimCopy(trimmed.substr(1));
                if (IsBareFormatMeta(trimmed)) {
                    return "";
                }
                return meta;
            }

            // DOS BASIC metacommands support their historical comment form. QB64-PE's
            // formatter-only $FORMAT directive is also comment-only.
            auto maybeCommentMeta = [&](std::string_view s) -> std::string {
                std::string rest = QBX::String::TrimCopy(s);
                if (rest.empty() || rest.front() != '$') {
                    return "";
                }
                std::string meta = QBX::String::TrimCopy(rest.substr(1));
                const auto cmd = ParseMetaCommand(meta);
                if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaInclude) || cmd.keyword == KeywordNameNoDollar(TokenKind::MetaStatic) ||
                    cmd.keyword == KeywordNameNoDollar(TokenKind::MetaDynamic)) {
                    return meta;
                }
                if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaFormat) && ParseFormatPolicy(cmd.value) != FormatPolicy::Invalid) {
                    return meta;
                }
                return "";
            };

            std::string upper = QBX::String::ToUpper(trimmed);
            if (QBX::String::BeginsWith(upper, KeywordName(TokenKind::KwRem))) {
                return maybeCommentMeta(trimmed.substr(3));
            }
            if (trimmed.front() == '\'') {
                return maybeCommentMeta(trimmed.substr(1));
            }
            return "";
        }

        [[nodiscard]] PreprocValue EvaluateExpression(const std::string &expr, const SourceLocation &loc) const {
            PreprocExpressionEvaluator eval(symbols, sink, loc);
            return eval.Evaluate(expr);
        }

        [[nodiscard]] bool EvalCondition(const std::string &expr, const SourceLocation &loc) const {
            PreprocExpressionEvaluator eval(symbols, sink, loc);
            return eval.EvaluateToBool(expr);
        }

        [[nodiscard]] bool IsReservedDefineName(const std::string &name) const {
            return FindPreprocPreset(name).has_value() || KeywordFromName(name) != TokenKind::Identifier;
        }

        void RequestConsoleMode(PreprocConsoleMode mode) {
            if (static_cast<int32_t>(mode) > symbols.GetInteger(PreprocPreset::ConsoleMode)) {
                symbols.SetMode(mode);
            }
        }

        void SetResizeMode(PreprocResizeMode mode) {
            symbols.SetMode(mode);
            // The public default is OFF. Link metadata still distinguishes an explicit OFF from no directive.
            metadata.resizeMode = static_cast<int32_t>(mode);
        }

        void ObserveSocketCalls(std::string_view source) {
            if (!socketScanStart) {
                return;
            }

            // Scan the emitted logical line so the lexer sees continuations, comments and include markers together.
            CollectingDiagnosticSink scanSink;
            Lexer lexer(source.substr(*socketScanStart), {}, scanSink);
            bool inData = false;
            bool afterDot = false;
            bool afterSocketFunction = false;
            for (Token token = lexer.NextToken(); token.kind != TokenKind::Eof; token = lexer.NextToken()) {
                if (token.kind == TokenKind::Newline || token.kind == TokenKind::Colon) {
                    inData = false;
                } else if (token.kind == TokenKind::KwData) {
                    inData = true;
                }

                if (!inData && afterSocketFunction && token.kind == TokenKind::LParen) {
                    symbols.SetBoolean(PreprocPreset::Sockets, true);
                    socketScanStart.reset();
                    return;
                }
                afterSocketFunction = !inData && !afterDot && (token.builtinId == BuiltinId::OpenHost || token.builtinId == BuiltinId::OpenClient);
                afterDot = token.kind == TokenKind::Dot;
            }
        }

        void FinishSocketScan(std::string_view source) {
            ObserveSocketCalls(source);
            socketScanStart.reset();
        }

        void ProcessBasicLine(const std::string &line, std::ostringstream &out) {
            const std::string trimmed = QBX::String::TrimCopy(line);
            const std::string upper = QBX::String::ToUpper(trimmed);
            std::string_view emitted = trimmed.empty() ? std::string_view{} : std::string_view{line};

            if (StartsWithKeyword(upper, "OPTION _EXPLICITARRAY")) {
                symbols.SetBoolean(PreprocPreset::ExplicitArray, true);
                emitted = {};
            } else if (StartsWithKeyword(upper, "OPTION _EXPLICIT")) {
                symbols.SetBoolean(PreprocPreset::Explicit, true);
                symbols.SetBoolean(PreprocPreset::ExplicitArray, true);
                emitted = {};
            }

            const bool mayContinue = !emitted.empty() && trimmed.ends_with('_');
            if (!socketScanStart && symbols.GetInteger(PreprocPreset::Sockets) == 0 &&
                (mayContinue || upper.find(Keyword::K__OPENCLIENT) != std::string::npos || upper.find(Keyword::K__OPENHOST) != std::string::npos)) {
                socketScanStart = out.view().size();
            }
            out << emitted << '\n';
            if (!mayContinue) {
                FinishSocketScan(out.view());
            }
        }

        void HandleMetaCommand(std::string meta, const std::string &filename, int32_t lineNo, std::ostringstream &out) {
            auto errAt = [&](const std::string &msg) { sink.Error(msg, SourceLocation{filename, lineNo, 1}); };
            auto warnAt = [&](const std::string &msg) { sink.Warning(msg, SourceLocation{filename, lineNo, 1}); };
            auto noteAt = [&](const std::string &msg) { sink.Note(msg, SourceLocation{filename, lineNo, 1}); };

            const std::string trimmedMeta = QBX::String::TrimCopy(meta);
            const auto cmd = ParseMetaCommand(trimmedMeta);
            const std::string upperValue = QBX::String::ToUpper(cmd.value);

            // $IF / $ELSEIF / $ELSE / $ENDIF control the preprocessor branch stack
            // and are always processed, even when a branch is inactive.
            if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaIf)) {
                const bool parentActive = CurrentBranchActive();
                auto pushRecoveryFrame = [&]() {
                    IfFrame recovery{parentActive, false, false, false, lineNo, filename};
                    ifStack.push_back(recovery);
                };

                if (!EndsWithThen(upperValue)) {
                    errAt("$IF without THEN");
                    pushRecoveryFrame();
                    return;
                }
                std::string condText = ExtractConditionBeforeThen(cmd.value, 0);
                if (condText.empty()) {
                    errAt("$IF condition is empty");
                    pushRecoveryFrame();
                    return;
                }
                bool cond = false;
                if (parentActive) {
                    cond = EvalCondition(condText, SourceLocation{filename, lineNo, 1});
                }
                IfFrame frame{parentActive, cond, parentActive && cond, false, lineNo, filename};
                ifStack.push_back(frame);
                return;
            }

            if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaElseIf)) {
                if (ifStack.size() <= 1) {
                    errAt("$ELSEIF without matching $IF");
                    return;
                }
                if (!EndsWithThen(upperValue)) {
                    errAt("$ELSEIF without THEN");
                    return;
                }
                std::string condText = ExtractConditionBeforeThen(cmd.value, 0);
                if (condText.empty()) {
                    errAt("$ELSEIF condition is empty");
                    return;
                }
                IfFrame &frame = ifStack.back();
                if (frame.seenElse) {
                    errAt("$ELSEIF after $ELSE is not allowed");
                    frame.currentActive = false;
                    return;
                }
                if (!frame.parentActive || frame.branchTaken) {
                    frame.currentActive = false;
                    return;
                }

                const bool cond = EvalCondition(condText, SourceLocation{filename, lineNo, 1});
                frame.currentActive = cond;
                if (cond) {
                    frame.branchTaken = true;
                }
                return;
            }

            if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaElse)) {
                if (ifStack.size() <= 1) {
                    errAt("$ELSE without matching $IF");
                    return;
                }
                IfFrame &frame = ifStack.back();
                if (frame.seenElse) {
                    errAt("duplicate $ELSE in same $IF block");
                    frame.currentActive = false;
                    return;
                }
                frame.seenElse = true;
                frame.currentActive = frame.parentActive && !frame.branchTaken;
                frame.branchTaken = true;
                return;
            }

            if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaEndIf) || (cmd.keyword == Keyword::K_END && upperValue == Keyword::K_IF)) {
                if (ifStack.size() <= 1) {
                    errAt("$ENDIF without matching $IF");
                    return;
                }
                ifStack.pop_back();
                return;
            }

            if (!CurrentBranchActive()) {
                return;
            }

            if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaPrint) || cmd.keyword == KeywordNameNoDollar(TokenKind::MetaWarning)) {
                if (cmd.value.empty()) {
                    errAt("$PRINT/$WARNING requires an expression");
                    return;
                }
                PreprocValue value = EvaluateExpression(cmd.value, SourceLocation{filename, lineNo, 1});
                if (sink.HasErrors()) {
                    return;
                }
                const std::string text = value.IsString() ? value.AsString() : std::to_string(value.AsInt());
                if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaPrint)) {
                    noteAt(text);
                } else {
                    warnAt(text);
                }
                return;
            }

            if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaLet)) {
                const auto let = ParseLetAssignment(cmd.value);
                if (let.first.empty()) {
                    errAt("invalid $LET syntax; expected $LET name = value");
                    return;
                }
                const std::string name = QBX::String::ToUpper(QBX::String::TrimCopy(let.first));
                if (IsReservedDefineName(name)) {
                    errAt("preprocessor symbol '" + name + "' is read-only");
                    return;
                }
                if (!IsValidDefineName(name)) {
                    errAt("invalid $LET symbol name");
                    return;
                }
                PreprocValue value = EvaluateExpression(let.second, SourceLocation{filename, lineNo, 1});
                if (sink.HasErrors()) {
                    return;
                }
                symbols.SetUserName(name, std::move(value));
                return;
            }

            if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaError)) {
                std::string message = UnquoteMetacommandString(cmd.value);
                if (message.empty()) {
                    message = "$ERROR triggered";
                }
                errAt(message);
                return;
            }

            if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaErrorLocation)) {
                if (!cmd.value.empty()) {
                    errAt("invalid $ERRORLOCATION syntax; expected no arguments");
                    return;
                }
                symbols.SetBoolean(PreprocPreset::ErrorLocation, true);
                return;
            }

            if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaStatic)) {
                if (!cmd.value.empty()) {
                    errAt("invalid $STATIC syntax; expected no arguments");
                    return;
                }
                symbols.SetBoolean(PreprocPreset::ArraysDynamic, false);
                metadata.arrayModeChanges.emplace_back(SourceLocation{filename, lineNo, 1}, false);
                return;
            }
            if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaDynamic)) {
                if (!cmd.value.empty()) {
                    errAt("invalid $DYNAMIC syntax; expected no arguments");
                    return;
                }
                symbols.SetBoolean(PreprocPreset::ArraysDynamic, true);
                metadata.arrayModeChanges.emplace_back(SourceLocation{filename, lineNo, 1}, true);
                return;
            }
            if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaFormat)) {
                metadata.formatPolicy = ParseFormatPolicy(cmd.value);
                if (metadata.formatPolicy == FormatPolicy::Invalid) {
                    errAt("invalid $FORMAT argument; expected ON or OFF");
                    metadata.formatPolicy = FormatPolicy::Default;
                }
                return;
            }
            if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaChecking)) {
                if (upperValue == Keyword::K_ON) {
                    symbols.SetBoolean(PreprocPreset::Checking, true);
                    metadata.checkingChanges.emplace_back(SourceLocation{filename, lineNo, 1}, true);
                    return;
                }
                if (upperValue == Keyword::K_OFF) {
                    symbols.SetBoolean(PreprocPreset::Checking, false);
                    metadata.checkingChanges.emplace_back(SourceLocation{filename, lineNo, 1}, false);
                    return;
                }
                errAt("invalid $CHECKING argument; expected ON or OFF");
                return;
            }

            if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaAlign)) {
                if (upperValue == Keyword::K_ON) {
                    symbols.SetBoolean(PreprocPreset::Align, true);
                    metadata.alignChanges.emplace_back(SourceLocation{filename, lineNo, 1}, true);
                    return;
                }
                if (upperValue == Keyword::K_OFF) {
                    symbols.SetBoolean(PreprocPreset::Align, false);
                    metadata.alignChanges.emplace_back(SourceLocation{filename, lineNo, 1}, false);
                    return;
                }
                errAt("invalid $ALIGN argument; expected ON or OFF");
                return;
            }

            if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaConsole)) {
                if (upperValue.empty()) {
                    RequestConsoleMode(PreprocConsoleMode::Enabled);
                    return;
                }
                if (upperValue == Keyword::K_ONLY) {
                    RequestConsoleMode(PreprocConsoleMode::Only);
                    return;
                }
                errAt("invalid $CONSOLE argument; expected ONLY or no argument");
                return;
            }
            if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaAsserts)) {
                if (upperValue.empty()) {
                    symbols.SetBoolean(PreprocPreset::Asserts, true);
                    symbols.SetBoolean(PreprocPreset::AssertsConsole, false);
                    return;
                }
                if (upperValue == Keyword::K_CONSOLE) {
                    symbols.SetBoolean(PreprocPreset::Asserts, true);
                    symbols.SetBoolean(PreprocPreset::AssertsConsole, true);
                    RequestConsoleMode(PreprocConsoleMode::Enabled);
                    return;
                }
                errAt("invalid $ASSERTS argument; expected CONSOLE or no argument");
                return;
            }
            if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaDebug)) {
                if (!cmd.value.empty()) {
                    errAt("invalid $DEBUG syntax; expected no arguments");
                    return;
                }
                symbols.SetBoolean(PreprocPreset::Debug, true);
                return;
            }

            if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaScreenhide)) {
                if (!cmd.value.empty()) {
                    errAt("invalid $SCREENHIDE syntax; expected no arguments");
                    return;
                }
                symbols.SetBoolean(PreprocPreset::ScreenHide, true);
                return;
            }
            if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaScreenshow)) {
                if (!cmd.value.empty()) {
                    errAt("invalid $SCREENSHOW syntax; expected no arguments");
                    return;
                }
                symbols.SetBoolean(PreprocPreset::ScreenHide, false);
                return;
            }
            if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaResize)) {
                if (upperValue == Keyword::K_ON) {
                    SetResizeMode(PreprocResizeMode::On);
                    return;
                }
                if (upperValue == Keyword::K_OFF) {
                    SetResizeMode(PreprocResizeMode::Off);
                    return;
                }
                if (upperValue == Keyword::K_STRETCH) {
                    SetResizeMode(PreprocResizeMode::Stretch);
                    return;
                }
                if (upperValue == Keyword::K_SMOOTH) {
                    SetResizeMode(PreprocResizeMode::Smooth);
                    return;
                }
                errAt("invalid $RESIZE argument; expected ON, OFF, STRETCH, or SMOOTH");
                return;
            }

            if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaIncludeOnce)) {
                if (!cmd.value.empty()) {
                    errAt("invalid $INCLUDEONCE syntax; expected no arguments");
                    return;
                }
                includeOnceFiles.insert(filename);
                return;
            }

            if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaInclude)) {
                if (cmd.value.empty()) {
                    errAt("invalid $INCLUDE syntax; expected file path");
                    return;
                }
                const std::filesystem::path includePath = ResolveIncludePath(cmd.value, filename);
                IncludeResolvedFile(includePath, filename, lineNo, out);
                out << '\x01' << lineNo << ' ' << '"' << filename << '"' << '\n';
                return;
            }

            if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaColor)) {
                if (upperValue == "0" || upperValue == "32") {
                    const std::filesystem::path colorFile = ResolveWorkspaceRelativePath(
                        upperValue == "0" ? std::filesystem::path("inc/color0.bi") : std::filesystem::path("inc/color32.bi"), filename);
                    if (colorFile.empty()) {
                        errAt("support include file not found for $COLOR:" + upperValue);
                        return;
                    }
                    IncludeResolvedFile(colorFile, filename, lineNo, out);
                    out << '\x01' << lineNo << ' ' << '"' << filename << '"' << '\n';
                    return;
                }
                errAt("invalid $COLOR argument; expected 0 or 32");
                return;
            }

            if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaEmbed)) {
                RegisterEmbeddedAsset(trimmedMeta, filename, lineNo);
                return;
            }

            if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaExeIcon)) {
                RegisterExeIcon(trimmedMeta, filename, lineNo);
                return;
            }

            if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaUnstable)) {
                // $UNSTABLE:TYPEFIELDS is active natively; MIDI and HTTP were stabilized
                // in QB64-PE and remain accepted; unknown tags are rejected.
                if (cmd.value.empty()) {
                    errAt("invalid $UNSTABLE syntax; expected a feature tag");
                    return;
                }
                if (upperValue == Keyword::K_TYPEFIELDS || upperValue == "MIDI" || upperValue == "HTTP") {
                    return;
                }
                errAt("unknown $UNSTABLE feature tag: " + cmd.value);
                return;
            }

            if (cmd.keyword == "MIDISOUNDFONT") {
                errAt("$MIDISOUNDFONT is deprecated and not supported; use _MIDISOUNDBANK instead");
                return;
            }

            if (cmd.keyword == "NOPREFIX") {
                errAt("$NOPREFIX is deprecated and not supported; use underscore-prefixed keywords");
                return;
            }

            if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaUseLibrary)) {
                std::string parsedLibrary;
                size_t nextPos = 0;
                if (!ParseQuotedString(cmd.value, parsedLibrary, nextPos)) {
                    errAt("invalid $USELIBRARY syntax; expected quoted library name");
                    return;
                }
                std::filesystem::path libraryPath = ResolveUseLibraryPath(parsedLibrary, filename);
                if (libraryPath.empty()) {
                    errAt("library not found for $USELIBRARY: " + parsedLibrary);
                    return;
                }
                metadata.useLibraries.push_back(parsedLibrary);
                IncludeResolvedFile(libraryPath, filename, lineNo, out);
                out << '\x01' << lineNo << ' ' << '"' << filename << '"' << '\n';
                return;
            }

            if (cmd.keyword == KeywordNameNoDollar(TokenKind::MetaVersionInfo)) {
                RegisterVersionInfo(trimmedMeta, filename, lineNo);
                return;
            }

            errAt("unknown metacommand: $" + trimmedMeta);
        }
    };

} // namespace QBC
