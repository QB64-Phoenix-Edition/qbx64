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
CONST TUI_CLR_SHADOW_FG = 2
CONST TUI_CLR_SHADOW_BG = 0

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
DIM SHARED __Tui_InternalForceFont AS _BYTE
DIM SHARED Tui_PromptCancelled AS _BYTE
' Last-known mouse position (character cells, 1-based).  Updated each frame by
' IDEInput_Handle and by IDEWM_RunModal so that render helpers can use it for
' hover effects without calling _MOUSEINPUT again (which would advance the
' event queue and swallow click-detection state).
DIM SHARED Tui_MouseRow AS LONG
DIM SHARED Tui_MouseCol AS LONG

CONST __TUI_MIN_W = 80
CONST __TUI_MIN_H = 25

FUNCTION __Tui_InternalPointInRect%% (BYVAL x AS LONG, BYVAL y AS LONG, BYVAL rectLeft AS LONG, BYVAL top AS LONG, BYVAL rectWidth AS LONG, BYVAL height AS LONG)
    IF x < rectLeft _ORELSE y < top THEN EXIT FUNCTION
    IF x > rectLeft + rectWidth - 1 _ORELSE y > top + height - 1 THEN EXIT FUNCTION
    __Tui_InternalPointInRect = _TRUE
END FUNCTION

FUNCTION Tui_RectContains%% (rect AS Tui_Rect, BYVAL col AS LONG, BYVAL row AS LONG)
    IF col < rect.x _ORELSE row < rect.y THEN EXIT FUNCTION
    IF col >= rect.x + rect.w _ORELSE row >= rect.y + rect.h THEN EXIT FUNCTION
    Tui_RectContains = _TRUE
END FUNCTION

SUB __Tui_InternalReadMouse (BYVAL row AS LONG, BYVAL col AS LONG, BYVAL lButton AS LONG, BYVAL click AS _BYTE)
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

FUNCTION Tui_Repeat$ (BYVAL fillText AS STRING, BYVAL count AS LONG)
    IF count <= 0 OR LEN(fillText) = 0 THEN EXIT FUNCTION
    Tui_Repeat = STRING$(count, LEFT$(fillText, 1))
END FUNCTION

FUNCTION Tui_PadRight$ (BYVAL text AS STRING, BYVAL targetWidth AS LONG)
    DIM result AS STRING

    IF targetWidth <= 0 THEN EXIT FUNCTION

    result = text
    IF LEN(result) > targetWidth THEN
        result = LEFT$(result, targetWidth)
    ELSEIF LEN(result) < targetWidth THEN
        result = result + SPACE$(targetWidth - LEN(result))
    END IF

    Tui_PadRight = result
END FUNCTION

FUNCTION Tui_ClipTail$ (BYVAL text AS STRING, BYVAL targetWidth AS LONG)
    IF targetWidth <= 0 THEN EXIT FUNCTION

    IF LEN(text) <= targetWidth THEN
        Tui_ClipTail = Tui_PadRight(text, targetWidth)
    ELSE
        Tui_ClipTail = RIGHT$(text, targetWidth)
    END IF
END FUNCTION

SUB Tui_DrawShadowCell (BYVAL x AS LONG, BYVAL y AS LONG)
    DIM chCode AS LONG

    IF x < 1 _ORELSE y < 1 _ORELSE x > __Tui_InternalScreenW _ORELSE y > __Tui_InternalScreenH THEN EXIT SUB

    chCode = SCREEN(y, x)
    IF chCode < 32 OR chCode > 255 THEN chCode = 32

    ' Keep the existing glyph but render it using the configured shadow colors.
    Tui_WriteAt x, y, CHR$(chCode), TUI_CLR_SHADOW_FG, TUI_CLR_SHADOW_BG
END SUB

SUB Tui_DrawShadowV (BYVAL x AS LONG, BYVAL topY AS LONG, BYVAL bottomY AS LONG)
    DIM y AS LONG

    IF bottomY < topY THEN EXIT SUB
    FOR y = topY TO bottomY
        Tui_DrawShadowCell x, y
    NEXT
END SUB

SUB Tui_DrawShadowH (BYVAL leftX AS LONG, BYVAL y AS LONG, BYVAL w AS LONG)
    DIM x AS LONG
    DIM rightX AS LONG

    IF w <= 0 THEN EXIT SUB
    rightX = leftX + w - 1

    FOR x = leftX TO rightX
        Tui_DrawShadowCell x, y
    NEXT
END SUB

