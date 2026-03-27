# QB64-PE Copilot Instructions

## Build and test commands

### Build

- `make OS=lnx BUILD_QB64=y EXE=./qb64pe -j22` only relinks from generated `internal/source`; it does **not** compile `source/qb64pe.bas`.
- Preferred direct validation of the current BASIC rewrite source on Linux:
  ```sh
  ./qb64pe_gold.exe -x -w source/qb64pe.bas
  ```
- That bootstrap compile emits the executable as `source/qb64pe`; move it to repo root as `./qb64pe` before relying on it for normal interactive use.
- To rebuild `./qb64pe` from generated sources after refreshing them:
  ```sh
  make OS=lnx clean && make OS=lnx BUILD_QB64=y EXE=./qb64pe -j22
  ```
- The user expects `make OS=lnx clean` before switching between `./qb64pe` and `./qb64pe_gold.exe`.
- `./setup_lnx.sh` is the repo's Linux bootstrap/install path. It installs system packages, runs `make clean OS=lnx`, then builds with `make OS=lnx BUILD_QB64=y -j3`.
- CI bootstraps from the checked-in generated sources with:
  ```sh
  .ci/bootstrap.sh lnx
  .ci/compile.sh lnx
  ```
  `bootstrap.sh` builds `./qb64pe_bootstrap`; `compile.sh` uses that bootstrap compiler to compile `source/qb64pe.bas`, then moves the generated `internal/temp/*` files into `internal/source/`.

### Tests

- Full regression suite after building `./qb64pe`:
  ```sh
  CI_OS=lnx tests/run_tests.sh
  ```
- Full C/libqb tests:
  ```sh
  make OS=lnx build-tests -j22 && tests/run_c_tests.sh
  ```
- Run one C test:
  ```sh
  make OS=lnx tests/exes/cpp/buffer_test -j22 && ./tests/exes/cpp/buffer_test
  ```
  Replace `buffer` with `http` for the other C test target.
- Run one compile-test category or a single compile test:
  ```sh
  CI_OS=lnx tests/compile_tests.sh ./qb64pe basic
  CI_OS=lnx tests/compile_tests.sh ./qb64pe print auto_semicolon_insertion.bas
  ```
  The second form uses the script's filename filter and accepts the basename/pattern passed to `find`.
- When running `tests/compile_tests.sh`, wrap it with the helper shim that defines `cp_if_exists`/`assert_success_named`:
  ```sh
  ./tests/assert.sh ./tests/compile_tests.sh ./qb64pe audio_mem_test sndopen_mem_test.bas
  ```
- Run one format-test category or a single format test:
  ```sh
  tests/format_tests.sh ./qb64pe general
  tests/format_tests.sh ./qb64pe general general.bas
  ```
- Distribution smoke tests:
  ```sh
  tests/run_dist_tests.sh ./dist/qb64pe lnx
  ```

### Lint

- There is no dedicated lint target in the `Makefile` or CI workflows.

## High-level architecture

- `source/qb64pe.bas` is the only `.bas` file in the rewrite and is the entry point. It includes compiler and IDE modules, parses CLI flags, adjusts logging, and routes into CLI compile/format/syntax flows or `IDE_Start`.
- The rewrite compiler is a straight pipeline in `source/compiler.bi`:
  1. `Preprocessor_Process`
  2. `Lexer_Process`
  3. `Parser_Parse`
  4. `Codegen_Cpp_Process`
  5. `Compiler_BuildBinary`
