$INCLUDEONCE

'$INCLUDE:'ide_state.bi'
'$INCLUDE:'ide_buffer.bi'
'$INCLUDE:'ide_menu.bi'
'$INCLUDE:'../compiler/qbc_api.bi'

FUNCTION __IDERender_IsAlpha%% (BYVAL ch AS STRING)
    DIM code AS LONG

    IF LEN(ch) = 0 THEN EXIT FUNCTION

    code = ASC(UCASE$(ch))
    IF (code >= 65 AND code <= 90) _ORELSE code = 95 THEN __IDERender_IsAlpha = _TRUE
END FUNCTION

FUNCTION __IDERender_IsDigit%% (BYVAL ch AS STRING)
    DIM code AS LONG

    IF LEN(ch) = 0 THEN EXIT FUNCTION

    code = ASC(ch)
    IF code >= 48 AND code <= 57 THEN __IDERender_IsDigit = _TRUE
END FUNCTION

FUNCTION __IDERender_KeywordClass% (BYVAL word AS STRING)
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

FUNCTION __IDERender_PaneScrollMax& (BYVAL itemCount AS LONG)
    DIM maxStart AS LONG
    DIM viewH AS LONG

    viewH = _CLAMP(IDEState_PaneRect.h - 2, 1, 999999)
    maxStart = itemCount - viewH + 1
    IF maxStart < 1 THEN maxStart = 1
    __IDERender_PaneScrollMax = maxStart
END FUNCTION

SUB __IDERender_DrawSpan (BYVAL baseX AS LONG, BYVAL y AS LONG, BYVAL segment AS STRING, BYVAL segCol AS LONG, BYVAL scrollCol AS LONG, BYVAL viewW AS LONG, BYVAL fg AS LONG, BYVAL bg AS LONG, BYVAL selStart AS LONG, BYVAL selEnd AS LONG)
    DIM startInSeg AS LONG
    DIM drawX AS LONG
    DIM drawText AS STRING
    DIM maxLen AS LONG
    DIM k AS LONG
    DIM charCol AS LONG
    DIM c AS STRING
    DIM charFg AS LONG
    DIM charBg AS LONG

    IF LEN(segment) = 0 THEN EXIT SUB

    startInSeg = 1
    IF segCol < scrollCol THEN startInSeg = scrollCol - segCol + 1
    IF startInSeg > LEN(segment) THEN EXIT SUB

    drawText = MID$(segment, startInSeg)
    drawX = baseX + (segCol + startInSeg - 1) - scrollCol
    maxLen = baseX + viewW - drawX
    IF maxLen <= 0 THEN EXIT SUB
    IF LEN(drawText) > maxLen THEN drawText = LEFT$(drawText, maxLen)

    IF selStart = 0 AND selEnd = 0 THEN
        Tui_WriteAt drawX, y, drawText, fg, bg
    ELSE
        FOR k = 1 TO LEN(drawText)
            charCol = (segCol + startInSeg - 1) + (k - 1)
            c = MID$(drawText, k, 1)
            IF charCol >= selStart AND charCol < selEnd THEN
                charFg = 0
                charBg = 7
            ELSE
                charFg = fg
                charBg = bg
            END IF
            Tui_WriteAt drawX + k - 1, y, c, charFg, charBg
        NEXT
    END IF
END SUB