SUB Tui_Init (BYVAL screenWidth AS LONG, BYVAL screenHeight AS LONG)
    IF screenWidth < __TUI_MIN_W THEN screenWidth = __TUI_MIN_W
    IF screenHeight < __TUI_MIN_H THEN screenHeight = __TUI_MIN_H

    __Tui_InternalScreenW = screenWidth
    __Tui_InternalScreenH = screenHeight
    __Tui_InternalForceFont = _FALSE

    _CONSOLE OFF
    SCREEN 0
    _SCREENSHOW
    WIDTH __Tui_InternalScreenW, __Tui_InternalScreenH
    _CONTROLCHR OFF
    __Tui_InternalFontHeight = _FONTHEIGHT
    IF __Tui_InternalFontHeight < 1 THEN __Tui_InternalFontHeight = 16
    _BLINK OFF
    Tui_ApplyDefaultPalette
    COLOR TUI_CLR_TEXT, TUI_CLR_BG
    CLS
    LOCATE , , 0
    _DISPLAY
END SUB

SUB Tui_Resize (BYVAL screenWidth AS LONG, BYVAL screenHeight AS LONG)
    IF screenWidth < __TUI_MIN_W THEN screenWidth = __TUI_MIN_W
    IF screenHeight < __TUI_MIN_H THEN screenHeight = __TUI_MIN_H

    __Tui_InternalScreenW = screenWidth
    __Tui_InternalScreenH = screenHeight

    ' Apply explicit font choice first, then restore target grid.
    WIDTH __Tui_InternalScreenW, __Tui_InternalScreenH
    IF __Tui_InternalForceFont THEN _FONT __Tui_InternalFontHeight
    _CONTROLCHR OFF
    _BLINK OFF
    Tui_ApplyDefaultPalette
    COLOR TUI_CLR_TEXT, TUI_CLR_BG
    CLS
    LOCATE , , 0
END SUB

SUB Tui_SetFontHeight (BYVAL fontHeight AS LONG)
    IF fontHeight < 8 THEN fontHeight = 8
    __Tui_InternalFontHeight = fontHeight
    __Tui_InternalForceFont = _TRUE
    _FONT __Tui_InternalFontHeight
END SUB

SUB Tui_SetConsoleFont (BYVAL fontFile AS STRING)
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

SUB Tui_WriteAt (BYVAL x AS LONG, BYVAL y AS LONG, BYVAL text AS STRING, BYVAL fg AS LONG, BYVAL bg AS LONG)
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

SUB Tui_FillRect (rect AS Tui_Rect, BYVAL fillText AS STRING, BYVAL fg AS LONG, BYVAL bg AS LONG)
    DIM row AS LONG
    DIM fillLine AS STRING

    IF rect.w <= 0 OR rect.h <= 0 THEN EXIT SUB

    fillLine = Tui_Repeat(fillText, rect.w)
    FOR row = 0 TO rect.h - 1
        Tui_WriteAt rect.x, rect.y + row, fillLine, fg, bg
    NEXT
END SUB

SUB Tui_DrawBox (rect AS Tui_Rect, BYVAL title AS STRING, BYVAL fg AS LONG, BYVAL bg AS LONG)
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

FUNCTION Tui_DrawVScroll& (BYVAL x AS LONG, BYVAL y AS LONG, BYVAL height AS LONG, BYVAL scrollPos AS LONG, BYVAL maxScroll AS LONG)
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

FUNCTION Tui_DrawHScroll& (BYVAL x AS LONG, BYVAL y AS LONG, BYVAL w AS LONG, BYVAL scrollPos AS LONG, BYVAL maxScroll AS LONG)
    DIM drawX AS LONG
    DIM ratio AS SINGLE
    DIM col AS LONG

    IF w < 1 THEN EXIT FUNCTION

    COLOR 0, 7

    IF w = 1 THEN
        Tui_WriteAt x, y, TUI_CHR_SCROLLBOX, 0, 7
        Tui_DrawHScroll = x
        EXIT FUNCTION
    END IF

    Tui_WriteAt x, y, TUI_CHR_LF, 0, 7
    IF w > 1 THEN Tui_WriteAt x + w - 1, y, TUI_CHR_RTARROW, 0, 7

    FOR col = x + 1 TO x + w - 2
        Tui_WriteAt col, y, TUI_CHR_SCROLL, 0, 7
    NEXT

    IF maxScroll < 1 THEN maxScroll = 1
    IF scrollPos < 1 THEN scrollPos = 1
    IF scrollPos > maxScroll THEN scrollPos = maxScroll

    IF w <= 2 OR maxScroll = 1 THEN
        drawX = x + _IIF(w > 2, 1, 0)
    ELSEIF scrollPos = 1 THEN
        drawX = x + 1
    ELSEIF scrollPos = maxScroll THEN
        drawX = x + w - 2
    ELSE
        ratio = (scrollPos - 1) / (maxScroll - 1)
        drawX = x + 2 + INT(ratio * (w - 4))
    END IF

    Tui_WriteAt drawX, y, TUI_CHR_SCROLLBOX, 0, 7
    Tui_DrawHScroll = drawX
