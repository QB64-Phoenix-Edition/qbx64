# **QBX64**

<!-- markdownlint-disable-next-line MD033 -->
<img src="src/qbx64.png" alt="QBX64 Logo" width="128" />

QBX64 is a modern re-implementation of the QB64-PE CLI compiler and runtime stack, incorporating selected PDS 7.1 and VBDOS 1.0 language extensions, built on a C++20 compiler pipeline.

---
> [!WARNING]
> **Experimental / Pre-Release Software**
>
> QBX64 is an experimental rewrite under active development and is **not ready for production use**. Features are incomplete, compatibility edge cases remain, and CLI options, compiler behavior, and runtime internals may change without notice.
>
> If you are looking for a stable, full-featured QB64 compiler and IDE, please use **[QB64-PE](https://github.com/QB64-Phoenix-Edition/QB64pe)**.
---

## **Compatibility goals**

- **Primary compatibility target:** Microsoft QuickBASIC 4.5.
- **Secondary compatibility target:** The latest QB64-PE release, provided that QB64-PE behavior does not conflict with QuickBASIC 4.5 compatibility.
- **Language extensions:** Selected PDS 7.1 and VBDOS 1.0 features are added as QBX64 language extensions, using the QB64-PE `_`-prefixed naming convention where applicable.
- See [doc/extensions/](doc/extensions) for documented QBX64-specific extensions and deviations.

---

## **What this project is**

- A modern QB64-PE CLI compiler rewrite.
- A C++20-based compiler pipeline with a standalone `qbc` driver.
- A runtime built on standard C++20 libraries.
- A growing test suite covering compile-time and runtime behavior.

---

## **Key areas**

- Compiler pipeline and CLI driver: [src/compiler](src/compiler)
- Runtime implementation: [src/runtime](src/runtime)
- Language and implementation notes: [doc](doc)
- Tests: [tests](tests)

---

## **Quick start**

### **Prerequisites**

- A version of Clang supporting C++20 (LLVM-MinGW on Windows: `winget install MartinStorsjo.LLVM-MinGW.UCRT`, Apple Clang on macOS, Clang on Linux)
- A working `make` implementation (`mingw32-make` on Windows, `make` on macOS and Linux)

### **Build**

```bash
make runtime
make compiler
```

### **Test**

```bash
make test
```

### **Format**

```bash
make format
```

---

## **Documentation**

- [AGENTS.md](AGENTS.md) — architecture, conventions, build/test commands, project state, and key learnings.
- [doc/extensions/](doc/extensions) — QBX64-specific language extensions and deviations from the QB64-PE baseline.

---

## **Contributing**

Contributions are welcome! Please see [CONTRIBUTING.md](CONTRIBUTING.md) for guidelines on development workflow, testing, and issue reporting.

---

## **License**

See [LICENSE.txt](LICENSE.txt).
