# QB64-PE Copilot Instructions

## Build and test commands

### Build

- Preferred local Linux rebuild of the compiler from the rewrite source:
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

- `source/qb64pe.bas` is the only `.bas` file in the rewrite and is the entry point. It includes `logger.bi`, `cli.bi`, and `compiler.bi`, parses CLI flags, adjusts logging, and currently routes either into CLI compilation or TODO IDE startup.
- The rewrite compiler is a straight pipeline in `source/compiler.bi`:
  1. `Preprocessor_Process`
  2. `Lexer_Process`
  3. `Parser_Parse`
  4. `Codegen_Cpp_Process`
  5. `Compiler_BuildBinary`
- `source/preprocessor.bi` expands metacommands such as `$IF`, `$ELSEIF`, `$ELSE`, `$LET`, `$INCLUDE`, and `$INCLUDEONCE`, while preserving original file and line metadata in `Preprocessor_Lines`.
- `source/lexer.bi` tokenizes the preprocessed lines into shared `Lexer_Tokens`; `source/keywords.bi` is the keyword lookup used to distinguish identifiers from QB64 keywords.
- `source/parser.bi` builds the AST in `Parser_Nodes` and cooperates with `source/symbols.bi` for symbol and UDT tracking. The symbol table strips suffixes for lookups, so parser/codegen reason about canonical names rather than raw sigils.
- `source/codegen_cpp.bi` emits legacy-shaped text fragments into `internal/temp/` such as `global.txt`, `main.txt`, `dyninfo.txt`, and related stub files. This contract matters: the C++ side expects those files.
- The `Makefile` does not compile the BASIC rewrite directly. Instead, it rebuilds `internal/c/qbx.cpp` dependencies from the generated `internal/temp/*.txt` files and links them with the C++ runtime in `internal/c/`.
- `gold_source/` is the legacy BASIC implementation and the main behavior reference. `qb64pe_gold.exe` is a known-good compiler binary for side-by-side behavior checks. `internal/source/` is generated C++ output that CI refreshes from compiler output; it is reference/build material, not the rewrite itself.

## Key conventions

- For rewrite work, default to editing only `source/` unless the user explicitly asks for something else.
- `source/qb64pe.bas` must remain directly under `source/` and must remain the only `.bas` file. All other rewrite modules should be `.bi`.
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
- Prefer `_ANDALSO` and `_ORELSE` for boolean logic. Use `_OS$` for runtime OS decisions instead of metacommand conditionals in portable compiler output.
- The rewrite must continue generating into `internal/temp/`. Tests and CI depend on files there, and several scripts read `internal/temp/compilelog.txt` after compiles.
- The repo is self-hosting, and CI still exercises command-line flags beyond the small rewrite CLI surface. Tests invoke `./qb64pe` with flags like `-m`, `-q`, and `-f:*`, so preserve command-line compatibility when touching the compiler front end.
- `gold_source/`, `internal/help/`, and `tests/` are the main sources of truth for behavior. Studying `gold_source/` is encouraged, but re-implement behavior cleanly rather than copying legacy code.
