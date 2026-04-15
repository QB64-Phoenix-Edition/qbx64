$INCLUDEONCE

'$INCLUDE:'ide_tui.bi'

CONST TUI_DLGCTL_NONE = 0
CONST TUI_DLGCTL_LABEL = 1
CONST TUI_DLGCTL_INPUT = 2
CONST TUI_DLGCTL_BUTTON = 3
CONST TUI_DLGCTL_SEPARATOR = 4
CONST TUI_DLG_MAX_CTRL = 32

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
    text AS STRING
    value AS STRING
    cursorPos AS LONG
    focusable AS _BYTE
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

SUB Tui_DialogInit (frame AS Tui_DialogFrame, title AS STRING, width AS LONG, height AS LONG)
    frame.title = title
    frame.rect.w = width
    frame.rect.h = height
    frame.rect.x = ((_WIDTH - frame.rect.w) \ 2) + 1
    frame.rect.y = ((_HEIGHT - frame.rect.h) \ 2) + 1
    frame.dragging = _FALSE
    frame.dragOffsetX = 0
    frame.dragOffsetY = 0
    __Tui_InternalClampDialog frame
END SUB

FUNCTION __Tui_InternalIsDialogTitleHit%% (frame AS Tui_DialogFrame, mouseCol AS LONG, mouseRow AS LONG)
    IF mouseRow <> frame.rect.y THEN EXIT FUNCTION
    IF mouseCol < frame.rect.x + 1 _ORELSE mouseCol > frame.rect.x + frame.rect.w - 2 THEN EXIT FUNCTION
    __Tui_InternalIsDialogTitleHit = _TRUE
END FUNCTION

SUB Tui_DialogUpdateDrag (frame AS Tui_DialogFrame, mouseCol AS LONG, mouseRow AS LONG, mouseButton AS LONG, mouseClick AS _BYTE)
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
        __Tui_DlgControls(i).text = ""
        __Tui_DlgControls(i).value = ""
        __Tui_DlgControls(i).cursorPos = 1
        __Tui_DlgControls(i).focusable = _FALSE
    NEXT
END SUB

SUB Tui_DialogBegin (dlg AS Tui_DialogModel, title AS STRING, width AS LONG, height AS LONG)
    Tui_DialogInit dlg.frame, title, width, height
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

SUB Tui_DialogAddLabel (dlg AS Tui_DialogModel, text AS STRING, x AS LONG, y AS LONG, width AS LONG)
    DIM ctl AS Tui_DialogControl

    ctl.kind = TUI_DLGCTL_LABEL
    ctl.id = 0
    ctl.x = x
    ctl.y = y
    ctl.w = width
    ctl.text = text
    ctl.focusable = _FALSE
    __Tui_DialogAddControl dlg, ctl
END SUB

SUB Tui_DialogAddSeparator (dlg AS Tui_DialogModel, x AS LONG, y AS LONG, width AS LONG)
    DIM ctl AS Tui_DialogControl

    ctl.kind = TUI_DLGCTL_SEPARATOR
    ctl.id = 0
    ctl.x = x
    ctl.y = y
    ctl.w = width
    ctl.focusable = _FALSE
    __Tui_DialogAddControl dlg, ctl
END SUB

SUB Tui_DialogAddInput (dlg AS Tui_DialogModel, controlId AS LONG, initialValue AS STRING, x AS LONG, y AS LONG, width AS LONG)
    DIM ctl AS Tui_DialogControl

    ctl.kind = TUI_DLGCTL_INPUT
    ctl.id = controlId
    ctl.x = x
    ctl.y = y
    ctl.w = width
    ctl.value = initialValue
    ctl.cursorPos = LEN(initialValue) + 1
    ctl.focusable = _TRUE
    __Tui_DialogAddControl dlg, ctl

    IF dlg.focusIndex = 0 THEN dlg.focusIndex = dlg.controlCount
END SUB

SUB Tui_DialogAddButton (dlg AS Tui_DialogModel, controlId AS LONG, caption AS STRING, x AS LONG, y AS LONG)
    DIM ctl AS Tui_DialogControl

    ctl.kind = TUI_DLGCTL_BUTTON
    ctl.id = controlId
    ctl.x = x
    ctl.y = y
    ctl.text = caption
    ctl.w = LEN(caption) + 4
    ctl.focusable = _TRUE
    __Tui_DialogAddControl dlg, ctl

    IF dlg.focusIndex = 0 THEN dlg.focusIndex = dlg.controlCount
END SUB

FUNCTION __Tui_DialogFindControlById& (dlg AS Tui_DialogModel, controlId AS LONG)
    DIM i AS LONG

    FOR i = 1 TO dlg.controlCount
        IF __Tui_DlgControls(i).id = controlId THEN
            __Tui_DialogFindControlById = i
            EXIT FUNCTION
        END IF
    NEXT
END FUNCTION

FUNCTION __Tui_DialogFocusNext& (dlg AS Tui_DialogModel, startIdx AS LONG, direction AS LONG)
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

