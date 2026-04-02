# CONST Behavior

QBX64 supports compile-time `CONST` declarations with QB64-style typing and currently lowers constants using OG-style inlining.

## QB64-PE Topic Basis

- `CONST`

## Supported Forms

```vb
CONST A = 10
CONST B% = 20
CONST C AS LONG = 30
CONST MSG$ = "hello"
CONST X = 1, Y = 2, Z AS _INTEGER64 = 3
```

## Key Behavior

- `CONST` values must be compile-time constants.
- Multiple constants can be declared on one line (comma-separated).
- Type can come from:
  - a suffix in the constant name (`%`, `&`, `!`, `#`, `$`, and extended suffixes), or
  - `AS <type>`.
- Constants are inlined at usage sites during code generation.

## QBX64 Status

- Global and local `CONST` declarations are supported.
- Comma-separated `CONST` declarations on a single line are supported.
- Constant expressions are checked during semantic analysis.
- The generated C++ no longer emits standalone constant variables for normal `CONST` usage; values are inlined OG-style.

## Scope

- Global constants are visible where expected.
- Local constants inside `SUB`/`FUNCTION` are supported and can shadow outer constants.

## Type and Value Handling

- Numeric constants are emitted with type-correct casts.
- Unsigned and hex-based constant behavior is preserved using semantic constant values.
- String constants are emitted as `qbx64::String` literals.

## Related Tests

- `tests/compile_tests/const/const_float.bas`
- `tests/compile_tests/const/hex_literals.bas`
- `tests/compile_tests/const/typed_const_extension.bas`
- `tests/compile_tests/const/const_sub.bas`
