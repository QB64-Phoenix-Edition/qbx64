# Mouse cursor styles

`_MOUSESHOW [style$]` shows the cursor and exits `_MOUSEHIDE _DISABLE` mode. A bare `_MOUSESHOW` reveals the last selected standard or custom cursor. `_MOUSESHOW "DEFAULT"` selects and shows the arrow. `_MOUSECURSOR` changes the selection while preserving its visibility.

| Style names | Cursor |
| --- | --- |
| `DEFAULT`, `ARROW` | Arrow |
| `LINK`, `POINTINGHAND` | Pointing hand |
| `TEXT`, `IBEAM` | I-beam |
| `CROSSHAIR` | Crosshair |
| `VERTICAL`, `RESIZENS` | North–south resize |
| `HORIZONTAL`, `RESIZEEW` | East–west resize |
| `TOPLEFT_BOTTOMRIGHT`, `RESIZENWSE` | Northwest–southeast resize |
| `TOPRIGHT_BOTTOMLEFT`, `RESIZENESW` | Northeast–southwest resize |
| `MOVE`, `RESIZEALL` | Move |
| `WAIT` | Busy |
| `HELP` | Help |
| `CYCLE` | Cycle or exchange |
| `NOTALLOWED` | Prohibited action |

The style is a case-insensitive string. With a graphics window active, an unknown name, an empty string, or a name padded with spaces raises Error 5 before changing the cursor or mouse mode. Console-only programs can use the same syntax.

The OS and cursor theme determine the appearance. Windows and X11 have distinct busy and help cursors. `CYCLE` uses the exchange cursor on X11 and the move cursor on Windows. macOS uses the open hand for move and supports diagonal resize cursors on macOS 15 and later. X11 can use its cursor font when a themed cursor is unavailable. Styles without a host equivalent use the default arrow.

```basic
_MOUSESHOW "MOVE"
_MOUSEHIDE
_MOUSESHOW
_MOUSESHOW "DEFAULT"
```