- Compiler sources live under `source/compiler/`; IDE sources live under `source/ide/`; `source/qb64pe.bas` stays at repo-root `source/` as the only `.bas` file.
- Current layout is monolithic under `source/compiler/` (e.g., `parser.bi`, `codegen_cpp.bi`); prior parser/codegen subdirectories were reverted. Add new `.bi` files only when required, not proactively.
- The rewrite IDE should follow gold's overall text-screen structure: menu bar, main editor, status area, and an optional diagnostics/help/debug subwindow instead of a permanently docked side pane.
- The reusable IDE/TUI layer is currently split as:
  - `source/ide/tui/tui_core.bi`: reusable ASCII TUI primitives, boxes, fills, prompts, simple modal confirm/input. Prefer `_PRINTSTRING` for rendering work rather than `PRINT`. Uses `_DISPLAY` manual mode (no `_AUTODISPLAY`) — call `Tui_Present` to flip the frame.
  - `source/ide/ide_settings.bi`: settings folder module. `IDESettings_Init` builds `settings/` path from `_STARTDIR$`, creates the folder if missing. `IDESettings_FilePath$(name)` returns the full path for any settings file (e.g. `recent.bin`, `config.ini`). Matches gold's `ConfigFolder$ = "settings"` pattern.
  - `source/ide/ide_state.bi`: IDE layout, pane state, diagnostics, watches, breakpoints, status. Holds `IDEState_ActiveMenu`/`IDEState_MenuSelItem`/`IDEState_AltHighlight` for the open dropdown and Alt highlight. Includes recent-file state and `IDEState_LoadRecent`/`IDEState_SaveRecent` which use `IDESettings_FilePath("recent.bin")`.
  - `source/ide/ide_buffer.bi`: text buffer, load/save, cursor movement, scrolling, editing. Includes `DupLine`, `ToggleComment`, `IndentLine`, `InsertProcStub`, `GotoLine`.
  - `source/ide/ide_menu.bi`: full 9-menu system (File/Edit/View/Search/Run/Debug/Options/Tools/Help). Must be included BEFORE `ide_render.bi`. Provides `IDEMenu_Init`, `IDEMenu_DrawDropdown`, `IDEMenu_DispatchAction`, hit-test helpers.
  - `source/ide/ide_render.bi`: pane rendering and syntax highlighting. Draws each menu bar title individually; calls `IDEMenu_DrawDropdown` when a menu is open.
  - `source/ide/ide_input.bi`: key dispatch and IDE command bindings. Handles mouse (click-to-cursor, scroll wheel, menu bar clicks, dropdown navigation) and keyboard (menu open/close/navigate, editor keys, Ctrl+S save, Ctrl+Home/End, auto-indent on Enter).
  - `source/ide/ide_help.bi`: local help lookup from `internal/help`.
  - `source/ide/ide_back.bi`: syntax/lint/format/build backend integration.
  - `source/ide/ide_main.bi`: IDE entry loop. Include order: `ide_menu.bi` before `ide_render.bi`.
- The preprocessor resolves `$INCLUDE` paths relative to the including file (and then as provided), so nested includes inside subdirectories work without adjusting the working directory.
- The preprocessor also resolves project-relative files against `_STARTDIR$`; this matters for IDE temp-buffer syntax checks and for injected support includes.
- `source/preprocessor.bi` expands metacommands such as `$IF`, `$ELSEIF`, `$ELSE`, `$LET`, `$INCLUDE`, and `$INCLUDEONCE`, while preserving original file and line metadata in `Preprocessor_Lines`.
- `source/lexer.bi` tokenizes the preprocessed lines into shared `Lexer_Tokens`; `source/keywords.bi` is the keyword lookup used to distinguish identifiers from QB64 keywords.
- `source/parser.bi` builds the AST in `Parser_Nodes` and cooperates with `source/symbols.bi` for symbol and UDT tracking. The symbol table strips suffixes for lookups, so parser/codegen reason about canonical names rather than raw sigils.
- `source/codegen_cpp.bi` emits legacy-shaped text fragments into `internal/temp/` such as `global.txt`, `main.txt`, `dyninfo.txt`, and related stub files. This contract matters: the C++ side expects those files.
- The `Makefile` does not compile the BASIC rewrite directly. Instead, it rebuilds `internal/c/qbx.cpp` dependencies from the generated `internal/temp/*.txt` files and links them with the C++ runtime in `internal/c/`.
- `gold_source/` is the legacy BASIC implementation and the main behavior reference. `qb64pe_gold.exe` is a known-good compiler binary for side-by-side behavior checks. `internal/source/` is generated C++ output that CI refreshes from compiler output; it is reference/build material, not the rewrite itself.
- IDE backend commands currently prefer `qb64pe_gold.exe` when it exists so syntax checking, formatting, and compile/build parity remain usable while the rewrite parser/front-end coverage is still incomplete. The rewrite still exposes an experimental `-k` syntax mode for direct development/testing.

