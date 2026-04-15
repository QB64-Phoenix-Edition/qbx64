$INCLUDEONCE

'$INCLUDE:'ide_state.bi'
'$INCLUDE:'ide_buffer.bi'
'$INCLUDE:'ide_menu.bi'
'$INCLUDE:'../compiler/qbc_api.bi'

FUNCTION __IDERender_IsAlpha%% (ch AS STRING)
    DIM code AS LONG

    IF LEN(ch) = 0 THEN EXIT FUNCTION

    code = ASC(UCASE$(ch))
    IF (code >= 65 AND code <= 90) _ORELSE code = 95 THEN __IDERender_IsAlpha = _TRUE
END FUNCTION

FUNCTION __IDERender_IsDigit%% (ch AS STRING)
    DIM code AS LONG

    IF LEN(ch) = 0 THEN EXIT FUNCTION

    code = ASC(ch)
    IF code >= 48 AND code <= 57 THEN __IDERender_IsDigit = _TRUE
END FUNCTION

FUNCTION __IDERender_KeywordClass% (word AS STRING)
    IF LEN(word) = 0 THEN EXIT FUNCTION
    __IDERender_KeywordClass = QBC_IsKeyword(word, LEN(word))
END FUNCTION

FUNCTION __IDERender_LineNumberDigits& ()
    DIM result AS LONG
    result = LEN(_TOSTR$(IDEBuffer_LineCount))
    IF result < 1 THEN result = 1
    __IDERender_LineNumberDigits = result
END FUNCTION

FUNCTION __IDERender_LongestLine& ()
    DIM i AS LONG
    DIM lineLen AS LONG
    DIM maxLen AS LONG

    maxLen = 0
    FOR i = 1 TO IDEBuffer_LineCount
        lineLen = LEN(IDEBuffer_ExpandTabs(IDEBuffer_Lines(i)))
        IF lineLen > maxLen THEN maxLen = lineLen
    NEXT

    __IDERender_LongestLine = maxLen
END FUNCTION

FUNCTION __IDERender_FirstDiagnostic$ ()
    DIM result AS STRING
    IF IDEState_DiagCount < 1 THEN EXIT FUNCTION

    result = IDEState_Diags(1).message
    IF IDEState_Diags(1).lineNumber > 0 THEN
        result = "Line " + _TOSTR$(IDEState_Diags(1).lineNumber) + ": " + result
    END IF
    __IDERender_FirstDiagnostic = result
END FUNCTION

FUNCTION __IDERender_PaneName$ ()
    DIM result AS STRING
    SELECT CASE IDEState_PaneMode
        CASE IDESTATE_PANE_DIAG
            result = "Diagnostics"
        CASE IDESTATE_PANE_HELP
            result = "Help"
        CASE IDESTATE_PANE_DEBUG
            result = "Debug"
        CASE ELSE
            result = "Hidden"
    END SELECT
    __IDERender_PaneName = result
END FUNCTION

FUNCTION __IDERender_PaneScrollMax& (itemCount AS LONG)
    DIM maxStart AS LONG
    DIM viewH AS LONG

    viewH = _CLAMP(IDEState_PaneRect.h - 2, 1, 999999)
    maxStart = itemCount - viewH + 1
    IF maxStart < 1 THEN maxStart = 1
    __IDERender_PaneScrollMax = maxStart
END FUNCTION

SUB __IDERender_DrawSpan (baseX AS LONG, y AS LONG, segment AS STRING, segCol AS LONG, scrollCol AS LONG, viewW AS LONG, fg AS LONG, bg AS LONG)
    DIM startInSeg AS LONG
    DIM drawX AS LONG
    DIM drawText AS STRING
    DIM maxLen AS LONG

    IF LEN(segment) = 0 THEN EXIT SUB

    startInSeg = 1
    IF segCol < scrollCol THEN startInSeg = scrollCol - segCol + 1
    IF startInSeg > LEN(segment) THEN EXIT SUB

    drawText = MID$(segment, startInSeg)
    drawX = baseX + (segCol + startInSeg - 1) - scrollCol
    maxLen = baseX + viewW - drawX
    IF maxLen <= 0 THEN EXIT SUB
    IF LEN(drawText) > maxLen THEN drawText = LEFT$(drawText, maxLen)

    Tui_WriteAt drawX, y, drawText, fg, bg
