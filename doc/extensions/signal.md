# `ON SIGNAL` and `SIGNAL` Event Handling & IPC

QBX64 provides full, cross-platform signal trapping, queuing, and inter-process event communication for Microsoft PDS 7.1 / VBDOS `ON SIGNAL` and `SIGNAL` statements across **Windows**, **Linux**, and **macOS**, supporting both event trapping control (`SIGNAL ON|OFF|STOP`) and signal raising / inter-process IPC (`SIGNAL sig [, pid]`).

---

## 1. Background & Architecture

Microsoft BASIC PDS 7.1 introduced `ON SIGNAL(sig%) GOSUB {label | 0}` and `SIGNAL[(sig%)] {ON | OFF | STOP}` for multitasking environments (such as OS/2 Protected Mode), allowing programs to trap asynchronous system events, interrupts, and user signals.

In QB64-PE, signals and POSIX/Windows asynchronous OS events were unsupported.

QBX64 implements full modern cross-platform support using async-signal-safe primitives and seamless integration into the event dispatcher:

- **Windows**: Traps console events (`CTRL_C_EVENT`, `CTRL_BREAK_EVENT`, `CTRL_CLOSE_EVENT`, `CTRL_LOGOFF_EVENT`) via `SetConsoleCtrlHandler`. Cross-process signaling uses `GenerateConsoleCtrlEvent`.
- **POSIX (Linux & macOS)**: Traps operating system signals (`SIGINT`, `SIGPIPE`, `SIGTERM`, `SIGQUIT`, `SIGUSR1`, `SIGUSR2`, `SIGHUP`) via `sigaction` with `SA_RESTART`. Cross-process signaling uses `kill(pid, sig)`.
- **Async-Signal Safety**: OS signal handlers only update atomic event flags and wake the event loop. The actual BASIC AST handler thunk (`__qbc_signal_handler_<label>()`) is executed synchronously on the BASIC program thread at statement checkpoints or delay wakes.

---

## 2. Signal Numbers & Mapping

Signals are identified by 1-based integer indices, aligning with Microsoft PDS 7.1 conventions and modern POSIX/Windows signals:

| Signal Index | PDS 7.1 Convention | POSIX Signal | Windows Console Event / Meaning |
| :---: | :--- | :--- | :--- |
| **`1`** | `SIGINTR` | `SIGINT` | `CTRL_C_EVENT` (Ctrl+C interrupt) |
| **`2`** | `SIGBROKENPIPE` | `SIGPIPE` | Broken pipe / disconnected stream |
| **`3`** | `SIGKILLPROCESS` | `SIGTERM` | `CTRL_CLOSE_EVENT` / Termination request |
| **`4`** | `SIGBREAK` | `SIGQUIT` | `CTRL_BREAK_EVENT` / Ctrl+Break interrupt |
| **`5`** | `SIGFLAGA` | `SIGUSR1` | User Signal 1 / Process Flag A |
| **`6`** | `SIGFLAGB` | `SIGUSR2` | User Signal 2 / Process Flag B |
| **`7`** | `SIGFLAGC` | `SIGHUP` | `CTRL_LOGOFF_EVENT` / Hangup |

---

## 3. Syntax & Statements

### `ON SIGNAL`

Registers an event handler label for a specific signal, or unregisters the handler:

```basic
ON SIGNAL(sig%) GOSUB {linelabel | 0}
```

- `sig%`: Numeric expression (1 to 7).
- `linelabel`: Target line label for the event handler routine.
- `0`: Unregisters the handler and disables trapping for signal `sig%`.

### `SIGNAL` (Trapping Control)

Controls event trapping state:

```basic
SIGNAL[(sig%)] {ON | OFF | STOP}
```

- If `sig%` is omitted, the statement affects **all signals**.
- **`ON`**: Enables event trapping. If any signals occurred while in `STOP` state, the handler is invoked immediately.
- **`OFF`**: Completely disables trapping for the specified signal(s). Any occurrences while `OFF` are discarded and never queued.
- **`STOP`**: Suspends handler invocation. Occurrences while `STOP`ped are remembered in an internal queue and executed sequentially once `SIGNAL ON` is next executed.

### `SIGNAL` (Raising Signals & IPC)

Raises an event signal in the current process or sends a signal to another process:

```basic
SIGNAL sig% [, pid&]
CALL SIGNAL(sig% [, pid&])
```

- In accordance with standard BASIC procedure and statement invocation rules:
  - Bare statement invocation requires unparenthesized arguments: `SIGNAL sig% [, pid&]`. Parenthesizing the argument list without `CALL` (e.g. `SIGNAL(5, 0)`) raises a compile-time syntax error.
  - Calling with `CALL` or `CALLS` strictly requires enclosing arguments in parentheses: `CALL SIGNAL(sig% [, pid&])`.
- `sig%`: Numeric signal identifier (1 to 7).
- `pid&` (optional): Target process ID. When omitted or `0`, triggers the signal on the current process immediately. On Windows, signals `1` (`CTRL_C_EVENT`) and `4` (`CTRL_BREAK_EVENT`) are routed via `GenerateConsoleCtrlEvent` to process group `pid&`. On POSIX systems, `kill(pid, sig)` is dispatched.

---

## 4. Execution Semantics & Re-entrancy Prevention

1. **Automatic `STOP` during Handler Execution**:
   - When a signal trap occurs, QBX64 automatically puts that signal into the `STOP` state before invoking the handler subroutine. This prevents recursive re-entrancy if another matching signal arrives while the handler is still executing.
2. **Automatic `ON` upon `RETURN`**:
   - Executing `RETURN` from the signal handler automatically restores `SIGNAL(sig%) ON`, draining any signals that arrived while the handler was running, unless `SIGNAL(sig%) OFF` was explicitly executed inside the handler.
3. **AST Cloning & Unstructured Control Flow**:
   - Global signal handlers are emitted as dedicated thunk functions (`__qbc_signal_handler_<label>()`) duplicating the module AST to preserve unstructured control flow (`GOSUB`, labels) without corrupting C++ stack unwinding.
4. **Statement Checkpoint Dispatch**:
   - Signal checks occur at the end of each BASIC statement checkpoint and immediately interrupt blocking delays (`SLEEP`, `_DELAY`) or timer waits (`WaitForTimer`).
