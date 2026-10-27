$INCLUDEONCE

'$INCLUDE:'ide_tui.bi'
'$INCLUDE:'ide_shortcut.bi'

CONST TUI_DLGCTL_NONE = 0
CONST TUI_DLGCTL_LABEL = 1
CONST TUI_DLGCTL_INPUT = 2
CONST TUI_DLGCTL_BUTTON = 3
CONST TUI_DLGCTL_SEPARATOR = 4
CONST TUI_DLGCTL_CHECKBOX = 5
CONST TUI_DLGCTL_MLEDIT = 6
CONST TUI_DLG_MAX_CTRL = 32

' ─── child-dialog depth ─────────────────────────────────────────────────────
' Tracks recursive dialog nesting so the cursor is hidden while a child dialog
' is active and restored when it exits.  QB64 call-stack recursion handles the
' rest naturally.
CONST TUI_MAX_DIALOG_DEPTH = 4
DIM SHARED __Tui_DialogDepth AS LONG

TYPE Tui_DialogFrame
    rect AS Tui_Rect
    title AS STRING
    dragging AS _BYTE
    dragOffsetX AS LONG
    dragOffsetY AS LONG
END TYPE

TYPE Tui_DialogControl
    kind AS LONG
    id AS LONG
    x AS LONG
    y AS LONG
    w AS LONG
    h AS LONG ' used by TUI_DLGCTL_MLEDIT for height in rows
    syntaxHL AS _BYTE ' TUI_DLGCTL_MLEDIT only: enable syntax highlighting
    text AS STRING
    value AS STRING
    shortcutText AS STRING
    cursorPos AS LONG
    scrollLine AS LONG ' TUI_DLGCTL_MLEDIT: first visible line (1-based)
    focusable AS _BYTE
    shortcutKeyCode AS LONG
    shortcutAltKeyCode AS LONG
    shortcutCtrl AS _BYTE
    shortcutAlt AS _BYTE
    shortcutShift AS _BYTE
    shortcutValid AS _BYTE
END TYPE

TYPE Tui_DialogModel
    frame AS Tui_DialogFrame
    controlCount AS LONG
    focusIndex AS LONG
    resultId AS LONG
    acceptButtonId AS LONG
    cancelButtonId AS LONG
END TYPE

DIM SHARED __Tui_DlgControls(1 TO TUI_DLG_MAX_CTRL) AS Tui_DialogControl

SUB __Tui_InternalClampDialog (frame AS Tui_DialogFrame)
    IF frame.rect.w < 20 THEN frame.rect.w = 20
    IF frame.rect.h < 5 THEN frame.rect.h = 5

    IF frame.rect.x < 1 THEN frame.rect.x = 1
    IF frame.rect.y < 2 THEN frame.rect.y = 2

    IF frame.rect.x + frame.rect.w - 1 > _WIDTH THEN
        frame.rect.x = _WIDTH - frame.rect.w + 1
    END IF
    IF frame.rect.y + frame.rect.h - 1 > _HEIGHT THEN
        frame.rect.y = _HEIGHT - frame.rect.h + 1
    END IF

    IF frame.rect.x < 1 THEN frame.rect.x = 1
    IF frame.rect.y < 2 THEN frame.rect.y = 2
END SUB

SUB Tui_DialogInit (frame AS Tui_DialogFrame, BYVAL title AS STRING, BYVAL w AS LONG, BYVAL height AS LONG)
    frame.title = title
    frame.rect.w = w
    frame.rect.h = height
    frame.rect.x = ((_WIDTH - frame.rect.w) \ 2) + 1
    frame.rect.y = ((_HEIGHT - frame.rect.h) \ 2) + 1
    frame.dragging = _FALSE
    frame.dragOffsetX = 0
    frame.dragOffsetY = 0
    __Tui_InternalClampDialog frame
END SUB

FUNCTION __Tui_InternalIsDialogTitleHit%% (frame AS Tui_DialogFrame, BYVAL mouseCol AS LONG, BYVAL mouseRow AS LONG)
    IF mouseRow <> frame.rect.y THEN EXIT FUNCTION
    IF mouseCol < frame.rect.x + 1 _ORELSE mouseCol > frame.rect.x + frame.rect.w - 2 THEN EXIT FUNCTION
    __Tui_InternalIsDialogTitleHit = _TRUE
END FUNCTION

SUB Tui_DialogUpdateDrag (frame AS Tui_DialogFrame, BYVAL mouseCol AS LONG, BYVAL mouseRow AS LONG, BYVAL mouseButton AS LONG, BYVAL mouseClick AS _BYTE)
    IF mouseClick _ANDALSO __Tui_InternalIsDialogTitleHit(frame, mouseCol, mouseRow) THEN
        frame.dragging = _TRUE
        frame.dragOffsetX = mouseCol - frame.rect.x
        frame.dragOffsetY = mouseRow - frame.rect.y
    END IF

    IF mouseButton = 0 THEN
        frame.dragging = _FALSE
        EXIT SUB
    END IF

    IF frame.dragging THEN
        frame.rect.x = mouseCol - frame.dragOffsetX
        frame.rect.y = mouseRow - frame.dragOffsetY
        __Tui_InternalClampDialog frame
    END IF
END SUB

SUB Tui_DialogDrawFrame (frame AS Tui_DialogFrame)
    DIM fillRect AS Tui_Rect

    fillRect = frame.rect
    Tui_FillRect fillRect, " ", TUI_CLR_TEXT, TUI_CLR_BG
    Tui_DrawBox frame.rect, frame.title, TUI_CLR_FRAME, TUI_CLR_BG

    ' Turbo Vision-inspired header accent and shadow.
    IF frame.rect.w > 2 THEN
        Tui_WriteAt frame.rect.x + 1, frame.rect.y, STRING$(frame.rect.w - 2, 196), TUI_CLR_BRIGHT, TUI_CLR_FRAME
    END IF
    Tui_DrawShadowV frame.rect.x + frame.rect.w, frame.rect.y + 1, frame.rect.y + frame.rect.h
    Tui_DrawShadowH frame.rect.x + 1, frame.rect.y + frame.rect.h, frame.rect.w
END SUB

SUB __Tui_DialogResetControls
    DIM i AS LONG

    FOR i = 1 TO TUI_DLG_MAX_CTRL
        __Tui_DlgControls(i).kind = TUI_DLGCTL_NONE
        __Tui_DlgControls(i).id = 0
        __Tui_DlgControls(i).x = 0
        __Tui_DlgControls(i).y = 0
        __Tui_DlgControls(i).w = 0
        __Tui_DlgControls(i).h = 1
        __Tui_DlgControls(i).syntaxHL = _FALSE
        __Tui_DlgControls(i).text = ""
        __Tui_DlgControls(i).value = ""
        __Tui_DlgControls(i).shortcutText = ""
        __Tui_DlgControls(i).cursorPos = 1
        __Tui_DlgControls(i).scrollLine = 1
        __Tui_DlgControls(i).focusable = _FALSE
        __Tui_DlgControls(i).shortcutKeyCode = 0
        __Tui_DlgControls(i).shortcutAltKeyCode = 0
        __Tui_DlgControls(i).shortcutCtrl = _FALSE
        __Tui_DlgControls(i).shortcutAlt = _FALSE
        __Tui_DlgControls(i).shortcutShift = _FALSE
        __Tui_DlgControls(i).shortcutValid = _FALSE
    NEXT
