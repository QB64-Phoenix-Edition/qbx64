# `ON UEVENT`, `UEVENT`, and `SETUEVENT` User Event Handling

QBX64 provides full, cross-platform user event trapping, multi-channel queuing, and asynchronous event notification for Microsoft QuickBASIC 4.5, BASIC PDS 7.1, and VBDOS 1.0 `ON UEVENT`, `UEVENT`, and `SETUEVENT` statements, extended with **unlimited** dynamic user event channels and a public C/C++ native triggering API.

---

## 1. Background & Architecture

Microsoft QuickBASIC 4.5, BASIC PDS 7.1, and Visual Basic for MS-DOS introduced user-defined event trapping (`ON UEVENT GOSUB label`, `UEVENT ON|OFF|STOP`, and `SETUEVENT`) to allow BASIC programs to trap application-specific events triggered either from within BASIC or externally from linked C/assembly language libraries. In legacy QuickBASIC, only a single global user-event channel was supported.

In QB64-PE, `ON UEVENT`, `UEVENT`, and `SETUEVENT` are unsupported.

QBX64 implements complete backward compatibility for legacy single-event programs while extending the mechanism to support **unlimited dynamic user event channels**:

- **Backward Compatibility**: Omission of the channel argument preserves classic single-event semantics:
  - `ON UEVENT GOSUB label` and `SETUEVENT` default to channel `1`.
  - `UEVENT ON`, `UEVENT OFF`, and `UEVENT STOP` apply globally across all channels.
- **Unlimited Dynamic Channels**: Channels are identified by positive integers (`channel >= 1`). Channels are dynamically allocated on demand in a thread-safe sparse map (`std::unordered_map<int64_t, UEventSlot>`) with no fixed limit.
- **Strict FIFO Ordering**: Event triggers are preserved in exact chronological order across all channels via an internal FIFO event queue and deferred queue.
- **Zero Polling Overhead**: A lock-free atomic counter (`g_pendingCount`) allows the per-statement `QBC_ERROR_CHECK` macro to verify whether any events are pending without acquiring mutex locks.
- **Thread-Safe & Delay-Waking**: `SETUEVENT` and the native C/C++ API can be called safely from background threads, UI callbacks, or native libraries. Triggering an event immediately wakes sleeping threads (`SLEEP`, `_DELAY`) and timer wait loops (`WaitForTimer`).

---

## 2. Syntax & Statements

### `ON UEVENT`

Registers an event handler label for a user event channel, or unregisters the handler:

```basic
ON UEVENT[(channel%)] GOSUB {linelabel | 0}
```

- `channel%` (optional): 1-based integer expression identifying the event channel (`channel >= 1`). If omitted, defaults to channel `1`.
- `linelabel`: Target line label for the event handler routine.
- `0`: Unregisters the handler and disables trapping for the channel.

A bare `RETURN` from the handler continues where the event interrupted the program. `RETURN linelabel` or `RETURN linenumber` continues at the specified module-level destination, including when the event interrupted a procedure. A `GOSUB` called by the handler has its own return frame.

### `UEVENT` (Trapping Control)

Controls event trapping state:

```basic
UEVENT[(channel%)] {ON | OFF | STOP}
```

- If `channel%` is omitted, the statement affects **all channels** globally.
- **`ON`**: Enables event trapping. If any events occurred while in `STOP` state, the handler is invoked immediately in chronological FIFO order.
- **`OFF`**: Disables event trapping for the specified channel(s). Any occurrences while `OFF` are discarded and never queued.
- **`STOP`**: Suspends handler invocation. Occurrences while `STOP`ped are remembered in the FIFO queue and executed sequentially once `UEVENT ON` is next executed.

### `SETUEVENT` (Triggering Events)

Triggers a user event on the specified channel:

```basic
SETUEVENT [channel%]
CALL SETUEVENT[(channel%)]
CALLS SETUEVENT[(channel%)]
```

- `channel%` (optional): 1-based integer expression identifying the event channel (`channel >= 1`). If omitted, defaults to channel `1`.
- **Calling Conventions**:
  - Bare statement invocation requires unparenthesized arguments: `SETUEVENT [channel%]`. Enclosing arguments in parentheses without `CALL` (e.g. `SETUEVENT(1)`) raises a compile-time syntax error.
  - Calling with `CALL` or `CALLS` allows optional parenthesized arguments: `CALL SETUEVENT` or `CALL SETUEVENT(channel%)`.

---

## 3. C & C++ Native API

External C/C++ libraries, background worker threads, or native GUI dialogs can notify the BASIC program thread directly via the runtime API:

```cpp
#include "events/qbx_uevent.hpp"

// Trigger channel 1 (default)
SetUEvent();

// Trigger a specific channel
SetUEvent(42);

// Alternative C ABI alias
QBX_SetUEvent(42);
```

Both functions are thread-safe, non-blocking, and immediately notify the BASIC main loop and timer condition variables to wake active `SLEEP` and `_DELAY` loops.

---

## 4. Execution Semantics & Re-entrancy Prevention

1. **Automatic Anti-Reentrancy**:
   - When a user event handler begins execution, the channel is marked as active (`inHandler`). If additional triggers for that same channel occur while the handler is executing, they are queued in `pendingCount` / `deferredQueue` rather than corrupting or re-entering the handler.
2. **Automatic Drain upon `RETURN`**:
   - When the handler executes `RETURN`, `QBX::UEvent::EndHandler(channel)` automatically clears the in-handler flag and transfers any pending events into the ready queue, immediately firing subsequent events in FIFO order.
3. **AST Cloning & Unstructured Control Flow**:
   - Handlers are generated as AST thunks (`__qbc_uevent_handler_<label>()`) duplicating the module AST to permit legacy `GOSUB`, labels, and `RETURN` constructs without corrupting the C++ stack.
4. **Statement Checkpoint Dispatch**:
   - Event traps are checked at the end of each statement (`QBC_ERROR_CHECK`) and immediately interrupt blocking delays (`SLEEP`, `_DELAY`).
