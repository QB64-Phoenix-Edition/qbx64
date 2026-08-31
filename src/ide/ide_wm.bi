$INCLUDEONCE

'$INCLUDE:'ide_render.bi'

' ─────────────────────────────────────────────────────────────────────────────
' IDE Window Manager
'
' Manages a pool of floating windows that live on top of the IDE chrome:
'   IDEWM_WTYPE_TEXT   — scrollable text-list windows (watches, output, etc.)
'   IDEWM_WTYPE_DIALOG — full dialog windows (replaces the old blocking loop)
'
' Architectural rules:
'   • IDEWM_DrawAll is called once per frame from IDERender_Draw.
'   • No window ever saves/restores the screen behind itself; every frame is a
'     full redraw which eliminates drag artifacts entirely.
'   • IDEWM_RunModal drives its own IDERender_Draw loop for modal dialogs,
'     keeping the full IDE background visible through the blocking call.
'   • When a modal window is open, all IDE keyboard and mouse routing is
'     suppressed by IDEWM_HasModal (checked in IDEInput_Handle).
' ─────────────────────────────────────────────────────────────────────────────

CONST IDEWM_MAX_WINDOWS = 8
CONST IDEWM_MAX_TEXT_LINES = 64
CONST IDEWM_WTYPE_TEXT = 1
CONST IDEWM_WTYPE_DIALOG = 2

TYPE IDEWM_Window
    isOpen AS _BYTE
    isModal AS _BYTE
    wType AS LONG
    zOrder AS LONG
    title AS STRING
    rect AS Tui_Rect
    scrollLine AS LONG
    dragging AS _BYTE
    dragOffsetX AS LONG
    dragOffsetY AS LONG
    closeable AS _BYTE
    resultId AS LONG
END TYPE

DIM SHARED __IDEWM_Windows(1 TO IDEWM_MAX_WINDOWS) AS IDEWM_Window
DIM SHARED __IDEWM_TextLines(1 TO IDEWM_MAX_WINDOWS, 1 TO IDEWM_MAX_TEXT_LINES) AS STRING
DIM SHARED __IDEWM_TextLineCounts(1 TO IDEWM_MAX_WINDOWS) AS LONG
DIM SHARED __IDEWM_DlgModels(1 TO IDEWM_MAX_WINDOWS) AS Tui_DialogModel
DIM SHARED __IDEWM_DlgControls(1 TO IDEWM_MAX_WINDOWS, 1 TO TUI_DLG_MAX_CTRL) AS Tui_DialogControl
DIM SHARED __IDEWM_FocusSlot AS LONG
DIM SHARED __IDEWM_NextZOrder AS LONG

' ─────────────────────────────────────────────────────────────────────────────
' Internal helpers
' ─────────────────────────────────────────────────────────────────────────────

FUNCTION __IDEWM_AllocSlot& ()
    DIM i AS LONG

    FOR i = 1 TO IDEWM_MAX_WINDOWS
        IF NOT __IDEWM_Windows(i).isOpen THEN
            __IDEWM_AllocSlot = i
            EXIT FUNCTION
        END IF
    NEXT
END FUNCTION

SUB __IDEWM_ClampRect (rect AS Tui_Rect)
    DIM sw AS LONG
    DIM sh AS LONG

    sw = _WIDTH
    sh = _HEIGHT

    IF rect.w < 10 THEN rect.w = 10
    IF rect.h < 3 THEN rect.h = 3

    IF rect.x < 1 THEN rect.x = 1
    IF rect.y < 2 THEN rect.y = 2

    IF rect.x + rect.w - 1 > sw THEN rect.x = sw - rect.w + 1
    IF rect.y + rect.h - 1 > sh THEN rect.y = sh - rect.h + 1

    IF rect.x < 1 THEN rect.x = 1
    IF rect.y < 2 THEN rect.y = 2
END SUB

' Push a slot's per-window controls into the shared working array.
SUB __IDEWM_PushControls (BYVAL slot AS LONG)
    DIM i AS LONG

    FOR i = 1 TO TUI_DLG_MAX_CTRL
        __Tui_DlgControls(i) = __IDEWM_DlgControls(slot, i)
    NEXT
END SUB

' Pull the shared working array back into a slot's per-window store.
SUB __IDEWM_PullControls (BYVAL slot AS LONG)
    DIM i AS LONG

    FOR i = 1 TO TUI_DLG_MAX_CTRL
        __IDEWM_DlgControls(slot, i) = __Tui_DlgControls(i)
    NEXT
END SUB

' ─────────────────────────────────────────────────────────────────────────────
' Public API — window lifecycle
' ─────────────────────────────────────────────────────────────────────────────