END SUB

SUB Tui_DialogBegin (dlg AS Tui_DialogModel, BYVAL title AS STRING, BYVAL w AS LONG, BYVAL height AS LONG)
    Tui_DialogInit dlg.frame, title, w, height
    dlg.controlCount = 0
    dlg.focusIndex = 0
    dlg.resultId = 0
    dlg.acceptButtonId = 0
    dlg.cancelButtonId = 0
    __Tui_DialogResetControls
END SUB

SUB __Tui_DialogAddControl (dlg AS Tui_DialogModel, ctl AS Tui_DialogControl)
    IF dlg.controlCount >= TUI_DLG_MAX_CTRL THEN EXIT SUB
    dlg.controlCount = dlg.controlCount + 1
    __Tui_DlgControls(dlg.controlCount) = ctl
END SUB

SUB Tui_DialogAddLabel (dlg AS Tui_DialogModel, BYVAL text AS STRING, BYVAL x AS LONG, BYVAL y AS LONG, BYVAL w AS LONG)
    DIM ctl AS Tui_DialogControl

    ctl.kind = TUI_DLGCTL_LABEL
    ctl.id = 0
    ctl.x = x
    ctl.y = y
    ctl.w = w
    ctl.text = text
    ctl.focusable = _FALSE
    __Tui_DialogAddControl dlg, ctl
END SUB

SUB Tui_DialogAddSeparator (dlg AS Tui_DialogModel, BYVAL x AS LONG, BYVAL y AS LONG, BYVAL w AS LONG)
    DIM ctl AS Tui_DialogControl

    ctl.kind = TUI_DLGCTL_SEPARATOR
    ctl.id = 0
    ctl.x = x
    ctl.y = y
    ctl.w = w
    ctl.focusable = _FALSE
    __Tui_DialogAddControl dlg, ctl
END SUB

SUB Tui_DialogAddInput (dlg AS Tui_DialogModel, BYVAL controlId AS LONG, BYVAL initialValue AS STRING, BYVAL x AS LONG, BYVAL y AS LONG, BYVAL w AS LONG)
    DIM ctl AS Tui_DialogControl

    ctl.kind = TUI_DLGCTL_INPUT
    ctl.id = controlId
    ctl.x = x
    ctl.y = y
    ctl.w = w
    ctl.value = initialValue
    ctl.cursorPos = LEN(initialValue) + 1
    ctl.focusable = _TRUE
    __Tui_DialogAddControl dlg, ctl

    IF dlg.focusIndex = 0 THEN dlg.focusIndex = dlg.controlCount
END SUB

SUB Tui_DialogAddButton (dlg AS Tui_DialogModel, BYVAL controlId AS LONG, BYVAL caption AS STRING, BYVAL x AS LONG, BYVAL y AS LONG)
    DIM ctl AS Tui_DialogControl

    ctl.kind = TUI_DLGCTL_BUTTON
    ctl.id = controlId
    ctl.x = x
    ctl.y = y
    ctl.text = caption
    ctl.w = LEN(Tui_AccelStrip(caption)) + 4
    ctl.focusable = _TRUE
    __Tui_DialogAddControl dlg, ctl

    IF dlg.focusIndex = 0 THEN dlg.focusIndex = dlg.controlCount
END SUB

SUB Tui_DialogSetControlShortcut (dlg AS Tui_DialogModel, BYVAL controlId AS LONG, BYVAL shortcutText AS STRING)
    DIM idx AS LONG

    idx = __Tui_DialogFindControlById(dlg, controlId)
    IF idx < 1 THEN EXIT SUB

    __Tui_DlgControls(idx).shortcutText = shortcutText
    Tui_ShortcutParse shortcutText, __Tui_DlgControls(idx).shortcutKeyCode, __Tui_DlgControls(idx).shortcutAltKeyCode, __Tui_DlgControls(idx).shortcutCtrl, __Tui_DlgControls(idx).shortcutAlt, __Tui_DlgControls(idx).shortcutShift, __Tui_DlgControls(idx).shortcutValid
END SUB

FUNCTION __Tui_DialogFindControlById& (dlg AS Tui_DialogModel, BYVAL controlId AS LONG)
    DIM i AS LONG

    FOR i = 1 TO dlg.controlCount
        IF __Tui_DlgControls(i).id = controlId THEN
            __Tui_DialogFindControlById = i
            EXIT FUNCTION
        END IF
    NEXT
END FUNCTION

FUNCTION __Tui_DialogFocusNext& (dlg AS Tui_DialogModel, BYVAL startIdx AS LONG, BYVAL direction AS LONG)
    DIM i AS LONG
    DIM tries AS LONG

    IF dlg.controlCount < 1 THEN EXIT FUNCTION

    i = startIdx
    IF i < 1 OR i > dlg.controlCount THEN i = 1

    FOR tries = 1 TO dlg.controlCount
        i = i + direction
        IF i < 1 THEN i = dlg.controlCount
        IF i > dlg.controlCount THEN i = 1

        IF __Tui_DlgControls(i).focusable THEN
            __Tui_DialogFocusNext = i
            EXIT FUNCTION
        END IF
    NEXT
END FUNCTION

