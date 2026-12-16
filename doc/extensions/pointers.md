# Memory Pointers and Address Descriptors: `VARPTR`, `SADD`, and `VARPTR$`

QBX64 modernizes the legacy Microsoft QuickBASIC memory address intrinsics (`VARPTR`, `SADD`, and `VARPTR$`) for 64-bit flat virtual memory address spaces.

---

## 1. 64-Bit Address Functions: `VARPTR` and `SADD`

### Baseline Comparison

- **QuickBASIC 4.5**: `VARPTR` and `SADD` returned 16-bit signed `INTEGER` values representing memory offsets within the current data segment (`DEF SEG`).
- **QB64-PE**: `VARPTR` and `SADD` return 32-bit `LONG` offsets within an emulated 16-bit conventional memory buffer. Pointers to memory outside this emulated buffer are not supported or are truncated.
- **QBX64**: Both `VARPTR` and `SADD` return native pointer-sized **`_OFFSET` (`intptr_t`)** integers (64-bit on 64-bit architectures).

### Syntax

```basic
ptr%& = VARPTR(variable)
ptr%& = VARPTR(array(index))
strPtr%& = SADD(stringVariable$)
```

### Semantics

1. **`VARPTR(variable)`**:
   - Returns the absolute 64-bit virtual memory address of the target variable or array element (`static_cast<intptr_t>(reinterpret_cast<uintptr_t>(&variable))`).
   - Equivalent to `_OFFSET(variable)`.
   - Works on all scalar numeric variables, user-defined types (UDTs), fixed strings, and array elements.
   - When called on a variable-length string variable `s$`, `VARPTR(s$)` returns the address of the string object itself.

2. **`SADD(stringVariable$)`**:
   - Returns the absolute 64-bit virtual memory address of the first character of the string data buffer (`static_cast<intptr_t>(reinterpret_cast<uintptr_t>(string.Data()))`).
   - Compatible with C-style string buffers and external C libraries via `DECLARE LIBRARY`.
   - If the string is empty, returns `0` (or the address of a null terminator).

`_OFFSET`, `VARPTR`, and `VARPTR$` take an operand backed by storage, such as
a variable, array element, field, or a function result returned by reference.
Use `_IIF(flag, _OFFSET(a), _OFFSET(b))` to select an address. To take the address
of a computed value, assign it to a variable first.

### C FFI and Interoperability

Because `VARPTR` and `SADD` return `_OFFSET`, their return values can be passed directly to external libraries without manual truncation or casting:

```basic
DECLARE LIBRARY "kernel32"
    SUB OutputDebugStringA (BYVAL lpOutputString AS _OFFSET)
END DECLARE

msg$ = "Hello from QBX64" + CHR$(0)
OutputDebugStringA SADD(msg$)
```

---

## Borrowed memory views

`_MEM(address, byteCount)` creates a byte view of existing storage. The address can be an `_OFFSET`, `_UNSIGNED _OFFSET`, `_INTEGER64`, or `_UNSIGNED _INTEGER64` expression. The count uses numeric conversion to a whole number with ties-to-even rounding.

```basic
DIM value AS LONG, viewBlock AS _MEM
value = 7
viewBlock = _MEM(_OFFSET(value), LEN(value))
_ECHO STR$(_MEMGET(viewBlock, viewBlock.OFFSET, LONG))
_MEMFREE viewBlock
```

The view has `.ELEMENTSIZE = 1`, `.TYPE = 16384`, `.IMAGE = -1`, and `.SOUND = 0`. `_MEMPUT` writes through to the backing storage, which must remain live while the view is used. `_MEMEXISTS` checks descriptor validity. Checked memory operations also enforce the view's byte bounds.

A zero-byte view can use a null address. Negative sizes, counts outside the signed 64-bit range, null addresses with positive sizes, and ranges that wrap the address space produce an invalid descriptor. `$CHECKING:ON` reports the corresponding runtime error.

