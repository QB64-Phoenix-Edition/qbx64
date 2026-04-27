// QBX64 Compiler
// Copyright (c) 2026 Samuel Gomes

#pragma once

#include "diagnostics.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace QBC {

    enum class FormatPolicy : uint8_t {
        Default = 0,
        Enabled = 1,
        Disabled = 2,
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
        bool defaultArraysDynamic = true;
        bool requireExplicitVariables = false;
        bool requireExplicitArrays = false;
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

    class Preprocessor {
      public:
        explicit Preprocessor(DiagnosticSink &sink) : sink(sink) {
            ResetDefines();
        }

        PreprocessResult Process(std::string_view source, std::string_view filename) {
            ResetDefines();
            PreprocessResult result;
            std::ostringstream out;

            const std::filesystem::path virtualPath = ResolveVirtualPath(filename);
            const std::filesystem::path constantsPath = ResolveWorkspaceRelativePath(std::filesystem::path("inc/internal/constants.bi"), virtualPath.string());
            const std::string normalizedInput = NormalizePath(virtualPath);
            const std::string normalizedConstants = constantsPath.empty() ? std::string() : NormalizePath(constantsPath);

            if (constantsPath.empty() || !std::filesystem::exists(constantsPath)) {
                sink.Error("auto-include file not found: inc/internal/constants.bi", SourceLocation{virtualPath.string(), 1, 1});
            } else if (normalizedInput != normalizedConstants) {
                IncludeResolvedFile(constantsPath, virtualPath.string(), 1, out);
            }
            ProcessSourceText(source, virtualPath, out);

            if (ifStack.size() > 1) {
                const IfFrame &f = ifStack.back();
                sink.Error("unterminated $IF block (missing $ENDIF)", SourceLocation{f.file, f.ifLine, 1});
            }

            result.ok = !sink.HasErrors();
            auto arraysMode = defines.find("_DEFAULT_ARRAYS_DYNAMIC_");
            if (arraysMode != defines.end()) {
                metadata.defaultArraysDynamic = arraysMode->second != 0;
            } else {
                metadata.defaultArraysDynamic = true;
            }
            auto explicitVars = defines.find("_EXPLICIT_");
            metadata.requireExplicitVariables = (explicitVars != defines.end()) && (explicitVars->second != 0);
            auto explicitArrays = defines.find("_EXPLICITARRAY_");
            metadata.requireExplicitArrays = (explicitArrays != defines.end()) && (explicitArrays->second != 0);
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
        std::unordered_map<std::string, int32_t> defines;
        std::unordered_set<std::string> includeOnceFiles;
        std::vector<std::string> includeStack;
        std::vector<IfFrame> ifStack;
        PreprocessMetadata metadata;

        void ResetDefines() {
            defines.clear();
            ifStack.clear();
            includeOnceFiles.clear();
            includeStack.clear();
            metadata = PreprocessMetadata{};

            // Sentinel frame for root scope.
            ifStack.push_back(IfFrame{});

#ifdef _WIN32
            defines["WIN"] = 1;
            defines["WINDOWS"] = 1;
#else
            defines["WIN"] = 0;
            defines["WINDOWS"] = 0;
#endif

#ifdef __APPLE__
            defines["MACOSX"] = 1;
            defines["MAC"] = 1;
            defines["LINUX"] = 0;
            defines["LNX"] = 0;
#elif defined(__linux__)
            defines["MACOSX"] = 0;
            defines["MAC"] = 0;
            defines["LINUX"] = 1;
            defines["LNX"] = 1;
#else
            defines["MACOSX"] = 0;
            defines["MAC"] = 0;
            defines["LINUX"] = 0;
            defines["LNX"] = 0;
#endif

            defines["32BIT"] = (sizeof(void *) == 4) ? 1 : 0;
            defines["64BIT"] = (sizeof(void *) == 8) ? 1 : 0;
#if defined(__aarch64__) || defined(_M_ARM64) || defined(__arm__) || defined(_M_ARM)
            defines["_ARM_"] = 1;
#else
            defines["_ARM_"] = 0;
#endif

            defines["_DEBUG_"] = 0;
            defines["_DEFAULT_ARRAYS_DYNAMIC_"] = 1;
            defines["_ASSERTS_"] = 0;
            defines["_CONSOLE_"] = 0;
            defines["_SOCKETS_"] = 0;
            defines["_EXPLICIT_"] = 0;
            defines["_EXPLICITARRAY_"] = 0;
        }

        bool CurrentBranchActive() const {
            return ifStack.back().currentActive;
        }

        static std::string Trim(std::string_view text) {
            size_t b = 0;
            size_t e = text.size();
            while (b < e && std::isspace(static_cast<unsigned char>(text[b]))) {
                ++b;
            }
            while (e > b && std::isspace(static_cast<unsigned char>(text[e - 1]))) {
                --e;
            }
            return std::string(text.substr(b, e - b));
        }

        static std::string ToUpper(std::string text) {
            std::transform(text.begin(), text.end(), text.begin(), [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });
            return text;
        }

        static bool ParseInt(std::string_view text, int32_t &value) {
            std::string trimmed = Trim(text);
            if (trimmed.empty()) {
                return false;
            }
            char *end = nullptr;
            long parsed = std::strtol(trimmed.c_str(), &end, 10);
            if (end == nullptr || *end != '\0') {
                return false;
            }
            value = static_cast<int32_t>(parsed);
            return true;
        }

        static bool StartsWithKeyword(const std::string &lineUpper, const char *kw) {
            const size_t n = std::strlen(kw);
            if (lineUpper.size() < n || lineUpper.compare(0, n, kw) != 0) {
                return false;
            }
            if (lineUpper.size() == n) {
                return true;
            }
            const char c = lineUpper[n];
            return std::isspace(static_cast<unsigned char>(c)) || c == ':' || c == '(' || c == '#';
        }

        static bool IsValidDefineName(const std::string &name) {
            if (name.empty()) {
                return false;
            }
            if (!(std::isalpha(static_cast<unsigned char>(name[0])) || name[0] == '_')) {
                return false;
            }
            for (size_t i = 1; i < name.size(); ++i) {
                const unsigned char ch = static_cast<unsigned char>(name[i]);
                if (!(std::isalnum(ch) || ch == '_')) {
                    return false;
                }
            }
            return true;
        }

        static bool EndsWithThen(const std::string &textUpperTrimmed) {
            if (textUpperTrimmed.size() < 4) {
                return false;
            }
            return textUpperTrimmed.compare(textUpperTrimmed.size() - 4, 4, "THEN") == 0;
        }

        static std::filesystem::path ResolveVirtualPath(std::string_view filename) {
            std::filesystem::path p = std::filesystem::path(std::string(filename));
            if (p.empty() || p == "<stdin>") {
                return std::filesystem::current_path() / "__memory__.bas";
            }
            if (p.is_absolute()) {
                return p.lexically_normal();
            }
            return (std::filesystem::current_path() / p).lexically_normal();
        }

        static std::string NormalizePath(const std::filesystem::path &p) {
            std::error_code ec;
            std::filesystem::path normalized = std::filesystem::weakly_canonical(p, ec);
            if (ec) {
                normalized = p.lexically_normal();
            }
            return normalized.string();
        }

        static std::string ReadTextFile(const std::filesystem::path &path) {
            std::ifstream in(path, std::ios::binary);
            if (!in) {
                return "";
            }
            return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        }

        static std::string ParseIncludePathArgument(const std::string &arg) {
            std::string text = Trim(arg);
            if (text.empty()) {
                return "";
            }

            // Accept optional ':' after INCLUDE.
            if (!text.empty() && text[0] == ':') {
                text = Trim(text.substr(1));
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
            std::string trimmed = Trim(text);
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

        static std::string StripOptionalColon(std::string text) {
            text = Trim(text);
            if (!text.empty() && text.front() == ':') {
                text = Trim(text.substr(1));
            }
            return text;
        }

        static FormatPolicy ParseFormatPolicy(const std::string &metaText) {
            std::string payload = StripOptionalColon(metaText.substr(6));
            if (payload.empty()) {
                return FormatPolicy::Enabled;
            }

            payload = ToUpper(payload);
            if (payload == "OFF" || payload == "NONE" || payload == "DISABLE" || payload == "DISABLED") {
                return FormatPolicy::Disabled;
            }
            return FormatPolicy::Enabled;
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
                includeName = Trim(raw);
            }
            if (includeName.empty()) {
                return std::filesystem::path();
            }

            std::filesystem::path includePath(includeName);
            if (includePath.is_absolute()) {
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
            return searchFrom(std::filesystem::current_path());
        }

        std::filesystem::path ResolveUseLibraryPath(const std::string &libraryName, const std::string &fromFile) const {
            const std::string cleanName = Trim(libraryName);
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
            std::string payload = StripOptionalColon(metaText.substr(5));
            std::string sourcePath;
            size_t nextPos = 0;
            if (!ParseQuotedString(payload, sourcePath, nextPos)) {
                sink.Error("invalid $EMBED syntax; expected $EMBED:'file','handle'", SourceLocation{filename, lineNo, 1});
                return false;
            }

            payload = Trim(payload.substr(nextPos));
            if (payload.empty() || payload.front() != ',') {
                sink.Error("invalid $EMBED syntax; expected $EMBED:'file','handle'", SourceLocation{filename, lineNo, 1});
                return false;
            }
            payload = Trim(payload.substr(1));

            std::string handle;
            nextPos = 0;
            if (!ParseQuotedString(payload, handle, nextPos)) {
                sink.Error("invalid $EMBED syntax; expected quoted handle", SourceLocation{filename, lineNo, 1});
                return false;
            }

            if (handle.empty() || !std::isalpha(static_cast<unsigned char>(handle.front()))) {
                sink.Error("$EMBED handle must start with a letter", SourceLocation{filename, lineNo, 1});
                return false;
            }
            for (char ch : handle) {
                const unsigned char uch = static_cast<unsigned char>(ch);
                if (!std::isalnum(uch)) {
                    sink.Error("$EMBED handle must contain only letters and digits", SourceLocation{filename, lineNo, 1});
                    return false;
                }
            }

            for (const EmbeddedAsset &asset : metadata.embeddedAssets) {
                if (ToUpper(asset.handle) == ToUpper(handle)) {
                    sink.Error("duplicate $EMBED handle: " + handle, SourceLocation{filename, lineNo, 1});
                    return false;
                }
            }

            std::filesystem::path resolvedPath = ResolveIncludePath(sourcePath, filename, true);
            if (resolvedPath.empty() || !std::filesystem::exists(resolvedPath)) {
                sink.Error("embedded file not found: " + sourcePath, SourceLocation{filename, lineNo, 1});
                return false;
            }

            metadata.embeddedAssets.push_back(EmbeddedAsset{handle, sourcePath, NormalizePath(resolvedPath)});
            return true;
        }

        bool RegisterExeIcon(const std::string &metaText, const std::string &filename, int32_t lineNo) {
            std::string iconArg = StripOptionalColon(metaText.substr(7));
            std::filesystem::path resolvedPath = ResolveIncludePath(iconArg, filename);
            if (resolvedPath.empty() || !std::filesystem::exists(resolvedPath)) {
                sink.Error("invalid $EXEICON syntax or file not found", SourceLocation{filename, lineNo, 1});
                return false;
            }

            metadata.exeIconPath = NormalizePath(resolvedPath);
            metadata.hasExeIcon = true;
            return true;
        }

        bool RegisterVersionInfo(const std::string &metaText, const std::string &filename, int32_t lineNo) {
            std::string payload = StripOptionalColon(metaText.substr(11));
            const size_t eqPos = payload.find('=');
            if (eqPos == std::string::npos || eqPos == 0 || eqPos + 1 >= payload.size()) {
                sink.Error("invalid $VERSIONINFO syntax; expected $VERSIONINFO:key=value", SourceLocation{filename, lineNo, 1});
                return false;
            }

            std::string key = ToUpper(Trim(payload.substr(0, eqPos)));
            std::string valueText = Trim(payload.substr(eqPos + 1));
            bool numeric = false;
            std::string value;
            if (!valueText.empty() && (valueText.front() == '\'' || valueText.front() == '"')) {
                size_t nextPos = 0;
                if (!ParseQuotedString(valueText, value, nextPos)) {
                    sink.Error("invalid $VERSIONINFO value", SourceLocation{filename, lineNo, 1});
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
            if (includePath.empty()) {
                sink.Error("invalid $INCLUDE syntax; expected quoted path", SourceLocation{filename, lineNo, 1});
                return false;
            }

            const std::string normalized = NormalizePath(includePath);
            if (includeOnceFiles.find(normalized) != includeOnceFiles.end()) {
                return true;
            }

            if (std::find(includeStack.begin(), includeStack.end(), normalized) != includeStack.end()) {
                sink.Error("circular include detected: " + normalized, SourceLocation{filename, lineNo, 1});
                return false;
            }

            if (!std::filesystem::exists(includePath)) {
                sink.Error("include file not found: " + includePath.string(), SourceLocation{filename, lineNo, 1});
                return false;
            }

            const std::string includeText = ReadTextFile(includePath);
            if (includeText.empty() && std::filesystem::file_size(includePath) > 0) {
                sink.Error("failed to read include file: " + includePath.string(), SourceLocation{filename, lineNo, 1});
                return false;
            }

            ProcessSourceText(includeText, includePath, out);
            return true;
        }

        void ProcessSourceText(std::string_view source, const std::filesystem::path &filePath, std::ostringstream &out) {
            const std::string normalizedFile = NormalizePath(filePath);
            includeStack.push_back(normalizedFile);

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
                    HandleMetaCommand(meta, normalizedFile, lineNo, out);
                    out << '\n';
                    continue;
                }

                if (!CurrentBranchActive()) {
                    out << '\n';
                    continue;
                }

                if (ApplyLineSideEffects(line)) {
                    out << line;
                }
                out << '\n';
            }

            includeStack.pop_back();
        }

        std::string ExtractMetaContent(std::string_view lineText) const {
            const std::string trimmed = Trim(lineText);
            if (trimmed.empty()) {
                return "";
            }
            if (trimmed.front() == '$') {
                return Trim(trimmed.substr(1));
            }

            // Legacy metacommands are traditionally commented. QBX64 extends
            // them so the same directive works in both commented and direct
            // form for the legacy subset: INCLUDE, INCLUDEONCE, STATIC,
            // DYNAMIC, and FORMAT.
            auto maybeLegacyMeta = [&](std::string_view s) -> std::string {
                std::string rest = Trim(s);
                if (rest.empty() || rest.front() != '$') {
                    return "";
                }
                std::string meta = Trim(rest.substr(1));
                std::string metaUpper = ToUpper(meta);
                if (metaUpper.rfind("INCLUDE", 0) == 0 || metaUpper == "STATIC" || metaUpper == "DYNAMIC" || metaUpper == "FORMAT" ||
                    metaUpper.rfind("FORMAT:", 0) == 0 || metaUpper.rfind("EMBED", 0) == 0 || metaUpper.rfind("EXEICON", 0) == 0 ||
                    metaUpper.rfind("USELIBRARY", 0) == 0 || metaUpper.rfind("VERSIONINFO", 0) == 0) {
                    return meta;
                }
                return "";
            };

            std::string upper = ToUpper(trimmed);
            if (upper.rfind("REM", 0) == 0) {
                return maybeLegacyMeta(trimmed.substr(3));
            }
            if (trimmed.front() == '\'') {
                return maybeLegacyMeta(trimmed.substr(1));
            }
            return "";
        }

        int32_t EvalAtom(std::string_view atom) const {
            std::string token = ToUpper(Trim(atom));
            if (token.empty()) {
                return 0;
            }
            if (token == "TRUE") {
                return 1;
            }
            if (token == "FALSE") {
                return 0;
            }
            int32_t parsed = 0;
            if (ParseInt(token, parsed)) {
                return parsed;
            }
            auto it = defines.find(token);
            if (it == defines.end()) {
                return 0;
            }
            return it->second;
        }

        bool EvalCondition(std::string expr) const {
            std::string cond = ToUpper(Trim(expr));
            if (cond.empty()) {
                return false;
            }

            if (cond.size() >= 4) {
                const size_t thenPos = cond.rfind("THEN");
                if (thenPos != std::string::npos && thenPos + 4 == cond.size()) {
                    cond = Trim(cond.substr(0, thenPos));
                }
            }

            if (cond.rfind("NOT ", 0) == 0) {
                return EvalAtom(cond.substr(4)) == 0;
            }

            size_t opPos = std::string::npos;
            std::string op;
            static constexpr std::array<const char *, 6> kOps = {"<=", ">=", "<>", "=", "<", ">"};
            for (const char *candidate : kOps) {
                const size_t p = cond.find(candidate);
                if (p != std::string::npos) {
                    opPos = p;
                    op = candidate;
                    break;
                }
            }

            if (opPos == std::string::npos) {
                return EvalAtom(cond) != 0;
            }

            const int32_t lhs = EvalAtom(cond.substr(0, opPos));
            const int32_t rhs = EvalAtom(cond.substr(opPos + op.size()));
            if (op == "=") {
                return lhs == rhs;
            }
            if (op == "<>") {
                return lhs != rhs;
            }
            if (op == "<") {
                return lhs < rhs;
            }
            if (op == "<=") {
                return lhs <= rhs;
            }
            if (op == ">") {
                return lhs > rhs;
            }
            if (op == ">=") {
                return lhs >= rhs;
            }
            return false;
        }

        void SetDefine(std::string name, int32_t value) {
            defines[ToUpper(Trim(name))] = value;
        }

        void SetConsoleMode(int32_t mode) {
            int32_t current = 0;
            auto it = defines.find("_CONSOLE_");
            if (it != defines.end()) {
                current = it->second;
            }
            if (mode > current) {
                defines["_CONSOLE_"] = mode;
            }
        }

        bool ApplyLineSideEffects(const std::string &line) {
            const std::string trimmed = Trim(line);
            const std::string upper = ToUpper(trimmed);

            if (trimmed.empty()) {
                return false;
            }
            if (trimmed.front() == '\'' || upper.rfind("REM", 0) == 0) {
                return true;
            }

            if (StartsWithKeyword(upper, "OPTION _EXPLICIT")) {
                SetDefine("_EXPLICIT_", 1);
                SetDefine("_EXPLICITARRAY_", 1);
                return false;
            } else if (StartsWithKeyword(upper, "OPTION _EXPLICITARRAY")) {
                SetDefine("_EXPLICITARRAY_", 1);
                return false;
            }

            if (upper.find("_OPENCLIENT(") != std::string::npos || upper.find("_OPENHOST(") != std::string::npos) {
                SetDefine("_SOCKETS_", 1);
            }

            return true;
        }

        void HandleMetaCommand(std::string meta, const std::string &filename, int32_t lineNo, std::ostringstream &out) {
            const std::string trimmedMeta = Trim(meta);
            const std::string upperMeta = ToUpper(trimmedMeta);

            if (upperMeta.rfind("IF ", 0) == 0) {
                const bool parentActive = CurrentBranchActive();
                auto pushRecoveryFrame = [&]() {
                    IfFrame recovery;
                    recovery.parentActive = parentActive;
                    recovery.branchTaken = false;
                    recovery.currentActive = false;
                    recovery.seenElse = false;
                    recovery.ifLine = lineNo;
                    recovery.file = filename;
                    ifStack.push_back(recovery);
                };

                if (!EndsWithThen(upperMeta)) {
                    sink.Error("$IF without THEN", SourceLocation{filename, lineNo, 1});
                    pushRecoveryFrame();
                    return;
                }
                std::string condText = Trim(trimmedMeta.substr(2));
                if (condText.size() >= 4 && ToUpper(condText).rfind("THEN") == condText.size() - 4) {
                    condText = Trim(condText.substr(0, condText.size() - 4));
                }
                if (condText.empty()) {
                    sink.Error("$IF condition is empty", SourceLocation{filename, lineNo, 1});
                    pushRecoveryFrame();
                    return;
                }
                bool cond = false;
                if (parentActive) {
                    cond = EvalCondition(condText);
                }
                IfFrame frame;
                frame.parentActive = parentActive;
                frame.branchTaken = cond;
                frame.currentActive = parentActive && cond;
                frame.seenElse = false;
                frame.ifLine = lineNo;
                frame.file = filename;
                ifStack.push_back(frame);
                return;
            }

            if (upperMeta.rfind("ELSEIF ", 0) == 0) {
                if (ifStack.size() <= 1) {
                    sink.Error("$ELSEIF without matching $IF", SourceLocation{filename, lineNo, 1});
                    return;
                }
                if (!EndsWithThen(upperMeta)) {
                    sink.Error("$ELSEIF without THEN", SourceLocation{filename, lineNo, 1});
                    return;
                }
                std::string condText = Trim(trimmedMeta.substr(6));
                if (condText.size() >= 4 && ToUpper(condText).rfind("THEN") == condText.size() - 4) {
                    condText = Trim(condText.substr(0, condText.size() - 4));
                }
                if (condText.empty()) {
                    sink.Error("$ELSEIF condition is empty", SourceLocation{filename, lineNo, 1});
                    return;
                }
                IfFrame &frame = ifStack.back();
                if (frame.seenElse) {
                    sink.Error("$ELSEIF after $ELSE is not allowed", SourceLocation{filename, lineNo, 1});
                    frame.currentActive = false;
                    return;
                }
                if (!frame.parentActive || frame.branchTaken) {
                    frame.currentActive = false;
                    return;
                }

                const bool cond = EvalCondition(condText);
                frame.currentActive = cond;
                if (cond) {
                    frame.branchTaken = true;
                }
                return;
            }

            if (upperMeta == "ELSE") {
                if (ifStack.size() <= 1) {
                    sink.Error("$ELSE without matching $IF", SourceLocation{filename, lineNo, 1});
                    return;
                }
                IfFrame &frame = ifStack.back();
                if (frame.seenElse) {
                    sink.Error("duplicate $ELSE in same $IF block", SourceLocation{filename, lineNo, 1});
                    frame.currentActive = false;
                    return;
                }
                frame.seenElse = true;
                frame.currentActive = frame.parentActive && !frame.branchTaken;
                frame.branchTaken = true;
                return;
            }

            if (upperMeta == "ENDIF" || upperMeta == "END IF") {
                if (ifStack.size() <= 1) {
                    sink.Error("$ENDIF without matching $IF", SourceLocation{filename, lineNo, 1});
                    return;
                }
                ifStack.pop_back();
                return;
            }

            if (!CurrentBranchActive()) {
                return;
            }

            if (upperMeta.rfind("LET ", 0) == 0) {
                const std::string expr = Trim(trimmedMeta.substr(3));
                const size_t eqPos = expr.find('=');
                if (eqPos == std::string::npos) {
                    sink.Error("invalid $LET syntax; expected $LET name = value", SourceLocation{filename, lineNo, 1});
                    return;
                }
                const std::string name = ToUpper(Trim(expr.substr(0, eqPos)));
                const std::string valueText = Trim(expr.substr(eqPos + 1));
                if (!IsValidDefineName(name)) {
                    sink.Error("invalid $LET symbol name", SourceLocation{filename, lineNo, 1});
                    return;
                }
                int32_t value = 0;
                if (!ParseInt(valueText, value)) {
                    sink.Error("$LET value must be an integer", SourceLocation{filename, lineNo, 1});
                    return;
                }
                SetDefine(name, value);
                return;
            }

            if (upperMeta == "ERROR" || upperMeta.rfind("ERROR:", 0) == 0 || upperMeta.rfind("ERROR ", 0) == 0) {
                std::string message = Trim(trimmedMeta.substr(5));
                if (!message.empty() && message.front() == ':') {
                    message = Trim(message.substr(1));
                }
                if (message.empty()) {
                    message = "$ERROR triggered";
                }
                sink.Error(message, SourceLocation{filename, lineNo, 1});
                return;
            }

            if (upperMeta == "STATIC") {
                SetDefine("_DEFAULT_ARRAYS_DYNAMIC_", 0);
                return;
            }
            if (upperMeta == "DYNAMIC") {
                SetDefine("_DEFAULT_ARRAYS_DYNAMIC_", 1);
                return;
            }
            if (upperMeta == "FORMAT" || upperMeta.rfind("FORMAT:", 0) == 0) {
                metadata.formatPolicy = ParseFormatPolicy(upperMeta);
                return;
            }
            if (upperMeta == "CHECKING" || upperMeta == "CHECKING:ON") {
                SetDefine("_CHECKING_", 1);
                return;
            }
            if (upperMeta == "CHECKING:OFF") {
                SetDefine("_CHECKING_", 0);
                return;
            }

            if (upperMeta == "CONSOLE") {
                SetConsoleMode(1);
                return;
            }
            if (upperMeta == "CONSOLE:ONLY") {
                SetConsoleMode(2);
                return;
            }
            if (upperMeta == "ASSERTS") {
                SetDefine("_ASSERTS_", 1);
                return;
            }
            if (upperMeta == "ASSERTS:CONSOLE") {
                SetDefine("_ASSERTS_", 1);
                SetConsoleMode(1);
                return;
            }
            if (upperMeta == "DEBUG") {
                SetDefine("_DEBUG_", 1);
                SetDefine("_SOCKETS_", 1);
                return;
            }

            if (upperMeta == "SCREENHIDE") {
                SetDefine("_SCREENHIDE_", 1);
                return;
            }
            if (upperMeta == "SCREENSHOW") {
                SetDefine("_SCREENHIDE_", 0);
                return;
            }
            if (upperMeta == "RESIZE:OFF") {
                SetDefine("_RESIZE_", 0);
                SetDefine("_RESIZE_MODE_", 0);
                return;
            }
            if (upperMeta == "RESIZE" || upperMeta == "RESIZE:ON") {
                SetDefine("_RESIZE_", 1);
                SetDefine("_RESIZE_MODE_", 1);
                return;
            }
            if (upperMeta == "RESIZE:STRETCH") {
                SetDefine("_RESIZE_", 1);
                SetDefine("_RESIZE_MODE_", 2);
                return;
            }
            if (upperMeta == "RESIZE:SMOOTH") {
                SetDefine("_RESIZE_", 1);
                SetDefine("_RESIZE_MODE_", 3);
                return;
            }

            if (upperMeta == "INCLUDEONCE") {
                includeOnceFiles.insert(filename);
                return;
            }

            if (upperMeta.rfind("INCLUDE", 0) == 0 && upperMeta.rfind("INCLUDEONCE", 0) != 0) {
                const std::string includeArg = Trim(trimmedMeta.substr(7));
                const std::filesystem::path includePath = ResolveIncludePath(includeArg, filename);
                IncludeResolvedFile(includePath, filename, lineNo, out);
                return;
            }

            if (upperMeta == "COLOR" || upperMeta.rfind("COLOR:", 0) == 0) {
                std::string colorMode = Trim(trimmedMeta.substr(5));
                if (!colorMode.empty() && colorMode.front() == ':') {
                    colorMode = Trim(colorMode.substr(1));
                }
                if (colorMode.empty()) {
                    return;
                }

                const std::string upperMode = ToUpper(colorMode);
                if (upperMode == "0" || upperMode == "32") {
                    const std::filesystem::path colorFile = ResolveWorkspaceRelativePath(
                        upperMode == "0" ? std::filesystem::path("inc/internal/color0.bi") : std::filesystem::path("inc/internal/color32.bi"), filename);
                    if (colorFile.empty()) {
                        sink.Error("support include file not found for $COLOR:" + upperMode, SourceLocation{filename, lineNo, 1});
                        return;
                    }
                    IncludeResolvedFile(colorFile, filename, lineNo, out);
                }
                return;
            }

            if (upperMeta.rfind("EMBED", 0) == 0) {
                RegisterEmbeddedAsset(trimmedMeta, filename, lineNo);
                return;
            }

            if (upperMeta.rfind("EXEICON", 0) == 0) {
                RegisterExeIcon(trimmedMeta, filename, lineNo);
                return;
            }

            if (upperMeta == "UNSTABLE") {
                SetDefine("_UNSTABLE_", 1);
                return;
            }

            if (upperMeta.rfind("USELIBRARY", 0) == 0) {
                std::string libraryName = StripOptionalColon(trimmedMeta.substr(10));
                std::string parsedLibrary;
                size_t nextPos = 0;
                if (!ParseQuotedString(libraryName, parsedLibrary, nextPos)) {
                    sink.Error("invalid $USELIBRARY syntax; expected quoted library name", SourceLocation{filename, lineNo, 1});
                    return;
                }
                std::filesystem::path libraryPath = ResolveUseLibraryPath(parsedLibrary, filename);
                if (libraryPath.empty()) {
                    sink.Error("library not found for $USELIBRARY: " + parsedLibrary, SourceLocation{filename, lineNo, 1});
                    return;
                }
                metadata.useLibraries.push_back(parsedLibrary);
                IncludeResolvedFile(libraryPath, filename, lineNo, out);
                return;
            }

            if (upperMeta.rfind("VERSIONINFO", 0) == 0) {
                RegisterVersionInfo(trimmedMeta, filename, lineNo);
                return;
            }

            if (upperMeta == "INCLUDEONCE" || upperMeta.rfind("INCLUDE", 0) == 0) {
                return;
            }

            sink.Error("unknown metacommand: $" + trimmedMeta, SourceLocation{filename, lineNo, 1});
        }
    };

} // namespace QBC
