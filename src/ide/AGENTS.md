# QBX64 IDE — Agent Instructions

This file applies to the `src/ide/` subsystem and `src/qbx64.bas`. It provides specific instructions for working on the interactive BASIC IDE.

---

## Architectural Principles

1. **Written in BASIC**:
   - The IDE is implemented purely in QBX64-flavored BASIC (`src/qbx64.bas` entry point + modular includes in `src/ide/*.bi`).
   - Built via `./qbc src/qbx64.bas -o qbx64` (or `make ide`).
2. **Graphics-Only Interactive Editor**:
   - The IDE runs in graphics mode.
   - Batch compilation, command-line syntax checking, and formatting are handled directly by the CLI compiler driver `qbc`.
   - CLI help (`-h`) and version (`-v`) in the IDE binary display native GUI dialogs (`_MESSAGEBOX`).
3. **Compiler Integration via Public C API**:
   - Consumes the compiler pipeline via `src/compiler/qbc_api.bi` (`DECLARE LIBRARY` bindings targeting `src/compiler/qbc_api.hpp`).
   - Key bridge routines in `ide_back.bi`: `QBC_CheckSyntax`, `QBC_Format`, `QBC_CompileFileEx`, `QBC_ReadSourceFile`.

---

## Module Breakdown

| Module | Responsibility |
| ------ | -------------- |
| `ide_cli.bi` | CLI option parsing and project root directory resolution. |
| `ide_back.bi` | Bridge to `qbc_api` for in-memory syntax checking, compilation, and source formatting. |
| `ide_buffer.bi` | Multi-line text editor buffer, line arrays, and cursor/navigation operations. |
| `ide_tui.bi` | Text UI layout, screen modes, font metrics, box drawing, and color themes. |
| `ide_dialog.bi` | Modal dialogs (open, save, search, replace, alerts). |
| `ide_menu.bi` | Dropdown menu handling and actions. |
| `ide_menubar.bi` | Top menubar layout and activation. |
| `ide_wm.bi` | Window manager, split panes, and active window state. |
| `ide_state.bi` | Global IDE state, active file tabs, diagnostics pane, user settings. |
| `ide_render.bi` | Frame rendering pipeline: menubar, editor buffers, status line, diagnostics pane. |
| `ide_input.bi` | Keyboard and mouse event dispatching, shortcuts, text entry. |
| `ide_main.bi` | IDE entry point, main event loop, and shutdown lifecycle. |
| `ide_config.bi` | User preferences and persistent configuration file I/O. |
| `ide_help.bi` | Context help and keyword reference lookup. |
| `ide_settings.bi`| IDE configuration dialogs and options. |
| `ide_shortcut.bi`| Shortcut key mappings and accelerators. |
| `ide_util.bi` | String manipulation and path utility functions. |

---

## BASIC Coding Conventions

- **Namespaces**: One namespace prefix per `.bi` file. Exported procedures follow `Namespace_VerbNoun` (e.g. `Buffer_InsertLine`, `Render_DrawStatusBar`).
- **Cross-Module Calls**: Always use fully-qualified `Module_ProcedureName` for calls across `.bi` modules.
- **Dispatch**: Use `SELECT CASE AS CONST` on integer constants for dispatch in event/menu handlers.
- **Constants & State**: Use `CONST` for module constants and `DIM SHARED` for module-scoped mutable state.
- **Structured Error Handling**: Do **not** use `ON ERROR` in IDE code. Always use structured existence checks (`_FILEEXISTS`, `_DIREXISTS`) and error return codes.
- **Formatting**: Run `make format-basic` to pretty-print BASIC sources with `qbc -y` before committing.