END FUNCTION

SUB Tui_DrawList (rect AS Tui_Rect, BYVAL title AS STRING, BYVAL itemCount AS LONG, BYVAL scrollPos AS LONG, BYVAL focusIdx AS LONG, BYVAL fg AS LONG, BYVAL bg AS LONG)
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

' ─────────────────────────────────────────────────────────────────────────────
' Progress bar
' Draws a horizontal filled bar inside a bordered panel.
' percent: 0..100
' ─────────────────────────────────────────────────────────────────────────────

SUB Tui_DrawProgress (BYVAL x AS LONG, BYVAL y AS LONG, BYVAL w AS LONG, BYVAL percent AS LONG, BYVAL label AS STRING)
    DIM filled AS LONG
    DIM pct AS LONG
    DIM barW AS LONG
    DIM centreText AS STRING

    IF w < 4 THEN EXIT SUB

    pct = _CLAMP(percent, 0, 100)
    barW = w - 2
    filled = (pct * barW) \ 100

    Tui_WriteAt x, y, CHR$(195) + STRING$(w - 2, 196) + CHR$(180), TUI_CLR_FRAME, TUI_CLR_BG
    Tui_WriteAt x, y + 1, CHR$(179), TUI_CLR_FRAME, TUI_CLR_BG
    Tui_WriteAt x + w - 1, y + 1, CHR$(179), TUI_CLR_FRAME, TUI_CLR_BG
    Tui_WriteAt x, y + 2, CHR$(195) + STRING$(w - 2, 196) + CHR$(180), TUI_CLR_FRAME, TUI_CLR_BG

    IF filled > 0 THEN
        Tui_WriteAt x + 1, y + 1, STRING$(filled, 219), TUI_CLR_ACTIVE, TUI_CLR_BG
    END IF
    IF filled < barW THEN
        Tui_WriteAt x + 1 + filled, y + 1, SPACE$(barW - filled), TUI_CLR_TEXT, TUI_CLR_BG
    END IF

    centreText = _TOSTR$(pct) + "%"
    IF LEN(label) > 0 THEN centreText = label + " " + centreText
    IF LEN(centreText) > barW THEN centreText = LEFT$(centreText, barW)
    DIM textX AS LONG
    textX = x + 1 + (barW - LEN(centreText)) \ 2
    Tui_WriteAt textX, y + 1, centreText, TUI_CLR_BG, TUI_CLR_ACTIVE
END SUB

' ─────────────────────────────────────────────────────────────────────────────
' Status bar with clickable zones
'
' Usage (non-modal; called from the main render loop):
'   1. Tui_StatusBarBegin bar, y, width          ' set up
'   2. Tui_StatusBarAddZone bar, text, id         ' add left zones
'   3. Tui_StatusBarAddZoneRight bar, text, id    ' add right-aligned zones
'   4. Tui_StatusBarDraw bar                      ' render
'   5. zoneId = Tui_StatusBarHit(bar, mouseCol)   ' hit-test click (returns id, 0=none)
' ─────────────────────────────────────────────────────────────────────────────

CONST TUI_STATUSBAR_MAX_ZONES = 16

TYPE Tui_StatusZone
    text AS STRING
    zoneId AS LONG
    startCol AS LONG ' 1-based column, filled by Tui_StatusBarDraw
    zoneW AS LONG
    alignRight AS _BYTE
END TYPE

TYPE Tui_StatusBar
    y AS LONG
    w AS LONG
    zoneCount AS LONG
END TYPE

DIM SHARED __Tui_StatusZones(1 TO TUI_STATUSBAR_MAX_ZONES) AS Tui_StatusZone

SUB Tui_StatusBarBegin (bar AS Tui_StatusBar, BYVAL y AS LONG, BYVAL w AS LONG)
    DIM i AS LONG
    bar.y = y
    bar.w = w
    bar.zoneCount = 0
    FOR i = 1 TO TUI_STATUSBAR_MAX_ZONES
        __Tui_StatusZones(i).text = ""
        __Tui_StatusZones(i).zoneId = 0
        __Tui_StatusZones(i).startCol = 0
        __Tui_StatusZones(i).zoneW = 0
        __Tui_StatusZones(i).alignRight = _FALSE
    NEXT
END SUB

SUB Tui_StatusBarAddZone (bar AS Tui_StatusBar, BYVAL text AS STRING, BYVAL zoneId AS LONG)
    IF bar.zoneCount >= TUI_STATUSBAR_MAX_ZONES THEN EXIT SUB
    bar.zoneCount = bar.zoneCount + 1
    __Tui_StatusZones(bar.zoneCount).text = text
    __Tui_StatusZones(bar.zoneCount).zoneId = zoneId
    __Tui_StatusZones(bar.zoneCount).alignRight = _FALSE
