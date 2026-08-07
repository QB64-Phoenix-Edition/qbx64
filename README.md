# QBX64

QBX64 is an implementation of the Microsoft BASIC PDS 7.1 compiler and IDE stack centered on a modern C++20 compiler pipeline and a Raylib-based runtime.

## Compatibility goals

- Primary compatibility target: Microsoft BASIC 7.1 PDS semantics.
- Secondary compatibility target: QB64-PE behavior, preserved where practical.
- The project remains designed to support a broad BASIC surface rather than being limited to QB64-PE compatibility alone.

## What this project is

- A modern compiler/IDE rewrite for BASIC dialects including QBX and QB64-style sources.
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
make compiler
make ide
```

### Test

```bash
make test
```

### Format

```bash
make format
```

## Documentation

- [AGENTS.md](AGENTS.md) — architecture, conventions, build/test commands, and the agent workflow.
- [MEMORY.md](MEMORY.md) — current session state, recent fixes, and active blockers.
- [doc/extensions/](doc/extensions) — QBX64-specific language extensions and deviations from the QB64-PE baseline.

## License

See [LICENSE.txt](LICENSE.txt).