' Open a scrollable text-list window.  Returns the slot (1–8) or 0 if full.
FUNCTION IDEWM_OpenText& (BYVAL title AS STRING, BYVAL x AS LONG, BYVAL y AS LONG, BYVAL w AS LONG, BYVAL h AS LONG, BYVAL isModal AS _BYTE, BYVAL closeable AS _BYTE)
    DIM slot AS LONG

    slot = __IDEWM_AllocSlot
    IF slot = 0 THEN EXIT FUNCTION

    __IDEWM_NextZOrder = __IDEWM_NextZOrder + 1

    __IDEWM_Windows(slot).isOpen = _TRUE
    __IDEWM_Windows(slot).isModal = isModal
    __IDEWM_Windows(slot).wType = IDEWM_WTYPE_TEXT
    __IDEWM_Windows(slot).zOrder = __IDEWM_NextZOrder
    __IDEWM_Windows(slot).title = title
    __IDEWM_Windows(slot).rect.x = x
    __IDEWM_Windows(slot).rect.y = y
    __IDEWM_Windows(slot).rect.w = w
    __IDEWM_Windows(slot).rect.h = h
    __IDEWM_Windows(slot).scrollLine = 1
    __IDEWM_Windows(slot).dragging = _FALSE
    __IDEWM_Windows(slot).dragOffsetX = 0
    __IDEWM_Windows(slot).dragOffsetY = 0
    __IDEWM_Windows(slot).closeable = closeable
    __IDEWM_Windows(slot).resultId = 0
    __IDEWM_TextLineCounts(slot) = 0

    __IDEWM_ClampRect __IDEWM_Windows(slot).rect
    __IDEWM_FocusSlot = slot
    IDEState_RequestDraw

    IDEWM_OpenText = slot
END FUNCTION

' Open a dialog window.  Controls must already be loaded in __Tui_DlgControls.
' Returns the slot or 0 if the pool is exhausted.
FUNCTION IDEWM_OpenDialog& (dlg AS Tui_DialogModel, BYVAL isModal AS _BYTE, BYVAL closeable AS _BYTE)
    DIM slot AS LONG
    DIM i AS LONG

    slot = __IDEWM_AllocSlot
    IF slot = 0 THEN EXIT FUNCTION

    __IDEWM_NextZOrder = __IDEWM_NextZOrder + 1

    __IDEWM_DlgModels(slot) = dlg
    __IDEWM_DlgModels(slot).resultId = 0

    FOR i = 1 TO dlg.controlCount
        __IDEWM_DlgControls(slot, i) = __Tui_DlgControls(i)
    NEXT

    __IDEWM_Windows(slot).isOpen = _TRUE
    __IDEWM_Windows(slot).isModal = isModal
    __IDEWM_Windows(slot).wType = IDEWM_WTYPE_DIALOG
    __IDEWM_Windows(slot).zOrder = __IDEWM_NextZOrder
    __IDEWM_Windows(slot).title = dlg.frame.title
    __IDEWM_Windows(slot).rect = dlg.frame.rect
    __IDEWM_Windows(slot).scrollLine = 1
    __IDEWM_Windows(slot).dragging = _FALSE
    __IDEWM_Windows(slot).dragOffsetX = 0
    __IDEWM_Windows(slot).dragOffsetY = 0
    __IDEWM_Windows(slot).closeable = closeable
    __IDEWM_Windows(slot).resultId = 0

    __IDEWM_FocusSlot = slot
    IDEState_RequestDraw

    IDEWM_OpenDialog = slot
END FUNCTION

' Close a window slot and request a redraw.
SUB IDEWM_Close (BYVAL slot AS LONG)
    IF slot < 1 _ORELSE slot > IDEWM_MAX_WINDOWS THEN EXIT SUB
    __IDEWM_Windows(slot).isOpen = _FALSE
    IF __IDEWM_FocusSlot = slot THEN __IDEWM_FocusSlot = 0
    IDEState_RequestDraw
END SUB

' Bring a window to the visual front (highest Z-order).
SUB IDEWM_BringToFront (BYVAL slot AS LONG)
    IF slot < 1 _ORELSE slot > IDEWM_MAX_WINDOWS THEN EXIT SUB
    IF NOT __IDEWM_Windows(slot).isOpen THEN EXIT SUB
    __IDEWM_NextZOrder = __IDEWM_NextZOrder + 1
    __IDEWM_Windows(slot).zOrder = __IDEWM_NextZOrder
    __IDEWM_FocusSlot = slot
    IDEState_RequestDraw
END SUB

' ─────────────────────────────────────────────────────────────────────────────
' Public API — text-window content
' ─────────────────────────────────────────────────────────────────────────────

SUB IDEWM_ClearText (BYVAL slot AS LONG)
    IF slot < 1 _ORELSE slot > IDEWM_MAX_WINDOWS THEN EXIT SUB
    __IDEWM_TextLineCounts(slot) = 0
    IDEState_RequestDraw
END SUB

SUB IDEWM_AddTextLine (BYVAL slot AS LONG, BYVAL textLine AS STRING)
    DIM n AS LONG

    IF slot < 1 _ORELSE slot > IDEWM_MAX_WINDOWS THEN EXIT SUB
    n = __IDEWM_TextLineCounts(slot)
    IF n >= IDEWM_MAX_TEXT_LINES THEN EXIT SUB
    n = n + 1
    __IDEWM_TextLines(slot, n) = textLine
    __IDEWM_TextLineCounts(slot) = n
    IDEState_RequestDraw
END SUB

SUB IDEWM_SetTextLine (BYVAL slot AS LONG, BYVAL lineIdx AS LONG, BYVAL textLine AS STRING)
    IF slot < 1 _ORELSE slot > IDEWM_MAX_WINDOWS THEN EXIT SUB
    IF lineIdx < 1 _ORELSE lineIdx > IDEWM_MAX_TEXT_LINES THEN EXIT SUB
    __IDEWM_TextLines(slot, lineIdx) = textLine
    IF lineIdx > __IDEWM_TextLineCounts(slot) THEN __IDEWM_TextLineCounts(slot) = lineIdx
    IDEState_RequestDraw
END SUB

