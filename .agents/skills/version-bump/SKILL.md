---
name: version-bump
description: Bump QBX64 compiler and IDE version following Semantic Versioning rules
---

# QBX64 Version Bump Guide

Use this skill when completing bug fixes, new language features, or milestone releases to increment the QBX64 version number consistently across all project surfaces.

---

## 1. Versioning Scheme

QBX64 follows **Semantic Versioning (`Major.Minor.Revision`)**:

| Tier | Format Change | Criteria |
| ---- | ------------- | -------- |
| **Revision (Patch)** | `0.2.x` $\rightarrow$ `0.2.x+1` | • Bug fixes in compiler, runtime, or IDE.<br>• Performance improvements or internal refactoring.<br>• Build system (`Makefile`), test harness, or CI enhancements.<br>• Asset or font updates (e.g. authentic VGA font tables). |
| **Minor** | `0.x.y` $\rightarrow$ `0.x+1.0` | • New BASIC statements, functions, or metacommands.<br>• New runtime subsystems or major library extensions.<br>• Significant IDE tools, menus, or dialogs.<br>• *Note: Resets `Revision` to 0.* |
| **Major** | `x.y.z` $\rightarrow$ `x+1.0.0` | • Breaking changes to the public C API (`qbc_api.hpp` / `qbc_api.bi`).<br>• Breaking language/syntax redesign.<br>• Milestone release readiness (e.g., v1.0.0).<br>• *Note: Resets `Minor` and `Revision` to 0.* |

---

## 2. Step-by-Step Bump Procedure

### Step 1: Update the Single Source of Truth
Edit [`src/compiler/version.hpp`](file:///C:/Users/samue/Source/Repos/a740g/qbx64/src/compiler/version.hpp):

```cpp
namespace QBC {

    static inline constexpr uint32_t VersionMajor = 0;
    static inline constexpr uint32_t VersionMinor = 2;
    static inline constexpr uint32_t VersionRevision = 18; // updated
    static inline constexpr auto VersionString = "0.2.18";  // updated

} // namespace QBC
```

### Step 2: Update Documentation
Update [`AGENTS.md`](file:///C:/Users/samue/Source/Repos/a740g/qbx64/AGENTS.md) under the **Compiler Architecture** table to match the new version string:

```markdown
| Version | `version.hpp` | Version constants (`0.2.18`). |
```

### Step 3: Rebuild and Verify Compiler Version
Recompile `qbc` and verify the version CLI output:

```bash
make compiler
./qbc -v
```

Expected output:
```text
QBC version 0.2.18
```

### Step 4: Verify IDE Compilation Gate
The IDE embeds the compiler version via `QBC_GetVersion` in `qbc_api.hpp`:

```bash
make ide
```

Verify that `qbx64` (or `qbx64.exe`) compiles with zero errors and zero warnings.

### Step 5: Run Regression Tests
Ensure all test cases pass:

```bash
make test
```

### Step 6: Git Tagging (For Releases)
When creating a release:
* Git tag format is `vX.Y.Z` (e.g. `git tag -a v0.2.18 -m "Release v0.2.18"`).
* Pushing tag `v*` to `origin` triggers `.github/workflows/release.yml`, which packages and publishes distribution archives across all 6 target platforms.