SUB __IDERender_DrawCodeLine (BYVAL x AS LONG, BYVAL y AS LONG, BYVAL viewW AS LONG, BYVAL lineText AS STRING, BYVAL scrollCol AS LONG, BYVAL bg AS LONG, BYVAL selStart AS LONG, BYVAL selEnd AS LONG)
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
            __IDERender_DrawSpan x, y, MID$(expanded, i), i, scrollCol, viewW, TUI_CLR_COMMENT, bg, selStart, selEnd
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
            __IDERender_DrawSpan x, y, part, i, scrollCol, viewW, TUI_CLR_STRING, bg, selStart, selEnd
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
                __IDERender_DrawSpan x, y, part, i, scrollCol, viewW, TUI_CLR_META, bg, selStart, selEnd
            ELSEIF keywordClass = 1 _ORELSE keywordClass = 2 THEN
                __IDERender_DrawSpan x, y, part, i, scrollCol, viewW, TUI_CLR_KEYWORD, bg, selStart, selEnd
            ELSE
                __IDERender_DrawSpan x, y, part, i, scrollCol, viewW, TUI_CLR_SYMBOL, bg, selStart, selEnd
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
            __IDERender_DrawSpan x, y, part, i, scrollCol, viewW, TUI_CLR_NUMBER, bg, selStart, selEnd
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
                __IDERender_DrawSpan x, y, MID$(expanded, i), i, scrollCol, viewW, TUI_CLR_COMMENT, bg, selStart, selEnd
                EXIT SUB
            ELSE
                keywordClass = __IDERender_KeywordClass(part)
            END IF

            IF keywordClass = 3 THEN
                __IDERender_DrawSpan x, y, part, i, scrollCol, viewW, TUI_CLR_META, bg, selStart, selEnd
            ELSEIF keywordClass = 1 _ORELSE keywordClass = 2 THEN
                __IDERender_DrawSpan x, y, part, i, scrollCol, viewW, TUI_CLR_KEYWORD, bg, selStart, selEnd
            ELSE
                __IDERender_DrawSpan x, y, part, i, scrollCol, viewW, TUI_CLR_TEXT, bg, selStart, selEnd
            END IF
            i = j
            _CONTINUE
        END IF

        IF ch <> " " THEN
            __IDERender_DrawSpan x, y, ch, i, scrollCol, viewW, TUI_CLR_SYMBOL, bg, selStart, selEnd
        END IF
        i = i + 1
    LOOP
END SUB

SUB __IDERender_DrawMenuBar
    MnuBar_Draw IDEState_ActiveMenu, IDEState_AltHighlight, IDEState_ScreenW
END SUB