SUB __Tui_DialogDrawControl (dlg AS Tui_DialogModel, BYVAL idx AS LONG, BYVAL mouseCol AS LONG, BYVAL mouseRow AS LONG)
    DIM ctl AS Tui_DialogControl
    DIM gx AS LONG
    DIM gy AS LONG
    DIM textOut AS STRING
    DIM isFocus AS _BYTE
    DIM isHot AS _BYTE
    DIM shownText AS STRING
    DIM textFg AS LONG
    DIM textBg AS LONG
    DIM lineIdx AS LONG
    DIM lineText AS STRING
    DIM viewH AS LONG
    DIM stripLen AS LONG

    ctl = __Tui_DlgControls(idx)
    gx = dlg.frame.rect.x + ctl.x
    gy = dlg.frame.rect.y + ctl.y
    isFocus = _IIF(idx = dlg.focusIndex, _TRUE, _FALSE)

    SELECT CASE ctl.kind
        CASE TUI_DLGCTL_LABEL
            ' Support '&' accelerator: highlighted char in TUI_CLR_BRIGHT.
            textOut = ctl.text
            IF ctl.w > 0 THEN
                stripLen = LEN(Tui_AccelStrip(textOut))
                IF stripLen < ctl.w THEN textOut = textOut + SPACE$(ctl.w - stripLen)
            END IF
            Tui_DrawAccelLabel gx, gy, textOut, TUI_CLR_TEXT, TUI_CLR_BRIGHT, TUI_CLR_BG

        CASE TUI_DLGCTL_SEPARATOR
            IF ctl.w > 0 THEN
                Tui_WriteAt gx, gy, STRING$(ctl.w, 196), TUI_CLR_MUTED, TUI_CLR_BG
            END IF

        CASE TUI_DLGCTL_INPUT
            IF ctl.w < 4 THEN EXIT SUB
            shownText = Tui_ClipTail(ctl.value, ctl.w - 2)
            textFg = _IIF(isFocus, TUI_CLR_BG, TUI_CLR_TEXT)
            textBg = _IIF(isFocus, TUI_CLR_ACTIVE, TUI_CLR_BG)
            Tui_WriteAt gx, gy, "[" + Tui_PadRight(shownText, ctl.w - 2) + "]", textFg, textBg

        CASE TUI_DLGCTL_BUTTON
            ' Support '&' accelerator: highlighted char in TUI_CLR_BRIGHT (or bg when active).
            isHot = __Tui_InternalPointInRect(mouseCol, mouseRow, gx, gy, LEN(Tui_AccelStrip(ctl.text)) + 4, 1)
            IF isHot OR isFocus THEN
                textFg = TUI_CLR_BG
                textBg = TUI_CLR_ACTIVE
                Tui_WriteAt gx, gy, "[ ", textFg, textBg
                Tui_DrawAccelLabel gx + 2, gy, ctl.text, textFg, TUI_CLR_BRIGHT, textBg
                Tui_WriteAt gx + 2 + LEN(Tui_AccelStrip(ctl.text)), gy, " ]", textFg, textBg
            ELSE
                textFg = TUI_CLR_ACTIVE
                textBg = TUI_CLR_BG
                Tui_WriteAt gx, gy, "[ ", textFg, textBg
                Tui_DrawAccelLabel gx + 2, gy, ctl.text, textFg, TUI_CLR_BRIGHT, textBg
                Tui_WriteAt gx + 2 + LEN(Tui_AccelStrip(ctl.text)), gy, " ]", textFg, textBg
            END IF

        CASE TUI_DLGCTL_CHECKBOX
            ' Render "[X] caption" or "[ ] caption"; accelerator support in caption.
            isHot = __Tui_InternalPointInRect(mouseCol, mouseRow, gx, gy, ctl.w, 1)
            IF isFocus OR isHot THEN
                textFg = TUI_CLR_BG
                textBg = TUI_CLR_ACTIVE
            ELSE
                textFg = TUI_CLR_TEXT
                textBg = TUI_CLR_BG
            END IF
            IF ctl.value = "1" THEN
                Tui_WriteAt gx, gy, "[X] ", textFg, textBg
            ELSE
                Tui_WriteAt gx, gy, "[ ] ", textFg, textBg
            END IF
            Tui_DrawAccelLabel gx + 4, gy, ctl.text, textFg, TUI_CLR_BRIGHT, textBg

        CASE TUI_DLGCTL_MLEDIT
            ' Bordered multiline edit area.  Renders up to ctl.h rows.
            viewH = ctl.h
            IF viewH < 1 THEN viewH = 1
            Tui_WriteAt gx, gy, CHR$(218) + STRING$(ctl.w - 2, 196) + CHR$(191), TUI_CLR_FRAME, TUI_CLR_BG
            Tui_WriteAt gx, gy + viewH + 1, CHR$(192) + STRING$(ctl.w - 2, 196) + CHR$(217), TUI_CLR_FRAME, TUI_CLR_BG
            FOR lineIdx = 1 TO viewH
                Tui_WriteAt gx, gy + lineIdx, CHR$(179), TUI_CLR_FRAME, TUI_CLR_BG
                Tui_WriteAt gx + ctl.w - 1, gy + lineIdx, CHR$(179), TUI_CLR_FRAME, TUI_CLR_BG
                lineText = Tui_DialogMultiEditGetLine(dlg, ctl.id, ctl.scrollLine + lineIdx - 1)
                lineText = Tui_ClipTail(lineText, ctl.w - 2)
                lineText = Tui_PadRight(lineText, ctl.w - 2)
                IF isFocus THEN
                    textFg = TUI_CLR_TEXT
                    textBg = TUI_CLR_ACTIVE
                ELSE
                    textFg = TUI_CLR_TEXT
                    textBg = TUI_CLR_BG
                END IF
                Tui_WriteAt gx + 1, gy + lineIdx, lineText, textFg, textBg
            NEXT
    END SELECT
END SUB

SUB __Tui_DialogHandleInputKey (BYVAL idx AS LONG, BYVAL keyCode AS LONG)
    DIM ctl AS Tui_DialogControl

    ctl = __Tui_DlgControls(idx)
    IF ctl.kind <> TUI_DLGCTL_INPUT THEN EXIT SUB

    SELECT CASE keyCode
        CASE 8
            IF LEN(ctl.value) > 0 THEN
                IF ctl.cursorPos < 1 THEN ctl.cursorPos = LEN(ctl.value) + 1
                IF ctl.cursorPos > LEN(ctl.value) + 1 THEN ctl.cursorPos = LEN(ctl.value) + 1
                IF ctl.cursorPos > 1 THEN
                    ctl.value = LEFT$(ctl.value, ctl.cursorPos - 2) + MID$(ctl.value, ctl.cursorPos)
                    ctl.cursorPos = ctl.cursorPos - 1
                END IF
            END IF
        CASE _KEY_LEFT
            IF ctl.cursorPos > 1 THEN ctl.cursorPos = ctl.cursorPos - 1
        CASE _KEY_RIGHT
            IF ctl.cursorPos < LEN(ctl.value) + 1 THEN ctl.cursorPos = ctl.cursorPos + 1
        CASE ELSE
            IF keyCode >= 32 AND keyCode <= 126 THEN
                IF ctl.cursorPos < 1 THEN ctl.cursorPos = LEN(ctl.value) + 1
                IF ctl.cursorPos > LEN(ctl.value) + 1 THEN ctl.cursorPos = LEN(ctl.value) + 1
                ctl.value = LEFT$(ctl.value, ctl.cursorPos - 1) + CHR$(keyCode) + MID$(ctl.value, ctl.cursorPos)
                ctl.cursorPos = ctl.cursorPos + 1
            END IF
    END SELECT

    __Tui_DlgControls(idx) = ctl
END SUB

SUB Tui_DialogAddPromptField (dlg AS Tui_DialogModel, BYVAL promptText AS STRING, BYVAL inputControlId AS LONG, BYVAL initialValue AS STRING)
    Tui_DialogAddLabel dlg, promptText, 2, 2, dlg.frame.rect.w - 4
    Tui_DialogAddInput dlg, inputControlId, initialValue, 2, 3, dlg.frame.rect.w - 4
