# QB64-PE Limit-Removing Compiler & IDE Rewrite

**Context and Operating Constraints**

## Project Overview

This is a **limit-removing surgical compiler rewrite project**.

The primary objective is to **re-implement the complete BASIC-side of the QB64-PE compiler**, followed by the **IDE**, using a **professional, modular, and maintainable architecture**—unlike the legacy approach found in the `gold_source` directory.

QB64-PE currently integrates the compiler and IDE into a **single executable**. While this rewrite will initially follow that model, the architecture **must allow clean separation into multiple executables** at a later stage.  
As such, **shared, reusable, and modular code is mandatory**.

This project will **not be completed in a single iteration**. It is explicitly expected to evolve over **multiple incremental iterations**, all of which will be performed **exclusively on Ubuntu Linux**.

---

## Repository Constraints

### Allowed Modifications

- You **may only modify code inside the `source/` directory at the repository root**
- You are **free to reorganize, refactor, or replace** anything inside `source/`
- You **must follow the best practices defined in this document**
- Other files in the repository **may change organically** as a result of running `make`

### Forbidden Modifications

- No direct edits outside `source/` (except via build artifacts)
- Do **not** modify repository structure outside permitted scope
- If an exception to this is needed, then ask me for approval. And I will decide on a case-to-case basis.

---

## Gold Source and Sources of Truth

The following directories are **authoritative references**:

- `gold_source/` — legacy implementation (you are encouraged to study it)
- `internal/help/` — official documentation
- `tests/` — test suite and expected behavior

You are **explicitly encouraged to cheat** by studying `gold_source`, but:

- **Do not copy code directly**
- Re-implement logic using **cleaner, better-designed approaches**
- Improve structure, clarity, and maintainability

---

## Gold Compiler Binary

A working reference compiler binary is provided:

- `qb64pe_gold.exe` (Linux ELF despite `.exe` extension)
- The extension exists only to satisfy `.gitignore`

### Notes

- This binary represents a **known-good compiler**
- It is generated from C++ files located in `internal/source`
- QB64-PE is **self-hosting**
- `internal/source` is generated via a GitHub workflow
- The compiler generates C++ files into `internal/temp`, `internal/temp2`, `internal/temp3` ...

### Critical Requirement

Your rewritten compiler **must generate output into `internal/temp`**.

You may:

- Use the same format as `gold_source`
- Or introduce a better format (if needed)

### Build Hygiene

Before testing **either** compiler:

```sh
make OS=lnx clean
```

This **must always be done** before switching between `qb64pe_gold.exe` and your implementation.

---

## Cross-Platform Requirements

The compiler must function correctly on:

- Windows
- macOS
- Linux

### Platform-Specific Logic Rules