## Key conventions

- For rewrite work, default to editing only `source/` unless the user explicitly asks for something else.
- The current project directive allows fixes outside `source/` as needed, including runtime/build/support files, but do not modify `tests/` unless explicitly requested. All test expectations still need to keep passing.
- Keep `.github/copilot-instructions.md` updated when the active architecture or workflow changes; this file is the one expected non-`source/` exception.
- `source/qb64pe.bas` must remain directly under `source/` and must remain the only `.bas` file. All other rewrite modules should be `.bi` and now live in `source/compiler/` unless they belong to the IDE (then `source/ide/`).
- Prefer putting reusable terminal UI pieces under `source/ide/tui/` and building the IDE on top of those abstractions rather than writing pane-specific screen logic directly in `ide_main.bi`.
- Treat each `.bi` as a pseudo-namespace. Use one namespace per file, `snake_case.bi` filenames, and guard include files with `$INCLUDEONCE`.
- Keep the required header at the top of `source/qb64pe.bas` exactly in this form:
  ```basic
  $CONSOLE
  _DEFINE A-Z AS LONG
  OPTION _EXPLICIT
  '$STATIC
  OPTION BASE 1
  ```
- Arrays are expected to declare both bounds explicitly. Type sigils are not used except where QB64 requires them for function return names.
- Naming is deliberate: local variables use `lowerCamelCase`; exported module members use `Namespace_VerbNoun` / `Namespace_TypeName`; pseudo-private globals shared across include files use a `__` prefix.
- `internal/support/include/beforefirstline.bi` is auto-included by **both** the gold and rewrite compilers. Its constants are always available without re-declaring them. Key constants include: `_KEY_LALT = 100308`, `_KEY_RALT = 100307`, `_KEY_LCTRL = 100306`, `_KEY_RCTRL = 100305`, `_KEY_LSHIFT = 100304`, `_KEY_RSHIFT = 100303`, `_KEY_F1`–`_KEY_F12`, `_KEY_UP/DOWN/LEFT/RIGHT`, `_KEY_HOME/END/PAGEUP/PAGEDOWN`, `_KEY_INSERT/DELETE`, `_KEY_BACKSPACE/TAB/ENTER/ESC`, and many `_TRUE`/`_FALSE`/`_SIZE_OF_*`/`_ERR_*` constants.
- Prefer `_ANDALSO` and `_ORELSE` for boolean logic. Unlike `AND`/`OR` (which are bitwise and evaluate **both** sides unconditionally), `_ANDALSO`/`_ORELSE` are short-circuit operators — the right operand is skipped when the result is already determined. This matters when the right side has side effects or accesses arrays/pointers that may be invalid (e.g., `IF i > 0 _ANDALSO arr(i) <> ""` is safe; `IF i > 0 AND arr(i) <> ""` will subscript-fault when `i = 0`). Use `_OS$` for runtime OS decisions instead of metacommand conditionals in portable compiler output.
- Prefer built-in `_CLAMP` over custom clamp helpers.
- Use `_IIF` for simple ternary-style expressions when it keeps the code clearer.
- `CALL` is obsolete. Invoke SUBs directly, and when passing arguments do not wrap them in parenthesis.
- For TUI and IDE screen rendering, prefer `_PRINTSTRING` over `PRINT`; it is faster and works in both `SCREEN 0` and graphics modes.
- Use `LEFT$` and `RIGHT$` directly; do not invent `_LEFT$` / `_RIGHT$`.
- Use `_TRIM$` only when trimming both ends is actually intended. If only one side should be trimmed, use the appropriate one-sided logic.
- Use `_TOSTR$(num)` instead of `_TRIM$(STR$(num))`.
- The rewrite must continue generating into `internal/temp/`. Tests and CI depend on files there, and several scripts read `internal/temp/compilelog.txt` after compiles.
- The repo is self-hosting, and CI still exercises command-line flags beyond the small rewrite CLI surface. Tests invoke `./qb64pe` with flags like `-m`, `-q`, and `-f:*`, so preserve command-line compatibility when touching the compiler front end.
- `gold_source/`, `internal/help/`, and `tests/` are the main sources of truth for behavior. Studying `gold_source/` is encouraged, but re-implement behavior cleanly rather than copying legacy code.

