# **QBX64**

QBX64 is a modern re‑implementation of the QB64‑PE compiler and IDE stack, incorporating selected PDS 7.1 and VBDOS 1.0 language extensions, built on a C++20 compiler pipeline.

---

## **Compatibility goals**

- **Primary compatibility target:** the latest QB64‑PE release (v4.6.0 as of this writing).
- **Secondary target:** selected PDS 7.1 and VBDOS 1.0 features are added as QBX64 language extensions, using the QB64‑PE `_`‑prefixed naming convention where applicable.
- **Legacy baseline:** QBasic 1.1 / QuickBASIC 4.5 semantics are preserved where they do not conflict with the primary target.
- See [doc/extensions/](doc/extensions) for documented QBX64‑specific extensions and deviations.

---

## **What this project is**

- A modern compiler/IDE rewrite for BASIC dialects including QBX and QB64‑style sources.
- A C++20‑based compiler pipeline with a standalone `qbc` driver.
- A runtime built on standard C++20 libraries.
- A growing test suite covering compile‑time and runtime behavior.

---

## **Key areas**

- Compiler pipeline: [src/compiler](src/compiler)
- BASIC IDE sources: [src/ide](src/ide)
- Runtime implementation: [lib/src](lib/src)
- Language and implementation notes: [doc](doc)
- Tests: [tests](tests)

---

## **Quick start**

### **Prerequisites**

- A C++20‑capable compiler
- A working `make` implementation  
  - Windows: `mingw32-make`  
  - Unix‑like systems: `make`

### **Build**

```bash
make compiler
make ide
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

- [AGENTS.md](AGENTS.md) — architecture, conventions, build/test commands, and the agent workflow.
- [MEMORY.md](MEMORY.md) — current session state, recent fixes, and active blockers.
- [doc/extensions/](doc/extensions) — QBX64-specific language extensions and deviations from the QB64-PE baseline.

## **License**

See [LICENSE.txt](LICENSE.txt).