SUB __IDERender_DrawDocWindow (BYVAL slot AS LONG, BYVAL isActive AS _BYTE)
    DIM r AS Tui_Rect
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
    DIM titleText AS STRING
    DIM titleX AS LONG
    DIM frameFg AS LONG
    DIM frameBg AS LONG
    DIM borderHChar AS STRING
    DIM borderVChar AS STRING
    DIM hasSel AS _BYTE
    DIM sLine AS LONG, sCol AS LONG, eLine AS LONG, eCol AS LONG
    DIM selStart AS LONG, selEnd AS LONG

    r = IDEDocs(slot).rect
    IF IDEDocs(slot).isMaximized THEN
        r.x = 1
        r.y = 2
        r.w = IDEState_ScreenW
        r.h = IDEState_EditRect.h
    END IF

    IF isActive THEN
        frameFg = TUI_CLR_BRIGHT
        frameBg = TUI_CLR_FRAME
        borderHChar = CHR$(205)
        borderVChar = CHR$(186)
    ELSE
        frameFg = TUI_CLR_FRAME
        frameBg = TUI_CLR_BG
        borderHChar = CHR$(196)
        borderVChar = CHR$(179)
    END IF

    ' Top border
    Tui_WriteAt r.x, r.y, STRING$(r.w, borderHChar), frameFg, frameBg
    IF isActive THEN
        Tui_WriteAt r.x, r.y, CHR$(201), frameFg, frameBg
        Tui_WriteAt r.x + r.w - 1, r.y, CHR$(187), frameFg, frameBg
        ' Close box [■]
        IF r.w >= 10 THEN
            Tui_WriteAt r.x + 2, r.y, "[" + CHR$(254) + "]", TUI_CLR_ERROR, frameBg
        END IF
        ' Zoom box [↑] / [↕]
        IF r.w >= 14 THEN
            DIM zoomChar AS STRING
            zoomChar = _IIF(IDEDocs(slot).isMaximized, CHR$(18), CHR$(24))
            Tui_WriteAt r.x + r.w - 5, r.y, "[" + zoomChar + "]", TUI_CLR_BRIGHT, frameBg
        END IF
    ELSE
        Tui_WriteAt r.x, r.y, CHR$(218), frameFg, frameBg
        Tui_WriteAt r.x + r.w - 1, r.y, CHR$(191), frameFg, frameBg
    END IF

    ' Title
    titleText = " " + _TOSTR$(IDEDocs(slot).windowNumber) + " " + IDEDocs(slot).fileName
    IF IDEDocs(slot).dirty THEN titleText = titleText + " *"
    IF IDEDocs(slot).isMainModule THEN titleText = titleText + " [Main]"
    titleText = titleText + " "
    IF LEN(titleText) > r.w - 12 THEN titleText = LEFT$(titleText, r.w - 12)
    titleX = r.x + ((r.w - LEN(titleText)) \ 2)
    IF titleX < r.x + 6 THEN titleX = r.x + 6
    Tui_WriteAt titleX, r.y, titleText, _IIF(isActive, TUI_CLR_BRIGHT, TUI_CLR_TEXT), frameBg

    ' Left and right borders
    FOR row = 1 TO r.h - 2
        Tui_WriteAt r.x, r.y + row, borderVChar, frameFg, frameBg
        Tui_WriteAt r.x + r.w - 1, r.y + row, borderVChar, frameFg, frameBg
    NEXT

    ' Bottom border
    Tui_WriteAt r.x, r.y + r.h - 1, STRING$(r.w, borderHChar), frameFg, frameBg
    IF isActive THEN
        Tui_WriteAt r.x, r.y + r.h - 1, CHR$(200), frameFg, frameBg
        Tui_WriteAt r.x + r.w - 1, r.y + r.h - 1, CHR$(188), frameFg, frameBg
    ELSE
        Tui_WriteAt r.x, r.y + r.h - 1, CHR$(192), frameFg, frameBg
        Tui_WriteAt r.x + r.w - 1, r.y + r.h - 1, CHR$(217), frameFg, frameBg
    END IF

    ' Content area setup
    gutterDigits = LEN(_TOSTR$(IDEDocs(slot).lineCount))
    IF gutterDigits < 1 THEN gutterDigits = 1
    gutterW = gutterDigits + 2
    separatorX = r.x + 1 + gutterW
    contentX = separatorX + 1
    contentW = r.w - 2 - gutterW - 2
    viewH = r.h - 2
    IF contentW < 1 THEN contentW = 1
    IF viewH < 1 THEN viewH = 1

    IF isActive THEN
        IDEBuffer_EnsureView contentW, viewH
    END IF

    hasSel = IDEDoc_HasSelection(slot)
    IF hasSel THEN
        IDEDoc_NormalizeSelection slot, sLine, sCol, eLine, eCol
    END IF

    FOR row = 0 TO r.h - 3
        y = r.y + 1 + row
        lineNo = IDEDocs(slot).scrollLine + row
        lineBg = TUI_CLR_BG
        IF isActive AND lineNo = IDEDocs(slot).curLine THEN lineBg = TUI_CLR_ACTIVE

        Tui_WriteAt r.x + 1, y, SPACE$(r.w - 2), TUI_CLR_TEXT, lineBg

        IF lineNo <= IDEDocs(slot).lineCount THEN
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

            Tui_WriteAt r.x + 1, y, marker + " " + numText, TUI_CLR_TEXT, lineBg
            Tui_WriteAt separatorX, y, borderVChar, frameFg, lineBg

            selStart = 0: selEnd = 0
            IF hasSel THEN
                IF lineNo = sLine AND lineNo = eLine THEN
                    selStart = sCol: selEnd = eCol
                ELSEIF lineNo = sLine THEN
                    selStart = sCol: selEnd = 999999
                ELSEIF lineNo = eLine THEN
                    selStart = 1: selEnd = eCol
                ELSEIF lineNo > sLine AND lineNo < eLine THEN
                    selStart = 1: selEnd = 999999
                END IF
            END IF

            DIM curLineText AS STRING
            IF isActive THEN
                curLineText = IDEBuffer_Lines(lineNo)
            ELSE
                curLineText = IDEDocs(slot).lines(lineNo)
            END IF

            __IDERender_DrawCodeLine contentX, y, contentW, curLineText, IDEDocs(slot).scrollCol, lineBg, selStart, selEnd
        ELSE
            Tui_WriteAt separatorX, y, borderVChar, frameFg, lineBg
        END IF
    NEXT

    ' Scrollbars
    scrollPos = Tui_DrawVScroll(r.x + r.w - 1, r.y + 1, r.h - 2, IDEDocs(slot).scrollLine, IDEDocs(slot).lineCount)

    barMax = 80
    scrollPos = Tui_DrawHScroll(r.x + 1, r.y + r.h - 1, r.w - 2, IDEDocs(slot).scrollCol, barMax)

    IF NOT IDEDocs(slot).isMaximized THEN
        Tui_WriteAt r.x + r.w - 1, r.y + r.h - 1, CHR$(217), frameFg, frameBg
        Tui_DrawShadowV r.x + r.w, r.y + 1, r.y + r.h
        Tui_DrawShadowH r.x + 1, r.y + r.h, r.w
    END IF
