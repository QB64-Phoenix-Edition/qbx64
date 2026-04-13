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
        explicit Preprocessor(DiagnosticSink &sink) : sink_(sink) {
            ResetDefines_();
        }

        PreprocessResult Process(std::string_view source, std::string_view filename) {
            ResetDefines_();
            PreprocessResult result;
            std::ostringstream out;

            const std::filesystem::path virtualPath = ResolveVirtualPath_(filename);
            const std::filesystem::path constantsPath = ResolveWorkspaceRelativePath_(std::filesystem::path("inc/internal/constants.bi"), virtualPath.string());
            const std::string normalizedInput = NormalizePath_(virtualPath);
            const std::string normalizedConstants = constantsPath.empty() ? std::string() : NormalizePath_(constantsPath);

            if (constantsPath.empty() || !std::filesystem::exists(constantsPath)) {
                sink_.Error("auto-include file not found: inc/internal/constants.bi", SourceLocation{virtualPath.string(), 1, 1});
            } else if (normalizedInput != normalizedConstants) {
                IncludeResolvedFile_(constantsPath, virtualPath.string(), 1, out);
            }
            ProcessSourceText_(source, virtualPath, out);

            if (ifStack_.size() > 1) {
                const IfFrame &f = ifStack_.back();
                sink_.Error("unterminated $IF block (missing $ENDIF)", SourceLocation{f.file, f.ifLine, 1});
            }

            result.ok = !sink_.HasErrors();
            auto arraysMode = defines_.find("_DEFAULT_ARRAYS_DYNAMIC_");
            if (arraysMode != defines_.end()) {
                metadata_.defaultArraysDynamic = arraysMode->second != 0;
            } else {
                metadata_.defaultArraysDynamic = true;
            }
            auto explicitVars = defines_.find("_EXPLICIT_");
            metadata_.requireExplicitVariables = (explicitVars != defines_.end()) && (explicitVars->second != 0);
            auto explicitArrays = defines_.find("_EXPLICITARRAY_");
            metadata_.requireExplicitArrays = (explicitArrays != defines_.end()) && (explicitArrays->second != 0);
            result.source = out.str();
            result.metadata = metadata_;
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

        DiagnosticSink &sink_;
        std::unordered_map<std::string, int32_t> defines_;
        std::unordered_set<std::string> includeOnceFiles_;
        std::vector<std::string> includeStack_;
        std::vector<IfFrame> ifStack_;
        PreprocessMetadata metadata_;

        void ResetDefines_() {
            defines_.clear();
            ifStack_.clear();
            includeOnceFiles_.clear();
            includeStack_.clear();
            metadata_ = PreprocessMetadata{};

            // Sentinel frame for root scope.
            ifStack_.push_back(IfFrame{});

#ifdef _WIN32
            defines_["WIN"] = 1;
            defines_["WINDOWS"] = 1;
#else
            defines_["WIN"] = 0;
            defines_["WINDOWS"] = 0;
#endif

#ifdef __APPLE__
            defines_["MACOSX"] = 1;
            defines_["MAC"] = 1;
            defines_["LINUX"] = 0;
            defines_["LNX"] = 0;
#elif defined(__linux__)
            defines_["MACOSX"] = 0;
            defines_["MAC"] = 0;
            defines_["LINUX"] = 1;
            defines_["LNX"] = 1;
#else
            defines_["MACOSX"] = 0;
            defines_["MAC"] = 0;
            defines_["LINUX"] = 0;
            defines_["LNX"] = 0;
#endif

            defines_["32BIT"] = (sizeof(void *) == 4) ? 1 : 0;
            defines_["64BIT"] = (sizeof(void *) == 8) ? 1 : 0;
#if defined(__aarch64__) || defined(_M_ARM64) || defined(__arm__) || defined(_M_ARM)
            defines_["_ARM_"] = 1;
#else
            defines_["_ARM_"] = 0;
#endif

            defines_["_DEBUG_"] = 0;
            defines_["_DEFAULT_ARRAYS_DYNAMIC_"] = 1;
            defines_["_ASSERTS_"] = 0;
            defines_["_CONSOLE_"] = 0;
            defines_["_SOCKETS_"] = 0;
            defines_["_EXPLICIT_"] = 0;
            defines_["_EXPLICITARRAY_"] = 0;
        }

        bool CurrentBranchActive_() const {
            return ifStack_.back().currentActive;
        }

        static std::string Trim_(std::string_view text) {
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

        static std::string ToUpper_(std::string text) {
            std::transform(text.begin(), text.end(), text.begin(), [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });
            return text;
        }

        static bool ParseInt_(std::string_view text, int32_t &value) {
            std::string trimmed = Trim_(text);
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

        static bool StartsWithKeyword_(const std::string &lineUpper, const char *kw) {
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

        static bool IsValidDefineName_(const std::string &name) {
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

        static bool EndsWithThen_(const std::string &textUpperTrimmed) {
            if (textUpperTrimmed.size() < 4) {
                return false;
            }
            return textUpperTrimmed.compare(textUpperTrimmed.size() - 4, 4, "THEN") == 0;
        }

        static std::filesystem::path ResolveVirtualPath_(std::string_view filename) {
            std::filesystem::path p = std::filesystem::path(std::string(filename));
            if (p.empty() || p == "<stdin>") {
                return std::filesystem::current_path() / "__memory__.bas";
            }
            if (p.is_absolute()) {
                return p.lexically_normal();
            }
            return (std::filesystem::current_path() / p).lexically_normal();
        }

        static std::string NormalizePath_(const std::filesystem::path &p) {
            std::error_code ec;
            std::filesystem::path normalized = std::filesystem::weakly_canonical(p, ec);
            if (ec) {
                normalized = p.lexically_normal();
            }
            return normalized.string();
        }

        static std::string ReadTextFile_(const std::filesystem::path &path) {
            std::ifstream in(path, std::ios::binary);
            if (!in) {
                return "";
            }
            return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        }

        static std::string ParseIncludePathArgument_(const std::string &arg) {
            std::string text = Trim_(arg);
            if (text.empty()) {
                return "";
            }

            // Accept optional ':' after INCLUDE.
            if (!text.empty() && text[0] == ':') {
                text = Trim_(text.substr(1));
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

        static bool ParseQuotedString_(std::string_view text, std::string &valueOut, size_t &nextPos) {
            std::string trimmed = Trim_(text);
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

        static std::string StripOptionalColon_(std::string text) {
            text = Trim_(text);
            if (!text.empty() && text.front() == ':') {
                text = Trim_(text.substr(1));
            }
            return text;
        }

        static FormatPolicy ParseFormatPolicy_(const std::string &metaText) {
            std::string payload = StripOptionalColon_(metaText.substr(6));
            if (payload.empty()) {
                return FormatPolicy::Enabled;
            }

            payload = ToUpper_(payload);
            if (payload == "OFF" || payload == "NONE" || payload == "DISABLE" || payload == "DISABLED") {
                return FormatPolicy::Disabled;
            }
            return FormatPolicy::Enabled;
        }

        std::filesystem::path ResolveIncludePath_(const std::string &includeArg, const std::string &fromFile, bool allowRawPath = false) {
            std::string includeName = ParseIncludePathArgument_(includeArg);
            if (includeName.empty() && allowRawPath) {
                std::string raw = StripOptionalColon_(includeArg);
                if (raw.size() >= 2) {
                    const char first = raw.front();
                    const char last = raw.back();
                    if ((first == '\'' || first == '"') && last == first) {
                        raw = raw.substr(1, raw.size() - 2);
                    }
                }
                includeName = Trim_(raw);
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

            std::filesystem::path workspaceCandidate = ResolveWorkspaceRelativePath_(includePath, fromFile);
            if (!workspaceCandidate.empty()) {
                return workspaceCandidate;
            }

            return candidate;
        }

        std::filesystem::path ResolveWorkspaceRelativePath_(const std::filesystem::path &relativePath, const std::string &fromFile) const {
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

        std::filesystem::path ResolveUseLibraryPath_(const std::string &libraryName, const std::string &fromFile) const {
            const std::string cleanName = Trim_(libraryName);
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
                std::filesystem::path resolved = ResolveWorkspaceRelativePath_(rel, fromFile);
                if (!resolved.empty()) {
                    return resolved;
                }
            }

            return std::filesystem::path();
        }

        bool RegisterEmbeddedAsset_(const std::string &metaText, const std::string &filename, int32_t lineNo) {
            std::string payload = StripOptionalColon_(metaText.substr(5));
            std::string sourcePath;
            size_t nextPos = 0;
            if (!ParseQuotedString_(payload, sourcePath, nextPos)) {
                sink_.Error("invalid $EMBED syntax; expected $EMBED:'file','handle'", SourceLocation{filename, lineNo, 1});
                return false;
            }

            payload = Trim_(payload.substr(nextPos));
            if (payload.empty() || payload.front() != ',') {
                sink_.Error("invalid $EMBED syntax; expected $EMBED:'file','handle'", SourceLocation{filename, lineNo, 1});
                return false;
            }
            payload = Trim_(payload.substr(1));

            std::string handle;
            nextPos = 0;
            if (!ParseQuotedString_(payload, handle, nextPos)) {
                sink_.Error("invalid $EMBED syntax; expected quoted handle", SourceLocation{filename, lineNo, 1});
                return false;
            }

            if (handle.empty() || !std::isalpha(static_cast<unsigned char>(handle.front()))) {
                sink_.Error("$EMBED handle must start with a letter", SourceLocation{filename, lineNo, 1});
                return false;
            }
            for (char ch : handle) {
                const unsigned char uch = static_cast<unsigned char>(ch);
                if (!std::isalnum(uch)) {
                    sink_.Error("$EMBED handle must contain only letters and digits", SourceLocation{filename, lineNo, 1});
                    return false;
                }
            }

            for (const EmbeddedAsset &asset : metadata_.embeddedAssets) {
                if (ToUpper_(asset.handle) == ToUpper_(handle)) {
                    sink_.Error("duplicate $EMBED handle: " + handle, SourceLocation{filename, lineNo, 1});
                    return false;
                }
            }

            std::filesystem::path resolvedPath = ResolveIncludePath_(sourcePath, filename, true);
            if (resolvedPath.empty() || !std::filesystem::exists(resolvedPath)) {
                sink_.Error("embedded file not found: " + sourcePath, SourceLocation{filename, lineNo, 1});
                return false;
            }

            metadata_.embeddedAssets.push_back(EmbeddedAsset{handle, sourcePath, NormalizePath_(resolvedPath)});
            return true;
        }

        bool RegisterExeIcon_(const std::string &metaText, const std::string &filename, int32_t lineNo) {
            std::string iconArg = StripOptionalColon_(metaText.substr(7));
            std::filesystem::path resolvedPath = ResolveIncludePath_(iconArg, filename);
            if (resolvedPath.empty() || !std::filesystem::exists(resolvedPath)) {
                sink_.Error("invalid $EXEICON syntax or file not found", SourceLocation{filename, lineNo, 1});
                return false;
            }

            metadata_.exeIconPath = NormalizePath_(resolvedPath);
            metadata_.hasExeIcon = true;
            return true;
        }

        bool RegisterVersionInfo_(const std::string &metaText, const std::string &filename, int32_t lineNo) {
            std::string payload = StripOptionalColon_(metaText.substr(11));
            const size_t eqPos = payload.find('=');
            if (eqPos == std::string::npos || eqPos == 0 || eqPos + 1 >= payload.size()) {
                sink_.Error("invalid $VERSIONINFO syntax; expected $VERSIONINFO:key=value", SourceLocation{filename, lineNo, 1});
                return false;
            }

            std::string key = ToUpper_(Trim_(payload.substr(0, eqPos)));
            std::string valueText = Trim_(payload.substr(eqPos + 1));
            bool numeric = false;
            std::string value;
            if (!valueText.empty() && (valueText.front() == '\'' || valueText.front() == '"')) {
                size_t nextPos = 0;
                if (!ParseQuotedString_(valueText, value, nextPos)) {
                    sink_.Error("invalid $VERSIONINFO value", SourceLocation{filename, lineNo, 1});
                    return false;
                }
            } else {
                value = valueText;
                numeric = key.find('#') != std::string::npos;
            }

            bool replaced = false;
            for (VersionInfoEntry &entry : metadata_.versionInfo) {
                if (entry.key == key) {
                    entry.value = value;
                    entry.numeric = numeric;
                    replaced = true;
                    break;
                }
            }
            if (!replaced) {
                metadata_.versionInfo.push_back(VersionInfoEntry{key, value, numeric});
            }
            return true;
        }

        bool IncludeResolvedFile_(const std::filesystem::path &includePath, const std::string &filename, int32_t lineNo, std::ostringstream &out) {
            if (includePath.empty()) {
                sink_.Error("invalid $INCLUDE syntax; expected quoted path", SourceLocation{filename, lineNo, 1});
                return false;
            }

            const std::string normalized = NormalizePath_(includePath);
            if (includeOnceFiles_.find(normalized) != includeOnceFiles_.end()) {
                return true;
            }

            if (std::find(includeStack_.begin(), includeStack_.end(), normalized) != includeStack_.end()) {
                sink_.Error("circular include detected: " + normalized, SourceLocation{filename, lineNo, 1});
                return false;
            }

            if (!std::filesystem::exists(includePath)) {
                sink_.Error("include file not found: " + includePath.string(), SourceLocation{filename, lineNo, 1});
                return false;
            }

            const std::string includeText = ReadTextFile_(includePath);
            if (includeText.empty() && std::filesystem::file_size(includePath) > 0) {
                sink_.Error("failed to read include file: " + includePath.string(), SourceLocation{filename, lineNo, 1});
                return false;
            }

            ProcessSourceText_(includeText, includePath, out);
            return true;
        }

        void ProcessSourceText_(std::string_view source, const std::filesystem::path &filePath, std::ostringstream &out) {
            const std::string normalizedFile = NormalizePath_(filePath);
            includeStack_.push_back(normalizedFile);

            std::istringstream input{std::string(source)};
            std::string line;
            int32_t lineNo = 0;

            while (std::getline(input, line)) {
                ++lineNo;
                if (!line.empty() && line.back() == '\r') {
                    line.pop_back();
                }

                const std::string meta = ExtractMetaContent_(line);
                if (!meta.empty()) {
                    HandleMetaCommand_(meta, normalizedFile, lineNo, out);
                    out << '\n';
                    continue;
                }

                if (!CurrentBranchActive_()) {
                    out << '\n';
                    continue;
                }

                if (ApplyLineSideEffects_(line)) {
                    out << line;
                }
                out << '\n';
            }

            includeStack_.pop_back();
        }

        std::string ExtractMetaContent_(std::string_view lineText) const {
            const std::string trimmed = Trim_(lineText);
            if (trimmed.empty()) {
                return "";
            }
            if (trimmed.front() == '$') {
                return Trim_(trimmed.substr(1));
            }

            // Legacy metacommands are traditionally commented. QBX64 extends
            // them so the same directive works in both commented and direct
            // form for the legacy subset: INCLUDE, INCLUDEONCE, STATIC,
            // DYNAMIC, and FORMAT.
            auto maybeLegacyMeta = [&](std::string_view s) -> std::string {
                std::string rest = Trim_(s);
                if (rest.empty() || rest.front() != '$') {
                    return "";
                }
                std::string meta = Trim_(rest.substr(1));
                std::string metaUpper = ToUpper_(meta);
                if (metaUpper.rfind("INCLUDE", 0) == 0 || metaUpper == "STATIC" || metaUpper == "DYNAMIC" || metaUpper == "FORMAT" ||
                    metaUpper.rfind("FORMAT:", 0) == 0 || metaUpper.rfind("EMBED", 0) == 0 || metaUpper.rfind("EXEICON", 0) == 0 ||
                    metaUpper.rfind("USELIBRARY", 0) == 0 || metaUpper.rfind("VERSIONINFO", 0) == 0) {
                    return meta;
                }
                return "";
            };

            std::string upper = ToUpper_(trimmed);
            if (upper.rfind("REM", 0) == 0) {
                return maybeLegacyMeta(trimmed.substr(3));
            }
            if (trimmed.front() == '\'') {
                return maybeLegacyMeta(trimmed.substr(1));
            }
            return "";
        }

        int32_t EvalAtom_(std::string_view atom) const {
            std::string token = ToUpper_(Trim_(atom));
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
            if (ParseInt_(token, parsed)) {
                return parsed;
            }
            auto it = defines_.find(token);
            if (it == defines_.end()) {
                return 0;
            }
            return it->second;
        }

        bool EvalCondition_(std::string expr) const {
            std::string cond = ToUpper_(Trim_(expr));
            if (cond.empty()) {
                return false;
            }

            if (cond.size() >= 4) {
                const size_t thenPos = cond.rfind("THEN");
                if (thenPos != std::string::npos && thenPos + 4 == cond.size()) {
                    cond = Trim_(cond.substr(0, thenPos));
                }
            }

            if (cond.rfind("NOT ", 0) == 0) {
                return EvalAtom_(cond.substr(4)) == 0;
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
                return EvalAtom_(cond) != 0;
            }

            const int32_t lhs = EvalAtom_(cond.substr(0, opPos));
            const int32_t rhs = EvalAtom_(cond.substr(opPos + op.size()));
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

        void SetDefine_(std::string name, int32_t value) {
            defines_[ToUpper_(Trim_(name))] = value;
        }

        void SetConsoleMode_(int32_t mode) {
            int32_t current = 0;
            auto it = defines_.find("_CONSOLE_");
            if (it != defines_.end()) {
                current = it->second;
            }
            if (mode > current) {
                defines_["_CONSOLE_"] = mode;
            }
        }

        bool ApplyLineSideEffects_(const std::string &line) {
            const std::string trimmed = Trim_(line);
            const std::string upper = ToUpper_(trimmed);

            if (trimmed.empty()) {
                return false;
            }
            if (trimmed.front() == '\'' || upper.rfind("REM", 0) == 0) {
                return true;
            }

            if (StartsWithKeyword_(upper, "OPTION _EXPLICIT")) {
                SetDefine_("_EXPLICIT_", 1);
                SetDefine_("_EXPLICITARRAY_", 1);
                return false;
            } else if (StartsWithKeyword_(upper, "OPTION _EXPLICITARRAY")) {
                SetDefine_("_EXPLICITARRAY_", 1);
                return false;
            }

            if (upper.find("_OPENCLIENT(") != std::string::npos || upper.find("_OPENHOST(") != std::string::npos) {
                SetDefine_("_SOCKETS_", 1);
            }

            return true;
        }

        void HandleMetaCommand_(std::string meta, const std::string &filename, int32_t lineNo, std::ostringstream &out) {
            const std::string trimmedMeta = Trim_(meta);
            const std::string upperMeta = ToUpper_(trimmedMeta);

            if (upperMeta.rfind("IF ", 0) == 0) {
                const bool parentActive = CurrentBranchActive_();
                auto pushRecoveryFrame = [&]() {
                    IfFrame recovery;
                    recovery.parentActive = parentActive;
                    recovery.branchTaken = false;
                    recovery.currentActive = false;
                    recovery.seenElse = false;
                    recovery.ifLine = lineNo;
                    recovery.file = filename;
                    ifStack_.push_back(recovery);
                };

                if (!EndsWithThen_(upperMeta)) {
                    sink_.Error("$IF without THEN", SourceLocation{filename, lineNo, 1});
                    pushRecoveryFrame();
                    return;
                }
                std::string condText = Trim_(trimmedMeta.substr(2));
                if (condText.size() >= 4 && ToUpper_(condText).rfind("THEN") == condText.size() - 4) {
                    condText = Trim_(condText.substr(0, condText.size() - 4));
                }
                if (condText.empty()) {
                    sink_.Error("$IF condition is empty", SourceLocation{filename, lineNo, 1});
                    pushRecoveryFrame();
                    return;
                }
                bool cond = false;
                if (parentActive) {
                    cond = EvalCondition_(condText);
                }
                IfFrame frame;
                frame.parentActive = parentActive;
                frame.branchTaken = cond;
                frame.currentActive = parentActive && cond;
                frame.seenElse = false;
                frame.ifLine = lineNo;
                frame.file = filename;
                ifStack_.push_back(frame);
                return;
            }

            if (upperMeta.rfind("ELSEIF ", 0) == 0) {
                if (ifStack_.size() <= 1) {
                    sink_.Error("$ELSEIF without matching $IF", SourceLocation{filename, lineNo, 1});
                    return;
                }
                if (!EndsWithThen_(upperMeta)) {
                    sink_.Error("$ELSEIF without THEN", SourceLocation{filename, lineNo, 1});
                    return;
                }
                std::string condText = Trim_(trimmedMeta.substr(6));
                if (condText.size() >= 4 && ToUpper_(condText).rfind("THEN") == condText.size() - 4) {
                    condText = Trim_(condText.substr(0, condText.size() - 4));
                }
                if (condText.empty()) {
                    sink_.Error("$ELSEIF condition is empty", SourceLocation{filename, lineNo, 1});
                    return;
                }
                IfFrame &frame = ifStack_.back();
                if (frame.seenElse) {
                    sink_.Error("$ELSEIF after $ELSE is not allowed", SourceLocation{filename, lineNo, 1});
                    frame.currentActive = false;
                    return;
                }
                if (!frame.parentActive || frame.branchTaken) {
                    frame.currentActive = false;
                    return;
                }

                const bool cond = EvalCondition_(condText);
                frame.currentActive = cond;
                if (cond) {
                    frame.branchTaken = true;
                }
                return;
            }

            if (upperMeta == "ELSE") {
                if (ifStack_.size() <= 1) {
                    sink_.Error("$ELSE without matching $IF", SourceLocation{filename, lineNo, 1});
                    return;
                }
                IfFrame &frame = ifStack_.back();
                if (frame.seenElse) {
                    sink_.Error("duplicate $ELSE in same $IF block", SourceLocation{filename, lineNo, 1});
                    frame.currentActive = false;
                    return;
                }
                frame.seenElse = true;
                frame.currentActive = frame.parentActive && !frame.branchTaken;
                frame.branchTaken = true;
                return;
            }

            if (upperMeta == "ENDIF" || upperMeta == "END IF") {
                if (ifStack_.size() <= 1) {
                    sink_.Error("$ENDIF without matching $IF", SourceLocation{filename, lineNo, 1});
                    return;
                }
                ifStack_.pop_back();
                return;
            }

            if (!CurrentBranchActive_()) {
                return;
            }

            if (upperMeta.rfind("LET ", 0) == 0) {
                const std::string expr = Trim_(trimmedMeta.substr(3));
                const size_t eqPos = expr.find('=');
                if (eqPos == std::string::npos) {
                    sink_.Error("invalid $LET syntax; expected $LET name = value", SourceLocation{filename, lineNo, 1});
                    return;
                }
                const std::string name = ToUpper_(Trim_(expr.substr(0, eqPos)));
                const std::string valueText = Trim_(expr.substr(eqPos + 1));
                if (!IsValidDefineName_(name)) {
                    sink_.Error("invalid $LET symbol name", SourceLocation{filename, lineNo, 1});
                    return;
                }
                int32_t value = 0;
                if (!ParseInt_(valueText, value)) {
                    sink_.Error("$LET value must be an integer", SourceLocation{filename, lineNo, 1});
                    return;
                }
                SetDefine_(name, value);
                return;
            }

            if (upperMeta == "ERROR" || upperMeta.rfind("ERROR:", 0) == 0 || upperMeta.rfind("ERROR ", 0) == 0) {
                std::string message = Trim_(trimmedMeta.substr(5));
                if (!message.empty() && message.front() == ':') {
                    message = Trim_(message.substr(1));
                }
                if (message.empty()) {
                    message = "$ERROR triggered";
                }
                sink_.Error(message, SourceLocation{filename, lineNo, 1});
                return;
            }

            if (upperMeta == "STATIC") {
                SetDefine_("_DEFAULT_ARRAYS_DYNAMIC_", 0);
                return;
            }
            if (upperMeta == "DYNAMIC") {
                SetDefine_("_DEFAULT_ARRAYS_DYNAMIC_", 1);
                return;
            }
            if (upperMeta == "FORMAT" || upperMeta.rfind("FORMAT:", 0) == 0) {
                metadata_.formatPolicy = ParseFormatPolicy_(upperMeta);
                return;
            }
            if (upperMeta == "CHECKING" || upperMeta == "CHECKING:ON") {
                SetDefine_("_CHECKING_", 1);
                return;
            }
            if (upperMeta == "CHECKING:OFF") {
                SetDefine_("_CHECKING_", 0);
                return;
            }

            if (upperMeta == "CONSOLE") {
                SetConsoleMode_(1);
                return;
            }
            if (upperMeta == "CONSOLE:ONLY") {
                SetConsoleMode_(2);
                return;
            }
            if (upperMeta == "ASSERTS") {
                SetDefine_("_ASSERTS_", 1);
                return;
            }
            if (upperMeta == "ASSERTS:CONSOLE") {
                SetDefine_("_ASSERTS_", 1);
                SetConsoleMode_(1);
                return;
            }
            if (upperMeta == "DEBUG") {
                SetDefine_("_DEBUG_", 1);
                SetDefine_("_SOCKETS_", 1);
                return;
            }

            if (upperMeta == "SCREENHIDE") {
                SetDefine_("_SCREENHIDE_", 1);
                return;
            }
            if (upperMeta == "SCREENSHOW") {
                SetDefine_("_SCREENHIDE_", 0);
                return;
            }
            if (upperMeta == "RESIZE:OFF") {
                SetDefine_("_RESIZE_", 0);
                SetDefine_("_RESIZE_MODE_", 0);
                return;
            }
            if (upperMeta == "RESIZE" || upperMeta == "RESIZE:ON") {
                SetDefine_("_RESIZE_", 1);
                SetDefine_("_RESIZE_MODE_", 1);
                return;
            }
            if (upperMeta == "RESIZE:STRETCH") {
                SetDefine_("_RESIZE_", 1);
                SetDefine_("_RESIZE_MODE_", 2);
                return;
            }
            if (upperMeta == "RESIZE:SMOOTH") {
                SetDefine_("_RESIZE_", 1);
                SetDefine_("_RESIZE_MODE_", 3);
                return;
            }

            if (upperMeta == "INCLUDEONCE") {
                includeOnceFiles_.insert(filename);
                return;
            }

            if (upperMeta.rfind("INCLUDE", 0) == 0 && upperMeta.rfind("INCLUDEONCE", 0) != 0) {
                const std::string includeArg = Trim_(trimmedMeta.substr(7));
                const std::filesystem::path includePath = ResolveIncludePath_(includeArg, filename);
                IncludeResolvedFile_(includePath, filename, lineNo, out);
                return;
            }

            if (upperMeta == "COLOR" || upperMeta.rfind("COLOR:", 0) == 0) {
                std::string colorMode = Trim_(trimmedMeta.substr(5));
                if (!colorMode.empty() && colorMode.front() == ':') {
                    colorMode = Trim_(colorMode.substr(1));
                }
                if (colorMode.empty()) {
                    return;
                }

                const std::string upperMode = ToUpper_(colorMode);
                if (upperMode == "0" || upperMode == "32") {
                    const std::filesystem::path colorFile = ResolveWorkspaceRelativePath_(
                        upperMode == "0" ? std::filesystem::path("inc/internal/color0.bi") : std::filesystem::path("inc/internal/color32.bi"), filename);
                    if (colorFile.empty()) {
                        sink_.Error("support include file not found for $COLOR:" + upperMode, SourceLocation{filename, lineNo, 1});
                        return;
                    }
                    IncludeResolvedFile_(colorFile, filename, lineNo, out);
                }
                return;
            }

            if (upperMeta.rfind("EMBED", 0) == 0) {
                RegisterEmbeddedAsset_(trimmedMeta, filename, lineNo);
                return;
            }

            if (upperMeta.rfind("EXEICON", 0) == 0) {
                RegisterExeIcon_(trimmedMeta, filename, lineNo);
                return;
            }

            if (upperMeta == "UNSTABLE") {
                SetDefine_("_UNSTABLE_", 1);
                return;
            }

            if (upperMeta.rfind("USELIBRARY", 0) == 0) {
                std::string libraryName = StripOptionalColon_(trimmedMeta.substr(10));
                std::string parsedLibrary;
                size_t nextPos = 0;
                if (!ParseQuotedString_(libraryName, parsedLibrary, nextPos)) {
                    sink_.Error("invalid $USELIBRARY syntax; expected quoted library name", SourceLocation{filename, lineNo, 1});
                    return;
                }
                std::filesystem::path libraryPath = ResolveUseLibraryPath_(parsedLibrary, filename);
                if (libraryPath.empty()) {
                    sink_.Error("library not found for $USELIBRARY: " + parsedLibrary, SourceLocation{filename, lineNo, 1});
                    return;
                }
                metadata_.useLibraries.push_back(parsedLibrary);
                IncludeResolvedFile_(libraryPath, filename, lineNo, out);
                return;
            }

            if (upperMeta.rfind("VERSIONINFO", 0) == 0) {
                RegisterVersionInfo_(trimmedMeta, filename, lineNo);
                return;
            }

            if (upperMeta == "INCLUDEONCE" || upperMeta.rfind("INCLUDE", 0) == 0) {
                return;
            }

            sink_.Error("unknown metacommand: $" + trimmedMeta, SourceLocation{filename, lineNo, 1});
        }
    };

} // namespace QBC
