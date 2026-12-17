# `RUN` and `CHAIN` Statements

In QBX64, the `RUN` and `CHAIN` statements provide program control transfer, in-process execution restarts, and out-of-process application handoffs.

---

## Syntax

```basic
RUN [line_number | filespec$][, command_parameters$]
CHAIN moduleName$[, command_parameters$]
```

### Supported Forms

| Statement Form | Description |
| :--- | :--- |
| `RUN` | In-process program restart: resets all variables, closes all files, restores DATA, resets error/PRNG state, and restarts execution from the first statement of the main module. |
| `RUN line_number` | In-process restart to label: performs complete state reset and restarts execution at the designated numeric line number label in the main module. |
| `RUN filespec$` | Launches an external executable, waits for it to finish, and exits with its status. |
| `RUN filespec$, command_parameters$` | Launches an external executable passing parsed command line arguments. |
| `CHAIN moduleName$` | Transfers `COMMON` values to another executable. The caller waits for the child to finish and exits with its status. |
| `CHAIN moduleName$, command_parameters$` | Out-of-process handoff with command line arguments passed to the launched module. |

---

## 1. In-Process Program Restart (`RUN [line_number]`)

When invoked without arguments or with a numeric line number label, `RUN` executes an in-process restart:

1. **Stack Unwinding:**
   - A lightweight `QBX::System::RunRestartException` is thrown at the call site.
   - All active procedure calls (`SUB`, `FUNCTION`, `DEF FN`), event handlers, and local scopes unwind cleanly through standard C++ RAII with zero stack frame leakage.
   - Unwinding is caught at the root module level in `qbx_main()`.

2. **State & Subsystem Reset:**
   - **Variables:** All global, procedure, static, and shared variables are zero-initialized or cleared to empty strings. Dynamic arrays are deallocated; fixed arrays are zero-initialized.
   - **Files:** All active file handles and devices are flushed and closed via `QBX::IO::CloseAll()`.
   - **DATA Store:** The `DATA` read pointer is restored to the first `DATA` entry in the program (`QBX::DataStore::Restore(0)`).
   - **Error Handling:** All error tracking flags (`ERR`, `_ERRORLINE`, active handler stack) are reset via `QBX::Error::Reset()`.
   - **Random Number Generator:** The PRNG seed is restored to its initial state via `QBX::Random::Reset()`.

3. **Dispatch Target:**
   - `RUN`: Re-enters statement 1 at the beginning of the main module.
   - `RUN line_number`: Evaluates the numeric target at compile time, verifies its existence in the module's label table (raising a compile-time error if undefined), and branches directly to the target line number label upon restart.

---

## 2. Out-of-Process Execution (`RUN filespec$` & `CHAIN moduleName$`)

When a string expression is supplied as the first argument, `RUN` and `CHAIN` perform an external process handoff:

1. **Executable Resolution:**
   The target string is resolved in the following priority order:
   1. Exact match at specified path (absolute or relative to current directory).
   2. Path with `.exe` extension appended (if not already present).
   3. Path relative to the application's executable directory (`_STARTDIR$`).
   4. Executable search across the system `PATH` environment variable (`SearchPathA` on Windows, `:`-delimited parsing on POSIX).

2. **Validation & Errors:**
   - If the target string is empty, Runtime Error 5 (`Illegal function call`) is raised.
   - If the executable cannot be resolved or does not exist, Runtime Error 53 (`File not found`) is raised. Trappable via `ON ERROR GOTO`.

3. **Argument Tokenization:**
   - If `command_parameters$` is supplied, it is tokenized into discrete arguments respecting quoted string literals (e.g. `"arg1 \"nested arg\" arg3"`).

4. **Process Launch & Caller Exit:**
   - All open files and devices are closed (`QBX::IO::CloseAll()`).
   - The parent waits for the child process to finish.
   - The parent exits with the child's exit status via `EndException`.

### COMMON transfer

`CHAIN` writes the main module's `COMMON` values to a temporary binary file and passes its path in the child's `QBX_COMMON_FILE` environment variable. The child reads and removes the file at startup and restores each block by declaration position. Blank `COMMON` uses an empty block name. The optional `command_parameters$` argument supplies the child's command-line arguments.

The runtime uses the system temporary directory and falls back to the current directory if it cannot resolve that directory. A `CHAIN` with no `COMMON` data to transfer can launch without a writable temporary directory.

If creating, writing, or closing the snapshot fails, the caller can trap the error with `ON ERROR GOTO`. The caller's files and variables remain available to the handler, and `RESUME` retries the `CHAIN` statement. The runtime raises error 61 for a full disk, 70 for denied access or write protection, and 75 for other snapshot file access failures.

---

## QuickBASIC 4.5 & QB64-PE Differences

- **16-Bit Real-Mode Memory Overlays:** In legacy MS-DOS QuickBASIC, `CHAIN` performed an in-memory overlay that preserved `COMMON` variables across distinct executable modules. In modern 64-bit protected memory architectures with separate address spaces, raw memory overlay is obsolete; `CHAIN` in QBX64 is implemented as a clean process handoff with executable resolution and argument forwarding.
- **QB64-PE Divergence:** QB64-PE does not implement `RUN [line_number]` or command-line parameters on `CHAIN`. In QBX64, `RUN` and `CHAIN` are fully first-class statements with comprehensive compile-time syntax and semantic validation.
