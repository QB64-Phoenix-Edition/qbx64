# DECLARE Procedure Handling

QBX64 parses and semantically records procedural `DECLARE SUB` and `DECLARE FUNCTION` statements.

## QB64-PE Topic Basis

- `SUB`
- `FUNCTION`
- procedural `DECLARE` behavior as used by QB64-PE

## Supported Syntax

```vb
DECLARE SUB Foo
DECLARE FUNCTION Bar% ()
DECLARE FUNCTION Baz ALIAS "baz_impl" (BYVAL x AS LONG) AS LONG
```

## Current Runtime/Codegen Behavior

- Procedural `DECLARE SUB/FUNCTION` statements are accepted in source.
- They do not generate executable code by themselves.
- In practice, this aligns with QB64-PE behavior where plain procedural `DECLARE` lines are non-executable declarations.

## QBX64 Status

- The semantic analyzer records procedural declarations as external sub/function symbols.
- Current code generation for plain procedural `DECLARE` statements is a no-op.
- This page documents procedural `DECLARE SUB/FUNCTION` only.

## Current Boundary

The current C++ compiler pipeline documentation here should not be read as claiming full `DECLARE LIBRARY` block support. When that feature lands in the active pipeline, it should get its own page in this directory.