' ─────────────────────────────────────────────────────────────────────────────
' Public API — queries
' ─────────────────────────────────────────────────────────────────────────────

' Returns _TRUE if any open window is modal.
FUNCTION IDEWM_HasModal%% ()
    DIM i AS LONG

    FOR i = 1 TO IDEWM_MAX_WINDOWS
        IF __IDEWM_Windows(i).isOpen _ANDALSO __IDEWM_Windows(i).isModal THEN
            IDEWM_HasModal = _TRUE
            EXIT FUNCTION
        END IF
    NEXT
END FUNCTION

' Returns the slot index of the topmost modal window, or 0 if none.
FUNCTION IDEWM_TopModal& ()
    DIM i AS LONG
    DIM bestSlot AS LONG
    DIM bestZ AS LONG

    bestSlot = 0
    bestZ = -1

    FOR i = 1 TO IDEWM_MAX_WINDOWS
        IF __IDEWM_Windows(i).isOpen _ANDALSO __IDEWM_Windows(i).isModal THEN
            IF __IDEWM_Windows(i).zOrder > bestZ THEN
                bestZ = __IDEWM_Windows(i).zOrder
                bestSlot = i
            END IF
        END IF
    NEXT

    IDEWM_TopModal = bestSlot
END FUNCTION

' ─────────────────────────────────────────────────────────────────────────────
' Internal draw routines
' ─────────────────────────────────────────────────────────────────────────────

SUB __IDEWM_DrawTextSlot (BYVAL slot AS LONG)
    DIM r AS Tui_Rect
    DIM innerR AS Tui_Rect
    DIM innerH AS LONG
    DIM textLineCount AS LONG
    DIM row AS LONG
    DIM lineIdx AS LONG
    DIM lineText AS STRING
    DIM contentW AS LONG
    DIM borderFg AS LONG
    DIM borderBg AS LONG

    r = __IDEWM_Windows(slot).rect

    ' Choose border color based on focus.
    IF __IDEWM_FocusSlot = slot THEN
        borderFg = TUI_CLR_BRIGHT
        borderBg = TUI_CLR_FRAME
    ELSE
        borderFg = TUI_CLR_FRAME
        borderBg = TUI_CLR_BG
    END IF

    ' Fill interior first, then draw border on top.
    innerR.x = r.x + 1
    innerR.y = r.y + 1
    innerR.w = r.w - 2
    innerR.h = r.h - 2
    Tui_FillRect innerR, " ", TUI_CLR_TEXT, TUI_CLR_BG
    Tui_DrawBox r, __IDEWM_Windows(slot).title, borderFg, borderBg

    ' Close button (×) in top-right corner of the border.
    IF __IDEWM_Windows(slot).closeable THEN
        Tui_WriteAt r.x + r.w - 2, r.y, CHR$(215), TUI_CLR_ERROR, borderBg
    END IF

    ' Content area: right column reserved for scrollbar when needed.
    innerH = r.h - 2
    IF innerH < 1 THEN EXIT SUB
    textLineCount = __IDEWM_TextLineCounts(slot)
    contentW = r.w - 3 ' left border + scrollbar col + right border = 3 overhead
    IF contentW < 1 THEN contentW = 1

    FOR row = 1 TO innerH
        lineIdx = __IDEWM_Windows(slot).scrollLine + row - 1
        IF lineIdx >= 1 _ANDALSO lineIdx <= textLineCount THEN
            lineText = LEFT$(__IDEWM_TextLines(slot, lineIdx), contentW)
        ELSE
            lineText = ""
        END IF
        lineText = lineText + SPACE$(contentW - LEN(lineText))
        Tui_WriteAt r.x + 1, r.y + row, lineText, TUI_CLR_TEXT, TUI_CLR_BG
    NEXT

    ' Vertical scrollbar replaces right border when content overflows.
    IF textLineCount > innerH THEN
        DIM dummy AS LONG
        dummy = Tui_DrawVScroll(r.x + r.w - 1, r.y + 1, innerH, __IDEWM_Windows(slot).scrollLine, textLineCount)
    END IF

    ' Drop shadow.
    Tui_DrawShadowV r.x + r.w, r.y + 1, r.y + r.h
    Tui_DrawShadowH r.x + 1, r.y + r.h, r.w
END SUB

SUB __IDEWM_DrawDialogSlot (BYVAL slot AS LONG, BYVAL mouseCol AS LONG, BYVAL mouseRow AS LONG)
    DIM i AS LONG

    ' Sync dialog frame position from the window rect (drag support).
    __IDEWM_DlgModels(slot).frame.rect = __IDEWM_Windows(slot).rect

    ' Push this slot's controls into the shared working array then draw.
    __IDEWM_PushControls slot

    Tui_DialogDrawFrame __IDEWM_DlgModels(slot).frame

    IF __IDEWM_Windows(slot).closeable THEN
        Tui_WriteAt __IDEWM_Windows(slot).rect.x + __IDEWM_Windows(slot).rect.w - 2, __IDEWM_Windows(slot).rect.y, CHR$(215), TUI_CLR_ERROR, TUI_CLR_BG
    END IF

    FOR i = 1 TO __IDEWM_DlgModels(slot).controlCount
        __Tui_DialogDrawControl __IDEWM_DlgModels(slot), i, mouseCol, mouseRow
    NEXT
END SUB

