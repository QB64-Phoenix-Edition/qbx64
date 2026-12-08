# Legacy MS-DOS Hardware & Memory Built-in Deprecations

QBX64 is a modern native 64-bit compiler targeting x86-64 and ARM64 platforms across Windows, Linux, and macOS. It is not an MS-DOS emulator or virtual machine. Consequently, legacy 16-bit real-mode MS-DOS constructs that directly access physical motherboard buses, CPU I/O port address spaces, interrupt vectors, or segmented memory are formally deprecated in QBX64.

When executed, these statements and functions evaluate their arguments for side-effects and raise **Runtime Error 80 (`Feature removed`)**, which can be caught using standard error-handling statements (`ON ERROR GOTO`, `ON LOCAL ERROR GOTO`, `ON ERROR RESUME NEXT`).

---

## 1. Summary of Deprecated Features

| Feature | Syntax | Behavior in QBX64 | Modern QBX64 Replacement |
| :--- | :--- | :--- | :--- |
| **`ABSOLUTE`** | `[CALL] ABSOLUTE [args,] offset` | Evaluates arguments; raises Error 80 | C functions via `DECLARE LIBRARY` |
| **`INTERRUPT`** | `CALL INTERRUPT(intnum, inreg, outreg)` | Included via `qb.bi`/`qbx.bi`; raises Error 80 | OS APIs via `DECLARE LIBRARY` |
| **`INTERRUPTX`** | `CALL INTERRUPTX(intnum, inreg, outreg)` | Included via `qb.bi`/`qbx.bi`; raises Error 80 | OS APIs via `DECLARE LIBRARY` |
| **`DEF SEG`** | `DEF SEG [= segment]` | Evaluates argument; raises Error 80 | Flat 64-bit pointers, `_OFFSET`, `_MEM` |
| **`VARSEG`** | `s% = VARSEG(variable)` | Evaluates argument; raises Error 80; returns 0 | Flat 64-bit pointer via `VARPTR` or `_OFFSET` |
| **`INP`** | `b% = INP(port)` | Evaluates argument; raises Error 80; returns 0 | See Modern Equivalents below |
| **`OUT`** | `OUT port, data` | Evaluates arguments; raises Error 80 | See Modern Equivalents below |
| **`WAIT`** | `WAIT port, andMask [, xorMask]` | Evaluates arguments; raises Error 80 | `_DISPLAY`, `_LIMIT` |
| **`PEEK` / `POKE`** | `PEEK(addr)`, `POKE addr, data` | Accepts flat 64-bit virtual addresses and raises Error 80 for legacy DOS offsets | Native memory access, `_MEMGET`, `_MEMPUT` |
| **`IOCTL`** | `IOCTL [#]fileNumber, string` | Evaluates arguments; raises Error 80 (Error 52 if closed) | OS APIs via `DECLARE LIBRARY` |
| **`IOCTL$`** | `var$ = IOCTL$([#]fileNumber)` | Evaluates argument; raises Error 80 (Error 52 if closed); returns `""` | OS APIs via `DECLARE LIBRARY` |

---

## 2. Hardware I/O Ports: `INP`, `OUT`, and `WAIT`

### Background

In real-mode MS-DOS on Intel x86 processors, `INP` and `OUT` executed the x86 `IN` and `OUT` assembly instructions, transferring raw bytes to and from the CPU's 16-bit hardware port address space. `WAIT` repeatedly polled a port in a busy loop until a masked bit condition was met.

On modern 64-bit operating systems (Windows NT, Linux, macOS), user-mode code executes in CPU Ring 3 (IOPL=0), where raw `IN` and `OUT` machine instructions trigger an immediate CPU General Protection Fault (`EXCEPTION_PRIVILEGED_INSTRUCTION` or `SIGSEGV`). Furthermore, modern cross-platform targets such as **ARM64** have no hardware port address space or I/O port instructions whatsoever.

### Modern Equivalents

Most legacy uses of `INP`, `OUT`, and `WAIT` were workarounds for missing features in classic QuickBASIC:

