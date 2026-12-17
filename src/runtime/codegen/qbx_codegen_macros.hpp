#pragma once

#include "qbx.hpp"
#include <cstdint>

namespace QBX {

    // A labelled event return transfers to the main module's live frame.
    struct EventReturnException {
        int64_t labelId;
    };

} // namespace QBX

// Sentinel used by the generated error-dispatch machinery to mean
// "no resume target chosen yet".  Statement IDs start at 1, so 0 is safe.
#ifndef QBC_ERROR_RESUME_SENTINEL
#    define QBC_ERROR_RESUME_SENTINEL (0)
#endif

// Emits a sequencing label for a BASIC statement.
#define QBC_STMT_LABEL(id) __qbc_stmt_##id:

// Declares the resume-state variables every generated function needs.
#define QBC_RESUME_VARS()                                                                                                                                      \
    int64_t __qbc_resume_stmt = 0;                                                                                                                             \
    int64_t __qbc_resume_retry_stmt = 0;                                                                                                                       \
    int64_t __qbc_resume_next_stmt = 0;                                                                                                                        \
    std::vector<void *> __qbc_gosub_stack;                                                                                                                     \
    void *__qbc_gosub_return = nullptr;                                                                                                                        \
    (void)__qbc_resume_stmt;                                                                                                                                   \
    (void)__qbc_resume_retry_stmt;                                                                                                                             \
    (void)__qbc_resume_next_stmt;                                                                                                                              \
    (void)__qbc_gosub_stack;                                                                                                                                   \
    (void)__qbc_gosub_return

// One-shot main() runtime initialisation.
#define QBC_MAIN_INIT(mode, hidden)                                                                                                                            \
    QBX::Console::Initialize(static_cast<int32_t>(mode));                                                                                                      \
    if ((mode) != 2) {                                                                                                                                         \
        if ((hidden)) {                                                                                                                                        \
            QBX::Graphics::SetInitiallyHidden(true);                                                                                                           \
            QBX::Graphics::SetSuppressAutoCreate(true);                                                                                                        \
        } else {                                                                                                                                               \
            QBX::Graphics::SetInitiallyHidden(false);                                                                                                          \
            QBX::Graphics::EnsureInit();                                                                                                                       \
        }                                                                                                                                                      \
    }

// Common prefix for per-statement error checking.  Returns true if the
// pending error is RESUME NEXT (in which case the caller should jump to
// __qbc_resume_dispatch).  Returns false for all other handler paths; the
// caller must then invoke the per-function dispatch function.
static inline bool QBC_HandleError(int64_t stmtId, int32_t line, const char *includedFile, const char *mainFile, int64_t &resumeStmt, int64_t &retryStmt,
                                   int64_t &nextStmt) {
    QBX::Error::SetLineInfo(line, includedFile, mainFile);
    if (QBX::Error::GetGotoLine() == 0) {
        QBX::Error::AbortUnhandled();
    }
    QBX::Error::SetHandling(true);
    QBX::Error::SetErr(static_cast<QBX::Error::Code>(QBX::Error::ConsumePending()));
    retryStmt = stmtId;
    nextStmt = stmtId + 1;
    if (QBX::Error::GetGotoLine() == -1) {
        QBX::Error::SetHandling(false);
        QBX::Error::SetErr(QBX::Error::Code::NoError);
        if (nextStmt != 0) {
            resumeStmt = nextStmt;
            return true;
        }
        QBX::Error::AbortUnhandled();
    }
    resumeStmt = QBC_ERROR_RESUME_SENTINEL;
    return false;
}

// Resolve a pending error and return true when the caller must use its resume label.
[[maybe_unused, gnu::noinline]] static bool QBC_ErrorCheckSlow(int64_t stmtId, int32_t line, const char *includedFile, const char *mainFile,
                                                               int64_t &resumeStmt, int64_t &retryStmt, int64_t &nextStmt, int64_t (*globalDispatch)(int64_t)) {
    if (QBC_HandleError(stmtId, line, includedFile, mainFile, resumeStmt, retryStmt, nextStmt)) {
        return true;
    }

    // The generated error handlers return these actions for the two unlabelled RESUME forms.
    constexpr int64_t resumeNextAction = 1;
    constexpr int64_t retryAction = 2;
    const int64_t action = globalDispatch(QBX::Error::GetGotoLine());
    if (action == resumeNextAction || action == retryAction) {
        QBX::Error::SetHandling(false);
        QBX::Error::SetErr(QBX::Error::Code::NoError);
        resumeStmt = action == resumeNextAction ? nextStmt : retryStmt;
        if (resumeStmt != 0) {
            return true;
        }
        QBX::Error::Raise(QBX::Error::Code::NoResume);
    } else if (action < 0) {
        throw QBX::ResumeException(-action);
    }
    throw QBX::ResumeException(QBX::Error::GetGotoLine());
}

inline constexpr uint32_t QBC_EventPollThreshold = 1024;

[[maybe_unused, gnu::noinline]] static void QBC_PollEvents() {
    QBX::Timer::EventTick = 0;
    for (auto invocation = QBX::Signal::TryFire(); invocation.handler; invocation = QBX::Signal::TryFire()) {
        int64_t action = 0;
        {
            struct SignalGuard {
                int64_t signal;

                ~SignalGuard() {
                    QBX::Signal::EndHandler(signal);
                }
            } guard{invocation.sig};

            action = invocation.handler();
        }
        if (action < 0) {
            throw QBX::ResumeException(-action);
        }
    }
    for (auto invocation = QBX::UEvent::TryFire(); invocation.handler; invocation = QBX::UEvent::TryFire()) {
        int64_t action = 0;
        {
            struct UEventGuard {
                int64_t channel;

                ~UEventGuard() {
                    QBX::UEvent::EndHandler(channel);
                }
            } guard{invocation.channel};

            action = invocation.handler();
        }
        if (action < 0) {
            throw QBX::ResumeException(-action);
        }
    }
    if (auto handler = QBX::Timer::TryFire()) {
        const int64_t action = handler();
        if (action < 0) {
            throw QBX::ResumeException(-action);
        }
    }
    for (auto invocation = QBX::InputState::StrigTryFire(); invocation.handler; invocation = QBX::InputState::StrigTryFire()) {
        int64_t action = 0;
        {
            struct StrigGuard {
                int64_t index;

                ~StrigGuard() {
                    QBX::InputState::StrigEndHandler(index);
                }
            } guard{invocation.index};

            action = invocation.handler();
        }
        if (action < 0) {
            throw QBX::ResumeException(-action);
        }
    }
}

// Clang reserves source-location space for the full macro body at each expansion.
// Keep the statement checks and local jump here, with the longer paths in helpers.
// clang-format off
#define QBC_ERROR_CHECK(stmtId, line, file, mainFile) \
    do { \
        if (QBX::Error::IsPending() && QBC_ErrorCheckSlow(stmtId, line, file, mainFile, __qbc_resume_stmt, __qbc_resume_retry_stmt, \
                                                        __qbc_resume_next_stmt, QBC_GlobalErrorDispatch)) { \
            goto __qbc_resume_dispatch; \
        } \
        if (++QBX::Timer::EventTick > QBC_EventPollThreshold) { \
            QBC_PollEvents(); \
        } \
    } while (false)
// clang-format on
