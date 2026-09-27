# `LOCK` and `UNLOCK` File Statements

QBX64 provides full, cross-platform runtime support and compiler normalization for the Microsoft QuickBASIC 4.5 / PDS 7.1 `LOCK` and `UNLOCK` file concurrency statements across **Windows**, **Linux**, and **macOS**.

---

## 1. Background & Architecture

In QuickBASIC 4.5 on MS-DOS, `LOCK` and `UNLOCK` provided multi-process concurrency control for networked DOS environments (requiring DOS 3.1+ networking and `SHARE.EXE`).

In QB64-PE, `LOCK` and `UNLOCK` were listed as unsupported on Linux and macOS (implemented only as no-op stubs returning success without taking any kernel locks) and relied on pointer-cast Win32 calls on Windows.

QBX64 implements native, 64-bit byte-range file locking across all supported operating systems:

- **Windows**: Uses Win32 kernel `LockFile` and `UnlockFile` via `_get_osfhandle(_fileno(fp))`.
- **Linux & macOS**: Uses POSIX `fcntl(fd, F_SETLK, &flock)` advisory record locking via `fileno(fp)`.

---

## 2. Syntax & Variations

```basic
LOCK [#]filenumber [,{record | [start] TO end}]
UNLOCK [#]filenumber [,{record | [start] TO end}]
```

QBX64 supports all four QuickBASIC argument forms:

| Form | Example | Meaning |
| :--- | :--- | :--- |
| **Whole File** | `LOCK #1` | Locks entire file from byte 0 to infinity. |
| **Single Record / Byte** | `LOCK #1, rec&` | Locks only record/byte `rec&`. |
| **From Beginning** | `LOCK #1, TO end&` | Locks from record/byte 1 through `end&` inclusive. |
| **Explicit Range** | `LOCK #1, start& TO end&` | Locks records/bytes from `start&` through `end&` inclusive. |

Expressions passed to `filenumber`, `start`, and `end` are strictly validated at compile time to ensure numeric types; string arguments produce compile-time errors.

---

## 3. File Mode Semantics

### `RANDOM` Mode

- `record`, `start`, and `end` specify 1-based record numbers.
- Record length is determined by `LEN = reclen` in `OPEN` (default 128 bytes).
- Physical byte calculations:
  - `byteOffset = (start - 1) * recordLen`
  - `byteCount = (end - start + 1) * recordLen`

### `BINARY` Mode

- `record`, `start`, and `end` specify 1-based byte positions.
- Physical byte calculations:
  - `byteOffset = start - 1`
  - `byteCount = end - start + 1`

### Sequential Modes (`INPUT`, `OUTPUT`, `APPEND`)

- Per QuickBASIC specification, any `LOCK` or `UNLOCK` on a sequential file locks or unlocks the **entire file**, regardless of whether range arguments are specified.

---

## 4. Strict Matching Pairs & Error Semantics

1. **Exact-Matching Pairs**:
   - `LOCK` and `UNLOCK` statements must match in exact pairs.
   - Attempting to unlock a range that was not explicitly locked with `LOCK` raises **Runtime Error 70 (`Permission denied`)**.
2. **Lock Collisions**:
   - Locking is non-blocking (`LOCKFILE_FAIL_IMMEDIATELY` on Windows, `F_SETLK` on POSIX).
   - If another file handle or process already holds an overlapping lock, `LOCK` immediately fails and raises **Runtime Error 70 (`Permission denied`)**.
3. **Invalid Handles & Record Numbers**:
   - Attempting to lock or unlock a closed or invalid file handle raises **Runtime Error 52 (`Bad file name or number`)**.
   - Specifying non-positive record numbers (`start < 1`) or inverted ranges (`end < start`) raises **Runtime Error 63 (`Bad record number`)**.
4. **Automatic Teardown**:
   - When a file handle is closed (`CLOSE #n`, `CLOSE`, or program exit), any remaining active locks held by that handle are automatically released.
