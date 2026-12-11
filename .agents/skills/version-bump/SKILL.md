---
name: version-bump
description: Bump QBX64 compiler version following Semantic Versioning rules
---

# QBX64 Version Bump Guide

Use this skill when completing bug fixes, new language features, or milestone releases to increment the QBX64 version number consistently across all project surfaces.

---

## 1. Versioning Scheme

QBX64 follows **Semantic Versioning (`Major.Minor.Revision`)**:

| Tier | Format Change | Criteria |
| ---- | ------------- | -------- |
| **Revision (Patch)** | `4.7.x` $\rightarrow$ `4.7.x+1` | • Bug fixes in compiler or runtime.<br>• Performance improvements or internal refactoring.<br>• Build system (`Makefile`), test harness, or CI enhancements.<br>• Asset or font updates (e.g. authentic VGA font tables). |
| **Minor** | `0.x.y` $\rightarrow$ `0.x+1.0` | • New BASIC statements, functions, or metacommands.<br>• New runtime subsystems or major library extensions.<br>• New CLI flags or compiler options.<br>• *Note: Resets `Revision` to 0.* |
| **Major** | `x.y.z` $\rightarrow$ `x+1.0.0` | • Breaking changes to the CLI driver or runtime ABI.<br>• Breaking language/syntax redesign.<br>• Milestone release readiness (e.g., v1.0.0).<br>• *Note: Resets `Minor` and `Revision` to 0.* |

---

## 2. Step-by-Step Bump Procedure

### Step 1: Update the Single Source of Truth
Edit [`src/compiler/version.hpp`](../../../src/compiler/version.hpp).

```cpp
#define QBC_VERSION_MAJOR 4
#define QBC_VERSION_MINOR 7
#define QBC_VERSION_REVISION 1 // updated
#define QBC_VERSION_BUILD 0
```

This single header automatically updates `QBC_VERSION_STRING`, `QBC_FILE_VERSION_STRING`, `QBC::Version*` C++ constants, and Windows `VERSIONINFO` resources in `src/compiler/qbc.rc`.

### Step 2. Update docs and exact-version fixtures
Update the version in the **Architecture Overview** table in [`src/compiler/AGENTS.md`](../../../src/compiler/AGENTS.md).

```markdown
| Version | `version.hpp` | Single source of truth for version macros/constants (`4.7.1`) shared across C++ and `qbc.rc`. |
```

Update [`compileinfo.output`](../../../tests/compile_tests/compiler_info/compileinfo.output), which compares `_COMPILEINFO` output exactly. Search the test tree for other exact expectations of the old version. Use `VERSION` where a preprocessor test derives an expectation from the running compiler.

### Step 3: Rebuild and Verify Compiler Version
Recompile `qbc` and verify the version CLI output (and on Windows, the embedded `FileVersion` / `ProductVersion` metadata):

```bash
make compiler
./qbc -v
```

Expected output:
```text
QBC version 4.7.1
```

### Step 4. Verify version-dependent behavior
Run the compiler info and preprocessor categories. Choose additional coverage for the underlying change using [test-compiler](../test-compiler/SKILL.md).

```bash
make test ARGS="[compiler_info],[preprocessor]"
```

### Step 5: Git Tagging (For Releases)
When creating a release:
* Git tag format is `vX.Y.Z` (e.g. `git tag -a v4.7.1 -m "Release v4.7.1"`).
* Pushing tag `v*` to `origin` triggers `.github/workflows/release.yml`, which packages and publishes distribution archives across all 6 target platforms.
