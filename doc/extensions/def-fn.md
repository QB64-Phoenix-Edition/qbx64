# `DEF FN` Legacy Function Definition

QBX64 supports the legacy QuickBASIC `DEF FN` syntax for defining short inline and block-level functions. This is provided for compatibility with Microsoft BASIC 7.1 PDS / QBX programs and is distinct from the modern `FUNCTION ... END FUNCTION` syntax.

## QB64-PE Baseline

QB64-PE does not support `DEF FN`. The equivalent functionality is provided by `FUNCTION` definitions:

```vb
FUNCTION Add% (a%, b%)
    Add% = a% + b%
END FUNCTION
```

## QBX64-Extended Syntax

```vb
' Single-line form
DEF FNname[(parameters)] [AS <type>] = expression

' Multi-line form
DEF FNname[(parameters)] [AS <type>]
    [statements]
    FNname = expression
END DEF
```

- The function name must begin with the prefix `FN` (e.g., `FNAdd%`, `FNHello$`).
- Parameters follow `FUNCTION`/`SUB` parameter syntax. Unlike `FUNCTION`/`SUB`, `DEF FN` parameters are passed `BYVAL` by default; `BYREF` may be used to pass a parameter by reference. Arrays are still passed by reference. `BYVAL` parameters may have default values.
- The return type is determined by the name suffix (`%`, `&`, `!`, `#`, `$`, etc.) or by an explicit `AS <type>` clause. If both are present, `AS <type>` takes precedence. If neither is present, the return type follows the active `DEF*` / `_DEFINE` default (defaulting to `SINGLE`).
- `DEF FN` functions may be recursive, including single-line definitions that use `_IIF` for the base case.
- Inside a `DEF FN` body, local variables may be declared with `DIM` or `STATIC`. `STATIC` variables persist across calls, while `DIM` variables are reinitialized each call. Variables that are not locally declared are treated as module-level (global) variables.

## Examples

### Single-line numeric function

```vb
DEF FNAdd% (a%, b%) = a% + b%

DIM x%, y%
x% = 10
y% = 20
PRINT FNAdd%(x%, y%)   ' 30
```

### Multi-line function with `STATIC`

```vb
DEF FNSum# (n%, m%)
    STATIC Counter#
    Counter# = Counter# + 1
    FNSum# = n% + m% + Counter#
END DEF

PRINT FNSum#(10, 20)   ' 31
PRINT FNSum#(1, 2)     ' 5 (Counter# persists)
```

### String function

```vb
DEF FNGreet$ (name$)
    FNGreet$ = "Hello, " + name$
END DEF

PRINT FNGreet$("World")   ' Hello, World
```

### No-argument function

```vb
DEF FNGetNum% = 42

DIM x%
x% = FNGetNum%
PRINT x%   ' 42
```

### `EXIT DEF`

```vb
DEF FNEarly% (x%)
    IF x% < 0 THEN
        FNEarly% = -1
        EXIT DEF
    END IF
    FNEarly% = x% * 2
END DEF

PRINT FNEarly%(-5)   ' -1
PRINT FNEarly%(3)    ' 6
```

### `BYVAL` / `BYREF` parameters and default arguments

```vb
DEF FNGreet$ (BYVAL name$ = "World")
    FNGreet$ = "Hello, " + name$
END DEF

PRINT FNGreet$()            ' Hello, World
PRINT FNGreet$("QBX64")     ' Hello, QBX64
```

```vb
DEF FNScale% (BYREF x%, BYVAL factor% = 2)
    x% = x% * factor%
    FNScale% = x%
END DEF

DIM v%
v% = 5
PRINT FNScale%(v%, 3)   ' 15
PRINT v%                 ' 15 (BYREF modified)
PRINT FNScale%(v%)       ' 30 (default factor = 2)
```

### Array parameter

```vb
DEF FNSumArr% (a%())
    FNSumArr% = a%(1) + a%(2) + a%(3)
END DEF

DIM arr%(1 TO 3)
arr%(1) = 10
arr%(2) = 20
arr%(3) = 30
PRINT FNSumArr%(arr%())   ' 60
```

### Explicit `AS <type>` return

```vb
DEF FNAddLong& (x&, y&) AS _INTEGER64
    FNAddLong& = x& + y&
END DEF

DIM a AS _INTEGER64
a = FNAddLong&(100000, 200000)
PRINT a   ' 300000
```

```vb
DEF FNAddLong (x AS LONG, y AS LONG) AS _INTEGER64 = x + y

DIM a AS _INTEGER64
a = FNAddLong(100000, 200000)
PRINT a   ' 300000
```

### Local `DIM` and `STATIC` variables

```vb
DEF FNCount%
    STATIC c%
    c% = c% + 1
    FNCount% = c%
END DEF

PRINT FNCount%   ' 1
PRINT FNCount%   ' 2
PRINT FNCount%   ' 3
```

```vb
DEF FNFoo%
    DIM x%
    x% = 5
    FNFoo% = x%
END DEF

PRINT FNFoo%   ' 5
```

### Single-line recursion with `_IIF`

```vb
DEF FNFact# (n%) = _IIF(n% <= 1, 1, n% * FNFact#(n% - 1))

PRINT FNFact#(5)   ' 120
```

## Current Boundaries

- `DEF FN` must be defined at module level; nested `DEF FN` definitions inside `SUB`/`FUNCTION` or control structures are rejected.
- `TYPE ... END TYPE` definitions are allowed inside a `DEF FN` body and are local to that `DEF FN`.
- `DEF FN` definitions must appear before their first use; there are no forward declarations.
- `EXIT DEF` is supported and returns the current function result.
- A `SUB` and a `FUNCTION` may share the same name; calls are disambiguated by context (a statement call invokes the `SUB`, an expression call invokes the `FUNCTION`).
- A `SUB` and a `DEF FN` may share the same name; the same statement-vs-expression rule applies.
- A `FUNCTION` and a `DEF FN` may **not** share the same name; they occupy the same function namespace and produce a `FUNCTION/DEF FN name conflict` error.

## Related Files / Tests

- `src/compiler/ast.hpp` (`FunctionDefStmt::isDefFn`, `ExitStmt::Target::DefFn`)
- `src/compiler/token.hpp` / `lexer.hpp` (`KwDef`)
- `src/compiler/parser.hpp` (`ParseDefFn`, `ParseExit`)
- `src/compiler/semantic_analyzer.hpp` (`AnalyzeFunctionDef`, `inDefFn`)
- `src/compiler/code_generator.hpp` (`MangleFunction`, `LocalVarInfo::isStatic`, `GenFunctionDef`, `GenCall`, `GenVariable`, `GenExit`)
- `tests/compile_tests/def_fn/`
  - `def_fn_as_type_multi.bas`
  - `def_fn_as_type_single.bas`
  - `def_fn_as_type_no_suffix.bas`
  - `def_fn_static.bas`
  - `def_fn_dim_inside.bas`
  - `def_fn_recursion.bas`
  - `def_fn_recursion_iif.bas`
  - `def_fn_ms_factorial.bas`
  - `def_fn_ms_isthereaz.bas`
  - `def_fn_ms_short.bas`
  - `def_fn_ms_default_return.bas`
  - `def_fn_sub_same_name.bas`
  - `def_fn_function_conflict.bas`
