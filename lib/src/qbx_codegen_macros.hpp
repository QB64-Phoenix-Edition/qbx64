#pragma once

#include "qbx.hpp"
#include <cstdint>

// Sentinel used by the generated error-dispatch machinery to mean
// "no resume target chosen yet".  Statement IDs start at 1, so 0 is safe.
#ifndef QBC_ERROR_RESUME_SENTINEL
#    define QBC_ERROR_RESUME_SENTINEL (0)
#endif

// Emits a sequencing label for a BASIC statement.
#define QBC_STMT_LABEL(id) __qbc_stmt_##id:

// Declares the resume-state variables every generated function needs.
#define QBC_RESUME_VARS()                                                                                                                                      \
    int32_t __qbc_resume_stmt = 0;                                                                                                                             \
    int32_t __qbc_resume_retry_stmt = 0;                                                                                                                       \
    int32_t __qbc_resume_next_stmt = 0;                                                                                                                        \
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
    if ((mode) == 1) {                                                                                                                                         \
        if ((hidden)) {                                                                                                                                        \
            QBX::Graphics::SetInitiallyHidden(true);                                                                                                           \
            QBX::Graphics::SetSuppressAutoCreate(true);                                                                                                        \
        } else {                                                                                                                                               \
            QBX::Graphics::SetInitiallyHidden(true);                                                                                                           \
            QBX::Graphics::EnsureInit();                                                                                                                       \
        }                                                                                                                                                      \
    }

// Common prefix for per-statement error checking.  Returns true if the
// pending error is RESUME NEXT (in which case the caller should jump to
// __qbc_resume_dispatch).  Returns false for all other handler paths; the
// caller must then invoke the per-function dispatch function.
static inline bool QBC_HandleError(int32_t stmtId, int32_t line, const char *includedFile, const char *mainFile, int32_t &resumeStmt, int32_t &retryStmt,
                                   int32_t &nextStmt) {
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

// Per-statement error check.  Must be used inside a function that declares
// QBC_RESUME_VARS() and provides a __qbc_resume_dispatch label.
#define QBC_ERROR_CHECK(stmtId, line, file, mainFile, dispatchFn)                                                                                              \
    do {                                                                                                                                                       \
        if (QBX::Error::IsPending()) {                                                                                                                         \
            if (QBC_HandleError(stmtId, line, file, mainFile, __qbc_resume_stmt, __qbc_resume_retry_stmt, __qbc_resume_next_stmt)) {                           \
                goto __qbc_resume_dispatch;                                                                                                                    \
            }                                                                                                                                                  \
            dispatchFn(__qbc_resume_stmt, __qbc_resume_retry_stmt, __qbc_resume_next_stmt);                                                                    \
            if (__qbc_resume_stmt != QBC_ERROR_RESUME_SENTINEL) {                                                                                              \
                goto __qbc_resume_dispatch;                                                                                                                    \
            }                                                                                                                                                  \
            QBX::Error::AbortUnhandled();                                                                                                                      \
        }                                                                                                                                                      \
        if (++QBX::Timer::EventTick > 1024) {                                                                                                                  \
            QBX::Timer::EventTick = 0;                                                                                                                         \
            if (void *__qbc_timer_handler = QBX::Timer::TryFire()) {                                                                                           \
                __qbc_gosub_stack.push_back(static_cast<void *>(&&__qbc_stmt_##stmtId));                                                                       \
                goto *__qbc_timer_handler;                                                                                                                     \
            }                                                                                                                                                  \
        }                                                                                                                                                      \
    } while (false)