END SUB

SUB Tui_DialogAddOkCancelButtons (dlg AS Tui_DialogModel, BYVAL okId AS LONG, BYVAL cancelId AS LONG, BYVAL okCaption AS STRING, BYVAL cancelCaption AS STRING)
    DIM okText AS STRING
    DIM cancelText AS STRING
    DIM okX AS LONG
    DIM cancelX AS LONG
    DIM buttonY AS LONG

    okText = "[ " + okCaption + " ]"
    cancelText = "[ " + cancelCaption + " ]"
    buttonY = dlg.frame.rect.h - 2
    cancelX = dlg.frame.rect.w - LEN(cancelText) - 2
    okX = cancelX - LEN(okText) - 2
    IF okX < 2 THEN okX = 2

    Tui_DialogAddButton dlg, okId, okCaption, okX, buttonY
    Tui_DialogAddButton dlg, cancelId, cancelCaption, cancelX, buttonY
    Tui_DialogSetAcceptCancel dlg, okId, cancelId
END SUB

SUB __Tui_DialogUpdateFocusFromMouse (dlg AS Tui_DialogModel, BYVAL mouseCol AS LONG, BYVAL mouseRow AS LONG, BYVAL mouseClick AS _BYTE)
    DIM i AS LONG
    DIM gx AS LONG
    DIM gy AS LONG
    DIM w AS LONG
    DIM h AS LONG

    IF NOT mouseClick THEN EXIT SUB

    FOR i = 1 TO dlg.controlCount
        gx = dlg.frame.rect.x + __Tui_DlgControls(i).x
        gy = dlg.frame.rect.y + __Tui_DlgControls(i).y

        SELECT CASE __Tui_DlgControls(i).kind
            CASE TUI_DLGCTL_INPUT
                w = __Tui_DlgControls(i).w
                IF __Tui_InternalPointInRect(mouseCol, mouseRow, gx, gy, w, 1) THEN
                    dlg.focusIndex = i
                    EXIT SUB
                END IF

            CASE TUI_DLGCTL_BUTTON
                w = LEN(Tui_AccelStrip(__Tui_DlgControls(i).text)) + 4
                IF __Tui_InternalPointInRect(mouseCol, mouseRow, gx, gy, w, 1) THEN
                    dlg.focusIndex = i
                    dlg.resultId = __Tui_DlgControls(i).id
                    EXIT SUB
                END IF

            CASE TUI_DLGCTL_CHECKBOX
                w = __Tui_DlgControls(i).w
                IF __Tui_InternalPointInRect(mouseCol, mouseRow, gx, gy, w, 1) THEN
                    dlg.focusIndex = i
                    ' Toggle on click.
                    IF __Tui_DlgControls(i).value = "1" THEN
                        __Tui_DlgControls(i).value = "0"
                    ELSE
                        __Tui_DlgControls(i).value = "1"
                    END IF
                    EXIT SUB
                END IF

            CASE TUI_DLGCTL_MLEDIT
                w = __Tui_DlgControls(i).w
                h = __Tui_DlgControls(i).h + 2 ' include border rows
                IF __Tui_InternalPointInRect(mouseCol, mouseRow, gx, gy, w, h) THEN
                    dlg.focusIndex = i
                    EXIT SUB
                END IF
        END SELECT
    NEXT
END SUB

FUNCTION Tui_DialogRun& (dlg AS Tui_DialogModel)
    ' Delegate to the Window Manager modal runner.
    Tui_DialogRun = IDEWM_RunModal(dlg)
END FUNCTION

FUNCTION Tui_DialogInputValue$ (dlg AS Tui_DialogModel, BYVAL controlId AS LONG)
    DIM idx AS LONG

    idx = __Tui_DialogFindControlById(dlg, controlId)
    IF idx > 0 THEN
        Tui_DialogInputValue = __Tui_DlgControls(idx).value
    END IF
END FUNCTION

SUB Tui_DialogSetAcceptCancel (dlg AS Tui_DialogModel, BYVAL acceptId AS LONG, BYVAL cancelId AS LONG)
    dlg.acceptButtonId = acceptId
    dlg.cancelButtonId = cancelId
END SUB

' ─────────────────────────────────────────────────────────────────────────────
' Checkbox control builder
' ─────────────────────────────────────────────────────────────────────────────

SUB Tui_DialogAddCheckbox (dlg AS Tui_DialogModel, BYVAL controlId AS LONG, BYVAL caption AS STRING, BYVAL initialChecked AS _BYTE, BYVAL x AS LONG, BYVAL y AS LONG)
    DIM ctl AS Tui_DialogControl

    ctl.kind = TUI_DLGCTL_CHECKBOX
    ctl.id = controlId
    ctl.x = x
    ctl.y = y
    ctl.text = caption
    ctl.w = LEN(Tui_AccelStrip(caption)) + 4  ' "[X] " + stripped caption
    ctl.value = _IIF(initialChecked, "1", "0")
    ctl.focusable = _TRUE
    __Tui_DialogAddControl dlg, ctl

    IF dlg.focusIndex = 0 THEN dlg.focusIndex = dlg.controlCount
END SUB

FUNCTION Tui_DialogCheckboxValue%% (dlg AS Tui_DialogModel, BYVAL controlId AS LONG)
    DIM idx AS LONG
    idx = __Tui_DialogFindControlById(dlg, controlId)
    IF idx > 0 THEN
        Tui_DialogCheckboxValue = _IIF(__Tui_DlgControls(idx).value = "1", _TRUE, _FALSE)
    END IF
END FUNCTION

FUNCTION __Tui_DialogHandleShortcut%% (dlg AS Tui_DialogModel, BYVAL keyCode AS LONG)
    DIM i AS LONG
    DIM ctrlHeld AS _BYTE
    DIM altHeld AS _BYTE
    DIM shiftHeld AS _BYTE

    ctrlHeld = _IIF(_KEYDOWN(_KEY_LCTRL) _ORELSE _KEYDOWN(_KEY_RCTRL), _TRUE, _FALSE)
    altHeld = _IIF(_KEYDOWN(_KEY_LALT) _ORELSE _KEYDOWN(_KEY_RALT), _TRUE, _FALSE)
    shiftHeld = _IIF(_KEYDOWN(_KEY_LSHIFT) _ORELSE _KEYDOWN(_KEY_RSHIFT), _TRUE, _FALSE)

    FOR i = 1 TO dlg.controlCount
        IF __Tui_DlgControls(i).shortcutValid THEN
            IF Tui_ShortcutMatches(keyCode, __Tui_DlgControls(i).shortcutKeyCode, __Tui_DlgControls(i).shortcutAltKeyCode, __Tui_DlgControls(i).shortcutCtrl, __Tui_DlgControls(i).shortcutAlt, __Tui_DlgControls(i).shortcutShift, ctrlHeld, altHeld, shiftHeld) THEN
                dlg.focusIndex = i
                SELECT CASE __Tui_DlgControls(i).kind
                    CASE TUI_DLGCTL_BUTTON
                        dlg.resultId = __Tui_DlgControls(i).id
                    CASE TUI_DLGCTL_CHECKBOX
                        IF __Tui_DlgControls(i).value = "1" THEN
                            __Tui_DlgControls(i).value = "0"
                        ELSE
                            __Tui_DlgControls(i).value = "1"
                        END IF
                END SELECT
                __Tui_DialogHandleShortcut = _TRUE
                EXIT FUNCTION
            END IF
        END IF
    NEXT
