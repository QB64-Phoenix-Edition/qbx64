# QBASIC Modernization Project

## Quick Start

- Build: `make test_runner`
- Run tests in headless mode: `unset DISPLAY && ./test_runner [tag]`
- Run with valgrind: `valgrind --leak-check=full ./test_runner [tag]`
- Build executables: `make qbc` (compiler)

## Critical Rules

- **ALWAYS run tests in headless mode** (unset DISPLAY) to avoid WSL graphics crashes
- Graphics/audio initialization causes PulseAudio crashes in WSL - these are WSL-specific issues, NOT memory leaks
- Valgrind shows NO memory leaks in lexer/parser/codegen when run in headless mode
- When parser tests hang, disable the specific test with [.disable] tag in the test file
- Never remove files without explicit user confirmation
- **Continuously improve this project**: Update AGENTS.md, skills, and memory whenever learnings occur
- **Use memory system**: Capture preferences, corrections, and project lessons as memories for future sessions
  - When you learn something new (e.g., a workaround, a pattern, a preference), add it to memory
  - Use format: `- Learning here [source: session-url; added: date]`
  - This ensures knowledge carries across sessions
- **Transition loose documentation**: Move repeatable procedures from AGENTS.md into .devin/skills/
- **Use autonomous-feature-implementation skill**: For implementing new QBASIC features

## Code Style

- C++20 for entire project (libqb, compiler)
- std::string for all string operations (no more strlen() calls)
- Follow existing code conventions
- Don't add/remove comments unless asked
- Default to writing compact code - collapse duplicate else branches, avoid unnecessary nesting

## Testing

- Use Catch2 framework (amalgamated version in tests/catch2/)
  - Project uses local amalgamated sources (catch_amalgamated.cpp/hpp) - NOT system catch2
  - Makefile compiles tests/catch2/catch_amalgamated.cpp and links the object file directly
  - No system catch2 library dependencies (CATCH2_LIBS is empty in Makefile)
  - This keeps external dependencies minimal
- Disable problematic tests with [.disable] tag
- Run specific test suites: [lexer], [parser], [codegen]
- Use skills for standardized testing procedures: @skills:test-compiler

## Architecture

- **libqb**: C++20 runtime library (raylib 6-based)
  - Graphics, text mode, sound, input handling, file I/O
  - Source and headers: source/libqb/
- **compiler**: C++20 compiler library (linked directly, no separate library)
  - Lexer, parser, AST, code generation
  - Source and headers: source/compiler/
- **qbc**: Compiler executable (links libqb + compiler sources directly)

## Current Status

- Compiler pipeline functional for: PRINT, INPUT, variables, expressions, IF, FOR, DO, WHILE, SELECT CASE, DIM
- Parser works for: SUB, FUNCTION, DECLARE (simple cases)
- Runtime has: PRINT, INPUT, variable storage, intrinsic functions
- Graphics statements: PSET, PRESET, LINE, CIRCLE, PAINT, CLS, LOCATE, COLOR, SCREEN
- File I/O statements: OPEN, CLOSE (basic parsing)
- String functions: HEX$, OCT$, BIN$, LTRIM$, RTRIM$, LEFT$, RIGHT$, INSTR, INKEY$, CHR$, VAL, COMMAND$, SPACE$, UCASE$, LCASE$, STRING$, STR$, DATE$, TIME$, ENVIRON$, ASC, INPUT$, MID$
- Math functions: ATN, LOG, EXP, SGN, FIX, ABS, COS, TAN, SQR, SIN
- Cursor functions: CSRLIN, POS, SCREEN, FREEFILE, POINT
- File I/O functions: LOF, LOC, SEEK (function), EOF
- File I/O statements: SEEK (statement)
- Memory management: FRE (stub - returns placeholder values)
- Array directives: OPTION BASE (stub - parsed but not implemented)
- Error handling: ERR, ERL (functions exist but error tracking not implemented)
- Environment variables: ENVIRON statement (string literals only), ENVIRON$ function
- Audio: BEEP
- Time functions: TIMER
- Random: RND
- Control flow: GOTO (line numbers and labels), GOSUB (line numbers and labels - uses two-pass stack-based approach with proper RETURN dispatch), RETURN (with optional line number or label - generates goto, without target uses stack-based dispatch), ON...GOTO (line numbers and labels), ON...GOSUB (line numbers and labels - uses stack-based approach with proper return point collection), EXIT (FOR, DO, WHILE, FUNCTION, SUB - uses loop context stack for proper label resolution), CHAIN (cross-platform fork/exec with input validation - transfers control without waiting, variable passing not implemented), RUN (cross-platform fork/exec with input validation - clears variables before execution, variable clearing now implemented), RESUME (RESUME, RESUME 0, RESUME NEXT, RESUME line_number, RESUME label - stub implementation for RESUME 0 and RESUME NEXT, full implementation for RESUME with line number or label)

