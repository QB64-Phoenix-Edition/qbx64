---
name: feature-implementation
description: Implement or extend QBX64 language features across compiler, runtime, and tests
---

# QBX64 Feature Implementation Guide

Use this skill when implementing new BASIC language statements, built-in functions, or runtime features in QBX64.

## Step-by-Step Implementation Workflow

1. **Research & Requirements**:
   - Check `AGENTS.md` and `doc/` for language specifications and compatibility targets (QuickBASIC 4.5 baseline, PDS 7.1 / VBDOS 1.0, and QB64-PE v4.7.0).
   - Check if the keyword or function is a statement (`SUB`) or function (`FUNCTION`) per the strict procedure dichotomy.

2. **Compiler Frontend**:
   - **Token**: If adding a new keyword, add its token kind to `src/compiler/token.hpp` and map it in `src/compiler/keywords.hpp`.
   - **Builtin Registry**: For built-in functions/statements, register in `src/compiler/builtins.hpp` (distinguishing `statementBuiltins_` vs expressions).
   - **AST Node** (if new syntax/statement): Add node definition to `src/compiler/ast.hpp`.
   - **Parser**: Parse the syntax in `src/compiler/parser.hpp`.

3. **Semantic Analysis**:
   - Resolve symbols and check types in `src/compiler/semantic_analyzer.hpp`.
   - Validate identifiers with `ValidateUserIdentifier` to disallow keyword collisions.
   - Implement constant folding in `EvalConstExpr` if the builtin can be evaluated at compile time.

4. **Code Generation**:
   - Emit modern C++20 code in `src/compiler/code_generator.hpp`.
   - Delegate runtime operations to `QBX::*` runtime helpers rather than inlining loops or lambdas.
   - Follow emitted identifier conventions (`VAR_<CPPTYPE>_name`, `FUNC_Name`, `SUB_Name`).

5. **Runtime Support** (if needed):
   - Declare in `src/runtime/qbx_*.hpp` and implement in `src/runtime/*.cpp` or `src/runtime/<subsystem>/*.cpp`.
   - Maintain the dependency hierarchy: C++20 standard library -> C standard library -> POSIX APIs -> compiler intrinsics -> OS APIs as last resort.
   - Ensure thread safety: GUI/OpenGL operations must route via `MainLoop::RunOnMainThread()`.

6. **Automated Testing**:
   - Add test cases in `tests/compile_tests/<category>/`:
     - Successful run: `<test>.bas` + `<test>.output` (use `_ECHO`, terminate with `SYSTEM`).
     - Expected compile failure: `<test>.bas` + `<test>.err`.
     - Multi-translation-unit: `<test>.bas` + `<test>.modules`.
     - Custom compiler flags: `<test>.bas` + `<test>.flags`.
   - Run verification:
     ```bash
     make runtime
     make compiler
     make test ARGS="[category]"
     ```

7. **Documentation**:
   - Update `AGENTS.md` under "Project State & Key Learnings" with any architectural decisions, edge cases, or platform quirks discovered.

8. **Version Bump**:
   - Consult the `version-bump` skill (`.agents/skills/version-bump/SKILL.md`) to determine if the change warrants a Minor (new language feature/subsystem) or Revision/Patch (bug fix/refactoring) increment.
   - Update `src/compiler/version.hpp` and `AGENTS.md` accordingly.