END FUNCTION

' ─────────────────────────────────────────────────────────────────────────────
' Multiline plain/syntax-highlighted edit control
'
' Content is stored as a pipe-delimited string in .value ("line1|line2|line3").
' syntaxHL: _TRUE = call __IDERender-style syntax highlighting per row.
'           _FALSE = plain text rendering.
' ─────────────────────────────────────────────────────────────────────────────

SUB Tui_DialogAddMultiEdit (dlg AS Tui_DialogModel, BYVAL controlId AS LONG, BYVAL x AS LONG, BYVAL y AS LONG, BYVAL w AS LONG, BYVAL height AS LONG, BYVAL syntaxHL AS _BYTE)
    DIM ctl AS Tui_DialogControl

    ctl.kind = TUI_DLGCTL_MLEDIT
    ctl.id = controlId
    ctl.x = x
    ctl.y = y
    ctl.w = w
    ctl.h = height
    ctl.syntaxHL = syntaxHL
    ctl.value = ""
    ctl.scrollLine = 1
    ctl.cursorPos = 1
    ctl.focusable = _TRUE
    __Tui_DialogAddControl dlg, ctl

    IF dlg.focusIndex = 0 THEN dlg.focusIndex = dlg.controlCount
END SUB

' Set the content of a multiline edit.  Lines are separated by CHR$(10).
' The control normalises them to pipe delimiter internally.
SUB Tui_DialogMultiEditSetContent (dlg AS Tui_DialogModel, BYVAL controlId AS LONG, BYVAL content AS STRING)
    DIM idx AS LONG
    DIM normalised AS STRING
    DIM i AS LONG
    DIM ch AS STRING

    idx = __Tui_DialogFindControlById(dlg, controlId)
    IF idx < 1 THEN EXIT SUB

    normalised = ""
    FOR i = 1 TO LEN(content)
        ch = MID$(content, i, 1)
        IF ch = CHR$(10) THEN
            normalised = normalised + "|"
        ELSEIF ch <> CHR$(13) THEN
            normalised = normalised + ch
        END IF
    NEXT
    __Tui_DlgControls(idx).value = normalised
    __Tui_DlgControls(idx).scrollLine = 1
END SUB

' Read one line from a multiline edit (1-based).  Returns "" if out of range.
FUNCTION Tui_DialogMultiEditGetLine$ (dlg AS Tui_DialogModel, BYVAL controlId AS LONG, BYVAL lineIdx AS LONG)
    DIM idx AS LONG
    DIM lineNum AS LONG
    DIM lineBuf AS STRING
    DIM i AS LONG
    DIM ch AS STRING

    idx = __Tui_DialogFindControlById(dlg, controlId)
    IF idx < 1 THEN EXIT FUNCTION

    lineNum = 1
    lineBuf = ""
    FOR i = 1 TO LEN(__Tui_DlgControls(idx).value)
        ch = MID$(__Tui_DlgControls(idx).value, i, 1)
        IF ch = "|" THEN
            IF lineNum = lineIdx THEN
                Tui_DialogMultiEditGetLine = lineBuf
                EXIT FUNCTION
            END IF
            lineNum = lineNum + 1
            lineBuf = ""
        ELSE
            lineBuf = lineBuf + ch
        END IF
    NEXT
    IF lineNum = lineIdx THEN Tui_DialogMultiEditGetLine = lineBuf
END FUNCTION

' ─────────────────────────────────────────────────────────────────────────────
' Popup list-window component
' ─────────────────────────────────────────────────────────────────────────────
'
' A lightweight bordered popup panel that shows a scrollable list of items with
' optional shortcut/annotation columns and separator rows.  Two usage modes:
'
'   Non-modal (for menu dropdowns drawn inside the main render loop):
'     1. Tui_PopupBegin pop, slot, x, y, width
'     2. Tui_PopupAddItem / Tui_PopupAddSep  (build item list)
'     3. Tui_PopupDraw pop, selItem, 0, 0    (render; pass 0,0 to skip hover)
'     4. Tui_PopupHitItem / Tui_PopupHitBounds  (hit-test in input handler)
'
'   Modal (for standalone pickers):
'     1. Tui_PopupBegin pop, slot, x, y, width
'     2. Tui_PopupAddItem / Tui_PopupAddSep
'     3. result = Tui_PopupRun(pop)          (blocks until selection or Esc)
'
' Multiple simultaneous popups (e.g. menu + submenu) are supported using
' different slot indices (0..TUI_POPUP_MAX_INSTANCES-1).
' ─────────────────────────────────────────────────────────────────────────────

CONST TUI_POPUP_MAX_ITEMS = 64
CONST TUI_POPUP_MAX_INSTANCES = 4

TYPE Tui_PopupModel
    slot AS LONG        ' item storage slot index (0-based)
    rect AS Tui_Rect    ' position and size (h auto = itemCount + 2)
    itemCount AS LONG
    selItem AS LONG     ' 1-based; managed internally by Tui_PopupRun
END TYPE

DIM SHARED __Tui_PopItemText(0 TO TUI_POPUP_MAX_INSTANCES - 1, 1 TO TUI_POPUP_MAX_ITEMS) AS STRING
DIM SHARED __Tui_PopItemShort(0 TO TUI_POPUP_MAX_INSTANCES - 1, 1 TO TUI_POPUP_MAX_ITEMS) AS STRING
DIM SHARED __Tui_PopItemData(0 TO TUI_POPUP_MAX_INSTANCES - 1, 1 TO TUI_POPUP_MAX_ITEMS) AS LONG

SUB Tui_PopupBegin (pop AS Tui_PopupModel, BYVAL slot AS LONG, BYVAL x AS LONG, BYVAL y AS LONG, BYVAL w AS LONG)
    DIM i AS LONG

    pop.slot = _CLAMP(slot, 0, TUI_POPUP_MAX_INSTANCES - 1)
    pop.rect.x = x
    pop.rect.y = y
    pop.rect.w = w
    pop.rect.h = 2
    pop.itemCount = 0
    pop.selItem = 0

    FOR i = 1 TO TUI_POPUP_MAX_ITEMS
        __Tui_PopItemText(pop.slot, i) = ""
        __Tui_PopItemShort(pop.slot, i) = ""
        __Tui_PopItemData(pop.slot, i) = 0
    NEXT
END SUB

