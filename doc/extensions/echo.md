# The `_ECHO` Statement

In QBX64, the `_ECHO` statement provides a universal, formatted stream to the standard output stream (`stdout`). It shares the complete syntax, expression capabilities, and formatting behavior of the BASIC `PRINT` statement while maintaining dedicated, unconditional routing to `stdout`.

---

## Motivation & Divergence from QB64-PE

In baseline QB64-PE:

- `_ECHO` is only permitted when the `$CONSOLE` or `$CONSOLE:ONLY` metacommand is active. Calling `_ECHO` in a standard windowed program without `$CONSOLE` is either disallowed or ignored.
- `_ECHO` accepts only a single expression, and that expression must be a string (`_ECHO "text"` or `_ECHO text$`). Outputting numeric values requires manual conversion via `STR$()`.
- `_ECHO` does not support expression lists, comma/semicolon separators, trailing newline suppression, `USING` clauses, or print directives (`SPC`, `TAB`).

In **QBX64**:

- **Universal Availability:** `_ECHO` is available and functional **at all times** in all execution modes. Even in pure windowed OpenGL/graphics applications without `$CONSOLE`, `_ECHO` writes directly to `stdout`. This enables seamless diagnostic logging, piping, and headless CLI integration.
- **Full `PRINT` Parity:** `_ECHO` supports arbitrary expression lists with `,` and `;` delimiters, numeric formatting with standard BASIC padding, automatic semicolon insertion between adjacent tokens, trailing newline suppression, `_ECHO USING`, and `SPC(n)` / `TAB(n)` directives.

---

## Syntax

```basic
_ECHO [expression_list]
_ECHO USING format_string$; expression_list
```

### Supported Forms

| Statement Form | Description |
| :--- | :--- |
| `_ECHO` | Emits a newline to `stdout`. |
| `_ECHO expr` | Evaluates `expr` and writes its formatted representation with a trailing newline. |
| `_ECHO expr1; expr2; ...` | Concatenates and outputs adjacent expressions without additional padding. |
| `_ECHO expr1, expr2, ...` | Advances to the next 14-column tab stop between expressions. |
| `_ECHO expr;` | Suppresses the trailing newline, leaving the cursor position ready for subsequent outputs. |
| `_ECHO expr1 expr2` | Auto-inserts a semicolon between adjacent printable tokens (`_ECHO "A" "B"` outputs `AB`). |
| `_ECHO SPC(n); expr` | Emits `n` space characters to `stdout`. |
| `_ECHO TAB(n); expr` | Advances the cursor to column `n` (1-indexed) on `stdout`. |
| `_ECHO USING fmt$; expr...` | Formats the expressions according to the template mask `fmt$`. |

---

## `_ECHO` vs `PRINT`

| Behavior | `PRINT` | `_ECHO` |
| :--- | :--- | :--- |
| **Default Target** | Active graphics page / canvas (`_DEST`) | Standard output (`stdout`) |
| **Console Output** | Only under `$CONSOLE:ONLY` or `_DEST _CONSOLE` | **Always** unconditionally |
| **File Redirection** | Supports `PRINT #n, ...` | Not permitted (`_ECHO #n` produces compile error) |
| **Form Factor** | Full expression lists, `USING`, `SPC`, `TAB` | Full expression lists, `USING`, `SPC`, `TAB` |

---

## Type Formatting Rules

- **Numbers:** Numbers are printed with standard BASIC spacing: positive numbers and zero include a leading space, negative numbers include a leading minus sign (`-`), and all numbers have a trailing space appended unless formatted via `USING`.
- **Strings:** Strings are printed literally without quotation marks or surrounding padding.
- **Booleans:** Evaluated and printed as BASIC integer truth values (`-1` for `TRUE`, `0` for `FALSE`).

---

## Examples

### Basic Expressions and Separators

```basic
_ECHO "Starting diagnostics..."
_ECHO "Progress: "; 25; "% completed"
_ECHO "Col 1", "Col 2", "Col 3"
_ECHO "Status: ";
_ECHO "READY"
```

Output:

```text
Starting diagnostics...
Progress:  25 % completed
Col 1         Col 2         Col 3
Status: READY
```

### Formatted Output with `_ECHO USING`

```basic
_ECHO USING "Item: & | Price: $###.##"; "Widget"; 19.95
_ECHO USING "Count: ###"; 42;
_ECHO USING " | Ratio: ##.###"; 0.125
```

Output:

```text
Item: Widget | Price: $ 19.95
Count:  42 | Ratio:  0.125
```

### Console-Free CLI Logging

```basic
' In a graphics application without $CONSOLE
SCREEN 13
_ECHO "Window initialized; graphics mode active."
' stdout can be redirected or piped from the parent shell
```

---

## Related Tests

- `tests/compile_tests/console/echo.bas`
- `tests/compile_tests/console/echo_basic.bas`
- `tests/compile_tests/console/echo_using.bas`
- `tests/compile_tests/console/echo_tab_spc.bas`
- `tests/compile_tests/console/echo_no_console.bas`
- `tests/compile_tests/console/echo_file_err.bas`
