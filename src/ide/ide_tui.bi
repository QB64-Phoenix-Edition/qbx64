$INCLUDEONCE

CONST TUI_CLR_BG = 1
CONST TUI_CLR_MUTED = 2
CONST TUI_CLR_ERROR_BAR = 3
CONST TUI_CLR_ERROR = 4
CONST TUI_CLR_MATCH = 5
CONST TUI_CLR_ACTIVE = 6
CONST TUI_CLR_FRAME = 7
CONST TUI_CLR_NUMBER = 8
CONST TUI_CLR_META = 10
CONST TUI_CLR_COMMENT = 11
CONST TUI_CLR_KEYWORD = 12
CONST TUI_CLR_TEXT = 13
CONST TUI_CLR_STRING = 14
CONST TUI_CLR_BRIGHT = 15
CONST TUI_CLR_TITLE = 1
CONST TUI_CLR_WARN = 14
CONST TUI_CLR_INFO = 10
CONST TUI_CLR_SYMBOL = 13

CONST TUI_CHR_TL = CHR$(218)
CONST TUI_CHR_TR = CHR$(191)
CONST TUI_CHR_BL = CHR$(192)
CONST TUI_CHR_BR = CHR$(217)
CONST TUI_CHR_H = CHR$(196)
CONST TUI_CHR_V = CHR$(179)
CONST TUI_CHR_LT = CHR$(195)
CONST TUI_CHR_RT = CHR$(180)
CONST TUI_CHR_UP = CHR$(24)
CONST TUI_CHR_DN = CHR$(25)
CONST TUI_CHR_LF = CHR$(27)
CONST TUI_CHR_RTARROW = CHR$(26)
CONST TUI_CHR_SCROLL = CHR$(176)
CONST TUI_CHR_SCROLLBOX = CHR$(219)

TYPE Tui_Rect
    x AS LONG
    y AS LONG
    w AS LONG
    h AS LONG
END TYPE

DIM SHARED __Tui_InternalScreenW AS LONG
DIM SHARED __Tui_InternalScreenH AS LONG
DIM SHARED __Tui_InternalFontHeight AS LONG
DIM SHARED Tui_PromptCancelled AS _BYTE

CONST __TUI_MIN_W = 80
CONST __TUI_MIN_H = 25

FUNCTION __Tui_InternalPointInRect%% (x AS LONG, y AS LONG, left AS LONG, top AS LONG, width AS LONG, height AS LONG)
    IF x < left _ORELSE y < top THEN EXIT FUNCTION
    IF x > left + width - 1 _ORELSE y > top + height - 1 THEN EXIT FUNCTION
    __Tui_InternalPointInRect = _TRUE
END FUNCTION

SUB __Tui_InternalReadMouse (row AS LONG, col AS LONG, lButton AS LONG, click AS _BYTE)
    STATIC prevLButton AS LONG

    WHILE _MOUSEINPUT
    WEND

    row = _MOUSEY
    col = _MOUSEX
    lButton = _MOUSEBUTTON(1)
    click = _IIF(lButton <> 0 _ANDALSO prevLButton = 0, _TRUE, _FALSE)
    prevLButton = lButton
END SUB

SUB Tui_ApplyDefaultPalette
    _PALETTECOLOR 1, _RGB32(0, 0, 39), 0
    _PALETTECOLOR 2, _RGB32(84, 84, 84), 0
    _PALETTECOLOR 4, _RGB32(170, 0, 0), 0
    _PALETTECOLOR 5, _RGB32(0, 88, 108), 0
    _PALETTECOLOR 6, _RGB32(0, 49, 78), 0
    _PALETTECOLOR 7, _RGB32(170, 170, 170), 0
    _PALETTECOLOR 8, _RGB32(216, 98, 78), 0
    _PALETTECOLOR 10, _RGB32(85, 206, 85), 0
    _PALETTECOLOR 11, _RGB32(98, 98, 98), 0
    _PALETTECOLOR 12, _RGB32(69, 118, 147), 0
    _PALETTECOLOR 13, _RGB32(216, 216, 216), 0
    _PALETTECOLOR 14, _RGB32(255, 167, 0), 0
    _PALETTECOLOR 15, _RGB32(255, 255, 255), 0
END SUB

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

SUB Tui_DrawShadowCell (x AS LONG, y AS LONG)
    DIM chCode AS LONG
    DIM attr AS LONG
    DIM fg AS LONG

    IF x < 1 _ORELSE y < 1 _ORELSE x > __Tui_InternalScreenW _ORELSE y > __Tui_InternalScreenH THEN EXIT SUB

    chCode = SCREEN(y, x)
    IF chCode < 32 OR chCode > 255 THEN chCode = 32

    attr = SCREEN(y, x, 1)
    fg = attr AND 15

    ' Keep existing character/foreground and only darken the background.
    Tui_WriteAt x, y, CHR$(chCode), fg, 0
