# QBX64

QBX64 is a rewrite of the QB64-PE compiler and IDE stack centered on a modern C++20 compiler pipeline and a Raylib-based runtime.

## What this project is

- A modern compiler/IDE rewrite for QB64-style BASIC.
- A C++20-based compiler pipeline with a standalone qbc driver.
- A runtime built on Raylib and standard C++20 libraries.
- A growing test suite for compile-time and runtime behavior.

## Key areas

- Compiler pipeline: [src/compiler](src/compiler)
- BASIC IDE sources: [src/ide](src/ide)
- Runtime implementation: [lib/src](lib/src)
- Language and implementation notes: [doc](doc)
- Tests: [tests](tests)

## Quick start

### Prerequisites

- A C++20-capable compiler
- A working make implementation
  - Windows: `mingw32-make`
  - Unix-like systems: `make`

### Build

```bash
mingw32-make compiler
mingw32-make ide
```

### Test

```bash
mingw32-make test
```

### Format

```bash
mingw32-make format
```

## Documentation

Detailed implementation notes, language extensions, and design references live in [doc/README.md](doc/README.md) and the [doc/extensions](doc/extensions) folder.

## License

See [LICENSE.txt](LICENSE.txt).
