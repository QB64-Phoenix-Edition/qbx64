# QBX64 Documentation

This directory contains implementation-facing documentation for the QBX64 language surface and build workflow.

The goal is to keep these pages aligned with the current compiler pipeline while using both Microsoft BASIC 7.1 PDS / QBX behavior and QB64-PE help topics as reference points. Pages should describe current QBX64 behavior first, then note QBX64-specific extensions, limitations, or deviations.

## Project status

QBX64 is currently transitioning from the legacy bootstrap flow to a compiler-first workflow centered on the qbc driver, with a broader compatibility goal spanning Microsoft BASIC 7.1 PDS / QBX and QB64-PE. The repository layout reflects that shift:

- The active compiler lives under [src/compiler](../src/compiler).
- The runtime is implemented in [lib/src](../lib/src).
- The IDE sources remain under [src/ide](../src/ide) and are expected to build through qbc over time.
- The test suite under [tests](../tests) is used to keep language and compiler behavior grounded.

## Documented language features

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

## Maintenance rule

When parser, semantic analyzer, code generator, runtime behavior, or tests materially change a documented feature, update the corresponding page in this directory in the same change set.