SUB Tui_PopupAddItem (pop AS Tui_PopupModel, BYVAL text AS STRING, BYVAL shortcut AS STRING, BYVAL itemData AS LONG)
    IF pop.itemCount >= TUI_POPUP_MAX_ITEMS THEN EXIT SUB
    pop.itemCount = pop.itemCount + 1
    pop.rect.h = pop.itemCount + 2
    __Tui_PopItemText(pop.slot, pop.itemCount) = text
    __Tui_PopItemShort(pop.slot, pop.itemCount) = shortcut
    __Tui_PopItemData(pop.slot, pop.itemCount) = itemData
END SUB

SUB Tui_PopupAddSep (pop AS Tui_PopupModel)
    Tui_PopupAddItem pop, "---", "", 0
END SUB

' Draw the popup at its stored position.  selItem is 1-based highlighted row
' (0 = none).  Pass mouseCol=0, mouseRow=0 to disable mouse-hover highlighting.
SUB Tui_PopupDraw (pop AS Tui_PopupModel, BYVAL selItem AS LONG, BYVAL mouseCol AS LONG, BYVAL mouseRow AS LONG)
    DIM i AS LONG
    DIM row AS LONG
    DIM isFg AS LONG
    DIM isBg AS LONG
    DIM itemText AS STRING
    DIM strippedText AS STRING
    DIM shortText AS STRING
    DIM padded AS STRING
    DIM contentText AS STRING
    DIM fillRect AS Tui_Rect
    DIM isHover AS _BYTE
    DIM dropX AS LONG
    DIM dropY AS LONG
    DIM dropW AS LONG
    DIM dropH AS LONG
    DIM ampPos AS LONG
    DIM accelCol AS LONG

    dropX = pop.rect.x
    dropY = pop.rect.y
    dropW = pop.rect.w
    dropH = pop.rect.h

    fillRect = pop.rect
    Tui_FillRect fillRect, " ", 0, 7

    Tui_DrawShadowV dropX + dropW, dropY + 1, dropY + dropH
    Tui_DrawShadowH dropX + 1, dropY + dropH, dropW

    Tui_WriteAt dropX, dropY, CHR$(218) + STRING$(dropW - 2, 196) + CHR$(191), 0, 7
    Tui_WriteAt dropX, dropY + dropH - 1, CHR$(192) + STRING$(dropW - 2, 196) + CHR$(217), 0, 7

    FOR i = 1 TO pop.itemCount
        row = dropY + i

        IF __Tui_PopItemText(pop.slot, i) = "---" THEN
            Tui_WriteAt dropX, row, CHR$(195) + STRING$(dropW - 2, 196) + CHR$(180), 0, 7
        ELSE
            isHover = _IIF(mouseCol >= dropX _ANDALSO mouseCol < dropX + dropW _ANDALSO mouseRow = row, _TRUE, _FALSE)

            IF i = selItem OR isHover THEN
                isFg = 15
                isBg = 1
            ELSE
                isFg = 0
                isBg = 7
            END IF

            itemText = " " + __Tui_PopItemText(pop.slot, i)
            shortText = __Tui_PopItemShort(pop.slot, i)
            strippedText = Tui_AccelStrip(itemText)
            ampPos = INSTR(itemText, "&")

            IF LEN(shortText) > 0 THEN
                padded = Tui_PadRight(strippedText, dropW - LEN(shortText) - 2) + shortText + " "
            ELSE
                padded = Tui_PadRight(strippedText, dropW - 2) + " "
            END IF

            contentText = LEFT$(padded, dropW - 2)
            Tui_WriteAt dropX, row, CHR$(179), 0, 7
            Tui_WriteAt dropX + 1, row, contentText, isFg, isBg
            Tui_WriteAt dropX + dropW - 1, row, CHR$(179), 0, 7

            ' Overlay accelerator char in red (color 4) on light-gray bg for unselected.
            IF ampPos > 0 AND NOT isHover AND i <> selItem THEN
                accelCol = dropX + ampPos
                IF accelCol >= dropX + 1 _ANDALSO accelCol <= dropX + dropW - 2 THEN
                    Tui_WriteAt accelCol, row, MID$(itemText, ampPos + 1, 1), 4, 7
                END IF
            END IF
        END IF
    NEXT
END SUB

' Returns 1-based item index at mouseRow, or 0 if the row is a separator or miss.
FUNCTION Tui_PopupHitItem& (pop AS Tui_PopupModel, BYVAL mouseRow AS LONG)
    DIM itemRow AS LONG

    itemRow = mouseRow - pop.rect.y
    IF itemRow < 1 OR itemRow > pop.itemCount THEN EXIT FUNCTION
    IF __Tui_PopItemText(pop.slot, itemRow) = "---" THEN EXIT FUNCTION
    Tui_PopupHitItem = itemRow
END FUNCTION

' Returns true (_TRUE) when (mouseCol, mouseRow) falls inside the popup border.
FUNCTION Tui_PopupHitBounds%% (pop AS Tui_PopupModel, BYVAL mouseCol AS LONG, BYVAL mouseRow AS LONG)
    Tui_PopupHitBounds = __Tui_InternalPointInRect(mouseCol, mouseRow, pop.rect.x, pop.rect.y, pop.rect.w, pop.rect.h)
END FUNCTION

' Returns the data value stored for item at itemIdx (1-based).
FUNCTION Tui_PopupGetItemData& (pop AS Tui_PopupModel, BYVAL itemIdx AS LONG)
    IF itemIdx < 1 OR itemIdx > pop.itemCount THEN EXIT FUNCTION
    Tui_PopupGetItemData = __Tui_PopItemData(pop.slot, itemIdx)
END FUNCTION

