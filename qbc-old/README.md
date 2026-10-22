# QBASIC Compiler

A modern QBASIC-compatible compiler written in C++20 with raylib 6 for graphics, input, and sound.

## Architecture

- **qbc** - Compiler that compiles BASIC to C++20 code and executables
- **libqb** - C++20 runtime library (raylib 6-based graphics, sound, runtime functions)
- **compiler** - C++20 compiler library (lexer, parser, AST, code generation)

## Building

```bash
make
```

This builds all libraries, executables, and the test suite.
On Windows with MinGW, use `mingw32-make` (or `make` from MSYS); executable targets such as `qbc` and `test_runner` produce `.exe` files.

### Prerequisites

- Clang
- make

## Usage

### Compiler

```bash
./qbc program.bas -o program
```

### Tests

```bash
make test
```

## Current Status

### Working

- ✅ Lexer (145 assertions in 17 test cases)
- ✅ Parser (statement parsing for 30+ statements)
- ✅ Code generator (412 assertions in 125 test cases)
- ✅ Runtime (graphics, sound, input, file I/O, arrays)

### BASIC Language Support

**Statements:** PRINT, INPUT, LET, DIM, IF...THEN...ELSE, IF blocks, FOR...NEXT, DO...LOOP, WHILE...WEND, SELECT CASE, GOTO, GOSUB, RETURN, END, STOP, EXIT, CLS, COLOR, SCREEN, LOCATE, PSET, PRESET, LINE, CIRCLE, PAINT, SLEEP, SOUND, BEEP, FILES, KILL, MKDIR, RMDIR, NAME, CHDIR, SYSTEM, CLEAR, ERASE, RANDOMIZE, LSET, RSET, OPEN, CLOSE

**Functions:** LEN, LEFT$, RIGHT$, MID$, INSTR, HEX$, OCT$, LTRIM$, RTRIM, CHR$, VAL, DATE$, TIME$, TIMER, RND, CSRLIN, POS, POINT, FREEFILE, TAB, ENVIRON$, SPACE$, UCASE$, LCASE$, STRING$, COMMAND$, LBOUND, UBOUND

**Math:** ATN, LOG, EXP, SGN, FIX, ABS, COS, TAN, SQR

**Types:** INTEGER, LONG, SINGLE, DOUBLE, STRING

## Development

See [AGENTS.md](AGENTS.md) for development guidelines and [ARCHITECTURE.md](ARCHITECTURE.md) for detailed architecture decisions and SDL3→raylib migration history.
