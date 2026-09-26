# 64-Bit File I/O and String Mutation Statements: `SEEK`, `LOC`, `LOF`, `FILEATTR`, `INPUT$`, `MID$`, `ASC`, `LSET`, `RSET`

QBX64 modernizes Microsoft QuickBASIC and QB64-PE file I/O operations and string mutation statements to provide full 64-bit file positioning, strict error compliance, and zero-allocation in-place string mutation.

---

## 1. 64-Bit File Positioning and Sizing

In Microsoft QuickBASIC 4.5 and 32-bit systems, file positions and lengths were historically limited to 32-bit signed integers (maximum 2 GB). QBX64 natively expands file positions and sizes across the compiler pipeline and runtime library to **64-bit signed integers (`_INTEGER64` / `int64_t`)**, enabling seamless access to files larger than 4 GB up to exabytes.

### A. `SEEK` Statement and Function

#### Syntax

```basic
SEEK [#]fileNumber, position&&
position&& = SEEK([#]fileNumber)
```

- **Statement**: Sets the next read/write byte position (for `BINARY` and `INPUT` modes) or record number (for `RANDOM` mode). Position is 1-based.
- **Function**: Returns the next read/write byte position (1-based) or record number.
- **64-Bit Support**: Both the statement `position` and function return value use 64-bit integers.
- **Optional `#` Prefix**: The `#` prefix before `fileNumber` is optional in both the statement and function (`SEEK #1, position` and `position = SEEK(#1)`).
- **Error Codes**:
  - `fileNumber` not open: Error 52 (`BadFileNameOrNumber`).
  - `position <= 0`: Error 5 (`IllegalFunctionCall`).

### B. `LOC` Function

#### Syntax

```basic
position&& = LOC([#]fileNumber)
```

- Returns the current file position in bytes (for `BINARY` and sequential modes) or the last read/written record number (for `RANDOM` mode).
- Returns a 64-bit signed integer (`int64_t`).
- Supports the optional `#` prefix: `LOC(#1)`.
- If `fileNumber` is not open, raises Error 52 (`BadFileNameOrNumber`).

### C. `LOF` Function

#### Syntax

```basic
size&& = LOF([#]fileNumber)
```

- Returns the total length of the open file in bytes as a 64-bit integer (`int64_t`).
- Supports the optional `#` prefix: `LOF(#1)`.
- If `fileNumber` is not open, raises Error 52 (`BadFileNameOrNumber`).

### D. `FILEATTR` Function

#### Syntax

```basic
attr&& = FILEATTR([#]fileNumber, attribute)
```

- Returns file information for the open file specified by `fileNumber`.
- Returns a 64-bit integer (`_INTEGER64` / `int64_t`).
- Supports the optional `#` prefix: `FILEATTR(#1, 1)`.
- **Supported Attributes**:
  - `attribute = 1`: Returns the file mode bitmask:
    - `1`: `INPUT`
    - `2`: `OUTPUT`
    - `4`: `RANDOM`
    - `8`: `APPEND`
    - `32`: `BINARY`
  - `attribute = 2`: Returns the C runtime / POSIX file descriptor via `fileno()` (`_fileno` on Windows, `fileno` on Linux/macOS).
- **Error Handling**:
  - If `fileNumber` is not open: Raises Error 52 (`BadFileNameOrNumber`).
  - If `attribute` is not `1` or `2`: Raises Error 5 (`IllegalFunctionCall`).

---

## 2. Character Input: `INPUT$` Function

#### Syntax

```basic
var$ = INPUT$(n [, [#]fileNumber])
```

- Reads `n` characters/bytes from the console (keyboard input buffer) if `fileNumber` is omitted or `0`, or from the specified file if `fileNumber` is provided.
- Supports the optional `#` prefix: `INPUT$(10, #1)`.
- **Error Handling**:
  - If `n <= 0`: Raises Error 5 (`IllegalFunctionCall`).
  - If reading from an unopened file: Raises Error 52 (`BadFileNameOrNumber`).
  - If the file is opened for `OUTPUT` or `APPEND`: Raises Error 54 (`BadFileMode`).
  - If end-of-file is encountered before `n` bytes can be read: Raises Error 62 (`InputPastEndOfFile`).
- **Synchronized File Pointer**: In QBX64, file read and write operations share a unified single cursor. Calling `INPUT$` reads directly from the current file position left by preceding `PUT`, `GET`, `PRINT #`, or `SEEK` statements.

---

## 3. In-Place String Mutation Statements

### A. `MID$` Statement

#### Syntax

```basic
MID$(var$, start [, length]) = expr$
```

- Mutates characters in `var$` in-place starting at 1-based character position `start`.
- If `length` is specified, at most `length` characters from `expr$` are copied; otherwise, characters from `expr$` are copied until either the end of `expr$` or the end of `var$` is reached.
- The length of `var$` is **never changed**; characters extending beyond the original length of `var$` are ignored.
- Supports both variable-length strings (`STRING` / `QBX::DString`) and fixed-length strings (`STRING * n` / `QBX::FString<N>`).
- **Error Handling**:
  - If `start <= 0` or `start > LEN(var$)`: Raises Error 5 (`IllegalFunctionCall`).
  - If `length < 0`: Raises Error 5 (`IllegalFunctionCall`).

### B. `ASC` Statement

#### Syntax

```basic
ASC(var$ [, position]) = code%
```

- Directly modifies the ASCII byte at 1-based `position` (default `1` if omitted) within `var$`.
- Mutates the underlying buffer in-place without reallocating or copying string memory.
- Supports both variable-length strings (`STRING` / `QBX::DString`) and fixed-length strings (`STRING * n` / `QBX::FString<N>`).
- `code%` is cast to an unsigned 8-bit byte (`uint8_t`), supporting values from `0` to `255`.
- **Error Handling**:
  - If `position <= 0` or `position > LEN(var$)`: Raises Error 5 (`IllegalFunctionCall`).
  - If `code% < 0` or `code% > 255`: Raises Error 5 (`IllegalFunctionCall`).

### C. `LSET` and `RSET` Statements

#### Syntax

```basic
LSET target$ = expr$
RSET target$ = expr$
```

- Left-aligns (`LSET`) or right-aligns (`RSET`) `expr$` within `target$`, padding any remaining space with ASCII space characters (`32`).
- The length of `target$` remains unchanged.
- Supports general string targets:
  - Simple variables: `LSET s$ = "data"`
  - User-defined type members: `RSET Card.Phone = Card.Phone`
  - Array elements: `LSET items$(i) = "test"`
  - Fixed-length strings: `STRING * n`
