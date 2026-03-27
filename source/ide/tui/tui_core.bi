$INCLUDEONCE

CONST TUI_CLR_TEXT = 7
CONST TUI_CLR_BG = 1
CONST TUI_CLR_FRAME = 15
CONST TUI_CLR_TITLE = 14
CONST TUI_CLR_MUTED = 8
CONST TUI_CLR_ACTIVE = 11
CONST TUI_CLR_ERROR = 12
CONST TUI_CLR_WARN = 14
CONST TUI_CLR_INFO = 10
CONST TUI_CLR_KEYWORD = 11
CONST TUI_CLR_STRING = 14
CONST TUI_CLR_NUMBER = 10
CONST TUI_CLR_COMMENT = 8
CONST TUI_CLR_SYMBOL = 15

TYPE Tui_Rect
    x AS LONG
    y AS LONG
    w AS LONG
    h AS LONG
END TYPE

DIM SHARED Tui_ScreenW AS LONG
DIM SHARED Tui_ScreenH AS LONG
DIM SHARED Tui_PromptCancelled AS _BYTE

FUNCTION Tui_Repeat$ (fillText AS STRING, count AS LONG)
    IF count <= 0 OR LEN(fillText) = 0 THEN EXIT FUNCTION
    Tui_Repeat = STRING$(count, LEFT$(fillText, 1))
END FUNCTION

FUNCTION Tui_PadRight$ (text AS STRING, width AS LONG)
    DIM result AS STRING

    IF width <= 0 THEN EXIT FUNCTION

    result = text
    IF LEN(result) > width THEN
        result = LEFT$(result, width)
    ELSEIF LEN(result) < width THEN
        result = result + SPACE$(width - LEN(result))
    END IF

    Tui_PadRight = result
END FUNCTION

FUNCTION Tui_ClipTail$ (text AS STRING, width AS LONG)
    IF width <= 0 THEN EXIT FUNCTION

    IF LEN(text) <= width THEN
        Tui_ClipTail = Tui_PadRight(text, width)
    ELSE
        Tui_ClipTail = RIGHT$(text, width)
    END IF
END FUNCTION

SUB Tui_Init (screenWidth AS LONG, screenHeight AS LONG)
    Tui_ScreenW = screenWidth
    Tui_ScreenH = screenHeight

    _CONSOLE ON
    _DEST _CONSOLE
    WIDTH Tui_ScreenW, Tui_ScreenH
    COLOR TUI_CLR_TEXT, TUI_CLR_BG
    CLS
    LOCATE , , 0
END SUB

SUB Tui_WriteAt (x AS LONG, y AS LONG, text AS STRING, fg AS LONG, bg AS LONG)
    DIM clipped AS STRING

    IF y < 1 OR y > Tui_ScreenH THEN EXIT SUB
    IF LEN(text) = 0 THEN EXIT SUB

    clipped = text

    IF x < 1 THEN
        IF 2 - x > LEN(clipped) THEN EXIT SUB
        clipped = MID$(clipped, 2 - x)
        x = 1
    END IF

    IF x > Tui_ScreenW THEN EXIT SUB

    IF LEN(clipped) > Tui_ScreenW - x + 1 THEN
        clipped = LEFT$(clipped, Tui_ScreenW - x + 1)
    END IF

    COLOR fg, bg
    LOCATE y, x
    PRINT clipped;
END SUB

SUB Tui_FillRect (rect AS Tui_Rect, fillText AS STRING, fg AS LONG, bg AS LONG)
    DIM row AS LONG
    DIM fillLine AS STRING

    IF rect.w <= 0 OR rect.h <= 0 THEN EXIT SUB

    fillLine = Tui_Repeat(fillText, rect.w)
    FOR row = 0 TO rect.h - 1
        Tui_WriteAt rect.x, rect.y + row, fillLine, fg, bg
    NEXT
END SUB

