/**
 * files.cc - QB_Files statement
 */

#include "libqb.h"
#include <ctype.h>
#include <dirent.h>
#include <string.h>
#ifdef _WIN32
#    define Rectangle Win32Rectangle
#    define CloseWindow Win32CloseWindow
#    define ShowCursor Win32ShowCursor
#    include <windows.h>
#    undef Rectangle
#    undef CloseWindow
#    undef ShowCursor
#endif

/* QB_Files - List files matching pattern
 * pattern: File pattern (e.g., "*.BAS" or "*")
 */
void QB_Files(const char *pattern) {
    if (!pattern) {
        pattern = "*"; /* Default to all files */
    }

#ifdef _WIN32
    WIN32_FIND_DATAA find_data;
    HANDLE hFind = FindFirstFileA(pattern, &find_data);

    if (hFind == INVALID_HANDLE_VALUE) {
        QB_PrintString("No files found");
        QB_PrintNewline();
        return;
    }

    do {
        QB_PrintString(find_data.cFileName);
        QB_PrintNewline();
    } while (FindNextFileA(hFind, &find_data) != 0);

    FindClose(hFind);
#else
    DIR *dir;
    struct dirent *entry;

    /* Extract directory from pattern (simple case: current directory) */
    dir = opendir(".");
    if (!dir) {
        QB_PrintString("Cannot open directory");
        QB_PrintNewline();
        return;
    }

    while ((entry = readdir(dir)) != NULL) {
        /* Skip . and .. */
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        /* Simple pattern matching (only supports * at the end) */
        const char *p = pattern;
        if (p[0] == '*' && p[1] == '\0') {
            /* Match all files */
            QB_PrintString(entry->d_name);
            QB_PrintNewline();
        } else if (p[0] == '*' && p[1] == '.') {
            /* Match all files with extension */
            const char *ext = strrchr(entry->d_name, '.');
            if (ext && strcmp(ext + 1, p + 2) == 0) {
                QB_PrintString(entry->d_name);
                QB_PrintNewline();
            }
        } else {
            /* Exact match or unsupported pattern */
            if (strcmp(entry->d_name, pattern) == 0) {
                QB_PrintString(entry->d_name);
                QB_PrintNewline();
            }
        }
    }

    closedir(dir);
#endif
}
