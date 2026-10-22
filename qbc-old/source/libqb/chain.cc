#include "libqb.h"
#include <cstring>
#include <stdio.h>
#include <string.h>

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

void QB_Chain(const char *program_name) {
    // CHAIN statement - transfer control to another program
    // Implementation: Use platform-specific process spawning
    // Note: This is a simplified implementation - full CHAIN would:
    // - Pass common variables to the chained program
    // - Handle program loading and execution

    if (program_name == nullptr || strlen(program_name) == 0) {
        fprintf(stderr, "CHAIN: No program name specified\n");
        return;
    }

    if (!is_safe_program_name(program_name)) {
        fprintf(stderr, "CHAIN: Invalid program name (contains unsafe characters)\n");
        return;
    }

#ifdef _WIN32
    // Windows implementation using _spawnl
    // _P_DETACH process doesn't wait for child to complete
    int result = _spawnl(_P_DETACH, program_name, program_name, nullptr);
    if (result == -1) {
        fprintf(stderr, "CHAIN: Failed to execute program (error code: %d)\n", errno);
        exit(1); // Exit with error code
    }
    // Exit immediately after spawning (CHAIN transfers control)
    exit(0);
#else
    // Unix implementation using fork/exec
    pid_t pid = fork();
    if (pid == 0) {
        // Child process
        execl(program_name, program_name, (char *)nullptr);
        // If execl returns, it failed
        perror("CHAIN: execl failed");
        _exit(1);
    } else if (pid > 0) {
        // Parent process - CHAIN does not wait, it transfers control
        // Exit immediately after forking the child
        _exit(0);
    } else {
        // Fork failed
        perror("CHAIN: fork failed");
    }
#endif
}
