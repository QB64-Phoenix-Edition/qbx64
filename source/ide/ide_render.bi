$INCLUDEONCE

'$INCLUDE:'ide_state.bi'
'$INCLUDE:'ide_buffer.bi'
'$INCLUDE:'../compiler/keywords.bi'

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

    CALL Tui_WriteAt(drawX, y, drawText, fg, bg)
END SUB

SUB __IDERender_DrawCodeLine (x AS LONG, y AS LONG, viewW AS LONG, lineText AS STRING, scrollCol AS LONG, bg AS LONG)
    DIM expanded AS STRING
    DIM i AS LONG
    DIM j AS LONG
    DIM ch AS STRING
    DIM part AS STRING
    DIM upperPart AS STRING

    expanded = IDEBuffer_ExpandTabs(lineText)
    CALL Tui_WriteAt(x, y, SPACE$(viewW), TUI_CLR_TEXT, bg)

    i = 1
    DO WHILE i <= LEN(expanded)
        ch = MID$(expanded, i, 1)

        IF ch = "'" THEN
            CALL __IDERender_DrawSpan(x, y, MID$(expanded, i), i, scrollCol, viewW, TUI_CLR_COMMENT, bg)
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
            CALL __IDERender_DrawSpan(x, y, part, i, scrollCol, viewW, TUI_CLR_STRING, bg)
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
            CALL __IDERender_DrawSpan(x, y, part, i, scrollCol, viewW, TUI_CLR_NUMBER, bg)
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
                CALL __IDERender_DrawSpan(x, y, MID$(expanded, i), i, scrollCol, viewW, TUI_CLR_COMMENT, bg)
                EXIT SUB
            ELSEIF Keywords_IsKeyword(part) THEN
                CALL __IDERender_DrawSpan(x, y, part, i, scrollCol, viewW, TUI_CLR_KEYWORD, bg)
            ELSE
                CALL __IDERender_DrawSpan(x, y, part, i, scrollCol, viewW, TUI_CLR_TEXT, bg)
            END IF
            i = j
            _CONTINUE
        END IF

        IF ch <> " " THEN
            CALL __IDERender_DrawSpan(x, y, ch, i, scrollCol, viewW, TUI_CLR_SYMBOL, bg)
        END IF
        i = i + 1
    LOOP
END SUB

SUB __IDERender_DrawEditor
    DIM titleText AS STRING
    DIM row AS LONG
    DIM lineNo AS LONG
    DIM marker AS STRING
    DIM diagLevel AS LONG
    DIM gutterBg AS LONG
    DIM lineBg AS LONG
    DIM numText AS STRING
    DIM lineNoText AS STRING
    DIM contentX AS LONG
    DIM contentW AS LONG

    titleText = "Editor [" + IDEBuffer_FileName + "]"
    IF IDEBuffer_Dirty THEN titleText = titleText + " *"
    IF IDEState_Focus = IDESTATE_FOCUS_EDITOR THEN titleText = titleText + " <"
    CALL Tui_DrawBox(IDEState_EditRect, titleText, TUI_CLR_FRAME, TUI_CLR_BG)

    contentX = IDEState_EditRect.x + 8
    contentW = IDEState_EditRect.w - 9

    FOR row = 0 TO IDEState_EditRect.h - 3
        lineNo = IDEBuffer_ScrollLine + row
        lineBg = TUI_CLR_BG
        gutterBg = TUI_CLR_BG

        IF lineNo = IDEBuffer_CurLine THEN
            lineBg = 6
            gutterBg = 6
        END IF

        CALL Tui_WriteAt(IDEState_EditRect.x + 1, IDEState_EditRect.y + 1 + row, SPACE$(IDEState_EditRect.w - 2), TUI_CLR_TEXT, lineBg)

        IF lineNo <= IDEBuffer_LineCount THEN
            marker = " "
            IF IDEState_HasBreak(lineNo) THEN marker = "B"

            diagLevel = IDEState_GetDiagLevel(lineNo)
            IF diagLevel = IDESTATE_DIAG_ERROR THEN
                marker = "!"
            ELSEIF diagLevel = IDESTATE_DIAG_WARN AND marker = " " THEN
                marker = "W"
            ELSEIF diagLevel = IDESTATE_DIAG_INFO AND marker = " " THEN
                marker = "I"
            END IF

            numText = _TOSTR$(lineNo)
            IF LEN(numText) < 4 THEN numText = SPACE$(4 - LEN(numText)) + numText
            lineNoText = marker + " " + numText + " |"
            CALL Tui_WriteAt(IDEState_EditRect.x + 1, IDEState_EditRect.y + 1 + row, lineNoText, TUI_CLR_MUTED, gutterBg)
            CALL __IDERender_DrawCodeLine(contentX, IDEState_EditRect.y + 1 + row, contentW, IDEBuffer_Lines(lineNo), IDEBuffer_ScrollCol, lineBg)
        ELSE
            CALL Tui_WriteAt(IDEState_EditRect.x + 1, IDEState_EditRect.y + 1 + row, "~      |", TUI_CLR_MUTED, gutterBg)
        END IF
    NEXT