SUB Tui_DrawBox (rect AS Tui_Rect, title AS STRING, fg AS LONG, bg AS LONG)
    DIM innerWidth AS LONG
    DIM row AS LONG
    DIM topLine AS STRING
    DIM midLine AS STRING
    DIM bottomLine AS STRING
    DIM titleText AS STRING

    IF rect.w < 2 OR rect.h < 2 THEN EXIT SUB

    innerWidth = rect.w - 2
    topLine = "+" + Tui_Repeat("-", innerWidth) + "+"
    midLine = "|" + Tui_Repeat(" ", innerWidth) + "|"
    bottomLine = topLine

    Tui_WriteAt rect.x, rect.y, topLine, fg, bg

    FOR row = 1 TO rect.h - 2
        Tui_WriteAt rect.x, rect.y + row, midLine, fg, bg
    NEXT

    Tui_WriteAt rect.x, rect.y + rect.h - 1, bottomLine, fg, bg

    IF LEN(title) > 0 AND rect.w > 6 THEN
        titleText = " " + Tui_PadRight(title, _CLAMP(rect.w - 4, 1, LEN(title))) + " "
        IF LEN(titleText) > rect.w - 2 THEN titleText = LEFT$(titleText, rect.w - 2)
        Tui_WriteAt rect.x + 2, rect.y, titleText, TUI_CLR_TITLE, bg
    END IF
END SUB

FUNCTION Tui_Prompt$ (title AS STRING, promptText AS STRING, initialValue AS STRING)
    DIM box AS Tui_Rect
    DIM inputText AS STRING
    DIM keyCode AS LONG
    DIM viewWidth AS LONG
    DIM shownText AS STRING

    Tui_PromptCancelled = _FALSE
    inputText = initialValue

    box.w = _CLAMP(Tui_ScreenW - 20, 32, 72)
    box.h = 6
    box.x = ((Tui_ScreenW - box.w) \ 2) + 1
    box.y = ((Tui_ScreenH - box.h) \ 2) + 1

    DO
        Tui_DrawBox box, title, TUI_CLR_FRAME, TUI_CLR_BG
        Tui_WriteAt box.x + 2, box.y + 2, Tui_PadRight(promptText, box.w - 4), TUI_CLR_TEXT, TUI_CLR_BG
        Tui_WriteAt box.x + 2, box.y + 3, Tui_Repeat(" ", box.w - 4), TUI_CLR_TEXT, TUI_CLR_BG

        viewWidth = box.w - 4
        shownText = Tui_ClipTail(inputText, viewWidth)
        Tui_WriteAt box.x + 2, box.y + 3, shownText, TUI_CLR_ACTIVE, TUI_CLR_BG

        LOCATE box.y + 3, box.x + 2 + LEN(RIGHT$(inputText, viewWidth)), 1
        keyCode = _KEYHIT

        IF keyCode = 0 THEN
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

FUNCTION Tui_Confirm%% (title AS STRING, promptText AS STRING)
    DIM box AS Tui_Rect
    DIM keyCode AS LONG

    box.w = _CLAMP(Tui_ScreenW - 24, 28, 64)
    box.h = 6
    box.x = ((Tui_ScreenW - box.w) \ 2) + 1
    box.y = ((Tui_ScreenH - box.h) \ 2) + 1

    DO
        Tui_DrawBox box, title, TUI_CLR_FRAME, TUI_CLR_BG
        Tui_WriteAt box.x + 2, box.y + 2, Tui_PadRight(promptText, box.w - 4), TUI_CLR_TEXT, TUI_CLR_BG
        Tui_WriteAt box.x + 2, box.y + 3, Tui_PadRight("[Y]es  [N]o", box.w - 4), TUI_CLR_ACTIVE, TUI_CLR_BG
        LOCATE , , 0

        keyCode = _KEYHIT
        IF keyCode = 0 THEN
            _LIMIT 30
        ELSEIF keyCode = 27 OR UCASE$(CHR$(keyCode)) = "N" THEN
            Tui_Confirm = _FALSE
            EXIT FUNCTION
        ELSEIF UCASE$(CHR$(keyCode)) = "Y" THEN
            Tui_Confirm = _TRUE
            EXIT FUNCTION
        END IF
    LOOP
END FUNCTION