' ─────────────────────────────────────────────────────────────────────────────
' Draw all open windows in ascending Z-order, modal on top.
' Called every frame from IDERender_Draw.
' ─────────────────────────────────────────────────────────────────────────────
SUB IDEWM_DrawAll ()
    DIM pass AS LONG
    DIM i AS LONG
    DIM minZ AS LONG
    DIM curZ AS LONG
    DIM hasAny AS _BYTE

    ' Quick bail-out: nothing open.
    hasAny = _FALSE
    FOR i = 1 TO IDEWM_MAX_WINDOWS
        IF __IDEWM_Windows(i).isOpen THEN hasAny = _TRUE: EXIT FOR
    NEXT
    IF NOT hasAny THEN EXIT SUB

    IF NOT IDEWM_HasModal THEN
        ' Simple case: all windows drawn in ascending Z-order.
        minZ = 0
        FOR pass = 1 TO IDEWM_MAX_WINDOWS
            curZ = 2147483647
            FOR i = 1 TO IDEWM_MAX_WINDOWS
                IF __IDEWM_Windows(i).isOpen THEN
                    IF __IDEWM_Windows(i).zOrder > minZ _ANDALSO __IDEWM_Windows(i).zOrder < curZ THEN
                        curZ = __IDEWM_Windows(i).zOrder
                    END IF
                END IF
            NEXT
            IF curZ = 2147483647 THEN EXIT FOR
            FOR i = 1 TO IDEWM_MAX_WINDOWS
                IF __IDEWM_Windows(i).isOpen _ANDALSO __IDEWM_Windows(i).zOrder = curZ THEN
                    IF __IDEWM_Windows(i).wType = IDEWM_WTYPE_TEXT THEN
                        __IDEWM_DrawTextSlot i
                    ELSEIF __IDEWM_Windows(i).wType = IDEWM_WTYPE_DIALOG THEN
                        __IDEWM_DrawDialogSlot i, Tui_MouseCol, Tui_MouseRow
                    END IF
                END IF
            NEXT
            minZ = curZ
        NEXT
    ELSE
        ' Modal present: non-modal windows first (no hover), then modal windows with hover.

        ' Non-modal pass (pass mouse coords as 0 to suppress hover effects).
        minZ = 0
        FOR pass = 1 TO IDEWM_MAX_WINDOWS
            curZ = 2147483647
            FOR i = 1 TO IDEWM_MAX_WINDOWS
                IF __IDEWM_Windows(i).isOpen _ANDALSO NOT __IDEWM_Windows(i).isModal THEN
                    IF __IDEWM_Windows(i).zOrder > minZ _ANDALSO __IDEWM_Windows(i).zOrder < curZ THEN
                        curZ = __IDEWM_Windows(i).zOrder
                    END IF
                END IF
            NEXT
            IF curZ = 2147483647 THEN EXIT FOR
            FOR i = 1 TO IDEWM_MAX_WINDOWS
                IF __IDEWM_Windows(i).isOpen _ANDALSO NOT __IDEWM_Windows(i).isModal _ANDALSO __IDEWM_Windows(i).zOrder = curZ THEN
                    IF __IDEWM_Windows(i).wType = IDEWM_WTYPE_TEXT THEN
                        __IDEWM_DrawTextSlot i
                    ELSEIF __IDEWM_Windows(i).wType = IDEWM_WTYPE_DIALOG THEN
                        __IDEWM_DrawDialogSlot i, 0, 0
                    END IF
                END IF
            NEXT
            minZ = curZ
        NEXT

        ' Modal pass (with hover).
        minZ = 0
        FOR pass = 1 TO IDEWM_MAX_WINDOWS
            curZ = 2147483647
            FOR i = 1 TO IDEWM_MAX_WINDOWS
                IF __IDEWM_Windows(i).isOpen _ANDALSO __IDEWM_Windows(i).isModal THEN
                    IF __IDEWM_Windows(i).zOrder > minZ _ANDALSO __IDEWM_Windows(i).zOrder < curZ THEN
                        curZ = __IDEWM_Windows(i).zOrder
                    END IF
                END IF
            NEXT
            IF curZ = 2147483647 THEN EXIT FOR
            FOR i = 1 TO IDEWM_MAX_WINDOWS
                IF __IDEWM_Windows(i).isOpen _ANDALSO __IDEWM_Windows(i).isModal _ANDALSO __IDEWM_Windows(i).zOrder = curZ THEN
                    IF __IDEWM_Windows(i).wType = IDEWM_WTYPE_TEXT THEN
                        __IDEWM_DrawTextSlot i
                    ELSEIF __IDEWM_Windows(i).wType = IDEWM_WTYPE_DIALOG THEN
                        __IDEWM_DrawDialogSlot i, Tui_MouseCol, Tui_MouseRow
                    END IF
                END IF
            NEXT
            minZ = curZ
        NEXT
    END IF
END SUB