END SUB

SUB __IDERender_DrawDiagPane
    DIM row AS LONG
    DIM idx AS LONG
    DIM fg AS LONG
    DIM lineText AS STRING
    DIM innerW AS LONG

    innerW = IDEState_PaneRect.w - 2
    CALL Tui_WriteAt(IDEState_PaneRect.x + 1, IDEState_PaneRect.y + 1, Tui_PadRight("Diagnostics", innerW), TUI_CLR_ACTIVE, TUI_CLR_BG)

    IF IDEState_DiagCount = 0 THEN
        CALL Tui_WriteAt(IDEState_PaneRect.x + 1, IDEState_PaneRect.y + 2, Tui_PadRight("No diagnostics yet.", innerW), TUI_CLR_MUTED, TUI_CLR_BG)
        EXIT SUB
    END IF

    FOR row = 0 TO IDEState_PaneRect.h - 4
        idx = IDEState_PaneScroll + row
        IF idx > IDEState_DiagCount THEN EXIT FOR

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
        CALL Tui_WriteAt(IDEState_PaneRect.x + 1, IDEState_PaneRect.y + 2 + row, Tui_PadRight(lineText, innerW), fg, TUI_CLR_BG)
    NEXT
END SUB

SUB __IDERender_DrawHelpPane
    DIM row AS LONG
    DIM idx AS LONG
    DIM innerW AS LONG
    DIM titleText AS STRING

    innerW = IDEState_PaneRect.w - 2
    titleText = "Help"
    IF LEN(IDEState_HelpTopic) > 0 THEN titleText = titleText + " [" + IDEState_HelpTopic + "]"
    CALL Tui_WriteAt(IDEState_PaneRect.x + 1, IDEState_PaneRect.y + 1, Tui_PadRight(titleText, innerW), TUI_CLR_ACTIVE, TUI_CLR_BG)

    FOR row = 0 TO IDEState_PaneRect.h - 4
        idx = IDEState_PaneScroll + row
        IF idx <= IDEState_HelpCount THEN
            CALL Tui_WriteAt(IDEState_PaneRect.x + 1, IDEState_PaneRect.y + 2 + row, Tui_PadRight(IDEState_HelpLines(idx), innerW), TUI_CLR_TEXT, TUI_CLR_BG)
        END IF
    NEXT
END SUB

SUB __IDERender_DrawDebugPane
    DIM innerW AS LONG
    DIM row AS LONG
    DIM i AS LONG

    innerW = IDEState_PaneRect.w - 2
    CALL Tui_WriteAt(IDEState_PaneRect.x + 1, IDEState_PaneRect.y + 1, Tui_PadRight("Debug", innerW), TUI_CLR_ACTIVE, TUI_CLR_BG)
    CALL Tui_WriteAt(IDEState_PaneRect.x + 1, IDEState_PaneRect.y + 2, Tui_PadRight(IDEState_DebugText, innerW), TUI_CLR_MUTED, TUI_CLR_BG)

    row = 4
    CALL Tui_WriteAt(IDEState_PaneRect.x + 1, IDEState_PaneRect.y + row, Tui_PadRight("Breakpoints:", innerW), TUI_CLR_TITLE, TUI_CLR_BG)
    row = row + 1
    IF IDEState_BreakCount = 0 THEN
        CALL Tui_WriteAt(IDEState_PaneRect.x + 1, IDEState_PaneRect.y + row, Tui_PadRight("(none)", innerW), TUI_CLR_MUTED, TUI_CLR_BG)
        row = row + 1
    ELSE
        FOR i = 1 TO IDEState_BreakCount
            IF row >= IDEState_PaneRect.h - 1 THEN EXIT FOR
            CALL Tui_WriteAt(IDEState_PaneRect.x + 1, IDEState_PaneRect.y + row, Tui_PadRight("line " + _TOSTR$(IDEState_Breaks(i)), innerW), TUI_CLR_WARN, TUI_CLR_BG)
            row = row + 1
        NEXT
    END IF

    IF row < IDEState_PaneRect.h - 2 THEN
        CALL Tui_WriteAt(IDEState_PaneRect.x + 1, IDEState_PaneRect.y + row, Tui_PadRight("Watches:", innerW), TUI_CLR_TITLE, TUI_CLR_BG)
        row = row + 1
    END IF

    IF IDEState_WatchCount = 0 AND row < IDEState_PaneRect.h - 1 THEN
        CALL Tui_WriteAt(IDEState_PaneRect.x + 1, IDEState_PaneRect.y + row, Tui_PadRight("(none)", innerW), TUI_CLR_MUTED, TUI_CLR_BG)
        row = row + 1
    ELSE
        FOR i = 1 TO IDEState_WatchCount
            IF row >= IDEState_PaneRect.h - 1 THEN EXIT FOR
            CALL Tui_WriteAt(IDEState_PaneRect.x + 1, IDEState_PaneRect.y + row, Tui_PadRight(IDEState_Watches(i), innerW), TUI_CLR_INFO, TUI_CLR_BG)
            row = row + 1
        NEXT
    END IF
