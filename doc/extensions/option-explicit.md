# OPTION _EXPLICIT and _EXPLICITARRAY

QBX64 preprocessor logic recognizes and activates explicit declaration flags from source directives.

## QB64-PE Topic Basis

- `OPTION _EXPLICIT`
- `OPTION _EXPLICITARRAY`

## Supported Directives

```vb
OPTION _EXPLICIT
OPTION _EXPLICITARRAY
```

## Behavior

- `OPTION _EXPLICIT` sets both:
  - `_EXPLICIT_ = 1`
  - `_EXPLICITARRAY_ = 1`
- `OPTION _EXPLICITARRAY` sets:
  - `_EXPLICITARRAY_ = 1`

These are processed during preprocessing and reflected through compiler define state.

## QBX64 Status

- Both directives are handled during preprocessing.
- `OPTION _EXPLICIT` implies `_EXPLICITARRAY`, matching QB64-PE expectations.
- Existing tests verify the resulting define state.

## Notes

- Directive handling is line-based and case-insensitive.
- The preprocessor also tracks other feature defines (for example socket usage) based on encountered source constructs.

## Related Tests

- `tests/compile_tests/precomp-flags/explicit.bas`
- `tests/compile_tests/precomp-flags/explicitarr.bas`
- `tests/compile_tests/precomp-flags/all.bas`
