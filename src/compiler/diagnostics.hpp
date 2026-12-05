// QBX64 Compiler
// Copyright (c) 2026, Samuel Gomes

#pragma once

#include "source_location.hpp"
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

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

    class StderrDiagnosticSink final : public DiagnosticSink {
      public:
        void Emit(const Diagnostic &diag) override {
            TrackCounts(diag);
            const char *sev = "note";
            if (diag.severity == DiagnosticSeverity::Warning)
                sev = "warning";
            else if (diag.severity == DiagnosticSeverity::Error)
                sev = "error";
            else if (diag.severity == DiagnosticSeverity::FatalError)
                sev = "fatal error";

            if (diag.location.IsValid()) {
                std::fprintf(stderr, "%s:%d:%d: %s: %s\n", diag.location.file.empty() ? "<stdin>" : diag.location.file.c_str(), diag.location.line,
                             diag.location.col, sev, diag.message.c_str());
            } else {
                std::fprintf(stderr, "%s: %s\n", sev, diag.message.c_str());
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