END SUB

SUB __IDERender_DrawPane
    DIM titleText AS STRING

    titleText = "Pane"
    IF IDEState_Focus = IDESTATE_FOCUS_PANE THEN titleText = titleText + " <"
    CALL Tui_DrawBox(IDEState_PaneRect, titleText, TUI_CLR_FRAME, TUI_CLR_BG)

    SELECT CASE IDEState_PaneMode
        CASE IDESTATE_PANE_DIAG
            CALL __IDERender_DrawDiagPane
        CASE IDESTATE_PANE_HELP
            CALL __IDERender_DrawHelpPane
        CASE ELSE
            CALL __IDERender_DrawDebugPane
    END SELECT
END SUB

SUB __IDERender_DrawStatus
    DIM lineText AS STRING

    CALL Tui_DrawBox(IDEState_StatusRect, "Status", TUI_CLR_FRAME, TUI_CLR_BG)

    CALL Tui_WriteAt(IDEState_StatusRect.x + 1, IDEState_StatusRect.y + 1, Tui_PadRight(IDEState_StatusText, IDEState_StatusRect.w - 2), TUI_CLR_TEXT, TUI_CLR_BG)

    lineText = IDEBuffer_FileName + "  line " + _TOSTR$(IDEBuffer_CurLine) + " col " + _TOSTR$(IDEBuffer_CurCol)
    IF IDEBuffer_InsertMode THEN
        lineText = lineText + "  INS"
    ELSE
        lineText = lineText + "  OVR"
    END IF
    IF IDEBuffer_Dirty THEN lineText = lineText + "  modified"
    CALL Tui_WriteAt(IDEState_StatusRect.x + 1, IDEState_StatusRect.y + 2, Tui_PadRight(lineText, IDEState_StatusRect.w - 2), TUI_CLR_ACTIVE, TUI_CLR_BG)

    lineText = "Tab editor/pane  Arrows move  Enter newline  Esc quit"
    CALL Tui_WriteAt(IDEState_StatusRect.x + 1, IDEState_StatusRect.y + 3, Tui_PadRight(lineText, IDEState_StatusRect.w - 2), TUI_CLR_MUTED, TUI_CLR_BG)
END SUB

SUB IDERender_Draw
    DIM cursorX AS LONG
    DIM cursorY AS LONG
    DIM contentW AS LONG
    DIM contentH AS LONG

    CALL IDEBuffer_EnsureView(IDEState_EditRect.w - 9, IDEState_EditRect.h - 2)
    CALL Tui_FillRect(IDEState_EditRect, " ", TUI_CLR_TEXT, TUI_CLR_BG)
    CALL Tui_FillRect(IDEState_PaneRect, " ", TUI_CLR_TEXT, TUI_CLR_BG)
    CALL Tui_FillRect(IDEState_StatusRect, " ", TUI_CLR_TEXT, TUI_CLR_BG)

    CALL Tui_WriteAt(1, 1, Tui_PadRight("QBX64 IDE Rewrite", IDEState_ScreenW), TUI_CLR_TITLE, TUI_CLR_BG)

    CALL __IDERender_DrawEditor
    CALL __IDERender_DrawPane
    CALL __IDERender_DrawStatus

    contentW = IDEState_EditRect.w - 9
    contentH = IDEState_EditRect.h - 2
    IF IDEState_Focus = IDESTATE_FOCUS_EDITOR THEN
        cursorX = IDEState_EditRect.x + 8 + IDEBuffer_CurCol - IDEBuffer_ScrollCol
        cursorY = IDEState_EditRect.y + 1 + IDEBuffer_CurLine - IDEBuffer_ScrollLine
        IF cursorX >= IDEState_EditRect.x + 8 AND cursorX < IDEState_EditRect.x + IDEState_EditRect.w - 1 _ANDALSO cursorY > IDEState_EditRect.y _ANDALSO cursorY < IDEState_EditRect.y + IDEState_EditRect.h - 1 THEN
            LOCATE cursorY, cursorX, 1
        ELSE
            LOCATE , , 0
        END IF
    ELSE
        LOCATE , , 0
    END IF

    IDEState_NeedsDraw = _FALSE
END SUB
