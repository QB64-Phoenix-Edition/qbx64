# QBX64 Language Extensions Catalog

This directory documents language features and deviations supported by **QBX64** beyond the baseline QB64-PE release (v4.7.0).

---

## Extension Overview

| Document | Category | Description |
| :--- | :--- | :--- |
| [arrays.md](arrays.md) | Arrays | Prefix & postfix `_DYNAMIC`/`_STATIC` qualifiers, non-zero dynamic array bounds (`QBX::DArray`), and open array views (`ArrayView`). |
| [as-type-cast.md](as-type-cast.md) | Types & Expressions | Postfix `value AS <type>` expression-level type cast operator (e.g. `300.5 AS INTEGER`). |
| [cdecl.md](cdecl.md) | Procedures & Linkage | `CDECL` keyword for explicit C language linkage (`extern "C"`) and C++ linkage for non-`CDECL` external declarations. |
| [common.md](common.md) | Multi-File & Scope | Blank and named `COMMON [SHARED] [/blockname/]` blocks and Multi-Translation-Unit (Multi-TU) CLI compilation. |
| [constants.md](constants.md) | Constants | Explicitly typed `CONST [AS <type>]` definitions and pointer-sized `_OFFSET` / `_UNSIGNED _OFFSET` constants (`%&`, `~%&`). |
| [def-fn.md](def-fn.md) | Procedures | Legacy QuickBASIC single-line and multi-line `DEF FN` functions with recursion and parameter modes. |
| [echo.md](echo.md) | Console & I/O | Universal standard output stream (`_ECHO`) with full `PRINT` statement syntax, expression lists, and formatting parity. |
| [enum.md](enum.md) | Types & Data | Scoped `_ENUM .. END _ENUM` types with qualified access, custom underlying integer storage, and auto-incrementing values. |
| [error-handling.md](error-handling.md) | Error Handling | `ON ERROR RESUME NEXT`, procedure-scoped `ON LOCAL ERROR`, and error-location tracking (`_ERRORFILE$`, `$ERRORLOCATION`). |
| [file-and-string-builtins.md](file-and-string-builtins.md) | File I/O & Strings | 64-bit file positioning (`SEEK`, `LOC`, `LOF`, `INPUT$`) and in-place string mutation (`MID$`, `ASC`, `LSET`, `RSET`). |
| [hash-functions.md](hash-functions.md) | Cryptography & Codec | Built-in hashing intrinsics: `_ADLER32`, `_CRC32`, `_MD5$`, `_SHA1$`, and `_SHA256$`. |
| [identifier-length.md](identifier-length.md) | Syntax & Identifiers | Removal of the legacy 40-character identifier length limit and support for multiple leading underscores (`__foo`). |
| [inline-initialization.md](inline-initialization.md) | Variables & Data | Inline initializers on `DIM` for scalar primitives (`DIM x = 10`) and brace aggregate initialization (`{ ... }`) for arrays and UDTs. |
| [legacy-dos.md](legacy-dos.md) | Legacy MS-DOS Compatibility | Deprecation policy, Error 80 behavior, and modern equivalents for `ABSOLUTE`, `INTERRUPT`, `DEF SEG`, `VARSEG`, `INP`, `OUT`, and `WAIT`. |
| [len-sizeof.md](len-sizeof.md) | Introspection | Using `LEN` directly on data type names (e.g. `LEN(LONG)`, `LEN(MyUDT)`, `LEN(STRING * 10)`). |
| [lock-unlock.md](lock-unlock.md) | File I/O & Concurrency | Full cross-platform 64-bit record/byte file locking (`LOCK` and `UNLOCK`) across Windows (`LockFile`) and POSIX (`fcntl`). |
| [metacommands.md](metacommands.md) | Preprocessor | Metacommand directives (`$DYNAMIC`, `$STATIC`, `$ALIGN`, `$PRINT`, `$WARNING`, `$USELIBRARY`, `$FORMAT`, `$ERRORLOCATION`, etc.), function-style `DEFINED()`/`UNDEFINED()`, and semantic versioning in `$IF`. |
| [mouse-cursors.md](mouse-cursors.md) | Mouse Input | `_MOUSESHOW` style names, native cursor shapes, and hide/show behavior. |
| [nesting.md](nesting.md) | Scoping & Grammar | Statement nesting restrictions and procedure-local `TYPE` definition scoping. |
| [pointers.md](pointers.md) | Memory & Addresses | 64-bit flat virtual addresses for `VARPTR` and `SADD` (`_OFFSET`), and dynamic token protocol for `VARPTR$` with `DRAW` and `PLAY`. |
| [preprocessor-defines.md](preprocessor-defines.md) | Preprocessor | Read-only Boolean, OS, architecture, and compiler presets. Includes metacommand state, initial values, and `DEFINED()` testing. |
| [procedures.md](procedures.md) | Procedures | Parameter modifiers (`BYVAL`/`BYREF`), defaults (`= expr`), `CONST` parameters, `FUNCTION ... AS <type>`, prefix `STATIC`, and return discarding (`CALL`). |
| [run-chain.md](run-chain.md) | Program Control & Execution | In-process execution restart with variable/state reset (`RUN [line_number]`), external application handoff (`RUN filespec$`), and process launching (`CHAIN moduleName$`). |
| [shift-operators.md](shift-operators.md) | Operators | Infix binary operator syntax for bitwise shifts and rotates (`_SHL`, `_SHR`, `_ROL`, `_ROR`). |
| [signal.md](signal.md) | Event Handling & IPC | Cross-platform `ON SIGNAL`, `SIGNAL`, and inter-process signaling (`SIGINT`, `SIGTERM`, etc.). |
| [udt-packing.md](udt-packing.md) | Memory & UDTs | `TYPE` layout control with `_ALIGNED`, `_PACKED`, and the `$ALIGN` metacommand. |
| [uevent.md](uevent.md) | Event Handling | Multi-channel `ON UEVENT`, `UEVENT`, `SETUEVENT`, and C/C++ native triggering API (`SetUEvent`). |
