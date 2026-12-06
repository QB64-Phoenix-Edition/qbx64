// QBX64 Compiler
// Copyright (c) 2026, QB64 Phoenix Edition Team

#pragma once

#include "source_location.hpp"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#if defined(_WIN32)
#    include <io.h>
#else
#    include <unistd.h>
#endif

namespace QBC {

    // ── Severity ─────────────────────────────────────────────────────────────────

    enum class DiagnosticSeverity : uint8_t {
        Note,
        Warning,
        Error,
        FatalError, // Stops further compilation
    };

    // ── Diagnostic record ─────────────────────────────────────────────────────────

    struct Diagnostic {
        DiagnosticSeverity severity = DiagnosticSeverity::Error;
        std::string message;
        SourceLocation location;

        // Optional secondary spans (e.g. "previously declared here")
        struct RelatedInfo {
            SourceLocation location;
            std::string message;
        };

        std::vector<RelatedInfo> related;

        // Convenience builders
        static Diagnostic Error(std::string msg, SourceLocation loc) {
            Diagnostic d;
            d.severity = DiagnosticSeverity::Error;
            d.message = std::move(msg);
            d.location = std::move(loc);
            return d;
        }

        static Diagnostic Warning(std::string msg, SourceLocation loc) {
            Diagnostic d;
            d.severity = DiagnosticSeverity::Warning;
            d.message = std::move(msg);
            d.location = std::move(loc);
            return d;
        }

        static Diagnostic Note(std::string msg, SourceLocation loc) {
            Diagnostic d;
            d.severity = DiagnosticSeverity::Note;
            d.message = std::move(msg);
            d.location = std::move(loc);
            return d;
        }

        [[nodiscard]] bool IsError() const {
            return severity == DiagnosticSeverity::Error || severity == DiagnosticSeverity::FatalError;
        }
    };

    // ── Sink interface ────────────────────────────────────────────────────────────

    // All pipeline stages emit diagnostics through a DiagnosticSink.
    // Callers can provide a custom sink or use the default implementation that
    // formats to stderr.
    class DiagnosticSink {
      public:
        virtual ~DiagnosticSink() = default;

        virtual void Emit(const Diagnostic &diag) = 0;

        // ── Convenience helpers ───────────────────────────────────────────────────
        void Error(std::string msg, SourceLocation loc) {
            Emit(Diagnostic::Error(std::move(msg), std::move(loc)));
        }

        void Warning(std::string msg, SourceLocation loc) {
            Emit(Diagnostic::Warning(std::move(msg), std::move(loc)));
        }

        void Note(std::string msg, SourceLocation loc) {
            Emit(Diagnostic::Note(std::move(msg), std::move(loc)));
        }

        [[nodiscard]] bool HasErrors() const {
            return errorCount > 0;
        }

        [[nodiscard]] bool HasWarnings() const {
            return warningCount > 0;
        }

        [[nodiscard]] int32_t ErrorCount() const {
            return errorCount;
        }

        [[nodiscard]] int32_t WarningCount() const {
            return warningCount;
        }

      protected:
        int32_t errorCount = 0;
        int32_t warningCount = 0;

        void TrackCounts(const Diagnostic &d) {
            if (d.severity == DiagnosticSeverity::Error || d.severity == DiagnosticSeverity::FatalError)
                ++errorCount;
            if (d.severity == DiagnosticSeverity::Warning)
                ++warningCount;
        }
    };

    // ── Standard stderr sink ──────────────────────────────────────────────────────

    [[nodiscard]] inline bool ShouldColorizeStderr(bool monochrome) {
        if (monochrome) {
            return false;
        }
        if (const char *noColor = std::getenv("NO_COLOR"); noColor && noColor[0] != '\0') {
            return false;
        }
#if defined(_WIN32)
        return _isatty(_fileno(stderr)) != 0;
#else
        return isatty(STDERR_FILENO) != 0;
#endif
    }

    class StderrDiagnosticSink final : public DiagnosticSink {
      public:
        explicit StderrDiagnosticSink(bool monochrome = false, bool suppressNotes = false)
            : colorize(ShouldColorizeStderr(monochrome)), suppressNotes(suppressNotes) {}

        void SetMonochrome(bool monochrome) {
            colorize = ShouldColorizeStderr(monochrome);
        }

        void SetSuppressNotes(bool suppress) {
            suppressNotes = suppress;
        }

        void Emit(const Diagnostic &diag) override {
            TrackCounts(diag);
            if (suppressNotes && diag.severity == DiagnosticSeverity::Note) {
                return;
            }
            EmitRecord(diag.location, SeverityText(diag.severity), SeverityColorCode(diag.severity), diag.message);
            for (const Diagnostic::RelatedInfo &rel : diag.related) {
                EmitRecord(rel.location, "note", "\x1b[1;36m", rel.message);
            }
        }

      private:
        bool colorize = false;
        bool suppressNotes = false;

        [[nodiscard]] static const char *SeverityText(DiagnosticSeverity severity) {
            switch (severity) {
            case DiagnosticSeverity::Note:
                return "note";
            case DiagnosticSeverity::Warning:
                return "warning";
            case DiagnosticSeverity::Error:
                return "error";
            case DiagnosticSeverity::FatalError:
                return "fatal error";
            }
            return "error";
        }

        [[nodiscard]] static const char *SeverityColorCode(DiagnosticSeverity severity) {
            switch (severity) {
            case DiagnosticSeverity::Note:
                return "\x1b[1;36m";
            case DiagnosticSeverity::Warning:
                return "\x1b[1;33m";
            case DiagnosticSeverity::Error:
            case DiagnosticSeverity::FatalError:
                return "\x1b[1;31m";
            }
            return "\x1b[1;31m";
        }

        void EmitRecord(const SourceLocation &loc, const char *sevText, const char *sevColor, const std::string &message) const {
            const char *bold = colorize ? "\x1b[1m" : "";
            const char *sevStart = colorize ? sevColor : "";
            const char *reset = colorize ? "\x1b[0m" : "";

            if (loc.IsValid()) {
                const char *file = loc.file.empty() ? "<stdin>" : loc.file.c_str();
                std::fprintf(stderr, "%s%s:%d:%d:%s %s%s:%s %s\n", bold, file, loc.line, loc.col, reset, sevStart, sevText, reset, message.c_str());
            } else {
                std::fprintf(stderr, "%s%s:%s %s\n", sevStart, sevText, reset, message.c_str());
            }
        }
    };

    // ── Collecting sink ───────────────────────────────────────────────────────────

    class CollectingDiagnosticSink final : public DiagnosticSink {
      public:
        void Emit(const Diagnostic &diag) override {
            TrackCounts(diag);
            diagnostics.push_back(diag);
        }

        [[nodiscard]] const std::vector<Diagnostic> &Diagnostics() const {
            return diagnostics;
        }

        void Clear() {
            diagnostics.clear();
            errorCount = 0;
            warningCount = 0;
        }

      private:
        std::vector<Diagnostic> diagnostics;
    };

} // namespace QBC