- **Do NOT use precompiler / metacommand conditional code**
- Output files (which will eventually make it's way into internal/source once this project is a success) must be portable and reusable across platforms
- Use the `_OS$` keyword for runtime OS differentiation (as in `gold_source`)

---

## Source Code Organization

### File Structure Rules

- `qb64pe.bas` **must remain directly under `source/`**
- It must be the **only `.bas` file**
- All other files must be `.bi`
- Use **snake_case** for filenames  
  Example: `lexer.bi`, `code_generator.bi`

### Namespacing

- Use **pseudo-namespaces**
- Each namespace must live in **one `.bi` file**
- Guard all `.bi` files with:

```basic
$INCLUDEONCE
```

- Subdirectories are allowed for logical grouping  
  Example: `source/code_generator/`

---

## Required Compiler Directives

The following **must appear at the top of `qb64pe.bas`**, without comments:

```basic
$CONSOLE
_DEFINE A-Z AS LONG
OPTION _EXPLICIT
'$STATIC
OPTION BASE 1
```

## Behavioral Implications

- Enable CONSOLE usage and output
- All variables default to LONG
- All variables must be explicitly declared
- Arrays are static unless explicitly REDIM
- Array lower bounds default to 1

---

## Arrays and Types

### Array Rules

- Arrays **must always declare both bounds**

```basic
REDIM Preprocessor_IncludeFile(0 TO 1000) AS STRING
```

### TYPE Symbols

- **Never use type symbols** (`%`, `%%`, `&`, `!`, `#`)
- Always use `AS TYPE`

### Functions

QB64-PE does not allow AS TYPE for function return values. Therefore, type symbols are allowed **only** in function names:

```basic
FUNCTION Lexer_GetCharacter$ (stopOnError AS _BYTE)
```

---

## Naming Conventions

### Namespaces

- The project use a pseudo-namespace approach since QB64-PE does not support real namespaces.
- A namespace name could be either "CamelCase" or "UPPERCASE". See below for examples.
- It should not contain any underscores.
- However:
  - It may being with double underscore "__" if the global identifier is private.
  - It may be followed by a single underscore "_" to separate the namespace name from the identifier name.

### Files

- `namespace.bi`
- `snake_case.bi`

### Functions & Subs

- `Namespace_VerbNoun`
- `ProperCamelCase`

### Global and Include Global Constants

- `NAMESPACE_CONST_NAME`
- `UPPER_SNAKE_CASE`

### Global and Include Global TYPES

- `Namespace_TypeName`
- `ProperCamelCase`

### Global and Include Global Variables

- `Namespace_VarName`
- `ProperCamelCase`

### Local Variables

- `lowerCamelCase`

### Global and Include Global Identifiers

- If a FUNCTION, SUB, CONSTANT, TYPE, VARIABLE must be private and yet must be put in the global scope for main source or include source to share prefix `__` to the name. Example: __lexer_FileName. QB64-PE reserves a single underscore for built-in extended keywords and constants.

---

## Identifier Length Limitation

- Current limit: **40 characters**
- Do not exceed this limit for now
- Removal/increase is a **secondary goal**

---

## Built-In Constants and Operators

- Use `_TRUE`, `_FALSE`, `_SIZE_OF_*`, `_ERR_*`
- Defined in `internal/support/include/beforefirstline.bi`
- See the file for more constants that can be used

---

## Boolean and Logical Operations

- Prefer `_ANDALSO` and `_ORELSE`
- `AND`, `OR`, `XOR` are bitwise. Use them only when needed.
- Prefer `NOT` over `_NEGATE` unless boolean purity is required.

---

## Control Flow Rules

- Avoid single-line IFs except trivial cases
- Avoid GOTO and GOSUB
- Avoid recursion unless trivial (<9 depth)

## Conditional Expressions

- Use _IIF for simple, non-nested cases
- Avoid nesting _IIF

---

## Working with files

- Never using hardcoded file numbers. Always use FREEFILE to get a free file number.
- Close the file when it is no longer required.

## Performance and Style Guidelines

- Use `LEN(myStr) = 0` instead of `myStr = ""`
- Use _TRIM$(s) instead of LTRIM$(RTRIM$(s))
- Avoid magic numbers and literals
- Use `_ECHO` for temporary debug output
- Comments only for TODO/FIXME
- Use -j22 when running make. The system being used has 22 CPU cores.

---

## Compiler and IDE Goals

### Primary Goal

- Match behavior of `qb64pe_gold.exe`

### Secondary Goals

- Fix gold_source bugs
- Remove (or increase) 40-character identifier limit
- LEN(TYPE) support. Example LEN(LOG), LEN(MyUTD), LEN(_MEM).
- Support both number and constant for STRING * n and _BIT * n.
- DIM variable initialization at declaration. Example DIM X AS LONG = 2.
- Support fixed-length UDTs in arrays.

```basic
TYPE Student
    nam AS STRING
    age AS LONG
    grade(1 TO 10) AS SINGLE
END TYPE

$DYNAMIC
DIM Students(0 TO 10) AS Student
REDIM Students(0 TO 10) AS Student
```

---

## Final Notes

- Long-term iterative rewrite
- Gold behavior is authoritative; gold implementation quality is not