| Legacy Operation | Classic DOS Code | Modern QBX64 Replacement |
| :--- | :--- | :--- |
| **Set Palette Color** | `OUT &H3C8, c : OUT &H3C9, r : OUT &H3C9, g : OUT &H3C9, b` | `_PALETTECOLOR c, _RGB32(r * 4, g * 4, b * 4)` or `PALETTE` |
| **Read Palette Color** | `OUT &H3C7, c : r = INP(&H3C9) : g = INP(&H3C9) : b = INP(&H3C9)` | `_PALETTECOLOR(c)` |
| **Wait for Retrace (VBLANK)** | `WAIT &H3DA, 8` or `WHILE (INP(&H3DA) AND 8) = 0 : WEND` | `_DISPLAY` (with hardware VSync) or `_LIMIT 60` |
| **Direct Keyboard Scancode** | `k% = INP(&H60)` | `_KEYDOWN(scancode)` or `_KEYHIT` / `INKEY$` |
| **PC Speaker Sound** | `OUT &H61, ...` | `SOUND freq, duration` or `PLAY "..."` |
| **FM Synthesis / AdLib** | `OUT &H388, reg : OUT &H389, val` | `_SNDOPEN` / `_SNDRAW` |

---

## 3. Segmented Memory: `DEF SEG`, `VARSEG`, `VARPTR`, `SADD`, `VARPTR$`

In 16-bit real-mode MS-DOS, memory was addressed via 16-bit segment registers and 16-bit offsets (`segment * 16 + offset`).

In QBX64:

- All memory pointers are flat 64-bit virtual memory addresses (`intptr_t` / `uintptr_t`).
- **`VARPTR(v)`** and **`SADD(s$)`** return flat 64-bit addresses as `_OFFSET` (`intptr_t`), compatible with `_OFFSET(v)`.
- **`VARSEG(v)`** and **`DEF SEG`** are obsolete in a flat address space; they evaluate their arguments and raise **Error 80 (`Feature removed`)**.
- **`VARPTR$(v)`** returns a portable 24-character token descriptor (`\x01VAR:<type>:<hex_ptr>;`) encoding the flat pointer address. This is natively decoded and dereferenced by `DRAW` and `PLAY` for variable commands (e.g. `DRAW "X" + VARPTR$(cmd$)` or `PLAY "T=" + VARPTR$(tempo%)`).
- **`PEEK`** and **`POKE`** accept flat 64-bit memory addresses. Legacy DOS offsets in the range `0` through `65535` raise Error 80, as do their sign-extended `INTEGER` forms in the range `-32768` through `-1`. For example, both `&HA000` and `&HA000&` raise Error 80 when used as an address.

For full details on 64-bit pointer semantics, C FFI integration, and the `VARPTR$` dynamic token format with `DRAW` and `PLAY`, see [pointers.md](pointers.md).

---

## 4. Software Interrupts and Machine Code: `INTERRUPT`, `INTERRUPTX`, `ABSOLUTE`

- **`INTERRUPT` / `INTERRUPTX`**: In QuickBASIC 4.5, these procedures were not built into the compiler; they required linking `qb.lib` / `qbx.lib` and including `qb.bi` / `qbx.bi`. QBX64 follows this exact model: `INTERRUPT` and `INTERRUPTX` are defined in `inc/qb.bi` and `inc/qbx.bi` and implemented in the runtime library. When called, they raise **Error 80 (`Feature removed`)**. Modern OS interaction should be performed through C functions declared with `DECLARE LIBRARY`.
- **`ABSOLUTE`**: In QuickBASIC, `CALL ABSOLUTE [args,] offset` jumped directly into 16-bit x86 machine code in memory. In QBX64, `ABSOLUTE` is a built-in statement that checks that all arguments are numeric, evaluates them for side-effects, and raises **Error 80 (`Feature removed`)**.

---

## 5. Character Device Control: `IOCTL` and `IOCTL$`

### Background

In 16-bit real-mode MS-DOS, `IOCTL` and `IOCTL$` interfaced with DOS Interrupt `21h`, Function `44h` (Subfunctions `03h` Write and `02h` Read) to exchange string commands (up to 32,767 bytes) directly with installed character device drivers (such as specialized industrial controllers or memory drivers). Regular files and standard devices (`COM1`, `LPT1`, disk drives) were explicitly not supported.

### Behavior in QBX64

Modern 64-bit operating systems do not support 16-bit real-mode MS-DOS device drivers.

- The compiler fully recognizes `IOCTL [#]fileNumber, command$` and `IOCTL$([#]fileNumber)` so vintage source code parses and compiles cleanly.
- At runtime, if `fileNumber` does not refer to an open file, QBX64 raises **Runtime Error 52 (`Bad file name or number`)**, matching standard DOS behavior.
- If the file is open, QBX64 evaluates all arguments for side-effects and raises **Runtime Error 80 (`Feature removed`)**. If trapped with `ON ERROR`, `IOCTL$` returns an empty string `""`.
- For interacting with modern OS devices or making kernel `ioctl()` / `DeviceIoControl()` calls, developers should use `DECLARE LIBRARY` bindings.
