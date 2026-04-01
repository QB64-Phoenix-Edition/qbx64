# Copilot instructions for this repository (qbc)

## Build / clean

Notes:
- The project builds with `-std=gnu++20`.
- `qbc` also defaults to compiling generated programs with `-std=gnu++20` (unless overridden by passing a different `-std=` flag).

### Build the `qbc` compiler
```sh
make
```

### Notes on dependency tracking
The build uses compiler-generated `*.d` files (`-MMD -MP`) for header dependencies (no `depfun.mak`, no perl).

### Clean outputs
```sh
make clean
```

### Regenerate generated sources (only when editing their inputs)

Regenerate the lexer (`src/lexer.cc` is generated and made read-only by the Makefile):
```sh
make regen-lexer
# optional visualization
make regen-lexer-dot
```

Regenerate language tables and embedded runtime pieces (writes files under `data/`):
```sh
make remake_data
```

### Notable build dependencies (from Makefile and `qbc --help`)
- `re2c` (needed to rebuild `src/lexer.cc` from `src/lexer.cc.re`)
- SDL 1.2 development files (`sdl-config` or `pkg-config sdl` should be available)
- S-Lang development files (linked with `-lslang`)
- OpenMP-capable toolchain (Makefile uses `-fopenmp`)

## Running / smoke-testing

### Compile a BASIC program to a native executable
```sh
./qbc path/to/program.bas
```
- `qbc` generates `path/to/program-bas.cc` and then invokes `$CXX` to build the final executable.
- By default the generated `*-bas.cc` is deleted after a successful compile.
- `qbc` currently expects **exactly one** BASIC source filename; any extra non-flag arguments are treated as filenames and will error.

### Run the bundled tests
This repo carries a qbc-native test harness under `tests/` (POSIX `sh`, invoked via `make`).

```sh
make test          # compile_tests (compile + run where .output exists)
make test-qbasic   # compile-only sweep of tests/qbasic_testcases (slower)
make test-one FILE=tests/compile_tests/<category>/<name>.bas
```

You can narrow compilation tests using:
```sh
make test-compile TEST_CATEGORY="types" TEST_PATTERN="*.bas"
```

Notes:
- Tests store output under `tests/results/` and executables under `tests/exes/` (both ignored by git).
- QB64-PE-specific flags files (`.flags`) are preserved into `tests/results/Compilation/*.flags.txt` for manual inspection, but are not currently applied to qbc.

### Keep the generated C++ for debugging
```sh
./qbc -fkeep-cpp path/to/program.bas
```

### Emit generated C++ only (no compilation)
```sh
./qbc -EE path/to/program.bas > program-bas.cc
```

### stdin/stdout workflows
```sh
./qbc -EE - < program.bas > program-bas.cc
```

### Passing options through to the C++ compiler
Most flags are forwarded to `$CXX` (e.g. `-O2`, `-g`, `-I...`, `-L...`, `-l...`, `-o ...`).

## High-level architecture (how qbc works)

### Compilation pipeline
1. **CLI + driver (`src/main.cc`)**
   - Parses qbc-specific flags (e.g. `-EE`, `-fkeep-cpp`, `-fresume`, `-flines`).
   - Calls `ParseAndCompile()` to parse BASIC and generate C++.
   - Invokes `$CXX` on the generated `*-bas.cc` and (unless `-fkeep-cpp`) removes it afterward.
   - Adds SDL/Slang link flags only if codegen detected they were used.

2. **Lexing (`src/lexer.cc` / `src/lexer.hh`)**
   - `src/lexer.cc` is generated from `src/lexer.cc.re` using **re2c** (`make regen-lexer`).
   - Reserved words and multi-token combos are generated into `data/lextokens.inc` and `data/lexpairs.inc`.

3. **Parsing (`src/parser.cc` + parser framework headers)**
   - Custom, boost::spirit-inspired parser framework (`parser_framework.hh`, `parser_lexiterator.hh`, etc.).
   - Statement/function parse tables are generated into `data/stmt_parser.hh` and `data/func_parser.hh`.
   - Produces an AST made from `stmt.*` and `expr.*` nodes.

4. **Binding / symbol tables (`binding.hh`, `symtables.hh`, `types.*`)**
   - Tracks scopes, variable definitions (implicit/explicit), user types, CONSTs, SUB/FUNCTION signatures.
   - Manages labels and control-flow constructs (used later to generate efficient C++ for things like GOSUB/RESUME).

5. **Code generation (`src/compile.cc`)**
   - Walks the AST and emits C++.
   - Injects runtime support as needed by pulling **embedded library pieces** from `data/libpieces.*`.
   - Tracks required system includes; codegen sets `sdl_was_used` / `slang_was_used`, which `src/main.cc` uses to guess/link the right flags.

### Where the generated `data/*` files come from
- `src/parse_language_base.cc` is a code generator.
- It consumes definitions in:
  - `language/*.hh` (statement/function patterns)
  - `macro/*.hh` (runtime/support snippets and helper code)
- It writes (among others):
  - `data/stmt_parser.hh`, `data/func_parser.hh`
  - `data/lexlist.inc`, `data/lextokens.inc`, `data/lexpairs.inc`, `data/lexnames.inc`
  - `data/libpieces.cc`, `data/libpieces.hh`

## Key repo conventions (important when changing language/runtime support)

### No binary artifacts in git
- This repo should not commit build outputs or binary artifacts (executables, object files, `.a/.so/.dylib/.dll`, etc.).
- A top-level `.gitignore` enforces this locally.
- CI also enforces this via `.github/workflows/no-binaries.yml`.
- The `DECLARE LIBRARY` test fixtures under `tests/compile_tests/declare_library_*` build their needed libraries on-demand via `prepare.sh` (so no prebuilt libs live in git).

### Don’t edit generated outputs directly
- `src/lexer.cc` (generated; Makefile runs `chmod -w src/lexer.cc`)
- anything under `data/` that begins with: `/* This file is automatically generated. Do not edit. */`

Instead:
- edit `src/lexer.cc.re` and run `make regen-lexer`
- edit `language/*.hh` and/or `macro/*.hh` and run `make remake_data`

### Adding/changing keywords, statements, or functions
- Tokens/keywords are declared in `language/*.hh` and `macro/*.hh` using comment directives like `//$TOKEN`, `//$STATEMENT`, `//$NUM_FUNCTION`, `//$STR_FUNCTION`.
- The token enum is extended via the generated include `data/lexlist.inc` (pulled into `src/tokens.hh`).
- The lexer’s reserved-word table is extended via `data/lextokens.inc` (pulled into `src/lexer.cc`).
- After edits, run:
  ```sh
  make remake_data
  ```
- Pattern syntax is documented in `doc/LanguagePattern.txt`.

### Useful internal reference docs
- `doc/Parser.txt` (parser design background)
- `doc/LanguagePattern.txt` (how the `$STATEMENT`/`$FUNCTION` pattern language works)