' Modal event loop.  Returns the data value of the confirmed item, or 0 on cancel.
FUNCTION Tui_PopupRun& (pop AS Tui_PopupModel)
    DIM keyCode AS LONG
    DIM mouseRow AS LONG
    DIM mouseCol AS LONG
    DIM mouseButton AS LONG
    DIM mouseClick AS _BYTE
    DIM hitItem AS LONG
    DIM newSel AS LONG
    DIM tries AS LONG

    ' Advance to first non-separator item.
    pop.selItem = 1
    tries = 0
    DO WHILE pop.selItem <= pop.itemCount AND __Tui_PopItemText(pop.slot, pop.selItem) = "---"
        pop.selItem = pop.selItem + 1
        tries = tries + 1
        IF tries > pop.itemCount THEN EXIT DO
    LOOP
    IF pop.selItem > pop.itemCount THEN pop.selItem = 0

    DO
        __Tui_InternalReadMouse mouseRow, mouseCol, mouseButton, mouseClick

        Tui_PopupDraw pop, pop.selItem, mouseCol, mouseRow
        Tui_Present

        ' Update hover selection.
        hitItem = Tui_PopupHitItem(pop, mouseRow)
        IF hitItem > 0 THEN pop.selItem = hitItem

        ' Mouse click confirms; click outside cancels.
        IF mouseClick THEN
            IF hitItem > 0 THEN
                Tui_PopupRun = __Tui_PopItemData(pop.slot, hitItem)
                EXIT DO
            END IF
            IF NOT Tui_PopupHitBounds(pop, mouseCol, mouseRow) THEN EXIT DO
        END IF

        keyCode = _KEYHIT
        IF keyCode = 0 THEN
            _LIMIT 30
            _CONTINUE
        END IF

        SELECT CASE keyCode
            CASE 27
                EXIT DO

            CASE 13
                IF pop.selItem > 0 THEN
                    Tui_PopupRun = __Tui_PopItemData(pop.slot, pop.selItem)
                END IF
                EXIT DO

            CASE _KEY_UP
                newSel = _IIF(pop.selItem > 1, pop.selItem - 1, pop.itemCount)
                tries = 0
                DO WHILE __Tui_PopItemText(pop.slot, newSel) = "---"
                    newSel = newSel - 1
                    IF newSel < 1 THEN newSel = pop.itemCount
                    tries = tries + 1
                    IF tries > pop.itemCount THEN EXIT DO
                LOOP
                IF __Tui_PopItemText(pop.slot, newSel) <> "---" THEN pop.selItem = newSel

            CASE _KEY_DOWN
                newSel = _IIF(pop.selItem < pop.itemCount, pop.selItem + 1, 1)
                tries = 0
                DO WHILE __Tui_PopItemText(pop.slot, newSel) = "---"
                    newSel = newSel + 1
                    IF newSel > pop.itemCount THEN newSel = 1
                    tries = tries + 1
                    IF tries > pop.itemCount THEN EXIT DO
                LOOP
                IF __Tui_PopItemText(pop.slot, newSel) <> "---" THEN pop.selItem = newSel
        END SELECT
    LOOP

    LOCATE , , 0
END FUNCTION

' ─────────────────────────────────────────────────────────────────────────────
' Prompt dialog
' ─────────────────────────────────────────────────────────────────────────────

FUNCTION Tui_Prompt$ (BYVAL title AS STRING, BYVAL promptText AS STRING, BYVAL initialValue AS STRING)
    DIM dlg AS Tui_DialogModel
    DIM resultId AS LONG

    CONST __TUI_PROMPT_INPUT_ID = 1
    CONST __TUI_PROMPT_OK_ID = 1001
    CONST __TUI_PROMPT_CANCEL_ID = 1002

    Tui_PromptCancelled = _FALSE

    Tui_DialogBegin dlg, title, _CLAMP(_WIDTH - 20, 32, 72), 7
    Tui_DialogAddPromptField dlg, promptText, __TUI_PROMPT_INPUT_ID, initialValue
    Tui_DialogAddOkCancelButtons dlg, __TUI_PROMPT_OK_ID, __TUI_PROMPT_CANCEL_ID, "OK", "Cancel"

    resultId = Tui_DialogRun(dlg)
    IF resultId = __TUI_PROMPT_CANCEL_ID OR resultId = 0 THEN Tui_PromptCancelled = _TRUE
    Tui_Prompt = Tui_DialogInputValue(dlg, __TUI_PROMPT_INPUT_ID)
END FUNCTION

SUB IDEDialog_Find ()
    DIM dlg AS Tui_DialogModel
    DIM initialText AS STRING
    DIM resultId AS LONG

    initialText = IDESearch_LastFindText
    IF LEN(initialText) = 0 THEN
        initialText = IDEBuffer_CurrentWord
    END IF

    Tui_DialogBegin dlg, "Find", 48, 9
    Tui_DialogAddLabel dlg, "Find text:", 3, 2, 12
    Tui_DialogAddInput dlg, 1, initialText, 16, 2, 28
    Tui_DialogAddCheckbox dlg, 2, "Match Case", IDESearch_MatchCase, 3, 4
    Tui_DialogAddButton dlg, 10, "Find Next", 12, 6
    Tui_DialogAddButton dlg, 11, "Cancel", 26, 6
    Tui_DialogSetAcceptCancel dlg, 10, 11

    resultId = Tui_DialogRun(dlg)
    IF resultId = 10 THEN
        IDESearch_LastFindText = Tui_DialogInputValue(dlg, 1)
        IDESearch_MatchCase = Tui_DialogCheckboxValue(dlg, 2)
        IF LEN(IDESearch_LastFindText) > 0 THEN
            DIM dummy AS LONG
            dummy = IDEDoc_FindNext
        END IF
    END IF
END SUB

SUB IDEDialog_Replace ()
    DIM dlg AS Tui_DialogModel
    DIM initialFind AS STRING
    DIM resultId AS LONG
    DIM findText AS STRING
    DIM replaceText AS STRING
    DIM matchCase AS _BYTE

    initialFind = IDESearch_LastFindText
    IF LEN(initialFind) = 0 THEN
        initialFind = IDEBuffer_CurrentWord
    END IF

    Tui_DialogBegin dlg, "Replace", 54, 12
    Tui_DialogAddLabel dlg, "Find text:", 3, 2, 14
    Tui_DialogAddInput dlg, 1, initialFind, 18, 2, 32
    Tui_DialogAddLabel dlg, "Replace with:", 3, 4, 14
    Tui_DialogAddInput dlg, 2, IDESearch_LastReplaceText, 18, 4, 32
    Tui_DialogAddCheckbox dlg, 3, "Match Case", IDESearch_MatchCase, 3, 6
    Tui_DialogAddButton dlg, 10, "Find Next", 4, 9
    Tui_DialogAddButton dlg, 11, "Replace All", 18, 9
    Tui_DialogAddButton dlg, 12, "Cancel", 34, 9
    Tui_DialogSetAcceptCancel dlg, 10, 12

    resultId = Tui_DialogRun(dlg)
    findText = Tui_DialogInputValue(dlg, 1)
    replaceText = Tui_DialogInputValue(dlg, 2)
    matchCase = Tui_DialogCheckboxValue(dlg, 3)

    IF LEN(findText) > 0 THEN
        IDESearch_LastFindText = findText
        IDESearch_LastReplaceText = replaceText
        IDESearch_MatchCase = matchCase

        IF resultId = 10 THEN
            DIM dummy AS LONG
            dummy = IDEDoc_FindNext
        ELSEIF resultId = 11 THEN
            IDEDoc_ReplaceAll findText, replaceText, matchCase
        END IF
    END IF
END SUB