END SUB

SUB Tui_DrawShadowV (x AS LONG, topY AS LONG, bottomY AS LONG)
    DIM y AS LONG

    IF bottomY < topY THEN EXIT SUB
    FOR y = topY TO bottomY
        Tui_DrawShadowCell x, y
    NEXT
END SUB

SUB Tui_DrawShadowH (leftX AS LONG, y AS LONG, width AS LONG)
    DIM x AS LONG
    DIM rightX AS LONG

    IF width <= 0 THEN EXIT SUB
    rightX = leftX + width - 1

    FOR x = leftX TO rightX
        Tui_DrawShadowCell x, y
    NEXT
END SUB

SUB Tui_Init (screenWidth AS LONG, screenHeight AS LONG)
    IF screenWidth < __TUI_MIN_W THEN screenWidth = __TUI_MIN_W
    IF screenHeight < __TUI_MIN_H THEN screenHeight = __TUI_MIN_H

    __Tui_InternalScreenW = screenWidth
    __Tui_InternalScreenH = screenHeight

    _CONSOLE OFF
    SCREEN 0
    _SCREENSHOW
    WIDTH __Tui_InternalScreenW, __Tui_InternalScreenH
    __Tui_InternalFontHeight = _FONTHEIGHT
    IF __Tui_InternalFontHeight < 1 THEN __Tui_InternalFontHeight = 16
    Tui_ApplyDefaultPalette
    COLOR TUI_CLR_TEXT, TUI_CLR_BG
    CLS
    LOCATE , , 0
    _DISPLAY
END SUB

SUB Tui_Resize (screenWidth AS LONG, screenHeight AS LONG)
    IF screenWidth < __TUI_MIN_W THEN screenWidth = __TUI_MIN_W
    IF screenHeight < __TUI_MIN_H THEN screenHeight = __TUI_MIN_H

    __Tui_InternalScreenW = screenWidth
    __Tui_InternalScreenH = screenHeight

    ' Update text buffer dimensions to match the resized window.
    WIDTH __Tui_InternalScreenW, __Tui_InternalScreenH

    ' Keep the same text font size after buffer resize.
    IF __Tui_InternalFontHeight > 0 THEN
        _FONT __Tui_InternalFontHeight
        WIDTH __Tui_InternalScreenW, __Tui_InternalScreenH
        IF _FONTHEIGHT <> __Tui_InternalFontHeight THEN _FONT __Tui_InternalFontHeight
    END IF

    ' WIDTH can reset visual attributes, so restore IDE colors.
    Tui_ApplyDefaultPalette
    COLOR TUI_CLR_TEXT, TUI_CLR_BG
    LOCATE , , 0
END SUB

SUB Tui_SetFontHeight (fontHeight AS LONG)
    IF fontHeight < 8 THEN fontHeight = 8
    __Tui_InternalFontHeight = fontHeight
    WIDTH __Tui_InternalScreenW, __Tui_InternalScreenH

    ' Apply the requested font after the target grid is in place.
    _FONT __Tui_InternalFontHeight

    ' If the font change snapped the grid back, restore the grid and try once more.
    IF _WIDTH <> __Tui_InternalScreenW _ORELSE _HEIGHT <> __Tui_InternalScreenH THEN
        WIDTH __Tui_InternalScreenW, __Tui_InternalScreenH
        _FONT __Tui_InternalFontHeight
    END IF

    Tui_ApplyDefaultPalette
    COLOR TUI_CLR_TEXT, TUI_CLR_BG
    LOCATE , , 0
END SUB

SUB Tui_SetConsoleFont (fontFile AS STRING)
    DIM trimmedPath AS STRING

    trimmedPath = _TRIM$(fontFile)
    IF LEN(trimmedPath) = 0 THEN EXIT SUB
    IF NOT _FILEEXISTS(trimmedPath) THEN EXIT SUB

    ' QB64-PE rewrite currently uses built-in console fonts.
    ' Keep this hook for config compatibility and future custom font support.
END SUB

SUB Tui_Present
    _DISPLAY
END SUB

