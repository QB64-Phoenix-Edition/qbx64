/*
 * qbx64_api.h — Public C API for the QBX64 compiler shared library.
 *
 * This header exposes the compiler pipeline as a set of extern "C" functions
 * callable from the BASIC IDE via:
 *
 *     DECLARE LIBRARY "qbx64_compiler"
 *         FUNCTION qbx64_init%()
 *         SUB qbx64_check_syntax(source AS STRING, sourceLen AS LONG, ...)
 *         ...
 *     END DECLARE
 *
 * All string arguments are null-terminated C strings unless noted otherwise
 * (BASIC strings are passed by reference; QB64-PE marshals them correctly).
 *
 * Return value convention:
 *   0   — success / no errors
 *  -1   — invalid argument (null pointer, zero-length buffer)
 *   N>0 — number of errors emitted
 *
 * Thread safety: Not required. The IDE calls these from the main thread only.
 */

#ifndef QBX64_API_H
#define QBX64_API_H

#ifdef __cplusplus
extern "C" {
#endif

// ── Library lifetime ──────────────────────────────────────────────────────────

/*
 * qbx64_init — must be called once before any other API call.
 * Returns 0 on success.
 */
int qbx64_init(void);

/*
 * qbx64_shutdown — releases all internal resources.
 * Call once when the IDE exits.
 */
void qbx64_shutdown(void);

// ── Syntax check ─────────────────────────────────────────────────────────────

/*
 * qbx64_check_syntax
 *
 * Performs a fast lex + parse + semantic pass on 'sourceLen' bytes of BASIC
 * source code in 'source' (need not be null-terminated).
 *
 * Diagnostics are serialised as a JSON array into 'diagOut' (at most
 * 'diagOutMax' bytes including the null terminator).
 *
 * JSON format:
 *   [
 *     {
 *       "severity": "error"|"warning"|"note",
 *       "message": "...",
 *       "file": "...",
 *       "line": 1,
 *       "col": 5
 *     },
 *     ...
 *   ]
 *
 * Returns 0 if there are no errors (warnings are still emitted into diagOut).
 * Returns >0 equal to the number of errors on failure.
 */
int qbx64_check_syntax(const char* source, int sourceLen,
                        char*       diagOut, int diagOutMax);

// ── Source formatter ──────────────────────────────────────────────────────────

/*
 * qbx64_format
 *
 * Parses 'sourceLen' bytes of BASIC source and pretty-prints the result
 * (canonical keyword casing, consistent indentation) into 'out'
 * (at most 'outMax' bytes).
 *
 * Returns the number of bytes written (excluding null terminator) on success,
 * or a negative error code on failure.
 */
int qbx64_format(const char* source, int sourceLen,
                 char*       out,    int outMax);

// ── Full compilation ──────────────────────────────────────────────────────────

/*
 * qbx64_compile_file
 *
 * Compiles 'inputPath' (a .bas file) to a native executable at 'outputPath'.
 * Errors are written to 'errOut' (at most 'errOutMax' bytes) as a
 * newline-separated plain-text list.
 *
 * Returns 0 on success, >0 equal to the number of errors on failure.
 */
int qbx64_compile_file(const char* inputPath,  const char* outputPath,
                        char*       errOut,      int         errOutMax);

// ── Completions ───────────────────────────────────────────────────────────────

/*
 * qbx64_complete
 *
 * Returns insert-mode completion candidates for the cursor at ('line', 'col')
 * (1-based) in 'source'.
 *
 * Results are written to 'out' as a JSON array of completion items:
 *   [{"label":"PRINT","detail":"statement","kind":"keyword"}, ...]
 *
 * Returns the number of items on success, or a negative error code.
 */
int qbx64_complete(const char* source,  int sourceLen,
                   int         line,    int col,
                   char*       out,     int outMax);

// ── Hover / signature help ────────────────────────────────────────────────────

/*
 * qbx64_hover
 *
 * Returns a Markdown string describing the symbol at ('line', 'col') in source.
 * Suitable for IDE hover tooltips and signature help panels.
 *
 * Written into 'out' (at most 'outMax' bytes).
 *
 * Returns the number of bytes written on success, or a negative error code.
 */
int qbx64_hover(const char* source,  int sourceLen,
                int         line,    int col,
                char*       out,     int outMax);

#ifdef __cplusplus
} // extern "C"
#endif

#endif /* QBX64_API_H */