' ─────────────────────────────────────────────────────────────────────────────
' Internal: key dispatch to a dialog slot's control engine.
' ─────────────────────────────────────────────────────────────────────────────
SUB __IDEWM_DispatchKeyToDialog (BYVAL slot AS LONG, BYVAL keyCode AS LONG)
    DIM dlg AS Tui_DialogModel
    DIM focusCtl AS Tui_DialogControl
    DIM i AS LONG
    DIM viewH AS LONG
    DIM lineCount AS LONG
    DIM accelKey AS STRING
    DIM ctlAccel AS STRING

    __IDEWM_PushControls slot
    dlg = __IDEWM_DlgModels(slot)

    SELECT CASE keyCode
        CASE 27
            dlg.resultId = dlg.cancelButtonId
            IF dlg.resultId = 0 THEN dlg.resultId = -1

        CASE 9
            IF _KEYDOWN(_KEY_LSHIFT) _ORELSE _KEYDOWN(_KEY_RSHIFT) THEN
                dlg.focusIndex = __Tui_DialogFocusNext(dlg, dlg.focusIndex, -1)
            ELSE
                dlg.focusIndex = __Tui_DialogFocusNext(dlg, dlg.focusIndex, 1)
            END IF

        CASE 13
            IF dlg.focusIndex > 0 THEN
                focusCtl = __Tui_DlgControls(dlg.focusIndex)
                IF focusCtl.kind = TUI_DLGCTL_BUTTON THEN
                    dlg.resultId = focusCtl.id
                ELSEIF focusCtl.kind = TUI_DLGCTL_INPUT THEN
                    IF dlg.acceptButtonId <> 0 THEN dlg.resultId = dlg.acceptButtonId
                ELSEIF focusCtl.kind = TUI_DLGCTL_CHECKBOX THEN
                    IF __Tui_DlgControls(dlg.focusIndex).value = "1" THEN
                        __Tui_DlgControls(dlg.focusIndex).value = "0"
                    ELSE
                        __Tui_DlgControls(dlg.focusIndex).value = "1"
                    END IF
                END IF
            END IF

        CASE 32
            IF dlg.focusIndex > 0 THEN
                focusCtl = __Tui_DlgControls(dlg.focusIndex)
                IF focusCtl.kind = TUI_DLGCTL_CHECKBOX THEN
                    IF __Tui_DlgControls(dlg.focusIndex).value = "1" THEN
                        __Tui_DlgControls(dlg.focusIndex).value = "0"
                    ELSE
                        __Tui_DlgControls(dlg.focusIndex).value = "1"
                    END IF
                ELSEIF focusCtl.kind = TUI_DLGCTL_INPUT THEN
                    __Tui_DialogHandleInputKey dlg.focusIndex, keyCode
                END IF
            END IF

        CASE _KEY_UP, _KEY_DOWN
            IF dlg.focusIndex > 0 THEN
                focusCtl = __Tui_DlgControls(dlg.focusIndex)
                IF focusCtl.kind = TUI_DLGCTL_MLEDIT THEN
                    viewH = focusCtl.h
                    lineCount = 1
                    FOR i = 1 TO LEN(focusCtl.value)
                        IF MID$(focusCtl.value, i, 1) = "|" THEN lineCount = lineCount + 1
                    NEXT
                    IF keyCode = _KEY_DOWN THEN
                        IF __Tui_DlgControls(dlg.focusIndex).scrollLine + viewH - 1 < lineCount THEN
                            __Tui_DlgControls(dlg.focusIndex).scrollLine = __Tui_DlgControls(dlg.focusIndex).scrollLine + 1
                        END IF
                    ELSE
                        IF __Tui_DlgControls(dlg.focusIndex).scrollLine > 1 THEN
                            __Tui_DlgControls(dlg.focusIndex).scrollLine = __Tui_DlgControls(dlg.focusIndex).scrollLine - 1
                        END IF
                    END IF
                END IF
            END IF

        CASE ELSE
            IF __Tui_DialogHandleShortcut(dlg, keyCode) THEN
                ' Shortcut already applied.
            ELSE
                ' Alt+letter accelerator routing.
                IF keyCode >= -122 _ANDALSO keyCode <= -65 THEN
                    accelKey = UCASE$(CHR$(-keyCode))
                    FOR i = 1 TO dlg.controlCount
                        IF __Tui_DlgControls(i).focusable THEN
                            SELECT CASE __Tui_DlgControls(i).kind
                                CASE TUI_DLGCTL_BUTTON, TUI_DLGCTL_CHECKBOX, TUI_DLGCTL_LABEL
                                    ctlAccel = Tui_AccelChar(__Tui_DlgControls(i).text)
                                CASE ELSE
                                    ctlAccel = ""
                            END SELECT
                            IF LEN(ctlAccel) > 0 _ANDALSO UCASE$(ctlAccel) = accelKey THEN
                                dlg.focusIndex = i
                                IF __Tui_DlgControls(i).kind = TUI_DLGCTL_BUTTON THEN
                                    dlg.resultId = __Tui_DlgControls(i).id
                                ELSEIF __Tui_DlgControls(i).kind = TUI_DLGCTL_CHECKBOX THEN
                                    IF __Tui_DlgControls(i).value = "1" THEN
                                        __Tui_DlgControls(i).value = "0"
                                    ELSE
                                        __Tui_DlgControls(i).value = "1"
                                    END IF
                                END IF
                                EXIT FOR
                            END IF
                        END IF
                    NEXT
                ELSE
                    ' Regular keystroke — forward to the focused input control.
                    IF dlg.focusIndex > 0 THEN
                        IF __Tui_DlgControls(dlg.focusIndex).kind = TUI_DLGCTL_INPUT THEN
                            __Tui_DialogHandleInputKey dlg.focusIndex, keyCode
                        END IF
                    END IF
                END IF
            END IF
    END SELECT

    __IDEWM_DlgModels(slot) = dlg
    IF dlg.resultId <> 0 THEN __IDEWM_Windows(slot).resultId = dlg.resultId
    __IDEWM_PullControls slot
END SUB

