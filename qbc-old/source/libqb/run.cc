#include "libqb.h"
#include <cstring>
#include <cstdio>
#include <cstring>

#ifdef _WIN32
#    define Rectangle Win32Rectangle
#    define CloseWindow Win32CloseWindow
#    define ShowCursor Win32ShowCursor
#    include <windows.h>
#    undef Rectangle
#    undef CloseWindow
#    undef ShowCursor
#    include <errno.h>
#    include <process.h>
#else
#    include <sys/wait.h>
#    include <unistd.h>
#endif

// Validate program name to prevent command injection
static bool is_safe_program_name(const char *program_name) {
    if (program_name == nullptr || strlen(program_name) == 0) {
        return false;
    }

    // Check for shell metacharacters that could lead to command injection
    // Note: We allow spaces for paths like "./my program.bas"
    const char *dangerous_chars = ";|&`$()<>\\";
    for (size_t i = 0; i < strlen(dangerous_chars); i++) {
        if (strchr(program_name, dangerous_chars[i]) != nullptr) {
            return false;
        }
    }

    return true;
}

void QB_Run(const char *program_name) {
    // RUN statement - run another program
    // Implementation: Clear all variables, then execute the program safely
    // Note: This is a simplified implementation - full RUN would:
    // - Clear all variables before running the program
    // - Handle program loading and execution

    if (program_name == nullptr || strlen(program_name) == 0) {
        fprintf(stderr, "RUN: No program name specified\n");
        return;
    }

    if (!is_safe_program_name(program_name)) {
        fprintf(stderr, "RUN: Invalid program name (contains unsafe characters)\n");
        return;
    }

    // Clear all variables and files before running (QuickBASIC semantics)
    QB_Clear();

#ifdef _WIN32
    // Windows implementation using _spawnl
    // _P_WAIT waits for child to complete
    int result = _spawnl(_P_WAIT, program_name, program_name, nullptr);
    if (result == -1) {
        fprintf(stderr, "RUN: Failed to execute program (error code: %d)\n", errno);
    } else if (result != 0) {
        fprintf(stderr, "RUN: Program exited with error code %d\n", result);
    }
#else
    // Unix implementation using fork/exec
    pid_t pid = fork();
    if (pid == 0) {
        // Child process
        execl(program_name, program_name, (char *)nullptr);
        // If execl returns, it failed
        perror("RUN: execl failed");
        _exit(1);
    } else if (pid > 0) {
        // Parent process - wait for child to complete
        int status;
        waitpid(pid, &status, 0);
        if (WIFEXITED(status) && WEXITSTATUS(status) != 0) {
            fprintf(stderr, "RUN: Program exited with error code %d\n", WEXITSTATUS(status));
        }
    } else {
        // Fork failed
        perror("RUN: fork failed");
    }
#endif
}