## Parity + debugging workflow (practical)

- For statement syntax, **always** consult `internal/help/` first (many builtins have quirky optional-argument rules).
- For statement→runtime mapping, check `gold_source/subs_functions/subs_functions.bas` (it documents the runtime `callname`, arg count/types, and the `specialformat` grammar used by gold).
- For lowering details (especially graphics), check the runtime implementation in `internal/c/libqb.cpp` for the expected **passed-bit** contract.

Common gotchas we’ve hit:

- Many “weird” C++ errors are **secondary symptoms** of a missing statement parser:
  - **C++**: `SUB_* was not declared` often means the parser mis-read an identifier as an implicit SUB call (because the real statement wasn’t recognized/consumed).
  - **BASIC**: `Duplicate label` often means a statement parser didn’t consume tokens before `:` and the leftover identifier/number got parsed as a label definition.
- Always ensure custom statement parsers consume their full syntax and finish with `__Parser_ConsumeStatementTerminator`.
- Lexer quirk: `-` is tokenized as `LEXER_TOKEN_TYPE_OPERATOR` (not a symbol), so statement parsers that expect a dash separator (e.g. graphics `LINE`/`GET`) must accept operator `-`.
- QB64 scoping quirk: `DIM` is procedure-scoped (even inside blocks). Repeating a `DIM` name inside one `FUNCTION` causes “Name already in use”.

Recently implemented graphics statements in the rewrite include: `GET` (graphics form), `LINE`, `PSET`, `PRESET`, `DRAW`, and `CIRCLE`.

**Context and Operating Constraints**

## Project Overview

This is a **limit-removing surgical compiler rewrite project**.

The primary objective is to **re-implement the complete BASIC-side of the QB64-PE compiler and IDE** using a **professional, modular, and maintainable architecture**—unlike the legacy approach found in the `gold_source` directory.

The current active implementation area is the IDE rewrite in `source/ide/`. The compiler rewrite remains foundational, but IDE work is no longer future/TODO work.

QB64-PE currently integrates the compiler and IDE into a **single executable**. While this rewrite will initially follow that model, the architecture **must allow clean separation into multiple executables** at a later stage.  
As such, **shared, reusable, and modular code is mandatory**.

This project will **not be completed in a single iteration**. It is explicitly expected to evolve over **multiple incremental iterations**, all of which will be performed **exclusively on Ubuntu Linux**.

---

## Repository Constraints

### Allowed Modifications

- You **may only modify code inside the `source/` directory at the repository root**
- You **should also update `.github/copilot-instructions.md`** when architecture, tooling workflow, or active implementation scope changes
- You are **free to reorganize, refactor, or replace** anything inside `source/`
- You **must follow the best practices defined in this document**
- Other files in the repository **may change organically** as a result of running `make`

### Forbidden Modifications

- No direct edits outside `source/` (except build artifacts and updates to `.github/copilot-instructions.md`)
- Do **not** modify repository structure outside permitted scope
- If an exception to this is needed, then ask me for approval. And I will decide on a case-to-case basis.

---

## Gold Source and Sources of Truth

The following directories are **authoritative references**:

- `gold_source/` — legacy implementation (you are encouraged to study it)
- `internal/help/` — official documentation
- `tests/` — test suite and expected behavior

You are **explicitly encouraged to cheat** by studying `gold_source`, but:

- **Do not copy code directly**
- Re-implement logic using **cleaner, better-designed approaches**
- Improve structure, clarity, and maintainability

---

## Gold Compiler Binary

A working reference compiler binary is provided:

- `qb64pe_gold.exe` (Linux ELF despite `.exe` extension)
- The extension exists only to satisfy `.gitignore`

### Notes

