# QBX64 Documentation

This directory contains implementation-facing documentation for the QBX64 language surface.

The goal is to keep these pages aligned with the current compiler pipeline, while using QB64-PE internal help topics as the conceptual baseline. Pages should describe actual QBX64 behavior first, then note QBX64-specific extensions, limitations, or deviations.

## Documented Language Features

- [DIM and Inline Initialization](extensions/inline-dim-initialization.md)
- [REDIM](extensions/redim.md)
- [CONST Behavior](extensions/const-behavior.md)
- [DECLARE SUB/FUNCTION Handling](extensions/declare-procedure-handling.md)
- [OPTION _EXPLICIT and _EXPLICITARRAY](extensions/option-explicit.md)
- [Metacommands](extensions/metacommands.md)
- [Extended Types and Type Suffixes](extensions/extended-types-and-suffixes.md)
- [_CAST](extensions/cast.md)
- [_IIF](extensions/iif.md)
- [_NEGATE](extensions/negate.md)
- [_ANDALSO and _ORELSE](extensions/short-circuit-logic.md)

## Maintenance Rule

When parser, semantic analyzer, code generator, runtime behavior, or tests materially change a documented feature, update the corresponding page in this directory in the same change set.
