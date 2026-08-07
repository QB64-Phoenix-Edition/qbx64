# DECLARE Procedure Handling

QBX64 supports procedural `DECLARE SUB` and `DECLARE FUNCTION` declarations, including an `ALIAS` clause that is not available in plain QB64-PE procedural `DECLARE` statements.

## QB64-PE Baseline

- QB64-PE accepts procedural `DECLARE SUB` / `DECLARE FUNCTION` lines as non-executable declarations.
- In QB64-PE, the `ALIAS` clause is only meaningful inside `DECLARE LIBRARY` blocks.

## QBX64-Extended Syntax

```vb
DECLARE SUB Foo
DECLARE FUNCTION Bar% ()
DECLARE FUNCTION Baz ALIAS "baz_impl" (BYVAL x AS LONG) AS LONG
```

The `ALIAS` clause in a procedural `DECLARE` lets the BASIC source expose one name (`Baz`) while the generated code links against a different external symbol (`baz_impl`). This is a QBX64 extension inspired by the `ALIAS` clause in PDS 7.1 / VBDOS procedural `DECLARE` statements, spelled without a leading underscore because `DECLARE` is not a new keyword.

## Current Runtime/Codegen Behavior

- Procedural `DECLARE SUB/FUNCTION` statements are accepted in source.
- They do not generate executable code by themselves.
- `ALIAS` is recorded on the symbol for use when the corresponding `SUB`/`FUNCTION` is emitted or linked.

## Current Boundary

This page documents procedural `DECLARE SUB/FUNCTION` only. `DECLARE LIBRARY` is a separate feature and will get its own page when it lands in the active pipeline.
