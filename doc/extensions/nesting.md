# Statement Nesting and Routine-Local `TYPE` Scoping

QBX64 enforces QB64-PE-compatible nesting rules for `SUB`, `FUNCTION`, `DEF FN`, `DECLARE`, `TYPE`, and related module-level statements, while also allowing `TYPE` definitions to be scoped to the routine that contains them.

## QB64-PE Baseline

In QB64-PE, `SUB`, `FUNCTION`, and `DEF FN` must be defined at module level. `DECLARE` and `DECLARE LIBRARY` are also module-level declarations, and `TYPE ... END TYPE` is a module-level definition. Control-flow statements (`IF`, `SELECT`, `FOR`, `DO`, `WHILE`) cannot contain procedure or `TYPE` definitions.

## QBX64-Extended Nesting Rules

### Module-level-only constructs

These constructs are accepted only at module level (not inside `SUB`/`FUNCTION`/`DEF FN` bodies and not inside control-flow blocks):

- `SUB ... END SUB`
- `FUNCTION ... END FUNCTION`
- `DEF FN ... END DEF`

Attempting to define one inside another procedure, inside an `IF`/`SELECT`/`FOR`/`DO`/`WHILE` block, or inside a `TYPE` definition produces an error such as:

```text
SUB must be defined at module level
FUNCTION must be defined at module level
DEF FN must be defined at module level
```

### Allowed anywhere and hoisted to module scope

- `DECLARE SUB` and `DECLARE FUNCTION`
- `DECLARE LIBRARY ... END DECLARE`

These declarations are collected from any source location, including inside routines and control blocks. Their type references are always resolved against the global/module-level `TYPE` namespace, never against a routine-local `TYPE`.

### Global-effect statements allowed anywhere

These statements are accepted inside routines and control blocks, but they affect the whole module at compile time:

- `OPTION BASE n`
- `OPTION _EXPLICIT`
- `DEFxxx` (`DEFINT`, `DEFLNG`, `DEFSNG`, etc.)
- `_DEFINE`

### `TYPE` definitions allowed almost anywhere

- `TYPE ... END TYPE` may appear at module level, inside control blocks, and inside `SUB`/`FUNCTION`/`DEF FN` bodies.
- `TYPE` may **not** be nested inside another `TYPE` definition.
- A `TYPE` defined inside a routine is **local** to that routine. Its name is mangled so that it does not collide with a global `TYPE` of the same name or with `TYPE`s in other routines.

## Routine-Local `TYPE` Scoping

When a `TYPE` is defined inside a `SUB`, `FUNCTION`, or `DEF FN`, the compiler creates a unique internal name from the routine key and the type name. Within that routine, references to the type name resolve to the local `TYPE`. Code outside the routine cannot see the local `TYPE` and uses the global `TYPE` of the same name if one exists.

```vb
TYPE T
    GlobalField AS LONG
END TYPE

SUB S
    TYPE T
        LocalField AS SINGLE
    END TYPE
    DIM A AS T
    A.LocalField = 3.14
    PRINT A.LocalField
END SUB

CALL S
```

Local `TYPE`s can be used for:

- `DIM`/`REDIM` variables and arrays inside the routine
- `SUB`/`FUNCTION`/`DEF FN` parameters and return types
- `CAST`, `LEN`, `ERASE`, and member access (`a.Field`)
- fields of other local `TYPE`s defined in the same routine

## Interaction with `DECLARE`

Because `DECLARE` is always global, a `DECLARE` inside a routine uses the module-level `TYPE` namespace even if the routine defines a local `TYPE` of the same name. This prevents a forward declaration inside one routine from accidentally referring to a local type.

```vb
TYPE T
    X AS LONG
END TYPE

SUB S
    TYPE T
        Y AS SINGLE
    END TYPE
    DECLARE SUB UseT (A AS T)   ' A is the global T (X), not the local T (Y)
END SUB
```

## Interaction with `DEF FN` Parameters

`DEF FN` scalar parameters are passed `BYVAL` by default, but array parameters must remain `BYREF`. The compiler treats an unspecified array parameter in a `DEF FN` as `BYREF` even when other parameters would default to `BYVAL`.

## Examples

### Rejected: `SUB` inside an `IF`

```vb
IF 1 THEN
    SUB S
    END SUB
END IF
```

Error: `SUB must be defined at module level`

### Rejected: `FUNCTION` inside a `SUB`

```vb
SUB S
    FUNCTION F () AS LONG
        F = 1
    END FUNCTION
END SUB
```

Error: `FUNCTION must be defined at module level`

### Accepted: `TYPE` inside a `FUNCTION`

```vb
FUNCTION F () AS SINGLE
    TYPE T
        V AS SINGLE
    END TYPE
    DIM A AS T
    A.V = 2.5
    F = A.V
END FUNCTION

PRINT F
```

### Accepted: `DECLARE` inside a `SUB`

```vb
SUB S
    DECLARE FUNCTION G () AS LONG
    PRINT G
END SUB

FUNCTION G () AS LONG
    G = 42
END FUNCTION

CALL S
```

## Current Boundary

- Local `TYPE`s are scoped to the *lexical* routine; they are not visible to nested `SUB`/`FUNCTION`/`DEF FN` definitions because such nesting is rejected.
- `TYPE` inside another `TYPE` is rejected by the parser.
- `DECLARE` type references always resolve globally, even when the `DECLARE` appears inside a routine that defines a local `TYPE` of the same name.

## Related Files / Tests

- `src/compiler/semantic_analyzer.hpp` (`Analyze`, `AnalyzeSubDef`, `AnalyzeFunctionDef`, `AnalyzeDeclare`, `AnalyzeTypeDef`, `HoistDeclarations`, `ResolveUserType`, `MangleLocalTypeName`, `ResolveTypeRef`, `IsAtModuleLevel`)
- `src/compiler/semantic_analyzer.hpp` (`AnalyzeBlock` `controlBlockDepth` tracking)
- `src/compiler/code_generator.hpp` (`emitTypes`, `MangleType`)
- `tests/compile_tests/def_fn/`
- `tests/compile_tests/declare_library/`
- `tests/compile_tests/types/`
- `tests/compile_tests/procedures/`