SUB Tui_WriteAt (x AS LONG, y AS LONG, text AS STRING, fg AS LONG, bg AS LONG)
    DIM clipped AS STRING

    IF y < 1 OR y > __Tui_InternalScreenH THEN EXIT SUB
    IF LEN(text) = 0 THEN EXIT SUB

    clipped = text

    IF x < 1 THEN
        IF 2 - x > LEN(clipped) THEN EXIT SUB
        clipped = MID$(clipped, 2 - x)
        x = 1
    END IF

    IF x > __Tui_InternalScreenW THEN EXIT SUB

    IF LEN(clipped) > __Tui_InternalScreenW - x + 1 THEN
        clipped = LEFT$(clipped, __Tui_InternalScreenW - x + 1)
    END IF

    COLOR fg, bg
    DIM printed AS LONG
    DIM chunk AS STRING

    printed = 0
    DO WHILE printed < LEN(clipped)
        chunk = MID$(clipped, printed + 1, 60)
        _PRINTSTRING (x + printed, y), chunk
        printed = printed + LEN(chunk)
    LOOP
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
    DIM row AS LONG
    DIM topLine AS STRING
    DIM midLine AS STRING
    DIM bottomLine AS STRING
    DIM titleText AS STRING

    IF rect.w < 2 OR rect.h < 2 THEN EXIT SUB

    topLine = TUI_CHR_TL + Tui_Repeat(TUI_CHR_H, rect.w - 2) + TUI_CHR_TR
    midLine = TUI_CHR_V + Tui_Repeat(" ", rect.w - 2) + TUI_CHR_V
    Tui_WriteAt rect.x, rect.y, topLine, fg, bg

    FOR row = 1 TO rect.h - 2
        Tui_WriteAt rect.x, rect.y + row, midLine, fg, bg
    NEXT

    bottomLine = TUI_CHR_BL + Tui_Repeat(TUI_CHR_H, rect.w - 2) + TUI_CHR_BR
    Tui_WriteAt rect.x, rect.y + rect.h - 1, bottomLine, fg, bg

    IF LEN(title) > 0 AND rect.w > 6 THEN
        titleText = " " + LEFT$(title, rect.w - 4) + " "
        IF LEN(titleText) > rect.w - 2 THEN titleText = LEFT$(titleText, rect.w - 2)
        Tui_WriteAt rect.x + 2, rect.y, titleText, TUI_CLR_TITLE, TUI_CLR_FRAME
    END IF
END SUB

FUNCTION Tui_DrawVScroll& (x AS LONG, y AS LONG, height AS LONG, scrollPos AS LONG, maxScroll AS LONG)
    DIM drawY AS LONG
    DIM ratio AS SINGLE
    DIM row AS LONG

    IF height < 1 THEN EXIT FUNCTION

    COLOR 0, 7

    IF height = 1 THEN
        Tui_WriteAt x, y, TUI_CHR_SCROLLBOX, 0, 7
        Tui_DrawVScroll = y
        EXIT FUNCTION
    END IF

    Tui_WriteAt x, y, TUI_CHR_UP, 0, 7
    IF height > 1 THEN Tui_WriteAt x, y + height - 1, TUI_CHR_DN, 0, 7

    FOR row = y + 1 TO y + height - 2
        Tui_WriteAt x, row, TUI_CHR_SCROLL, 0, 7
    NEXT

    IF maxScroll < 1 THEN maxScroll = 1
    IF scrollPos < 1 THEN scrollPos = 1
    IF scrollPos > maxScroll THEN scrollPos = maxScroll

    IF height <= 2 OR maxScroll = 1 THEN
        drawY = y + _IIF(height > 2, 1, 0)
    ELSEIF scrollPos = 1 THEN
        drawY = y + 1
    ELSEIF scrollPos = maxScroll THEN
        drawY = y + height - 2
    ELSE
        ratio = (scrollPos - 1) / (maxScroll - 1)
        drawY = y + 2 + INT(ratio * (height - 4))
    END IF

    Tui_WriteAt x, drawY, TUI_CHR_SCROLLBOX, 0, 7
    Tui_DrawVScroll = drawY
END FUNCTION

