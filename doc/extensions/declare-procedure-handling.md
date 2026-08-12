# DECLARE Procedure Handling

QBX64 supports procedural `DECLARE SUB` and `DECLARE FUNCTION` declarations, including an `AS <type>` return-type clause and an `ALIAS` clause that are not available in plain QB64-PE procedural `DECLARE` statements.

## QB64-PE Baseline

- QB64-PE accepts procedural `DECLARE SUB` / `DECLARE FUNCTION` lines as non-executable declarations.
- In QB64-PE, the `ALIAS` clause is only meaningful inside `DECLARE LIBRARY` blocks.

## QBX64-Extended Syntax

```vb
DECLARE SUB Foo
DECLARE FUNCTION Bar% ()
DECLARE FUNCTION Baz ALIAS "baz_impl" (BYVAL x AS LONG) AS LONG
DECLARE FUNCTION LibCall LIBRARY "mylib" (BYVAL n AS INTEGER = 7) AS LONG
DECLARE SUB CCall CDECL ALIAS "c_func" (BYVAL x AS LONG)
```

- `AS <type>` on `DECLARE FUNCTION` specifies the return type explicitly, just like on a `FUNCTION` definition.
- Parameters may use `BYVAL`/`BYREF` and may include default values for `BYVAL` parameters (see [procedure-parameter-modifiers.md](procedure-parameter-modifiers.md)).
- `ALIAS "symbol"` lets the BASIC source expose one name while the generated code links against a different external symbol.
- `LIBRARY "name"` attaches the declaration to a dynamic library or header set.
- `CDECL` marks the declaration as using C calling conventions; the flag is recorded on the symbol and will be honored by the external-call wrapper once full `DECLARE LIBRARY` codegen is wired.

The `ALIAS`, `LIBRARY`, and `CDECL` clauses are inspired by PDS 7.1 / VBDOS procedural `DECLARE` statements and are spelled without a leading underscore because `DECLARE` is not a new keyword.

## Placement and Scope

- Procedural `DECLARE SUB` and `DECLARE FUNCTION` statements may appear anywhere in the source, including inside `SUB`/`FUNCTION`/`DEF FN` bodies and inside control blocks. They are collected at module scope.
- Type references in `DECLARE` parameters and return types are always resolved against the global/module-level `TYPE` namespace, never against a routine-local `TYPE` that may be visible at the point of declaration.
- `DECLARE LIBRARY ... END DECLARE` blocks are also collected at module scope regardless of where they appear.

## Current Runtime/Codegen Behavior

- Procedural `DECLARE SUB/FUNCTION` statements are accepted in source.
- They do not generate executable code by themselves.
- `ALIAS` is recorded on the symbol for use when the corresponding `SUB`/`FUNCTION` is emitted or linked.

## Current Boundary

This page documents procedural `DECLARE SUB/FUNCTION` only. `DECLARE LIBRARY` is a separate feature and will get its own page when it lands in the active pipeline.