Each `_MEM(address, byteCount)` call creates an independent lifetime. Assigning a descriptor to another variable shares that lifetime. `_MEMFREE` invalidates every copy of that descriptor and leaves the backing bytes intact. Copies of a descriptor created by `_MEMNEW` likewise share a lifetime, and freeing any copy releases the allocation once.

## 2. Dynamic Command Address Token: `VARPTR$`

### Baseline Comparison

- **QuickBASIC 4.5**: `VARPTR$` returned a 3-byte binary string containing raw null bytes (`\0`) and a 16-bit segment-relative pointer for use with `DRAW` and `PLAY`.
- **QB64-PE**: `VARPTR$` returned an internal representation designed for its graphics/audio interpreter.
- **QBX64**: `VARPTR$` returns a portable, safe 24-character string token: `\x01VAR:<type>:<hex_ptr>;`

### Token Format

| Field | Length | Description |
| :--- | :--- | :--- |
| `\x01` | 1 byte | Unprintable ASCII SOH (Start of Heading) sentinel marker, preventing collisions with normal DRAW/PLAY commands. |
| `VAR:` | 4 bytes | Static protocol header. |
| `<type>` | 1 byte | Single ASCII character specifying the variable data type: <br>• `'I'` = `INTEGER` (`int16_t`)<br>• `'L'` = `LONG` (`int32_t`)<br>• `'Q'` = `_INTEGER64` / `_OFFSET` (`int64_t`)<br>• `'S'` = `SINGLE` (`float`)<br>• `'D'` = `DOUBLE` (`double`)<br>• `'B'` = `_BYTE` (`int8_t`)<br>• `'T'` = `STRING` (`QBX::DString`) |
| `:` | 1 byte | Field delimiter. |
| `<hex_address>` | 16 bytes | Zero-padded 16-digit hexadecimal string representing the 64-bit memory address (`%016llx`). |
| `;` | 1 byte | Record terminator. |

### Key Advantages

1. **Null-Byte Free**: Contains no null bytes (`\0`), making it completely safe for C-string manipulation, logging, concatenation, and slicing.
2. **Type-Safe Dynamic Dereferencing**: Encodes the underlying variable type so that `DRAW` and `PLAY` can safely unpack and cast different integer and floating-point sizes.
3. **Flat 64-Bit Compatibility**: Encodes the full 64-bit virtual memory address space.

---

## 3. Integration with `DRAW` and `PLAY`

Both the `DRAW` and `PLAY` runtime engines natively detect and unpack `VARPTR$` tokens:

### A. Substring Execution (`X` Command)

The `X` command executes another command string at the address returned by `VARPTR$`:

```basic
SCREEN 12
box$ = "U50 R50 D50 L50"
DRAW "BM 100,100"
DRAW "X" + VARPTR$(box$)
```

- QBX64 dereferences the string pointer and executes the child commands.
- Includes a recursion depth guard (maximum depth 16) to prevent stack overflows on self-referential or cyclic substrings.

### B. Dynamic Numeric Parameters (`=` Command)

Numeric parameters in `DRAW` and `PLAY` can reference live variables using the `=` syntax:

```basic
' DRAW Turn Angle:
angle% = 45
DRAW "TA=" + VARPTR$(angle%) + " U100"

' DRAW Relative Move:
dx% = 20 : dy% = 30
DRAW "M+=" + VARPTR$(dx%) + ",-=" + VARPTR$(dy%)

' PLAY Tempo and Octave:
tempo% = 180
octave% = 4
PLAY "T=" + VARPTR$(tempo%) + " O=" + VARPTR$(octave%) + " C D E F G A B"
```

- When the command is executed, `DRAW` / `PLAY` dereferences the pointer, casts the memory to the encoded type (`INTEGER`, `LONG`, `SINGLE`, `DOUBLE`, etc.), and uses the live value.
