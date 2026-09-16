# Identifier Length

This page documents QBX64's lack of the 40-character identifier limit that QB64-PE enforces.

## QB64-PE Baseline

- QB64-PE rejects identifiers (variable, function, sub, label, and UDT names) longer than 40 characters.
- The error is reported at compile time as "Identifier longer than 40 character limit".

## QBX64 Extension

QBX64 does not impose a 40-character identifier limit. Identifiers may be longer than 40 characters as long as they are valid BASIC names and are unique in their scope.

## Supported Forms

```vb
DIM verylongvariablenamethatislongerthanfortycharacters AS INTEGER
verylongvariablenamethatislongerthanfortycharacters = 1
PRINT verylongvariablenamethatislongerthanfortycharacters

SUB aVeryDescriptiveSubroutineNameThatIsAlsoQuiteLong
END SUB

FUNCTION aVeryDescriptiveFunctionNameThatIsAlsoQuiteLong%%
    aVeryDescriptiveFunctionNameThatIsAlsoQuiteLong = 42
END FUNCTION
```

## Notes

- The generated C++ code uses the same identifier names (with `VAR_`/`FUNC_`/`SUB_`/`TYPE_`/`LABEL_` prefixes and type tags), so very long identifiers simply produce longer generated symbol names. `LABEL_` is produced by `CodeGenerator::MangleLabel` in `src/compiler/code_generator.hpp`.
- Names must still follow normal BASIC rules: start with a letter or an underscore, contain only letters, digits, underscores, and type suffixes, and be distinct from keywords and other symbols in scope.
- QB64-PE and QBX64 reserve all identifiers beginning with a **single** leading underscore for internal use (extended keywords, built-in constants, functions, statements, etc.). Using a single-underscore prefix for a user identifier (e.g., `_foo`) is rejected by the compiler as an identifier rule violation.
- Two or more leading underscores (`__foo`, `___bar`, etc.) are explicitly allowed for user identifiers in both QB64-PE and QBX64, provided the rest of the name is valid.

## Leading Underscores

```vb
' QB64-PE and QBX64: rejected (reserved internal namespace)
' _foo = 1

' QB64-PE and QBX64: allowed (user identifiers)
__foo = 1
___foo = 1
____foo = 1
PRINT __foo; ___foo; ____foo
```

## Current Limitation

There is no explicit upper bound in QBX64, but extremely long identifiers may eventually hit filesystem or compiler-command-line limits when emitted into generated source. In practice, identifiers of a few hundred characters work fine.

## Related Tests

- `tests/compile_tests/syntax/*` (general identifier handling)
- `tests/compile_tests/types/*` (typed variable names)
