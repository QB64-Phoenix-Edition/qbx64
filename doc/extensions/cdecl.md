# `CDECL` Procedure Linkage and C/C++ Interoperability

QBX64 restores and modernizes the Microsoft QuickBASIC 4.5 / PDS 7.1 `CDECL` keyword, giving programmers explicit, fine-grained control over language linkage (**C** vs **C++**) across external procedure declarations.

---

## 1. Background & Modern Architecture

### Legacy QuickBASIC 4.5 Calling Convention

In 16-bit real-mode MS-DOS:

- Standard BASIC and Pascal procedures pushed parameters **Left-to-Right** and the callee stripped the stack on exit (`RET n`).
- C language routines (`cdecl`) pushed parameters **Right-to-Left** and the caller adjusted the stack pointer (`ADD SP, n`).
- QuickBASIC used `CDECL` in `DECLARE` statements to declare foreign C routines. Without `ALIAS`, `CDECL` stripped the type suffix and prepended a leading underscore (`_name`) to form the external symbol name.

### Modern 64-Bit Linkage Reality

On modern 64-bit systems (x86-64 System V AMD64 ABI, x86-64 Windows ABI, and ARM64 AAPCS):

- Register passing conventions and stack alignment rules are unified by the host OS ABI across both C and C++.
- The fundamental distinction between C and C++ procedures is **symbol name mangling and language linkage**:
  - Pure C procedures have **C linkage** (`extern "C"`): symbols in object files and libraries are unmangled (e.g., `add_values`).
  - C++ procedures have **C++ linkage**: symbol names are mangled by the compiler to encode parameter types (e.g., `_Z10add_valuesii`).

In QBX64, `CDECL` serves as the explicit selector for **C language linkage** (`extern "C"`), while omitting `CDECL` on external declarations produces **C++ linkage** (mangled symbols).

---

## 2. Syntax & Declaration Forms

`CDECL` can be used on both standalone procedure declarations and inside `DECLARE LIBRARY` blocks:

### Standalone QuickBASIC 4.5 Parity

```basic
DECLARE SUB name [CDECL] [ALIAS "aliasname"] [([parameterlist])]
DECLARE FUNCTION name [CDECL] [ALIAS "aliasname"] [([parameterlist])] [AS <type>]
```

`CDECL` and `ALIAS` can appear in any order between the procedure name and the parameter list.

### `DECLARE LIBRARY` Blocks

```basic
DECLARE [STATIC | DYNAMIC | CUSTOMTYPE] LIBRARY ["library_name"]
    SUB name [CDECL] [ALIAS "alias_name"] (parameters...)
    FUNCTION name [CDECL] [ALIAS "alias_name"] (parameters...) [AS <type>]
END DECLARE
```

Each procedure declaration within a `DECLARE LIBRARY` block independently specifies or omits `CDECL`.

---

## 3. Linkage Rules & Semantics (Strict Dichotomy)

Linkage is evaluated on a per-declaration basis:

| Declaration Form | Language Linkage | Emitted C++ Prototype | Link Target |
| :--- | :--- | :--- | :--- |
| `DECLARE SUB Foo (...)` (no CDECL, no ALIAS, no LIBRARY) | Internal BASIC | `void SUB_Foo(...);` | BASIC procedure body in this or another TU |
| `DECLARE SUB Foo CDECL (...)` | C Linkage | `extern "C" void Foo(...);` | Unmangled C function (`Foo`) in C object file or library |
| `DECLARE SUB Foo CDECL ALIAS "c_foo" (...)` | C Linkage | `extern "C" void c_foo(...);` | Unmangled C function (`c_foo`) in C object file or library |
| `DECLARE SUB Foo ALIAS "cpp_foo" (...)` (no CDECL) | C++ Linkage | `void cpp_foo(...);` | Mangled C++ function (`cpp_foo`) in C++ object file or library |
| Inside `DECLARE LIBRARY` with `CDECL` | C Linkage | `extern "C" ...` | Unmangled C symbol in static library, `.o`, or export |
| Inside `DECLARE LIBRARY` without `CDECL` | C++ Linkage | Standard C++ prototype | Mangled C++ symbol in static library, `.o`, or C++ export |
| Inside `DECLARE LIBRARY` with C++ header | Header-defined | `#include "header.h"` | Defined by the included C/C++ header |
| Symbol containing `::` or `< >` (e.g. `std::clamp`) | C++ Linkage | C++ scope / header | C++ namespace or template |

---

## 4. Symbol Name Resolution

1. If an `ALIAS` is specified, the alias name is used verbatim as the external symbol identifier.
2. If `ALIAS` is omitted, the stripped procedure name (without `%`, `&`, `!`, `#`, `$`, `%%`, etc.) is used.
3. In modern 64-bit systems, C compilers do not prepend a leading underscore in source code. When `ALIAS` is omitted, the name is emitted without an underscore. If a leading underscore is explicitly required (e.g. legacy MSVC CRT symbols), specify `ALIAS "_symbol"`.

---

## 5. Examples

### Example 1: Linking Pure C and C++ Objects with CLI

**`c_math.c`**:

```c
int c_add(int a, int b) { return a + b; }
```

**`cpp_math.cpp`**:

```cpp
int cpp_multiply(int a, int b) { return a * b; }
```

**`main.bas`**:

```basic
$CONSOLE:ONLY

' Standalone CDECL declaration links with C object
DECLARE FUNCTION c_add& CDECL (BYVAL a AS LONG, BYVAL b AS LONG)

' Standalone ALIAS (without CDECL) links with C++ object
DECLARE FUNCTION MultiplyCpp& ALIAS "cpp_multiply" (BYVAL a AS LONG, BYVAL b AS LONG)

_ECHO STR$(c_add&(10, 20))         ' Prints 30
_ECHO STR$(MultiplyCpp&(6, 7))     ' Prints 42
SYSTEM
```

Compile and run:

```bash
./qbc main.bas c_math.c cpp_math.cpp -o main
./main
```

### Example 2: Mixed Linkage in a Single `DECLARE STATIC LIBRARY`

```basic
$CONSOLE:ONLY

DECLARE STATIC LIBRARY "./libcombined"
    ' C procedure (unmangled symbol)
    FUNCTION c_calc& CDECL ALIAS "c_calc" (BYVAL x AS LONG)

    ' C++ procedure (mangled symbol)
    FUNCTION cpp_calc& ALIAS "cpp_calc" (BYVAL x AS LONG)
END DECLARE

_ECHO STR$(c_calc&(5))
_ECHO STR$(cpp_calc&(5))
SYSTEM
```

---

## 6. Related Tests

- `tests/compile_tests/procedures/cdecl_c_linkage.bas`
- `tests/compile_tests/procedures/cdecl_mixed.bas`
- `tests/compile_tests/procedures/cdecl_standalone_cpp.bas`
- `tests/compile_tests/procedures/cdecl_attr_order.bas`
- `tests/compile_tests/declare_library_static/static.bas`