SUB IDEDialog_Project ()
    IF NOT IDEProject.isActive THEN
        IDEState_SetStatus "No project open. Use File -> Open Project (.MAK)"
        EXIT SUB
    END IF

    DIM listItems(1 TO IDEDOC_MAX) AS STRING
    DIM listSlots(1 TO IDEDOC_MAX) AS LONG
    DIM count AS LONG
    DIM i AS LONG
    count = 0

    FOR i = 1 TO IDEDOC_MAX
        IF IDEDocs(i).isOpen THEN
            count = count + 1
            listSlots(count) = i
            listItems(count) = _IIF(IDEDocs(i).isMainModule, "[Main] ", "       ") + _TOSTR$(IDEDocs(i).windowNumber) + ": " + IDEDocs(i).fileName
        END IF
    NEXT

    IF count = 0 THEN EXIT SUB

    DIM pop AS Tui_PopupModel
    DIM popX AS LONG, popY AS LONG, popW AS LONG
    popW = 48
    popX = ((IDEState_ScreenW - popW) \ 2) + 1
    popY = ((IDEState_ScreenH - (count + 4)) \ 2) + 1
    IF popY < 2 THEN popY = 2

    Tui_PopupBegin pop, 0, popX, popY, popW
    FOR i = 1 TO count
        Tui_PopupAddItem pop, listItems(i), "", i
    NEXT

    DIM selIdx AS LONG
    selIdx = Tui_PopupRun(pop)
    IF selIdx >= 1 AND selIdx <= count THEN
        IDEDoc_Activate listSlots(selIdx)
    END IF
END SUB

SUB IDEDialog_AsciiChart ()
    DIM dlgW AS LONG, dlgH AS LONG
    DIM dlgX AS LONG, dlgY AS LONG
    dlgW = 54
    dlgH = 22
    dlgX = ((IDEState_ScreenW - dlgW) \ 2) + 1
    dlgY = ((IDEState_ScreenH - dlgH) \ 2) + 1
    IF dlgX < 1 THEN dlgX = 1
    IF dlgY < 2 THEN dlgY = 2

    DIM selRow AS LONG, selCol AS LONG
    selRow = 4: selCol = 1

    DIM r AS Tui_Rect
    r.x = dlgX: r.y = dlgY: r.w = dlgW: r.h = dlgH

    DIM keyCode AS LONG
    DIM mouseRow AS LONG, mouseCol AS LONG, mouseBtn AS LONG, mouseClick AS _BYTE
    DIM row AS LONG, col AS LONG
    DIM charCode AS LONG
    DIM hexDigits AS STRING
    hexDigits = "0123456789ABCDEF"

    DO
        Tui_DrawBox r, " ASCII Chart ", TUI_CLR_BRIGHT, TUI_CLR_FRAME
        Tui_DrawShadowV r.x + r.w, r.y + 1, r.y + r.h
        Tui_DrawShadowH r.x + 1, r.y + r.h, r.w

        DIM headerStr AS STRING
        headerStr = "   "
        FOR col = 0 TO 15
            headerStr = headerStr + " " + MID$(hexDigits, col + 1, 1) + " "
        NEXT
        Tui_WriteAt r.x + 2, r.y + 1, headerStr, TUI_CLR_MUTED, TUI_CLR_BG

        FOR row = 0 TO 15
            DIM rowHeader AS STRING
            rowHeader = MID$(hexDigits, row + 1, 1) + " "
            Tui_WriteAt r.x + 3, r.y + 2 + row, rowHeader, TUI_CLR_MUTED, TUI_CLR_BG
            FOR col = 0 TO 15
                charCode = row * 16 + col
                DIM cellX AS LONG, cellY AS LONG
                cellX = r.x + 5 + col * 3
                cellY = r.y + 2 + row
                DIM cellChar AS STRING
                IF charCode = 0 THEN
                    cellChar = " "
                ELSE
                    cellChar = CHR$(charCode)
                END IF

                IF row = selRow AND col = selCol THEN
                    Tui_WriteAt cellX, cellY, " " + cellChar + " ", 0, 7
                ELSE
                    Tui_WriteAt cellX, cellY, " " + cellChar + " ", TUI_CLR_TEXT, TUI_CLR_BG
                END IF
            NEXT
        NEXT

        Tui_WriteAt r.x, r.y + 18, CHR$(195) + STRING$(r.w - 2, 196) + CHR$(180), TUI_CLR_FRAME, TUI_CLR_BG

        charCode = selRow * 16 + selCol
        DIM charDisplay AS STRING
        charDisplay = _IIF(charCode = 0, "NUL", CHR$(charCode))
        DIM hexCode AS STRING
        hexCode = MID$(hexDigits, (charCode \ 16) + 1, 1) + MID$(hexDigits, (charCode MOD 16) + 1, 1)
        DIM statusInfo AS STRING
        statusInfo = " Char: '" + charDisplay + "'   Dec: " + _TOSTR$(charCode) + "   Hex: " + hexCode
        Tui_WriteAt r.x + 3, r.y + 19, Tui_PadRight(statusInfo, r.w - 6), TUI_CLR_BRIGHT, TUI_CLR_BG
        Tui_WriteAt r.x + 3, r.y + 20, "[ Enter: Insert ]            [ Esc: Cancel ]", TUI_CLR_MUTED, TUI_CLR_BG

        Tui_Present

        __Tui_InternalReadMouse mouseRow, mouseCol, mouseBtn, mouseClick
        IF mouseClick THEN
            IF mouseRow >= r.y + 2 AND mouseRow <= r.y + 17 THEN
                IF mouseCol >= r.x + 5 AND mouseCol < r.x + 5 + 48 THEN
                    selRow = mouseRow - (r.y + 2)
                    selCol = (mouseCol - (r.x + 5)) \ 3
                    selRow = _CLAMP(selRow, 0, 15)
                    selCol = _CLAMP(selCol, 0, 15)
                END IF
            ELSEIF mouseRow = r.y + 20 THEN
                IF mouseCol >= r.x + 3 AND mouseCol <= r.x + 20 THEN
                    keyCode = 13
                ELSEIF mouseCol >= r.x + 30 AND mouseCol <= r.x + 46 THEN
                    EXIT DO
                END IF
            ELSEIF NOT Tui_RectContains(r, mouseCol, mouseRow) THEN
                EXIT DO
            END IF
        END IF

        IF keyCode = 0 THEN keyCode = _KEYHIT
        IF keyCode = 0 THEN
            _LIMIT 30
            _CONTINUE
        END IF

        SELECT CASE keyCode
            CASE 27
                EXIT DO
            CASE 13
                charCode = selRow * 16 + selCol
                IF IDEDoc_Active > 0 THEN IDEDoc_PushUndo IDEDoc_Active
                IDEBuffer_InsertText CHR$(charCode)
                IDEState_SetStatus "Inserted ASCII character " + _TOSTR$(charCode)
                EXIT DO
            CASE _KEY_LEFT
                selCol = _IIF(selCol > 0, selCol - 1, 15)
            CASE _KEY_RIGHT
                selCol = _IIF(selCol < 15, selCol + 1, 0)
            CASE _KEY_UP
                selRow = _IIF(selRow > 0, selRow - 1, 15)
            CASE _KEY_DOWN
                selRow = _IIF(selRow < 15, selRow + 1, 0)
        END SELECT
        keyCode = 0
    LOOP

    IDEState_RequestDraw
END SUB