END SUB

SUB __IDERender_DrawCodeLine (x AS LONG, y AS LONG, viewW AS LONG, lineText AS STRING, scrollCol AS LONG, bg AS LONG)
    DIM expanded AS STRING
    DIM i AS LONG
    DIM j AS LONG
    DIM ch AS STRING
    DIM part AS STRING
    DIM upperPart AS STRING
    DIM keywordClass AS LONG

    expanded = IDEBuffer_ExpandTabs(lineText)
    Tui_WriteAt x, y, SPACE$(viewW), TUI_CLR_TEXT, bg

    i = 1
    DO WHILE i <= LEN(expanded)
        ch = MID$(expanded, i, 1)

        IF ch = "'" THEN
            __IDERender_DrawSpan x, y, MID$(expanded, i), i, scrollCol, viewW, TUI_CLR_COMMENT, bg
            EXIT SUB
        END IF

        IF ch = CHR$(34) THEN
            j = i + 1
            DO WHILE j <= LEN(expanded)
                IF MID$(expanded, j, 1) = CHR$(34) THEN
                    j = j + 1
                    EXIT DO
                END IF
                j = j + 1
            LOOP
            part = MID$(expanded, i, j - i)
            __IDERender_DrawSpan x, y, part, i, scrollCol, viewW, TUI_CLR_STRING, bg
            i = j
            _CONTINUE
        END IF

        IF ch = "$" THEN
            j = i + 1
            DO WHILE j <= LEN(expanded)
                ch = MID$(expanded, j, 1)
                IF __IDEBuffer_IsWordChar(ch) _ORELSE ch = "$" THEN
                    j = j + 1
                ELSE
                    EXIT DO
                END IF
            LOOP
            part = MID$(expanded, i, j - i)
            keywordClass = __IDERender_KeywordClass(part)
            IF keywordClass = 3 THEN
                __IDERender_DrawSpan x, y, part, i, scrollCol, viewW, TUI_CLR_META, bg
            ELSEIF keywordClass = 1 _ORELSE keywordClass = 2 THEN
                __IDERender_DrawSpan x, y, part, i, scrollCol, viewW, TUI_CLR_KEYWORD, bg
            ELSE
                __IDERender_DrawSpan x, y, part, i, scrollCol, viewW, TUI_CLR_SYMBOL, bg
            END IF
            i = j
            _CONTINUE
        END IF

        IF __IDERender_IsDigit(ch) _ORELSE (ch = "." _ANDALSO i < LEN(expanded) _ANDALSO __IDERender_IsDigit(MID$(expanded, i + 1, 1))) THEN
            j = i + 1
            DO WHILE j <= LEN(expanded)
                ch = MID$(expanded, j, 1)
                IF __IDERender_IsDigit(ch) _ORELSE __IDERender_IsAlpha(ch) _ORELSE ch = "." _ORELSE ch = "%" _ORELSE ch = "&" _ORELSE ch = "#" _ORELSE ch = "!" _ORELSE ch = "~" THEN
                    j = j + 1
                ELSE
                    EXIT DO
                END IF
            LOOP
            part = MID$(expanded, i, j - i)
            __IDERender_DrawSpan x, y, part, i, scrollCol, viewW, TUI_CLR_NUMBER, bg
            i = j
            _CONTINUE
        END IF

        IF __IDERender_IsAlpha(ch) THEN
            j = i + 1
            DO WHILE j <= LEN(expanded)
                IF __IDEBuffer_IsWordChar(MID$(expanded, j, 1)) THEN
                    j = j + 1
                ELSE
                    EXIT DO
                END IF
            LOOP

            part = MID$(expanded, i, j - i)
            upperPart = UCASE$(part)
            IF upperPart = "REM" THEN
                __IDERender_DrawSpan x, y, MID$(expanded, i), i, scrollCol, viewW, TUI_CLR_COMMENT, bg
                EXIT SUB
            ELSE
                keywordClass = __IDERender_KeywordClass(part)
            END IF

            IF keywordClass = 3 THEN
                __IDERender_DrawSpan x, y, part, i, scrollCol, viewW, TUI_CLR_META, bg
            ELSEIF keywordClass = 1 _ORELSE keywordClass = 2 THEN
                __IDERender_DrawSpan x, y, part, i, scrollCol, viewW, TUI_CLR_KEYWORD, bg
            ELSE
                __IDERender_DrawSpan x, y, part, i, scrollCol, viewW, TUI_CLR_TEXT, bg
            END IF
            i = j
            _CONTINUE
        END IF

        IF ch <> " " THEN
            __IDERender_DrawSpan x, y, ch, i, scrollCol, viewW, TUI_CLR_SYMBOL, bg
        END IF
        i = i + 1
    LOOP
