$INCLUDEONCE

'$INCLUDE:'ide_tui.bi'

TYPE Tui_DialogFrame
    rect AS Tui_Rect
    title AS STRING
    dragging AS _BYTE
    dragOffsetX AS LONG
    dragOffsetY AS LONG
END TYPE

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

FUNCTION Tui_Prompt$ (title AS STRING, promptText AS STRING, initialValue AS STRING)
    DIM frame AS Tui_DialogFrame
    DIM inputText AS STRING
    DIM keyCode AS LONG
    DIM viewWidth AS LONG
    DIM shownText AS STRING
    DIM mouseRow AS LONG
    DIM mouseCol AS LONG
    DIM mouseButton AS LONG
    DIM mouseClick AS _BYTE
    DIM okX AS LONG
    DIM cancelX AS LONG
    DIM buttonY AS LONG
    DIM okHot AS _BYTE
    DIM cancelHot AS _BYTE

    Tui_PromptCancelled = _FALSE
    inputText = initialValue

    Tui_DialogInit frame, title, _CLAMP(_WIDTH - 20, 32, 72), 7

    DO
        __Tui_InternalReadMouse mouseRow, mouseCol, mouseButton, mouseClick
        Tui_DialogUpdateDrag frame, mouseCol, mouseRow, mouseButton, mouseClick
        Tui_DialogDrawFrame frame

        buttonY = frame.rect.y + 5
        okX = frame.rect.x + frame.rect.w - 18
        cancelX = frame.rect.x + frame.rect.w - 10

        Tui_WriteAt frame.rect.x + 2, frame.rect.y + 2, Tui_PadRight(promptText, frame.rect.w - 4), TUI_CLR_TEXT, TUI_CLR_BG
        Tui_WriteAt frame.rect.x + 2, frame.rect.y + 3, Tui_Repeat(" ", frame.rect.w - 4), TUI_CLR_TEXT, TUI_CLR_BG

        viewWidth = frame.rect.w - 4
        shownText = Tui_ClipTail(inputText, viewWidth)
        Tui_WriteAt frame.rect.x + 2, frame.rect.y + 3, shownText, TUI_CLR_ACTIVE, TUI_CLR_BG

        okHot = __Tui_InternalPointInRect(mouseCol, mouseRow, okX, buttonY, 6, 1)
        cancelHot = __Tui_InternalPointInRect(mouseCol, mouseRow, cancelX, buttonY, 10, 1)
        Tui_WriteAt okX, buttonY, "[ OK ]", _IIF(okHot, TUI_CLR_BG, TUI_CLR_ACTIVE), _IIF(okHot, TUI_CLR_ACTIVE, TUI_CLR_BG)
        Tui_WriteAt cancelX, buttonY, "[ Cancel ]", _IIF(cancelHot, TUI_CLR_BG, TUI_CLR_ACTIVE), _IIF(cancelHot, TUI_CLR_ACTIVE, TUI_CLR_BG)

        LOCATE frame.rect.y + 3, frame.rect.x + 2 + LEN(RIGHT$(inputText, viewWidth)), 1
        Tui_Present
        keyCode = _KEYHIT

        IF mouseClick THEN
            IF okHot THEN EXIT DO
            IF cancelHot THEN
                Tui_PromptCancelled = _TRUE
                EXIT DO
            END IF
        ELSEIF keyCode = 0 THEN
            _LIMIT 30
        ELSEIF keyCode = 27 THEN
            Tui_PromptCancelled = _TRUE
            EXIT DO
        ELSEIF keyCode = 13 THEN
            EXIT DO
        ELSEIF keyCode = 8 THEN
            IF LEN(inputText) > 0 THEN inputText = LEFT$(inputText, LEN(inputText) - 1)
        ELSEIF keyCode = 9 THEN
            inputText = inputText + SPACE$(4)
        ELSEIF keyCode >= 32 AND keyCode <= 126 THEN
            inputText = inputText + CHR$(keyCode)
        END IF
    LOOP

    LOCATE , , 0
    Tui_Prompt = inputText
END FUNCTION