FUNCTION Tui_DrawHScroll& (x AS LONG, y AS LONG, width AS LONG, scrollPos AS LONG, maxScroll AS LONG)
    DIM drawX AS LONG
    DIM ratio AS SINGLE
    DIM col AS LONG

    IF width < 1 THEN EXIT FUNCTION

    COLOR 0, 7

    IF width = 1 THEN
        Tui_WriteAt x, y, TUI_CHR_SCROLLBOX, 0, 7
        Tui_DrawHScroll = x
        EXIT FUNCTION
    END IF

    Tui_WriteAt x, y, TUI_CHR_LF, 0, 7
    IF width > 1 THEN Tui_WriteAt x + width - 1, y, TUI_CHR_RTARROW, 0, 7

    FOR col = x + 1 TO x + width - 2
        Tui_WriteAt col, y, TUI_CHR_SCROLL, 0, 7
    NEXT

    IF maxScroll < 1 THEN maxScroll = 1
    IF scrollPos < 1 THEN scrollPos = 1
    IF scrollPos > maxScroll THEN scrollPos = maxScroll

    IF width <= 2 OR maxScroll = 1 THEN
        drawX = x + _IIF(width > 2, 1, 0)
    ELSEIF scrollPos = 1 THEN
        drawX = x + 1
    ELSEIF scrollPos = maxScroll THEN
        drawX = x + width - 2
    ELSE
        ratio = (scrollPos - 1) / (maxScroll - 1)
        drawX = x + 2 + INT(ratio * (width - 4))
    END IF

    Tui_WriteAt drawX, y, TUI_CHR_SCROLLBOX, 0, 7
    Tui_DrawHScroll = drawX
END FUNCTION

FUNCTION Tui_Prompt$ (title AS STRING, promptText AS STRING, initialValue AS STRING)
    DIM box AS Tui_Rect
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

    box.w = _CLAMP(__Tui_InternalScreenW - 20, 32, 72)
    box.h = 7
    box.x = ((__Tui_InternalScreenW - box.w) \ 2) + 1
    box.y = ((__Tui_InternalScreenH - box.h) \ 2) + 1
    buttonY = box.y + 5
    okX = box.x + box.w - 18
    cancelX = box.x + box.w - 10

    DO
        Tui_DrawBox box, title, TUI_CLR_FRAME, TUI_CLR_BG
        Tui_WriteAt box.x + 2, box.y + 2, Tui_PadRight(promptText, box.w - 4), TUI_CLR_TEXT, TUI_CLR_BG
        Tui_WriteAt box.x + 2, box.y + 3, Tui_Repeat(" ", box.w - 4), TUI_CLR_TEXT, TUI_CLR_BG

        viewWidth = box.w - 4
        shownText = Tui_ClipTail(inputText, viewWidth)
        Tui_WriteAt box.x + 2, box.y + 3, shownText, TUI_CLR_ACTIVE, TUI_CLR_BG

        __Tui_InternalReadMouse mouseRow, mouseCol, mouseButton, mouseClick
        okHot = __Tui_InternalPointInRect(mouseCol, mouseRow, okX, buttonY, 6, 1)
        cancelHot = __Tui_InternalPointInRect(mouseCol, mouseRow, cancelX, buttonY, 10, 1)
        Tui_WriteAt okX, buttonY, "[ OK ]", _IIF(okHot, TUI_CLR_BG, TUI_CLR_ACTIVE), _IIF(okHot, TUI_CLR_ACTIVE, TUI_CLR_BG)
        Tui_WriteAt cancelX, buttonY, "[ Cancel ]", _IIF(cancelHot, TUI_CLR_BG, TUI_CLR_ACTIVE), _IIF(cancelHot, TUI_CLR_ACTIVE, TUI_CLR_BG)

        LOCATE box.y + 3, box.x + 2 + LEN(RIGHT$(inputText, viewWidth)), 1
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