END SUB

SUB __IDERender_DrawMenuBar
    DIM i AS LONG
    DIM fg AS LONG
    DIM bg AS LONG
    DIM titleText AS STRING
    DIM txPos AS LONG

    ' Full gray bar
    Tui_WriteAt 1, 1, SPACE$(IDEState_ScreenW), 0, 7

    FOR i = 1 TO IDEMENU_COUNT
        IF i = IDEState_ActiveMenu THEN
            fg = 7
            bg = 0
        ELSE
            fg = 0
            bg = 7
        END IF

        txPos = __IDEMenu_TitleX(i)
        titleText = __IDEMenu_Title(i)

        ' Leading space before the title
        Tui_WriteAt txPos - 1, 1, " ", fg, bg

        ' When Alt is held: first letter bright white (accelerator highlight)
        IF IDEState_AltHighlight _ANDALSO i <> IDEState_ActiveMenu THEN
            Tui_WriteAt txPos, 1, LEFT$(titleText, 1), 15, 7
            IF LEN(titleText) > 1 THEN
                Tui_WriteAt txPos + 1, 1, MID$(titleText, 2), fg, bg
            END IF
        ELSE
            Tui_WriteAt txPos, 1, titleText, fg, bg
        END IF

        ' Trailing space separator
        Tui_WriteAt txPos + LEN(titleText), 1, " ", fg, bg
    NEXT
END SUB

SUB __IDERender_DrawEditor
    DIM gutterDigits AS LONG
    DIM gutterW AS LONG
    DIM separatorX AS LONG
    DIM contentX AS LONG
    DIM contentW AS LONG
    DIM viewH AS LONG
    DIM row AS LONG
    DIM y AS LONG
    DIM lineNo AS LONG
    DIM marker AS STRING
    DIM diagLevel AS LONG
    DIM lineBg AS LONG
    DIM numText AS STRING
    DIM barMax AS LONG
    DIM scrollPos AS LONG

    Tui_DrawBox IDEState_EditRect, "", TUI_CLR_FRAME, TUI_CLR_BG

    gutterDigits = __IDERender_LineNumberDigits
    gutterW = gutterDigits + 2
    separatorX = IDEState_EditRect.x + gutterW + 1
    contentX = separatorX + 1
    contentW = IDEState_EditRect.w - gutterW - 3
    viewH = IDEState_EditRect.h - 2

    IF contentW < 1 THEN contentW = 1
    IF viewH < 1 THEN viewH = 1

    IDEBuffer_EnsureView contentW, viewH

    FOR row = 0 TO IDEState_EditRect.h - 3
        y = IDEState_EditRect.y + 1 + row
        lineNo = IDEBuffer_ScrollLine + row
        lineBg = TUI_CLR_BG
        IF lineNo = IDEBuffer_CurLine THEN lineBg = TUI_CLR_ACTIVE

        Tui_WriteAt IDEState_EditRect.x + 1, y, SPACE$(IDEState_EditRect.w - 2), TUI_CLR_TEXT, lineBg

        IF lineNo <= IDEBuffer_LineCount THEN
            marker = " "
            IF IDEState_HasBreak(lineNo) THEN marker = CHR$(16)

            diagLevel = IDEState_GetDiagLevel(lineNo)
            IF diagLevel = IDESTATE_DIAG_ERROR THEN
                marker = "!"
            ELSEIF diagLevel = IDESTATE_DIAG_WARN AND marker = " " THEN
                marker = CHR$(7)
            END IF

            numText = _TOSTR$(lineNo)
            IF LEN(numText) < gutterDigits THEN numText = SPACE$(gutterDigits - LEN(numText)) + numText

            Tui_WriteAt IDEState_EditRect.x + 1, y, marker + " " + numText, TUI_CLR_TEXT, lineBg
            Tui_WriteAt separatorX, y, TUI_CHR_V, TUI_CLR_FRAME, lineBg
            __IDERender_DrawCodeLine contentX, y, contentW, IDEBuffer_Lines(lineNo), IDEBuffer_ScrollCol, lineBg
        ELSE
            Tui_WriteAt separatorX, y, TUI_CHR_V, TUI_CLR_FRAME, lineBg
        END IF
    NEXT

    scrollPos = Tui_DrawVScroll(IDEState_EditRect.x + IDEState_EditRect.w - 1, IDEState_EditRect.y + 1, IDEState_EditRect.h - 2, IDEBuffer_ScrollLine, IDEBuffer_LineCount)

    barMax = __IDERender_LongestLine - contentW + 1
    IF barMax < 1 THEN barMax = 1
    scrollPos = Tui_DrawHScroll(IDEState_EditRect.x + 1, IDEState_EditRect.y + IDEState_EditRect.h - 1, IDEState_EditRect.w - 2, IDEBuffer_ScrollCol, barMax)
