---
name: release
description: Prepare, build, verify, and package a production release of QBX64
---

# Release Preparation & Build Guide

Use this skill when preparing and building release distributions for QBX64 across supported platforms (Windows, Linux, macOS; x86-64 and ARM64).

## Release Checklist

1. **Verify Clean Workspace**:
   - Ensure all working changes are committed or stashed:
     ```bash
     git status
     ```

2. **Check Version Numbers**:
   - Ensure `src/compiler/version.hpp` reflects the target release version.
   - If a version bump is required, invoke the `version-bump` skill.

3. **Format Code**:
   - Format all C++ and BASIC source files:
     ```bash
     make format
     ```

4. **Run Full Test Suite**:
   - Verify 100% test pass rate across both feature tests and QBasic legacy tests:
     ```bash
     make test
     ```

5. **Build Release Binaries**:
   - Build optimized, stripped binaries (`qbc` CLI, `libqbx64.a` runtime library, and `qbx64` IDE):
     ```bash
     make release
     ```
   - On Windows (MinGW):
     ```cmd
     mingw32-make RELEASE=1 all
     ```

6. **Verify Release Artifacts**:
   - Verify `qbc` (or `qbc.exe`) executes and reports the expected version:
     ```bash
     ./qbc -v
     ```
   - Verify `lib/libqbx64.a` was created.
   - Verify `qbx64` (or `qbx64.exe`) was successfully generated and passes the milestone gate.

7. **Tagging & Documentation**:
   - Update `CHANGELOG.md` or release notes.
   - Tag the release commit:
     ```bash
     git tag -a vX.Y.Z -m "Release vX.Y.Z"
     ```