' ─────────────────────────────────────────────────────────────────────────────
' Internal: drag state update for a specific window slot.
' ─────────────────────────────────────────────────────────────────────────────
SUB __IDEWM_UpdateDrag (BYVAL slot AS LONG, BYVAL mouseRow AS LONG, BYVAL mouseCol AS LONG, BYVAL mouseBtn AS LONG, BYVAL mouseClick AS _BYTE)
    IF mouseClick _ANDALSO mouseRow = __IDEWM_Windows(slot).rect.y THEN
        IF mouseCol >= __IDEWM_Windows(slot).rect.x + 1 _ANDALSO mouseCol <= __IDEWM_Windows(slot).rect.x + __IDEWM_Windows(slot).rect.w - 2 THEN
            __IDEWM_Windows(slot).dragging = _TRUE
            __IDEWM_Windows(slot).dragOffsetX = mouseCol - __IDEWM_Windows(slot).rect.x
            __IDEWM_Windows(slot).dragOffsetY = mouseRow - __IDEWM_Windows(slot).rect.y
        END IF
    END IF

    IF mouseBtn = 0 THEN __IDEWM_Windows(slot).dragging = _FALSE

    IF __IDEWM_Windows(slot).dragging THEN
        __IDEWM_Windows(slot).rect.x = mouseCol - __IDEWM_Windows(slot).dragOffsetX
        __IDEWM_Windows(slot).rect.y = mouseRow - __IDEWM_Windows(slot).dragOffsetY
        __IDEWM_ClampRect __IDEWM_Windows(slot).rect
        ' Keep dialog frame in sync.
        IF __IDEWM_Windows(slot).wType = IDEWM_WTYPE_DIALOG THEN
            __IDEWM_DlgModels(slot).frame.rect = __IDEWM_Windows(slot).rect
        END IF
        IDEState_RequestDraw
    END IF
END SUB

' ─────────────────────────────────────────────────────────────────────────────
' Dispatch mouse input.  Returns _TRUE if the event was consumed by a window.
' ─────────────────────────────────────────────────────────────────────────────
FUNCTION IDEWM_DispatchMouse%% (BYVAL mouseRow AS LONG, BYVAL mouseCol AS LONG, BYVAL mouseBtn AS LONG, BYVAL mouseClick AS _BYTE)
    DIM modalSlot AS LONG
    DIM i AS LONG
    DIM hitSlot AS LONG
    DIM hitZ AS LONG
    DIM innerH AS LONG
    DIM lineCount AS LONG

    modalSlot = IDEWM_TopModal

    IF modalSlot > 0 THEN
        ' Modal window gets exclusive mouse.

        ' Close button.
        IF __IDEWM_Windows(modalSlot).closeable _ANDALSO mouseClick THEN
            IF mouseRow = __IDEWM_Windows(modalSlot).rect.y _ANDALSO mouseCol = __IDEWM_Windows(modalSlot).rect.x + __IDEWM_Windows(modalSlot).rect.w - 2 THEN
                __IDEWM_Windows(modalSlot).resultId = -1
                IDEWM_DispatchMouse = _TRUE
                EXIT FUNCTION
            END IF
        END IF

        __IDEWM_UpdateDrag modalSlot, mouseRow, mouseCol, mouseBtn, mouseClick

        IF NOT __IDEWM_Windows(modalSlot).dragging THEN
            IF __IDEWM_Windows(modalSlot).wType = IDEWM_WTYPE_DIALOG THEN
                __IDEWM_PushControls modalSlot
                __Tui_DialogUpdateFocusFromMouse __IDEWM_DlgModels(modalSlot), mouseCol, mouseRow, mouseClick
                IF __IDEWM_DlgModels(modalSlot).resultId <> 0 THEN
                    __IDEWM_Windows(modalSlot).resultId = __IDEWM_DlgModels(modalSlot).resultId
                END IF
                __IDEWM_PullControls modalSlot
            ELSEIF __IDEWM_Windows(modalSlot).wType = IDEWM_WTYPE_TEXT _ANDALSO mouseClick THEN
                innerH = __IDEWM_Windows(modalSlot).rect.h - 2
                lineCount = __IDEWM_TextLineCounts(modalSlot)
                IF mouseCol = __IDEWM_Windows(modalSlot).rect.x + __IDEWM_Windows(modalSlot).rect.w - 1 THEN
                    IF mouseRow = __IDEWM_Windows(modalSlot).rect.y + 1 THEN
                        IF __IDEWM_Windows(modalSlot).scrollLine > 1 THEN
                            __IDEWM_Windows(modalSlot).scrollLine = __IDEWM_Windows(modalSlot).scrollLine - 1
                            IDEState_RequestDraw
                        END IF
                    ELSEIF mouseRow = __IDEWM_Windows(modalSlot).rect.y + __IDEWM_Windows(modalSlot).rect.h - 2 THEN
                        IF __IDEWM_Windows(modalSlot).scrollLine + innerH - 1 < lineCount THEN
                            __IDEWM_Windows(modalSlot).scrollLine = __IDEWM_Windows(modalSlot).scrollLine + 1
                            IDEState_RequestDraw
                        END IF
                    END IF
                END IF
            END IF
        END IF

        IDEWM_DispatchMouse = _TRUE
        EXIT FUNCTION
    END IF

    ' No modal: find topmost window under the mouse pointer.
    hitSlot = 0
    hitZ = -1
    FOR i = 1 TO IDEWM_MAX_WINDOWS
        IF __IDEWM_Windows(i).isOpen THEN
            IF __Tui_InternalPointInRect(mouseCol, mouseRow, __IDEWM_Windows(i).rect.x, __IDEWM_Windows(i).rect.y, __IDEWM_Windows(i).rect.w, __IDEWM_Windows(i).rect.h) THEN
                IF __IDEWM_Windows(i).zOrder > hitZ THEN
                    hitZ = __IDEWM_Windows(i).zOrder
                    hitSlot = i
                END IF
            END IF
        END IF
    NEXT

    IF hitSlot = 0 THEN EXIT FUNCTION

    ' Bring to front on click.
    IF mouseClick THEN IDEWM_BringToFront hitSlot

    ' Close button.
    IF __IDEWM_Windows(hitSlot).closeable _ANDALSO mouseClick THEN
        IF mouseRow = __IDEWM_Windows(hitSlot).rect.y _ANDALSO mouseCol = __IDEWM_Windows(hitSlot).rect.x + __IDEWM_Windows(hitSlot).rect.w - 2 THEN
            IDEWM_Close hitSlot
            IDEWM_DispatchMouse = _TRUE
            EXIT FUNCTION
        END IF
    END IF

    __IDEWM_UpdateDrag hitSlot, mouseRow, mouseCol, mouseBtn, mouseClick

    IF NOT __IDEWM_Windows(hitSlot).dragging THEN
        IF __IDEWM_Windows(hitSlot).wType = IDEWM_WTYPE_TEXT _ANDALSO mouseClick THEN
            innerH = __IDEWM_Windows(hitSlot).rect.h - 2
            lineCount = __IDEWM_TextLineCounts(hitSlot)
            IF mouseCol = __IDEWM_Windows(hitSlot).rect.x + __IDEWM_Windows(hitSlot).rect.w - 1 THEN
                IF mouseRow = __IDEWM_Windows(hitSlot).rect.y + 1 THEN
                    IF __IDEWM_Windows(hitSlot).scrollLine > 1 THEN
                        __IDEWM_Windows(hitSlot).scrollLine = __IDEWM_Windows(hitSlot).scrollLine - 1
                        IDEState_RequestDraw
                    END IF
                ELSEIF mouseRow = __IDEWM_Windows(hitSlot).rect.y + __IDEWM_Windows(hitSlot).rect.h - 2 THEN
                    IF __IDEWM_Windows(hitSlot).scrollLine + innerH - 1 < lineCount THEN
                        __IDEWM_Windows(hitSlot).scrollLine = __IDEWM_Windows(hitSlot).scrollLine + 1
                        IDEState_RequestDraw
                    END IF
                END IF
            END IF
        ELSEIF __IDEWM_Windows(hitSlot).wType = IDEWM_WTYPE_DIALOG THEN
            __IDEWM_PushControls hitSlot
            __Tui_DialogUpdateFocusFromMouse __IDEWM_DlgModels(hitSlot), mouseCol, mouseRow, mouseClick
            IF __IDEWM_DlgModels(hitSlot).resultId <> 0 THEN
                __IDEWM_Windows(hitSlot).resultId = __IDEWM_DlgModels(hitSlot).resultId
            END IF
            __IDEWM_PullControls hitSlot
        END IF
    END IF

    IDEWM_DispatchMouse = _TRUE