END SUB

SUB __IDERender_DrawDiagPane
    DIM row AS LONG
    DIM idx AS LONG
    DIM y AS LONG
    DIM fg AS LONG
    DIM lineText AS STRING
    DIM innerW AS LONG
    DIM viewH AS LONG

    Tui_DrawList IDEState_PaneRect, " " + __IDERender_PaneName + " ", IDEState_DiagCount, IDEState_PaneScroll, 0, TUI_CLR_FRAME, TUI_CLR_BG

    innerW = IDEState_PaneRect.w - 2
    viewH = IDEState_PaneRect.h - 2

    FOR row = 0 TO viewH - 1
        idx = IDEState_PaneScroll + row
        IF idx > IDEState_DiagCount THEN EXIT FOR

        y = IDEState_PaneRect.y + 1 + row

        SELECT CASE IDEState_Diags(idx).severity
            CASE IDESTATE_DIAG_ERROR
                fg = TUI_CLR_ERROR
            CASE IDESTATE_DIAG_WARN
                fg = TUI_CLR_WARN
            CASE ELSE
                fg = TUI_CLR_INFO
        END SELECT

        lineText = ""
        IF IDEState_Diags(idx).lineNumber > 0 THEN
            lineText = "L" + _TOSTR$(IDEState_Diags(idx).lineNumber) + " "
        END IF
        lineText = lineText + IDEState_Diags(idx).message
        Tui_WriteAt IDEState_PaneRect.x + 1, y, Tui_PadRight(lineText, innerW), fg, TUI_CLR_BG
    NEXT
END SUB

SUB __IDERender_DrawHelpPane
    DIM row AS LONG
    DIM idx AS LONG
    DIM y AS LONG
    DIM innerW AS LONG
    DIM viewH AS LONG
    DIM titleText AS STRING

    titleText = " " + __IDERender_PaneName
    IF LEN(IDEState_HelpTopic) > 0 THEN titleText = titleText + " [" + IDEState_HelpTopic + "]"
    titleText = titleText + " "

    Tui_DrawList IDEState_PaneRect, titleText, IDEState_HelpCount, IDEState_PaneScroll, 0, TUI_CLR_FRAME, TUI_CLR_BG

    innerW = IDEState_PaneRect.w - 2
    viewH = IDEState_PaneRect.h - 2

    FOR row = 0 TO viewH - 1
        idx = IDEState_PaneScroll + row
        IF idx > IDEState_HelpCount THEN EXIT FOR

        y = IDEState_PaneRect.y + 1 + row
        Tui_WriteAt IDEState_PaneRect.x + 1, y, Tui_PadRight(IDEState_HelpLines(idx), innerW), TUI_CLR_TEXT, TUI_CLR_BG
    NEXT
END SUB

FUNCTION __IDERender_DebugTotal& ()
    DIM result AS LONG
    result = 5 + IDEState_BreakCount + IDEState_WatchCount
    __IDERender_DebugTotal = result
END FUNCTION