SUB __Tui_DialogDrawControl (dlg AS Tui_DialogModel, idx AS LONG, mouseCol AS LONG, mouseRow AS LONG)
    DIM ctl AS Tui_DialogControl
    DIM gx AS LONG
    DIM gy AS LONG
    DIM textOut AS STRING
    DIM isFocus AS _BYTE
    DIM isHot AS _BYTE
    DIM shownText AS STRING
    DIM textFg AS LONG
    DIM textBg AS LONG

    ctl = __Tui_DlgControls(idx)
    gx = dlg.frame.rect.x + ctl.x
    gy = dlg.frame.rect.y + ctl.y
    isFocus = _IIF(idx = dlg.focusIndex, _TRUE, _FALSE)

    SELECT CASE ctl.kind
        CASE TUI_DLGCTL_LABEL
            textOut = ctl.text
            IF ctl.w > 0 THEN textOut = Tui_PadRight(textOut, ctl.w)
            Tui_WriteAt gx, gy, textOut, TUI_CLR_TEXT, TUI_CLR_BG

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
            textOut = "[ " + ctl.text + " ]"
            isHot = __Tui_InternalPointInRect(mouseCol, mouseRow, gx, gy, LEN(textOut), 1)
            IF isHot OR isFocus THEN
                Tui_WriteAt gx, gy, textOut, TUI_CLR_BG, TUI_CLR_ACTIVE
            ELSE
                Tui_WriteAt gx, gy, textOut, TUI_CLR_ACTIVE, TUI_CLR_BG
            END IF
    END SELECT
END SUB

SUB __Tui_DialogHandleInputKey (idx AS LONG, keyCode AS LONG)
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

SUB Tui_DialogAddPromptField (dlg AS Tui_DialogModel, promptText AS STRING, inputControlId AS LONG, initialValue AS STRING)
    Tui_DialogAddLabel dlg, promptText, 2, 2, dlg.frame.rect.w - 4
    Tui_DialogAddInput dlg, inputControlId, initialValue, 2, 3, dlg.frame.rect.w - 4
END SUB

SUB Tui_DialogAddOkCancelButtons (dlg AS Tui_DialogModel, okId AS LONG, cancelId AS LONG, okCaption AS STRING, cancelCaption AS STRING)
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

SUB __Tui_DialogUpdateFocusFromMouse (dlg AS Tui_DialogModel, mouseCol AS LONG, mouseRow AS LONG, mouseClick AS _BYTE)
    DIM i AS LONG
    DIM gx AS LONG
    DIM gy AS LONG
    DIM w AS LONG
    DIM buttonText AS STRING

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
                buttonText = "[ " + __Tui_DlgControls(i).text + " ]"
                IF __Tui_InternalPointInRect(mouseCol, mouseRow, gx, gy, LEN(buttonText), 1) THEN
                    dlg.focusIndex = i
                    dlg.resultId = __Tui_DlgControls(i).id
                    EXIT SUB
                END IF
        END SELECT
    NEXT
END SUB

FUNCTION Tui_DialogRun& (dlg AS Tui_DialogModel)
    DIM keyCode AS LONG
    DIM mouseRow AS LONG
    DIM mouseCol AS LONG
    DIM mouseButton AS LONG
    DIM mouseClick AS _BYTE
    DIM i AS LONG
    DIM focusCtl AS Tui_DialogControl
    DIM inputViewW AS LONG
    DIM caretOffset AS LONG
    DIM inputLeft AS LONG

    DO
        __Tui_InternalReadMouse mouseRow, mouseCol, mouseButton, mouseClick
        Tui_DialogUpdateDrag dlg.frame, mouseCol, mouseRow, mouseButton, mouseClick

        Tui_DialogDrawFrame dlg.frame
        FOR i = 1 TO dlg.controlCount
            __Tui_DialogDrawControl dlg, i, mouseCol, mouseRow
        NEXT

        IF dlg.focusIndex > 0 THEN
            focusCtl = __Tui_DlgControls(dlg.focusIndex)
            IF focusCtl.kind = TUI_DLGCTL_INPUT THEN
                inputViewW = focusCtl.w - 2
                IF inputViewW < 1 THEN inputViewW = 1
                caretOffset = LEN(RIGHT$(LEFT$(focusCtl.value, focusCtl.cursorPos - 1), inputViewW))
                inputLeft = dlg.frame.rect.x + focusCtl.x + 1
                LOCATE dlg.frame.rect.y + focusCtl.y, inputLeft + caretOffset, 1
            ELSE
                LOCATE , , 0
            END IF
        ELSE
            LOCATE , , 0
        END IF

        Tui_Present

        __Tui_DialogUpdateFocusFromMouse dlg, mouseCol, mouseRow, mouseClick
        IF dlg.resultId <> 0 THEN EXIT DO

        keyCode = _KEYHIT
        IF keyCode = 0 THEN
            _LIMIT 30
            _CONTINUE
        END IF

        SELECT CASE keyCode
            CASE 27
                dlg.resultId = dlg.cancelButtonId
                EXIT DO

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
                        EXIT DO
                    ELSEIF focusCtl.kind = TUI_DLGCTL_INPUT THEN
                        IF dlg.acceptButtonId <> 0 THEN
                            dlg.resultId = dlg.acceptButtonId
                            EXIT DO
                        END IF
                    END IF
                END IF

            CASE ELSE
                IF dlg.focusIndex > 0 THEN
                    __Tui_DialogHandleInputKey dlg.focusIndex, keyCode
                END IF
        END SELECT
    LOOP

    LOCATE , , 0
    Tui_DialogRun = dlg.resultId
END FUNCTION

FUNCTION Tui_DialogInputValue$ (dlg AS Tui_DialogModel, controlId AS LONG)
    DIM idx AS LONG

    idx = __Tui_DialogFindControlById(dlg, controlId)
    IF idx > 0 THEN
        Tui_DialogInputValue = __Tui_DlgControls(idx).value
    END IF
END FUNCTION

SUB Tui_DialogSetAcceptCancel (dlg AS Tui_DialogModel, acceptId AS LONG, cancelId AS LONG)
    dlg.acceptButtonId = acceptId
    dlg.cancelButtonId = cancelId
END SUB

FUNCTION Tui_Prompt$ (title AS STRING, promptText AS STRING, initialValue AS STRING)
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