END FUNCTION

' ─────────────────────────────────────────────────────────────────────────────
' Dispatch a keycode to the appropriate window.
' Returns _TRUE if consumed.  When a modal is present, non-focused keys are
' swallowed regardless so the IDE handler below does not see them.
' ─────────────────────────────────────────────────────────────────────────────
FUNCTION IDEWM_DispatchKey%% (BYVAL keyCode AS LONG)
    DIM modalSlot AS LONG
    DIM innerH AS LONG
    DIM lineCount AS LONG

    modalSlot = IDEWM_TopModal

    IF modalSlot > 0 THEN
        IF __IDEWM_Windows(modalSlot).wType = IDEWM_WTYPE_DIALOG THEN
            __IDEWM_DispatchKeyToDialog modalSlot, keyCode
        ELSEIF __IDEWM_Windows(modalSlot).wType = IDEWM_WTYPE_TEXT THEN
            innerH = __IDEWM_Windows(modalSlot).rect.h - 2
            lineCount = __IDEWM_TextLineCounts(modalSlot)
            IF keyCode = _KEY_UP THEN
                IF __IDEWM_Windows(modalSlot).scrollLine > 1 THEN
                    __IDEWM_Windows(modalSlot).scrollLine = __IDEWM_Windows(modalSlot).scrollLine - 1
                    IDEState_RequestDraw
                END IF
            ELSEIF keyCode = _KEY_DOWN THEN
                IF __IDEWM_Windows(modalSlot).scrollLine + innerH - 1 < lineCount THEN
                    __IDEWM_Windows(modalSlot).scrollLine = __IDEWM_Windows(modalSlot).scrollLine + 1
                    IDEState_RequestDraw
                END IF
            ELSEIF keyCode = 27 THEN
                __IDEWM_Windows(modalSlot).resultId = -1
            END IF
        END IF
        IDEWM_DispatchKey = _TRUE
        EXIT FUNCTION
    END IF

    ' No modal: forward to the focused window (if any).
    IF __IDEWM_FocusSlot < 1 _ORELSE __IDEWM_FocusSlot > IDEWM_MAX_WINDOWS THEN EXIT FUNCTION
    IF NOT __IDEWM_Windows(__IDEWM_FocusSlot).isOpen THEN EXIT FUNCTION

    IF __IDEWM_Windows(__IDEWM_FocusSlot).wType = IDEWM_WTYPE_DIALOG THEN
        __IDEWM_DispatchKeyToDialog __IDEWM_FocusSlot, keyCode
        IDEWM_DispatchKey = _TRUE
    ELSEIF __IDEWM_Windows(__IDEWM_FocusSlot).wType = IDEWM_WTYPE_TEXT THEN
        innerH = __IDEWM_Windows(__IDEWM_FocusSlot).rect.h - 2
        lineCount = __IDEWM_TextLineCounts(__IDEWM_FocusSlot)
        IF keyCode = _KEY_UP THEN
            IF __IDEWM_Windows(__IDEWM_FocusSlot).scrollLine > 1 THEN
                __IDEWM_Windows(__IDEWM_FocusSlot).scrollLine = __IDEWM_Windows(__IDEWM_FocusSlot).scrollLine - 1
                IDEState_RequestDraw
            END IF
            IDEWM_DispatchKey = _TRUE
        ELSEIF keyCode = _KEY_DOWN THEN
            IF __IDEWM_Windows(__IDEWM_FocusSlot).scrollLine + innerH - 1 < lineCount THEN
                __IDEWM_Windows(__IDEWM_FocusSlot).scrollLine = __IDEWM_Windows(__IDEWM_FocusSlot).scrollLine + 1
                IDEState_RequestDraw
            END IF
            IDEWM_DispatchKey = _TRUE
        ELSEIF keyCode = 27 THEN
            IF __IDEWM_Windows(__IDEWM_FocusSlot).closeable THEN
                IDEWM_Close __IDEWM_FocusSlot
                IDEWM_DispatchKey = _TRUE
            END IF
        END IF
    END IF