SUB __IDERender_GetDebugLine (logicalLine AS LONG, lineText AS STRING, fg AS LONG)
    DIM watchBase AS LONG

    fg = TUI_CLR_TEXT
    watchBase = 5 + IDEState_BreakCount

    SELECT CASE logicalLine
        CASE 1
            lineText = IDEState_DebugText
            fg = TUI_CLR_MUTED
        CASE 2
            lineText = ""
        CASE 3
            lineText = "Breakpoints:"
            fg = TUI_CLR_STRING
        CASE ELSE
            IF logicalLine >= 4 AND logicalLine < watchBase THEN
                lineText = "line " + _TOSTR$(IDEState_Breaks(logicalLine - 3))
                fg = TUI_CLR_WARN
            ELSEIF logicalLine = watchBase THEN
                lineText = ""
            ELSEIF logicalLine = watchBase + 1 THEN
                lineText = "Watches:"
                fg = TUI_CLR_STRING
            ELSEIF logicalLine > watchBase + 1 THEN
                lineText = IDEState_Watches(logicalLine - watchBase - 1)
                fg = TUI_CLR_INFO
            END IF
    END SELECT

    IF IDEState_BreakCount = 0 AND logicalLine = 4 THEN
        lineText = "(none)"
        fg = TUI_CLR_MUTED
    END IF

    IF IDEState_WatchCount = 0 AND logicalLine = watchBase + 2 THEN
        lineText = "(none)"
        fg = TUI_CLR_MUTED
    END IF
END SUB

SUB __IDERender_DrawDebugPane
    DIM row AS LONG
    DIM y AS LONG
    DIM innerW AS LONG
    DIM viewH AS LONG
    DIM lineText AS STRING
    DIM fg AS LONG
    DIM logicalLine AS LONG
    DIM totalLines AS LONG

    totalLines = __IDERender_DebugTotal
    Tui_DrawList IDEState_PaneRect, " " + __IDERender_PaneName + " ", totalLines, IDEState_PaneScroll, 0, TUI_CLR_FRAME, TUI_CLR_BG

    innerW = IDEState_PaneRect.w - 2
    viewH = IDEState_PaneRect.h - 2

    FOR row = 0 TO viewH - 1
        logicalLine = IDEState_PaneScroll + row
        IF logicalLine > totalLines THEN EXIT FOR

        y = IDEState_PaneRect.y + 1 + row
        lineText = ""
        fg = TUI_CLR_TEXT
        __IDERender_GetDebugLine logicalLine, lineText, fg
        Tui_WriteAt IDEState_PaneRect.x + 1, y, Tui_PadRight(lineText, innerW), fg, TUI_CLR_BG
    NEXT
END SUB

SUB __IDERender_DrawPane
    IF IDEState_PaneVisible = _FALSE OR IDEState_PaneRect.h < 3 THEN EXIT SUB

    SELECT CASE IDEState_PaneMode
        CASE IDESTATE_PANE_DIAG
            __IDERender_DrawDiagPane
        CASE IDESTATE_PANE_HELP
            __IDERender_DrawHelpPane
        CASE ELSE
            __IDERender_DrawDebugPane
    END SELECT
END SUB

SUB __IDERender_DrawStatus
    DIM titleText AS STRING
    DIM line1 AS STRING
    DIM line2 AS STRING
    DIM line3 AS STRING
    DIM backendText AS STRING

    Tui_DrawBox IDEState_StatusRect, "", TUI_CLR_FRAME, TUI_CLR_BG

    titleText = " Status "
    Tui_WriteAt ((IDEState_StatusRect.w - LEN(titleText)) \ 2) + 1, IDEState_StatusRect.y, titleText, 1, 7

    line1 = IDEState_StatusText
    backendText = __IDEBuffer_BaseName(IDEState_CompilerExe)
    IF LEN(backendText) = 0 THEN backendText = IDEState_CompilerExe
    line2 = "Backend: " + backendText + "  Pane: " + __IDERender_PaneName

    IF IDEState_SyntaxReady THEN
        IF IDEState_SyntaxOk THEN
            line2 = line2 + "  Syntax: OK"
        ELSE
            line2 = line2 + "  Syntax: issues"
        END IF
    END IF

    line3 = __IDERender_FirstDiagnostic
    IF LEN(line3) = 0 THEN
        IF IDEState_PaneVisible THEN
            line3 = "Esc closes subwindow. F2 cycles Diagnostics/Help/Debug."
        ELSE
            line3 = "F1 Help  F2 Pane  F3 Syntax  F4 Lint  F5 Run  F6 Format  F7/^S Save  F8 Focus  F9 Break  F10 Watch"
        END IF
    END IF

    Tui_WriteAt 2, IDEState_StatusRect.y + 1, Tui_PadRight(line1, IDEState_StatusRect.w - 2), TUI_CLR_TEXT, TUI_CLR_BG
    Tui_WriteAt 2, IDEState_StatusRect.y + 2, Tui_PadRight(line2, IDEState_StatusRect.w - 2), TUI_CLR_MUTED, TUI_CLR_BG
    Tui_WriteAt 2, IDEState_StatusRect.y + 3, Tui_PadRight(line3, IDEState_StatusRect.w - 2), TUI_CLR_TEXT, TUI_CLR_BG
