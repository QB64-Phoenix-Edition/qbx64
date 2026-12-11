---
name: test-compiler
description: Run QBX64 compiler and runtime tests using the native Catch2 test runner
---

# QBX64 Test Runner Guide

Use this skill to execute, filter, and debug test cases in the QBX64 test suite using the native Catch2 v3 test runner.

## Quick Execution

> [!TIP]
> Running the entire test suite takes ~20+ minutes. Prefer targeted category or test-case filters below for localized changes, and reserve full suite runs for large, cross-cutting, or sweeping changes.

- **Run full regression suite** (use only for large/sweeping changes):
  ```bash
  make test
  ```

- **Run a single test category**:
  ```bash
  make test ARGS="[arrays]"
  # or invoke test_runner directly:
  ./test_runner [arrays]
  ```

- **Run multiple categories**:
  ```bash
  make test ARGS="[strings],[math]"
  ./test_runner "[strings],[math]"
  ```

- **Run a specific test case within a category**:
  ```bash
  ./test_runner "compile/arrays" -c "04_redim_uinteger"
  ```

- **List all available test categories**:
  ```bash
  ./test_runner --list-tests
  ```

- **Run legacy QBasic smoke tests** (hidden by default):
  ```bash
  ./test_runner [qbasic]
  ```

## Verify compatibility regressions

- Match the reported build mode. Use `-k` for BASIC diagnostics and `-z` or `-f:KeepCpp=true` to inspect emitted C++. For storage, code generation, and linking bugs, build with `-x` and run the executable.
- When a change affects scope or type binding, write through the reference and read the original variable from its declaring scope. Cover alternate spellings, `OPTION _EXPLICIT`, and local shadowing where applicable.
- Use a `.modules` fixture for multi-source builds. When independent objects matter, test `qbc -c` for each module and link the objects through `qbc`, as in the [`COMMON SHARED` object-link test](../../../tests/test_cli_formatter.cpp).

## Advanced CLI Options

- `--compiler <path>` or `--qbc <path>`: Specify a custom `qbc` binary path to test.
- `--timeout <seconds>`: Override the default 30-second per-test timeout guard.
- `-s` or `--success`: Show successful assertion details in output.
- `-r <reporter>`: Select Catch2 reporter (e.g. `console`, `xml`, `compact`, `junit`).

## Test File Conventions (`tests/compile_tests/<category>/`)

- `<name>.bas`: Main BASIC test file.
- `<name>.output`: Expected stdout text. Must match exactly after line ending normalization.
- `<name>.err`: Expected compilation error message for negative tests.
- `<name>.flags`: Extra CLI flags passed to `qbc`.
- `<name>.modules`: Extra source modules compiled alongside the main module.
- `<name>.compile-from-base`: Compile relative to repository root instead of the test folder.
