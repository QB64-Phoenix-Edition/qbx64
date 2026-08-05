# QBX64 Conventions

This document records the coding and style conventions used across the QBX64 compiler, runtime, and IDE sources. The goals are portability, consistency, and the ability to embed the C++ compiler pipeline into the BASIC IDE as a header-only library.

## General Rules

- **No shell commands in the compiler or runtime.** Do not use `system()`, `popen()`, `uname`, or any subprocess invocation. Use Raylib or standard C/C++ libraries instead.
- **No `ON ERROR` in compiler/IDE code.** `ON ERROR GOTO`, `ON ERROR RESUME NEXT`, and similar variants are user-language features. Internal code uses structured checks (`_FILEEXISTS`, `_DIREXISTS`, etc.).
- **OS-specific code must cover all three targets.** Use `$IF` metacommands in BASIC or `#ifdef` in C++:
  - BASIC: test `MACOSX` first (it also defines `LINUX`), then `LINUX`, then `WINDOWS`.
  - C++: test `__APPLE__`, then `__linux__`, then `_WIN32`.
- **Logging in C++ code** uses `TraceLog` from Raylib. Avoid custom loggers.
- **C++ standard floor:** `gnu++20` minimum. Use modern C++20 idioms.
- **No `using` keyword.** Do not write `using namespace std;`. Always use fully qualified names (`std::string`, `QBC::String`).
- **Standard fixed-width types.** Use `<cstdint>` types directly (`int32_t`, `uint8_t`, `int64_t`). No custom aliases (`Int32`, `Byte`).

## C++ Naming

- **Types** — `CamelCase` (`CodeGenerator`, `AstNode`).
- **Functions** — `CamelCase` (`ProcessFile()`, `Match()`).
- **Variables** — `camelCase` (`current`, `tok`).
- **Constants**
  - `constexpr` constants — `CamelCase` (`MaxDepth`).
  - Non-`constexpr` `const` locals — `camelBack` (`maxRetries`).
  - Global non-static constants — `camelBack` with `g_` prefix (`g_maxDepth`).
  - Preprocessor macros — `UPPER_SNAKE_CASE`.
- **Filenames** — `snake_case` matching the primary class (`semantic_analyzer.hpp`, `token.hpp`).

## Standard C++ Types

Use these types everywhere:

- `int8_t`, `uint8_t`, `int16_t`, `uint16_t`, `int32_t`, `uint32_t`, `int64_t`, `uint64_t`, `uintptr_t`, `std::size_t`.
- `char`, `signed char`, `unsigned char` for byte/character operations.
- `bool` for logical values.
- `float`, `double` for IEEE floating point when fixed width is not the constraint.

Do not use `int`, `long`, `short`, `unsigned int`, or similar platform-dependent types.

## Generated Code Naming

Generated C++ must keep BASIC identifier uniqueness. The compiler emits:

- Functions — `FUNC_MyFunction`
- Subroutines — `SUB_MySub`
- Types/structs — `TYPE_MyStruct`
- Variables — `VAR_<CPPTYPE>_name` (e.g. `VAR_INT32_i`, `VAR_STRING_s`, `VAR_FLOAT64_result`)

This disambiguates BASIC variables like `i%`, `i&`, `i$` in the same scope.

## Style and Tooling

- Follow `.clang-tidy` and `.clang-format` at the repository root.
- The `.clang-tidy` config exempts generated-style functions matching `^(QBC_.*|qbx_.*|func_.*|sub_.*)$` and `constexpr` functions matching `^(func_.*|sub_.*)$` from CamelCase rules to match their specialized naming.
- Run `make format-cpp` to format C++ sources.
- Run `make format-basic` to format BASIC sources with the compiler formatter.

## BASIC Conventions

- **Pseudo-namespaces.** One namespace per `.bi` file. Exported members use `Namespace_VerbNoun` or `Namespace_TypeName`.
- **Private globals** use `__Namespace_Internal`.
- **Local variables** use `lowerCamelCase`.
- **Filenames** use `snake_case.bi` and start with `$INCLUDEONCE`.
- **Type symbols** (`%`, `%%`, `&`, `!`, `#`) are not used except where `AS TYPE` is unsupported.
- **Boolean logic** prefers `_ANDALSO` and `_ORELSE` for short-circuit evaluation.
- **Paths** resolve project-relative files against `_STARTDIR$`. Walk parent directories to locate the repo root before composing `lib/`, `inc/`, and `tests/` paths.

## Language Semantics

- `DIM` declares variables and may include initializers.
- `REDIM` redimensions dynamic arrays only and does not accept initializers.
- Array bounds must be declared explicitly in both `DIM` and `REDIM`.
- Fixed-size arrays (`DIM arr(1 TO 10)`) are compile-time bounds checked.
- Dynamic arrays (`DIM arr()`) use `REDIM` at runtime.
- `OPTION BASE 0` and `OPTION BASE 1` are supported and resolved before code generation.

## Allowed Modifications

- Modify `src/`, `lib/src/`, `inc/`, `tests/`, `.github/`, and the root `Makefile`.
- Update `AGENTS.md`, `DESIGN.md`, and `CONVENTIONS.md` when architecture or workflows change.
- Do not modify `og/` unless explicitly requested.

## Reference Sources

Before changing language/compiler/runtime behavior, consult the gold docs in `og/qb64pe/internal/help`, the QB64-PE MCP, and `og/qb64pe/qb64pe -x -w` for observed behavior. Use `og/qbc/` as an implementation reference but rewrite cleanly.