END SUB

SUB __IDERender_DrawInfoBar
    DIM leftText AS STRING
    DIM rightText AS STRING
    DIM gapWidth AS LONG
    DIM fileText AS STRING

    fileText = IDEBuffer_FileName
    IF IDEBuffer_Dirty THEN fileText = fileText + " *"

    leftText = " " + fileText
    rightText = "Ln " + _TOSTR$(IDEBuffer_CurLine) + "  Col " + _TOSTR$(IDEBuffer_CurCol)
    rightText = rightText + "  " + _IIF(IDEBuffer_InsertMode, "INS", "OVR")

    gapWidth = IDEState_InfoRect.w - LEN(leftText) - LEN(rightText)
    IF gapWidth < 1 THEN
        IF LEN(leftText) > IDEState_InfoRect.w - LEN(rightText) - 1 THEN
            leftText = LEFT$(leftText, IDEState_InfoRect.w - LEN(rightText) - 1)
        END IF
        gapWidth = 1
    END IF

    Tui_WriteAt IDEState_InfoRect.x, IDEState_InfoRect.y, Tui_PadRight(leftText + SPACE$(gapWidth) + rightText, IDEState_InfoRect.w), 0, 3
END SUB

SUB IDERender_Draw
    DIM row AS LONG
    DIM gutterDigits AS LONG
    DIM gutterW AS LONG
    DIM separatorX AS LONG
    DIM contentX AS LONG
    DIM contentW AS LONG
    DIM contentH AS LONG
    DIM cursorX AS LONG
    DIM cursorY AS LONG

    FOR row = 2 TO IDEState_ScreenH
        Tui_WriteAt 1, row, SPACE$(IDEState_ScreenW), TUI_CLR_TEXT, TUI_CLR_BG
    NEXT

    __IDERender_DrawMenuBar
    __IDERender_DrawEditor
    __IDERender_DrawStatus
    __IDERender_DrawPane
    __IDERender_DrawInfoBar

    IF IDEState_ActiveMenu > 0 THEN IDEMenu_DrawDropdown IDEState_ActiveMenu

    ' Window manager: draw all open windows on top of the IDE chrome.
    IDEWM_DrawAll


    gutterDigits = __IDERender_LineNumberDigits
    gutterW = gutterDigits + 2
    separatorX = IDEState_EditRect.x + gutterW + 1
    contentX = separatorX + 1
    contentW = IDEState_EditRect.w - gutterW - 3
    contentH = IDEState_EditRect.h - 2

    IF IDEState_Focus = IDESTATE_FOCUS_EDITOR _ANDALSO IDEState_ActiveMenu = 0 THEN
        cursorX = contentX + IDEBuffer_CurCol - IDEBuffer_ScrollCol
        cursorY = IDEState_EditRect.y + 1 + IDEBuffer_CurLine - IDEBuffer_ScrollLine
        IF cursorX >= contentX AND cursorX < contentX + contentW _ANDALSO cursorY > IDEState_EditRect.y _ANDALSO cursorY < IDEState_EditRect.y + IDEState_EditRect.h - 1 THEN
            LOCATE cursorY, cursorX, 1
        ELSE
            LOCATE , , 0
        END IF
    ELSE
        LOCATE , , 0
    END IF

    IDEState_NeedsDraw = _FALSE
END SUB