END SUB

SUB Tui_StatusBarAddZoneRight (bar AS Tui_StatusBar, BYVAL text AS STRING, BYVAL zoneId AS LONG)
    IF bar.zoneCount >= TUI_STATUSBAR_MAX_ZONES THEN EXIT SUB
    bar.zoneCount = bar.zoneCount + 1
    __Tui_StatusZones(bar.zoneCount).text = text
    __Tui_StatusZones(bar.zoneCount).zoneId = zoneId
    __Tui_StatusZones(bar.zoneCount).alignRight = _TRUE
END SUB

SUB Tui_StatusBarSetZoneText (bar AS Tui_StatusBar, BYVAL zoneId AS LONG, BYVAL text AS STRING)
    DIM i AS LONG
    FOR i = 1 TO bar.zoneCount
        IF __Tui_StatusZones(i).zoneId = zoneId THEN
            __Tui_StatusZones(i).text = text
            EXIT FOR
        END IF
    NEXT
END SUB

SUB Tui_StatusBarDraw (bar AS Tui_StatusBar)
    DIM i AS LONG
    DIM leftX AS LONG
    DIM rightX AS LONG
    DIM zText AS STRING
    DIM zW AS LONG

    ' Background
    Tui_WriteAt 1, bar.y, SPACE$(bar.w), 0, 3

    leftX = 1
    rightX = bar.w

    ' Right-aligned zones: walk right to left
    FOR i = bar.zoneCount TO 1 STEP -1
        IF __Tui_StatusZones(i).alignRight THEN
            zText = " " + __Tui_StatusZones(i).text + " "
            zW = LEN(zText)
            __Tui_StatusZones(i).startCol = rightX - zW + 1
            __Tui_StatusZones(i).zoneW = zW
            IF __Tui_StatusZones(i).startCol >= leftX THEN
                Tui_WriteAt __Tui_StatusZones(i).startCol, bar.y, zText, 0, 3
            END IF
            rightX = rightX - zW
        END IF
    NEXT

    ' Left-aligned zones
    FOR i = 1 TO bar.zoneCount
        IF NOT __Tui_StatusZones(i).alignRight THEN
            zText = " " + __Tui_StatusZones(i).text + " "
            zW = LEN(zText)
            __Tui_StatusZones(i).startCol = leftX
            __Tui_StatusZones(i).zoneW = zW
            IF leftX + zW - 1 <= rightX THEN
                Tui_WriteAt leftX, bar.y, zText, 0, 3
            END IF
            leftX = leftX + zW
        END IF
    NEXT
END SUB

' Returns zone id at mouseCol, or 0 if none.
FUNCTION Tui_StatusBarHit& (bar AS Tui_StatusBar, BYVAL mouseCol AS LONG)
    DIM i AS LONG
    FOR i = 1 TO bar.zoneCount
        IF mouseCol >= __Tui_StatusZones(i).startCol _ANDALSO _
           mouseCol < __Tui_StatusZones(i).startCol + __Tui_StatusZones(i).zoneW THEN
            Tui_StatusBarHit = __Tui_StatusZones(i).zoneId

            EXIT FUNCTION
        END IF
    NEXT
END FUNCTION
' ─────────────────────────────────────────────────────────────────────────────
' Tooltip
' Draws a tooltip box near (anchorCol, anchorRow).  Floats below the anchor
' unless there is no room, in which case it floats above.
' ─────────────────────────────────────────────────────────────────────────────
SUB Tui_DrawTooltip (BYVAL anchorCol AS LONG, BYVAL anchorRow AS LONG, BYVAL tipText AS STRING)
    DIM tipW AS LONG
    DIM tipX AS LONG
    DIM tipY AS LONG

    IF LEN(tipText) = 0 THEN EXIT SUB

    tipW = LEN(tipText) + 2
    tipX = anchorCol
    tipY = anchorRow + 1
    IF tipY + 2 > __Tui_InternalScreenH THEN tipY = anchorRow - 2
    IF tipY < 1 THEN tipY = 1
    IF tipX + tipW - 1 > __Tui_InternalScreenW THEN tipX = __Tui_InternalScreenW - tipW + 1
    IF tipX < 1 THEN tipX = 1

    Tui_WriteAt tipX, tipY, TUI_CHR_TL + STRING$(tipW - 2, 196) + TUI_CHR_TR, TUI_CLR_FRAME, TUI_CLR_BG
    Tui_WriteAt tipX, tipY + 1, TUI_CHR_V + " " + tipText + " " + TUI_CHR_V, TUI_CLR_BRIGHT, TUI_CLR_BG
    Tui_WriteAt tipX, tipY + 2, TUI_CHR_BL + STRING$(tipW - 2, 196) + TUI_CHR_BR, TUI_CLR_FRAME, TUI_CLR_BG
END SUB
