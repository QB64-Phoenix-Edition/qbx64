# qbc

qbc is a QuickBASIC/QB64 compiler that translates BASIC to generated C++ and then invokes a C++ compiler to produce a native executable.

This repository is being modernized with the goal of becoming **QB64-PE compatible**. The `tests/` directory is sourced from QB64-PE and is wired to run directly against qbc.

## Build

```sh
make
```

## Run

```sh
./qbc path/to/program.bas
```

Useful options:

- `-EE`: emit generated C++ to stdout (do not compile)
- `-fkeep-cpp`: keep the generated `*-bas.cc` file

## Requirements

- A C++20-capable compiler (qbc defaults to `-std=gnu++20` when compiling generated programs)
- GNU make
- SDL **1.2** development files (`sdl-config` or `pkg-config sdl`)
- S-Lang development files (`-lslang`)

Notes:

- `Makefile.sets` currently enables OpenMP (`-fopenmp`). If your toolchain doesn’t support it, remove/disable those flags there.
- `re2c` is only needed if you regenerate `src/lexer.cc` from `src/lexer.cc.re` (`make regen-lexer`).

## Project layout

- `src/`: qbc compiler sources
- `data/`: generated tables + embedded runtime pieces (`make remake_data`)
- `language/`, `macro/`: language definitions used by the code generator
- `tests/`: QB64-PE test corpus + qbc-native runners

## Tests (QB64-PE corpus bolted onto qbc)

```sh
make test          # compile_tests: compile + run when a .output exists
make test-qbasic   # compile-only sweep of tests/qbasic_testcases
make test-one FILE=tests/compile_tests/<category>/<name>.bas
```

Filter compilation tests:

```sh
make test-compile TEST_CATEGORY="types" TEST_PATTERN="*.bas"
```

Artifacts are written under `tests/results/` and `tests/exes/` (both gitignored).

## License

See [COPYING](COPYING).