END FUNCTION

' ─────────────────────────────────────────────────────────────────────────────
' Run a dialog modally, blocking the caller until a result is produced.
'
' The full IDE background and any other open windows are redrawn every frame so
' nothing is obscured or corrupted by dragging.
'
' On return, dlg is updated with the final control values (INPUT text, checkbox
' states, etc.).  Return value: the resultId (button id, cancelButtonId on
' Escape, -1 if close button clicked).
' ─────────────────────────────────────────────────────────────────────────────
FUNCTION IDEWM_RunModal& (dlg AS Tui_DialogModel)
    DIM slot AS LONG
    DIM mouseRow AS LONG
    DIM mouseCol AS LONG
    DIM mouseBtn AS LONG
    DIM mouseClick AS _BYTE
    DIM keyCode AS LONG
    DIM focusCtl AS Tui_DialogControl
    DIM inputViewW AS LONG
    DIM caretOffset AS LONG
    DIM inputLeft AS LONG
    DIM wmMouseConsumed AS _BYTE

    slot = IDEWM_OpenDialog(dlg, _TRUE, _FALSE)
    IF slot = 0 THEN EXIT FUNCTION

    __Tui_DialogDepth = __Tui_DialogDepth + 1
    LOCATE , , 0

    DO
        ' Full-IDE redraw every iteration (IDEWM_DrawAll is called inside
        ' IDERender_Draw, so the modal dialog is composited on top automatically).
        IDERender_Draw

        ' Position the text cursor for a focused INPUT control, then present.
        __IDEWM_PushControls slot
        IF __IDEWM_DlgModels(slot).focusIndex > 0 THEN
            focusCtl = __Tui_DlgControls(__IDEWM_DlgModels(slot).focusIndex)
            IF focusCtl.kind = TUI_DLGCTL_INPUT THEN
                inputViewW = focusCtl.w - 2
                IF inputViewW < 1 THEN inputViewW = 1
                caretOffset = LEN(RIGHT$(LEFT$(focusCtl.value, focusCtl.cursorPos - 1), inputViewW))
                inputLeft = __IDEWM_DlgModels(slot).frame.rect.x + focusCtl.x + 1
                LOCATE __IDEWM_DlgModels(slot).frame.rect.y + focusCtl.y, inputLeft + caretOffset, 1
            ELSE
                LOCATE , , 0
            END IF
        ELSE
            LOCATE , , 0
        END IF

        Tui_Present

        ' Read mouse once per frame and share the position for hover rendering.
        __Tui_InternalReadMouse mouseRow, mouseCol, mouseBtn, mouseClick
        Tui_MouseRow = mouseRow
        Tui_MouseCol = mouseCol

        wmMouseConsumed = IDEWM_DispatchMouse(mouseRow, mouseCol, mouseBtn, mouseClick)
        IF __IDEWM_Windows(slot).resultId <> 0 THEN EXIT DO

        keyCode = _KEYHIT
        IF keyCode = 0 THEN
            _LIMIT 30
            _CONTINUE
        END IF

        __IDEWM_DispatchKeyToDialog slot, keyCode
        IF __IDEWM_Windows(slot).resultId <> 0 THEN EXIT DO
    LOOP

    LOCATE , , 0
    __Tui_DialogDepth = __Tui_DialogDepth - 1
    IF __Tui_DialogDepth < 0 THEN __Tui_DialogDepth = 0

    ' Return final control values to caller.
    __IDEWM_PushControls slot
    dlg = __IDEWM_DlgModels(slot)

    IDEWM_RunModal = __IDEWM_Windows(slot).resultId
    IDEWM_Close slot
END FUNCTION