FUNCTION Tui_Confirm%% (title AS STRING, promptText AS STRING)
    DIM box AS Tui_Rect
    DIM keyCode AS LONG
    DIM keyText AS STRING
    DIM mouseRow AS LONG
    DIM mouseCol AS LONG
    DIM mouseButton AS LONG
    DIM mouseClick AS _BYTE
    DIM yesX AS LONG
    DIM noX AS LONG
    DIM buttonY AS LONG
    DIM yesHot AS _BYTE
    DIM noHot AS _BYTE

    box.w = _CLAMP(__Tui_InternalScreenW - 24, 28, 64)
    box.h = 7
    box.x = ((__Tui_InternalScreenW - box.w) \ 2) + 1
    box.y = ((__Tui_InternalScreenH - box.h) \ 2) + 1
    buttonY = box.y + 5
    yesX = box.x + box.w - 18
    noX = box.x + box.w - 10

    DO
        Tui_DrawBox box, title, TUI_CLR_FRAME, TUI_CLR_BG
        Tui_WriteAt box.x + 2, box.y + 2, Tui_PadRight(promptText, box.w - 4), TUI_CLR_TEXT, TUI_CLR_BG

        __Tui_InternalReadMouse mouseRow, mouseCol, mouseButton, mouseClick
        yesHot = __Tui_InternalPointInRect(mouseCol, mouseRow, yesX, buttonY, 7, 1)
        noHot = __Tui_InternalPointInRect(mouseCol, mouseRow, noX, buttonY, 6, 1)
        Tui_WriteAt yesX, buttonY, "[ Yes ]", _IIF(yesHot, TUI_CLR_BG, TUI_CLR_ACTIVE), _IIF(yesHot, TUI_CLR_ACTIVE, TUI_CLR_BG)
        Tui_WriteAt noX, buttonY, "[ No ]", _IIF(noHot, TUI_CLR_BG, TUI_CLR_ACTIVE), _IIF(noHot, TUI_CLR_ACTIVE, TUI_CLR_BG)
        LOCATE , , 0
        Tui_Present

        keyCode = _KEYHIT
        IF mouseClick THEN
            IF yesHot THEN
                Tui_Confirm = _TRUE
                EXIT FUNCTION
            ELSEIF noHot THEN
                Tui_Confirm = _FALSE
                EXIT FUNCTION
            END IF
        ELSEIF keyCode = 0 THEN
            _LIMIT 30
        ELSEIF keyCode = 27 THEN
            Tui_Confirm = _FALSE
            EXIT FUNCTION
        ELSEIF keyCode >= 1 AND keyCode <= 255 THEN
            keyText = UCASE$(CHR$(keyCode))
            IF keyText = "N" THEN
                Tui_Confirm = _FALSE
                EXIT FUNCTION
            ELSEIF keyText = "Y" THEN
                Tui_Confirm = _TRUE
                EXIT FUNCTION
            END IF
        END IF
    LOOP
END FUNCTION

SUB Tui_Message (title AS STRING, messageText AS STRING)
    DIM box AS Tui_Rect
    DIM keyCode AS LONG
    DIM mouseRow AS LONG
    DIM mouseCol AS LONG
    DIM mouseButton AS LONG
    DIM mouseClick AS _BYTE
    DIM okX AS LONG
    DIM okY AS LONG
    DIM okHot AS _BYTE

    box.w = _CLAMP(__Tui_InternalScreenW - 24, 28, 64)
    box.h = 7
    box.x = ((__Tui_InternalScreenW - box.w) \ 2) + 1
    box.y = ((__Tui_InternalScreenH - box.h) \ 2) + 1
    okX = box.x + box.w - 10
    okY = box.y + 5

    DO
        Tui_DrawBox box, title, TUI_CLR_FRAME, TUI_CLR_BG
        Tui_WriteAt box.x + 2, box.y + 2, Tui_PadRight(messageText, box.w - 4), TUI_CLR_TEXT, TUI_CLR_BG

        __Tui_InternalReadMouse mouseRow, mouseCol, mouseButton, mouseClick
        okHot = __Tui_InternalPointInRect(mouseCol, mouseRow, okX, okY, 6, 1)
        Tui_WriteAt okX, okY, "[ OK ]", _IIF(okHot, TUI_CLR_BG, TUI_CLR_ACTIVE), _IIF(okHot, TUI_CLR_ACTIVE, TUI_CLR_BG)
        LOCATE , , 0
        Tui_Present

        keyCode = _KEYHIT
        IF mouseClick _ANDALSO okHot THEN
            EXIT DO
        ELSEIF keyCode = 0 THEN
            _LIMIT 30
        ELSEIF keyCode = 27 OR keyCode = 13 OR keyCode = 32 THEN
            EXIT DO
        END IF
    LOOP
END SUB

SUB Tui_DrawList (rect AS Tui_Rect, title AS STRING, itemCount AS LONG, scrollPos AS LONG, focusIdx AS LONG, fg AS LONG, bg AS LONG)
    DIM viewH AS LONG
    DIM i AS LONG
    DIM y AS LONG
    DIM lineBg AS LONG
    DIM itemIdx AS LONG

    Tui_DrawBox rect, title, fg, bg
    viewH = rect.h - 2
    IF viewH < 1 THEN EXIT SUB

    FOR i = 0 TO viewH - 1
        y = rect.y + 1 + i
        itemIdx = scrollPos + i
        lineBg = bg
        IF itemIdx = focusIdx THEN lineBg = TUI_CLR_ACTIVE

        Tui_WriteAt rect.x + 1, y, SPACE$(rect.w - 2), TUI_CLR_TEXT, lineBg
    NEXT

    IF itemCount > viewH THEN
        DIM maxScroll AS LONG
        maxScroll = itemCount - viewH + 1
        IF maxScroll < 1 THEN maxScroll = 1
        DIM dummy AS LONG
        dummy = Tui_DrawVScroll(rect.x + rect.w - 1, rect.y + 1, viewH, scrollPos, maxScroll)
    END IF
END SUB