- This binary represents a **known-good compiler**
- It is generated from C++ files located in `internal/source`
- QB64-PE is **self-hosting**
- `internal/source` is generated via a GitHub workflow
- The compiler generates C++ files into `internal/temp`, `internal/temp2`, `internal/temp3` ...

### Critical Requirement

Your rewritten compiler **must generate output into `internal/temp`**.

You may:

- Use the same format as `gold_source`
- Or introduce a better format (if needed)

### Build Hygiene

Before testing **either** compiler:

```sh
make OS=lnx clean
```

This **must always be done** before switching between `qb64pe_gold.exe` and your implementation.

---

## Cross-Platform Requirements

The compiler must function correctly on:

- Windows
- macOS
- Linux

### Platform-Specific Logic Rules

- **Do NOT use precompiler / metacommand conditional code**
- Output files (which will eventually make it's way into internal/source once this project is a success) must be portable and reusable across platforms
- Use the `_OS$` keyword for runtime OS differentiation (as in `gold_source`)

---

## Source Code Organization

### File Structure Rules

- `qb64pe.bas` **must remain directly under `source/`**
- It must be the **only `.bas` file**
- All other files must be `.bi`
- Use **snake_case** for filenames  
  Example: `lexer.bi`, `code_generator.bi`
- Subdirectories are permitted when needed. `source/compiler/` stays mostly monolithic unless there is a clear need to split further; `source/ide/` and `source/ide/tui/` are the preferred homes for IDE/TUI work.

### Namespacing

- Use **pseudo-namespaces**
- Each namespace must live in **one `.bi` file**
- Guard all `.bi` files with:

```basic
$INCLUDEONCE
```

- Subdirectories are allowed for logical grouping  
  Example: `source/code_generator/`

---

## Required Compiler Directives

The following **must appear at the top of `qb64pe.bas`**, without comments:

```basic
$CONSOLE
_DEFINE A-Z AS LONG
OPTION _EXPLICIT
'$STATIC
OPTION BASE 1
```

## Behavioral Implications

- Enable CONSOLE usage and output
- All variables default to LONG
- All variables must be explicitly declared
- Arrays are static unless explicitly REDIM
- Array lower bounds default to 1

---

## Arrays and Types

### Array Rules

- Arrays **must always declare both bounds**

```basic
REDIM Preprocessor_IncludeFile(0 TO 1000) AS STRING
```

### TYPE Symbols

- **Never use type symbols** (`%`, `%%`, `&`, `!`, `#`)
- Always use `AS TYPE`

### Functions

QB64-PE does not allow AS TYPE for function return values. Therefore, type symbols are allowed **only** in function names:

```basic
FUNCTION Lexer_GetCharacter$ (stopOnError AS _BYTE)
```

---

## Naming Conventions

### Namespaces

- The project use a pseudo-namespace approach since QB64-PE does not support real namespaces.
- A namespace name could be either "CamelCase" or "UPPERCASE". See below for examples.
- It should not contain any underscores.
- However:
  - It may being with double underscore "__" if the global identifier is private.
  - It may be followed by a single underscore "_" to separate the namespace name from the identifier name.

### Files

- `namespace.bi`
- `snake_case.bi`

### Functions & Subs

- `Namespace_VerbNoun`
- `ProperCamelCase`

### Global and Include Global Constants

- `NAMESPACE_CONST_NAME`
- `UPPER_SNAKE_CASE`

### Global and Include Global TYPES

- `Namespace_TypeName`
- `ProperCamelCase`

### Global and Include Global Variables

- `Namespace_VarName`
- `ProperCamelCase`

### Local Variables

- `lowerCamelCase`

### Global and Include Global Identifiers

- If a FUNCTION, SUB, CONSTANT, TYPE, VARIABLE must be private and yet must be put in the global scope for main source or include source to share prefix `__` to the name. Example: __lexer_FileName. QB64-PE reserves a single underscore for built-in extended keywords and constants.

---

## Identifier Length Limitation

- Current limit: **40 characters**
- Do not exceed this limit for now
- Removal/increase is a **secondary goal**

---

## Built-In Constants and Operators

- Use `_TRUE`, `_FALSE`, `_SIZE_OF_*`, `_ERR_*`
- Defined in `internal/support/include/beforefirstline.bi`
- See the file for more constants that can be used

---

## Boolean and Logical Operations

- Prefer `_ANDALSO` and `_ORELSE`
- `AND`, `OR`, `XOR` are bitwise. Use them only when needed.
- Prefer `NOT` over `_NEGATE` unless boolean purity is required.

---

## Control Flow Rules

- Avoid single-line IFs except trivial cases
- Avoid GOTO and GOSUB
- Avoid recursion unless trivial (<9 depth)

## Conditional Expressions

- Use _IIF for simple, non-nested cases
- Avoid nesting _IIF

---

## Working with files

- Never using hardcoded file numbers. Always use FREEFILE to get a free file number.
- Close the file when it is no longer required.

## Performance and Style Guidelines

- Use `LEN(myStr) = 0` instead of `myStr = ""`
- Use _TRIM$(s) instead of LTRIM$(RTRIM$(s))
- Use `_TOSTR$(num)` instead of `_TRIM$(STR$(num))`
- Avoid magic numbers and literals
- Use `_ECHO` for temporary debug output
- Comments only for TODO/FIXME
- Use -j22 when running make. The system being used has 22 CPU cores.

---

## Compiler and IDE Goals

### Primary Goal

- Match behavior of `qb64pe_gold.exe`

### Current IDE Rewrite Status

- Implemented foundation: reusable ASCII TUI primitives, editor buffer, pane/state model, syntax highlighting, local help lookup, lint pass, formatting command wiring, syntax-check command wiring, breakpoint/watch UI state.
- Full dropdown menu system: 9 menus (File/Edit/View/Search/Run/Debug/Options/Tools/Help) with box-drawing borders (`CHR$(218/191/192/217/196/179/195/180)`), no app-name prefix on menu bar, Alt+letter accelerator keys (first letter highlighted bright white when Alt held), recent files in `settings/recent.bin`.
- Mouse support: click-to-cursor in editor, scroll wheel scrolling, menu bar and dropdown hit-testing. `_MOUSEX`/`_MOUSEY` return 1-based text column/row in SCREEN 0.
- Double-buffering via `_DISPLAY` manual mode eliminates screen flicker. `Tui_Present` flips the frame.
- Editor features: auto-indent on Enter, Ctrl+S save, Ctrl+Home/End, Tab indents 4 spaces, F-key shortcuts.
- Settings module (`ide_settings.bi`): all persistent IDE data goes under `settings/` dir (path built from `_STARTDIR$`), matching gold's `ConfigFolder$ = "settings"` pattern.
- Dead gold_source passthrough stubs in `source/utilities/` and `source/global/` have been removed.
- Current backend strategy: prefer `qb64pe_gold.exe` for IDE syntax/format/build commands until the rewrite front end reaches broader language parity.
- Current gap: debugger UI is scaffolded (breakpoints/watches tracked in state), but runtime stepping, stack inspection, watch evaluation, and breakpoint execution are not implemented. Clipboard, undo/redo, and find/replace are also not yet implemented.
- Current validation reality: compiling rewrite BASIC sources is verified via `./qb64pe_gold.exe -x -w source/qb64pe.bas`; running QB64-produced executables is not reliably verifiable in this headless sandbox.

### Secondary Goals

- Fix gold_source bugs
- Remove (or increase) 40-character identifier limit
- LEN(TYPE) support. Example LEN(LOG), LEN(MyUTD), LEN(_MEM).
- Support both number and constant for STRING * n and _BIT * n.
- DIM variable initialization at declaration. Example DIM X AS LONG = 2.
- Support fixed-length UDTs in arrays.

```basic
TYPE Student
    nam AS STRING
    age AS LONG
    grade(1 TO 10) AS SINGLE
END TYPE

$DYNAMIC
DIM Students(0 TO 10) AS Student
REDIM Students(0 TO 10) AS Student
```

---

## Final Notes

- Long-term iterative rewrite
- Gold behavior is authoritative; gold implementation quality is not