END SUB

SUB __IDERender_DrawEditor
    DIM pass AS LONG
    DIM i AS LONG
    DIM minZ AS LONG
    DIM curZ AS LONG
    DIM hasAny AS _BYTE

    hasAny = _FALSE
    FOR i = 1 TO IDEDOC_MAX
        IF IDEDocs(i).isOpen THEN hasAny = _TRUE: EXIT FOR
    NEXT
    IF NOT hasAny THEN EXIT SUB

    ' Sync active document before drawing
    IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
        IDEDoc_SyncFromBuffer IDEDoc_Active
    END IF

    ' Draw non-active windows in ascending Z-order
    minZ = 0
    FOR pass = 1 TO IDEDOC_MAX
        curZ = 2147483647
        FOR i = 1 TO IDEDOC_MAX
            IF IDEDocs(i).isOpen AND i <> IDEDoc_Active THEN
                IF IDEDocs(i).zOrder > minZ AND IDEDocs(i).zOrder < curZ THEN
                    curZ = IDEDocs(i).zOrder
                END IF
            END IF
        NEXT
        IF curZ = 2147483647 THEN EXIT FOR
        FOR i = 1 TO IDEDOC_MAX
            IF IDEDocs(i).isOpen AND i <> IDEDoc_Active AND IDEDocs(i).zOrder = curZ THEN
                __IDERender_DrawDocWindow i, _FALSE
            END IF
        NEXT
        minZ = curZ
    NEXT

    ' Draw active window on top
    IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
        IF IDEDocs(IDEDoc_Active).isOpen THEN
            __IDERender_DrawDocWindow IDEDoc_Active, _TRUE
        END IF
    END IF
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

SUB __IDERender_GetDebugLine (BYVAL logicalLine AS LONG, BYVAL lineText AS STRING, BYVAL fg AS LONG)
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
    IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
        IF IDEDocs(IDEDoc_Active).isMainModule THEN fileText = fileText + " [Main]"
    END IF
    IF IDEProject.isActive THEN
        fileText = "[" + IDEProject.makName + "] " + fileText
    END IF

    leftText = " " + fileText
    rightText = "Ln " + _TOSTR$(IDEBuffer_CurLine) + "  Col " + _TOSTR$(IDEBuffer_CurCol)
    rightText = rightText + "  " + _IIF(IDEBuffer_InsertMode, "INS", "OVR")
    IF IDEDoc_Count > 1 THEN
        rightText = rightText + "  [" + _TOSTR$(IDEDoc_Active) + "/" + _TOSTR$(IDEDoc_Count) + "]"
    END IF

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


    IF IDEState_Focus = IDESTATE_FOCUS_EDITOR _ANDALSO IDEState_ActiveMenu = 0 _ANDALSO IDEDoc_Active >= 1 _ANDALSO IDEDoc_Active <= IDEDOC_MAX THEN
        IF IDEDocs(IDEDoc_Active).isOpen THEN
            DIM actR AS Tui_Rect
            actR = IDEDocs(IDEDoc_Active).rect
            IF IDEDocs(IDEDoc_Active).isMaximized THEN
                actR.x = 1: actR.y = 2: actR.w = IDEState_ScreenW: actR.h = IDEState_EditRect.h
            END IF
            gutterDigits = LEN(_TOSTR$(IDEDocs(IDEDoc_Active).lineCount))
            IF gutterDigits < 1 THEN gutterDigits = 1
            gutterW = gutterDigits + 2
            contentX = actR.x + 1 + gutterW + 1
            contentW = actR.w - gutterW - 4
            IF contentW < 1 THEN contentW = 1

            cursorX = contentX + IDEDocs(IDEDoc_Active).curCol - IDEDocs(IDEDoc_Active).scrollCol
            cursorY = actR.y + 1 + IDEDocs(IDEDoc_Active).curLine - IDEDocs(IDEDoc_Active).scrollLine
            IF cursorX >= contentX AND cursorX < contentX + contentW _ANDALSO cursorY > actR.y _ANDALSO cursorY < actR.y + actR.h - 1 THEN
                LOCATE cursorY, cursorX, 1
            ELSE
                LOCATE , , 0
            END IF
        ELSE
            LOCATE , , 0
        END IF
    ELSE
        LOCATE , , 0
    END IF

    IDEState_NeedsDraw = _FALSE
END SUB