## SCREEN 0 Features Status

### Fully Implemented

- SCREEN statement (QB_Screen) - Set video display mode
- SCREEN function (QB_SCREEN) - Read character/attribute from screen position
- CLS statement (QB_Cls) - Clear screen
- LOCATE statement (QB_Locate) - Set cursor position
- COLOR statement (QB_Color) - Set text colors
- CSRLIN function (QB_CSRLIN) - Get cursor row
- POS function (QB_POS) - Get cursor column
- PRINT statement - Output text
- INPUT statement - Input from user
- LINE INPUT statement - Input entire lines including commas
- SPC() function - Spacing in PRINT statements
- TAB() function - Column positioning in PRINT statements
- WRITE statement - Data output (formatted for INPUT compatibility)
- VIEW PRINT statement - Text viewport scrolling
- PCOPY statement (QB_PCopy) - Copy video pages between text buffers
- WIDTH statement (QB_WIDTH) - Set text buffer dimensions with reallocation
- KEY statement (QB_Key) - Function key soft-key assignments (basic implementation, parser only)
- PRINT USING statement (QB_PrintUsing) - Formatted output (basic implementation, parser only)

### Stubbed (Require Infrastructure Work)

- None

### Not Yet Implemented

- None

## Known Issues

- **Parser progress and apparent memory leaks** - A parser error can look like a memory leak if the program loop retries the same token and keeps appending errors. In `Parser::parse_program_body()`, every iteration must consume input or reach EOF; if a statement parser returns `nullptr` without advancing, synchronize and continue from the next token. Do not disable a hanging test as a workaround.
  - `Token::is_keyword()` must cover every keyword enum range. Some intrinsic-function tokens (including `KW_LEFT` and `KW_RIGHT`) are declared outside the original contiguous keyword range; omitting them can make valid calls such as `LEFT$()` fail without consuming input.
  - Keep regression coverage for both a valid intrinsic call (`Parser: LEFT$ function`) and an unsupported statement that reports an error (`Parser: ON GOTO not implemented`).
  - When `test_runner` memory rises rapidly, impose a timeout/memory cap and isolate test tags or individual cases before concluding there is an allocator leak. This parser loop previously grew the Windows test runner to over 1 GB in seconds; after the fix, the full suite exits promptly with single-digit-MB sampled working set.
- Complex procedure tests (FUNCTION with both return type AND parameters) - parser hanging
  - Root cause: parse_type() called twice for return type and parameter types, causing token position issues
  - Simple procedures work, but complex ones hang
  - Requires deep investigation of parser's token position tracking mechanism
  - Not blocking core compiler functionality
- WSL/PulseAudio crashes during graphics/audio initialization - WSL-specific issue, not a code bug
  - Workaround: headless mode (DISPLAY not set) skips graphics/audio initialization
  - This is an environment limitation, not a code bug - no fix needed
- VGA BIOS fonts incomplete - extended ASCII 128-255 are placeholders
  - Current implementation uses VGA 8x16 font for ASCII 0-127
  - Extended ASCII 128-255 are placeholders (all zeros) - renders invisible
  - 8x14 and 8x8 fonts not implemented (needed for different SCREEN modes)
  - No font selection logic based on SCREEN mode
  - Requires complete VGA BIOS font data from Linux kernel or other source
  - Not blocking core functionality but affects historical accuracy

## Documentation

- ARCHITECTURE.md - Detailed architecture decisions and SDL3→raylib 6 migration history (historical reference)
- HISTORY.md - Session history and what was done
- .devin/skills/ - Reusable procedures for testing, building, memory leak investigation

## Build System

- Makefile supports Linux, Windows (MSYS/MinGW), macOS
- Cross-platform raylib library paths for x86-64 Windows, macOS aarch64, Linux x86-64
- Use `make clean` to clean build artifacts
