$INCLUDEONCE

'$INCLUDE:'ide_state.bi'

DIM SHARED IDEBuffer_FilePath AS STRING
DIM SHARED IDEBuffer_FileName AS STRING
DIM SHARED IDEBuffer_CurLine AS LONG
DIM SHARED IDEBuffer_CurCol AS LONG
DIM SHARED IDEBuffer_PrefCol AS LONG
DIM SHARED IDEBuffer_ScrollLine AS LONG
DIM SHARED IDEBuffer_ScrollCol AS LONG
DIM SHARED IDEBuffer_DetachedScroll AS _BYTE
DIM SHARED IDEBuffer_Dirty AS _BYTE
DIM SHARED IDEBuffer_InsertMode AS _BYTE
DIM SHARED IDEBuffer_LineCount AS LONG

REDIM SHARED IDEBuffer_Lines(1 TO 1) AS STRING

FUNCTION __IDEBuffer_BaseName$ (filePath AS STRING)
    DIM i AS LONG

    FOR i = LEN(filePath) TO 1 STEP -1
        IF MID$(filePath, i, 1) = "/" _ORELSE MID$(filePath, i, 1) = "\" THEN
            __IDEBuffer_BaseName = MID$(filePath, i + 1)
            EXIT FUNCTION
        END IF
    NEXT

    __IDEBuffer_BaseName = filePath
END FUNCTION

FUNCTION __IDEBuffer_NormalizeText$ (fileText AS STRING)
    DIM result AS STRING
    DIM i AS LONG
    DIM c AS LONG

    FOR i = 1 TO LEN(fileText)
        c = ASC(fileText, i)
        IF c = 13 THEN
            IF i < LEN(fileText) AND ASC(fileText, i + 1) = 10 THEN i = i + 1
            result = result + CHR$(10)
        ELSE
            result = result + CHR$(c)
        END IF
    NEXT

    __IDEBuffer_NormalizeText = result
END FUNCTION

FUNCTION IDEBuffer_ExpandTabs$ (lineText AS STRING)
    DIM result AS STRING
    DIM i AS LONG
    DIM ch AS STRING

    FOR i = 1 TO LEN(lineText)
        ch = MID$(lineText, i, 1)
        IF ch = CHR$(9) THEN
            result = result + SPACE$(4)
        ELSE
            result = result + ch
        END IF
    NEXT

    IDEBuffer_ExpandTabs = result
END FUNCTION

FUNCTION __IDEBuffer_IsWordChar%% (ch AS STRING)
    IF LEN(ch) = 0 THEN EXIT FUNCTION

    SELECT CASE ASC(UCASE$(ch))
        CASE 48 TO 57, 65 TO 90, 95
            __IDEBuffer_IsWordChar = _TRUE
            EXIT FUNCTION
    END SELECT

    IF ch = "$" _ORELSE ch = "%" _ORELSE ch = "&" _ORELSE ch = "!" _ORELSE ch = "#" THEN
        __IDEBuffer_IsWordChar = _TRUE
    END IF
END FUNCTION

FUNCTION __IDEBuffer_LiveFormatLine$ (lineText AS STRING)
    DIM formatted AS STRING

    formatted = IDEBuffer_ExpandTabs(lineText)

    DO WHILE LEN(formatted) > 0
        IF RIGHT$(formatted, 1) = " " _ORELSE RIGHT$(formatted, 1) = CHR$(9) THEN
            formatted = LEFT$(formatted, LEN(formatted) - 1)
        ELSE
            EXIT DO
        END IF
    LOOP

    __IDEBuffer_LiveFormatLine = formatted
END FUNCTION

SUB IDEBuffer_New (filePath AS STRING)
    IDEBuffer_FilePath = filePath
    IDEBuffer_FileName = __IDEBuffer_BaseName(filePath)
    IF LEN(IDEBuffer_FileName) = 0 THEN IDEBuffer_FileName = "untitled.bas"

    IDEBuffer_LineCount = 1
    REDIM IDEBuffer_Lines(1 TO 1) AS STRING
    IDEBuffer_Lines(1) = ""

    IDEBuffer_CurLine = 1
    IDEBuffer_CurCol = 1
    IDEBuffer_PrefCol = 1
    IDEBuffer_ScrollLine = 1
    IDEBuffer_ScrollCol = 1
    IDEBuffer_DetachedScroll = _FALSE
    IDEBuffer_Dirty = _FALSE
    IDEBuffer_InsertMode = _TRUE
END SUB

SUB IDEBuffer_LoadText (fileText AS STRING, filePath AS STRING, markDirty AS _BYTE)
    DIM textLen AS LONG
    DIM startPos AS LONG
    DIM lineStart AS LONG
    DIM i AS LONG
    DIM c AS LONG
    DIM nextC AS LONG

    textLen = LEN(fileText)

    IDEBuffer_FilePath = filePath
    IDEBuffer_FileName = __IDEBuffer_BaseName(filePath)
    IF LEN(IDEBuffer_FileName) = 0 THEN IDEBuffer_FileName = "untitled.bas"

    ' Pass 1: count logical lines while treating CRLF as a single line break.
    IDEBuffer_LineCount = 1
    i = 1
    DO WHILE i <= textLen
        c = ASC(fileText, i)
        IF c = 10 THEN
            IDEBuffer_LineCount = IDEBuffer_LineCount + 1
        ELSEIF c = 13 THEN
            IDEBuffer_LineCount = IDEBuffer_LineCount + 1
            IF i < textLen THEN
                nextC = ASC(fileText, i + 1)
                IF nextC = 10 THEN i = i + 1
            END IF
        END IF
        i = i + 1
    LOOP

    REDIM IDEBuffer_Lines(1 TO IDEBuffer_LineCount) AS STRING

    ' Pass 2: split lines without normalization/reallocation overhead.
    startPos = 1
    lineStart = 1
    i = 1
    DO WHILE i <= textLen
        c = ASC(fileText, i)
        IF c = 10 THEN
            IDEBuffer_Lines(lineStart) = MID$(fileText, startPos, i - startPos)
            lineStart = lineStart + 1
            startPos = i + 1
        ELSEIF c = 13 THEN
            IDEBuffer_Lines(lineStart) = MID$(fileText, startPos, i - startPos)
            lineStart = lineStart + 1
            IF i < textLen THEN
                nextC = ASC(fileText, i + 1)
                IF nextC = 10 THEN i = i + 1
            END IF
            startPos = i + 1
        END IF
        i = i + 1
    LOOP

    IDEBuffer_Lines(lineStart) = MID$(fileText, startPos)

    IDEBuffer_CurLine = 1
    IDEBuffer_CurCol = 1
    IDEBuffer_PrefCol = 1
    IDEBuffer_ScrollLine = 1
    IDEBuffer_ScrollCol = 1
    IDEBuffer_Dirty = markDirty
    IDEBuffer_InsertMode = _TRUE
    IDEBuffer_DetachedScroll = _FALSE
END SUB

FUNCTION IDEBuffer_LoadPath%% (filePath AS STRING)
    DIM fileText AS STRING
    DIM errText AS STRING
    DIM errTrimmed AS STRING
    DIM probeText AS STRING
    DIM readOut AS STRING
    DIM formatId AS LONG
    DIM neededChars AS LONG
    DIM readCount AS LONG

    errText = SPACE$(1024)
    neededChars = QBC_ReadSourceFileEx(filePath, LEN(filePath), probeText, 0, formatId, errText, LEN(errText))
    IF neededChars >= 0 THEN
        IF neededChars > 0 THEN
            readOut = SPACE$(neededChars + 1)
        ELSE
            readOut = SPACE$(1)
        END IF

        readCount = QBC_ReadSourceFileEx(filePath, LEN(filePath), readOut, LEN(readOut), formatId, errText, LEN(errText))
        IF readCount >= 0 THEN
            IF readCount > 0 THEN
                fileText = LEFT$(readOut, readCount)
            ELSE
                fileText = ""
            END IF
            IDEBuffer_LoadText fileText, filePath, _FALSE
            IDEBuffer_LoadPath = _TRUE
            EXIT FUNCTION
        END IF
    END IF

    errTrimmed = __QBX64_CStrTrim(errText)
    IF LEN(errTrimmed) = 0 THEN errTrimmed = "The file could not be loaded."
    _MESSAGEBOX "File Load Error", "Unable to open the selected source file." + CHR$(10) + CHR$(10) + errTrimmed, "error"
END FUNCTION

SUB IDEBuffer_Init (filePath AS STRING)
    DIM isLoaded AS _BYTE

    IF LEN(filePath) = 0 THEN
        IDEBuffer_New ""
    ELSE
        isLoaded = IDEBuffer_LoadPath(filePath)
    END IF
END SUB

FUNCTION IDEBuffer_SaveCopy%% (filePath AS STRING)
    DIM f AS LONG
    DIM i AS LONG

    f = FREEFILE
    OPEN filePath FOR OUTPUT AS #f
    FOR i = 1 TO IDEBuffer_LineCount
        PRINT #f, IDEBuffer_Lines(i);
        IF i < IDEBuffer_LineCount THEN PRINT #f,
    NEXT
    CLOSE #f

    IDEBuffer_SaveCopy = _TRUE
END FUNCTION

FUNCTION IDEBuffer_Save%% ()
    IF LEN(IDEBuffer_FilePath) = 0 THEN EXIT FUNCTION
    IF IDEBuffer_SaveCopy(IDEBuffer_FilePath) = 0 THEN EXIT FUNCTION
    IDEBuffer_Dirty = _FALSE
    IDEBuffer_Save = _TRUE
END FUNCTION

SUB IDEBuffer_EnsureView (viewW AS LONG, viewH AS LONG)
    IF IDEBuffer_DetachedScroll = _FALSE THEN
        IF IDEBuffer_CurLine < IDEBuffer_ScrollLine THEN
            IDEBuffer_ScrollLine = IDEBuffer_CurLine
        END IF
        IF IDEBuffer_CurLine >= IDEBuffer_ScrollLine + viewH THEN
            IDEBuffer_ScrollLine = IDEBuffer_CurLine - viewH + 1
        END IF

        IF IDEBuffer_CurCol < IDEBuffer_ScrollCol THEN
            IDEBuffer_ScrollCol = IDEBuffer_CurCol
        END IF
        IF IDEBuffer_CurCol >= IDEBuffer_ScrollCol + viewW THEN
            IDEBuffer_ScrollCol = IDEBuffer_CurCol - viewW + 1
        END IF
    END IF
    IF IDEBuffer_ScrollLine < 1 THEN IDEBuffer_ScrollLine = 1
    IF IDEBuffer_ScrollCol < 1 THEN IDEBuffer_ScrollCol = 1
END SUB

SUB IDEBuffer_MoveLeft
    IDEBuffer_DetachedScroll = _FALSE
    IF IDEBuffer_CurCol > 1 THEN
        IDEBuffer_CurCol = IDEBuffer_CurCol - 1
    ELSEIF IDEBuffer_CurLine > 1 THEN
        IDEBuffer_CurLine = IDEBuffer_CurLine - 1
        IDEBuffer_CurCol = LEN(IDEBuffer_Lines(IDEBuffer_CurLine)) + 1
    END IF
    IDEBuffer_PrefCol = IDEBuffer_CurCol
END SUB

SUB IDEBuffer_MoveRight
    IDEBuffer_DetachedScroll = _FALSE
    IF IDEBuffer_CurCol <= LEN(IDEBuffer_Lines(IDEBuffer_CurLine)) THEN
        IDEBuffer_CurCol = IDEBuffer_CurCol + 1
    ELSEIF IDEBuffer_CurLine < IDEBuffer_LineCount THEN
        IDEBuffer_CurLine = IDEBuffer_CurLine + 1
        IDEBuffer_CurCol = 1
    END IF
    IDEBuffer_PrefCol = IDEBuffer_CurCol
END SUB

SUB IDEBuffer_MoveUp
    IDEBuffer_DetachedScroll = _FALSE
    IF IDEBuffer_CurLine > 1 THEN IDEBuffer_CurLine = IDEBuffer_CurLine - 1
    IF IDEBuffer_PrefCol < 1 THEN IDEBuffer_PrefCol = IDEBuffer_CurCol
    IDEBuffer_CurCol = _CLAMP(IDEBuffer_PrefCol, 1, LEN(IDEBuffer_Lines(IDEBuffer_CurLine)) + 1)
END SUB

SUB IDEBuffer_MoveDown
    IDEBuffer_DetachedScroll = _FALSE
    IF IDEBuffer_CurLine < IDEBuffer_LineCount THEN IDEBuffer_CurLine = IDEBuffer_CurLine + 1
    IF IDEBuffer_PrefCol < 1 THEN IDEBuffer_PrefCol = IDEBuffer_CurCol
    IDEBuffer_CurCol = _CLAMP(IDEBuffer_PrefCol, 1, LEN(IDEBuffer_Lines(IDEBuffer_CurLine)) + 1)
END SUB

SUB IDEBuffer_MoveHome
    IDEBuffer_DetachedScroll = _FALSE
    IDEBuffer_CurCol = 1
    IDEBuffer_PrefCol = IDEBuffer_CurCol
END SUB

SUB IDEBuffer_MoveEnd
    IDEBuffer_DetachedScroll = _FALSE
    IDEBuffer_CurCol = LEN(IDEBuffer_Lines(IDEBuffer_CurLine)) + 1
    IDEBuffer_PrefCol = IDEBuffer_CurCol
END SUB

SUB IDEBuffer_PageUp (pageSize AS LONG)
    IDEBuffer_DetachedScroll = _FALSE
    IDEBuffer_CurLine = IDEBuffer_CurLine - pageSize
    IF IDEBuffer_CurLine < 1 THEN IDEBuffer_CurLine = 1
    IDEBuffer_CurCol = _CLAMP(IDEBuffer_PrefCol, 1, LEN(IDEBuffer_Lines(IDEBuffer_CurLine)) + 1)
END SUB

SUB IDEBuffer_PageDown (pageSize AS LONG)
    IDEBuffer_DetachedScroll = _FALSE
    IDEBuffer_CurLine = IDEBuffer_CurLine + pageSize
    IF IDEBuffer_CurLine > IDEBuffer_LineCount THEN IDEBuffer_CurLine = IDEBuffer_LineCount
    IDEBuffer_CurCol = _CLAMP(IDEBuffer_PrefCol, 1, LEN(IDEBuffer_Lines(IDEBuffer_CurLine)) + 1)
END SUB

FUNCTION __IDEBuffer_LeadingWhitespace$ (lineText AS STRING)
    DIM i AS LONG

    FOR i = 1 TO LEN(lineText)
        IF MID$(lineText, i, 1) <> " " AND MID$(lineText, i, 1) <> CHR$(9) THEN
            __IDEBuffer_LeadingWhitespace = LEFT$(lineText, i - 1)
            EXIT FUNCTION
        END IF
    NEXT

    __IDEBuffer_LeadingWhitespace = lineText
END FUNCTION

FUNCTION __IDEBuffer_ShouldIndentAfter%% (lineText AS STRING)
    DIM upText AS STRING

    upText = UCASE$(LTRIM$(RTRIM$(lineText)))
    IF LEN(upText) = 0 THEN EXIT FUNCTION

    IF LEFT$(upText, 3) = "FOR" _ORELSE LEFT$(upText, 2) = "DO" _ORELSE LEFT$(upText, 5) = "WHILE" _ORELSE LEFT$(upText, 6) = "SELECT" _ORELSE LEFT$(upText, 3) = "SUB" _ORELSE LEFT$(upText, 8) = "FUNCTION" _ORELSE LEFT$(upText, 4) = "TYPE" THEN
        __IDEBuffer_ShouldIndentAfter = _TRUE
        EXIT FUNCTION
    END IF

    IF LEFT$(upText, 4) = "ELSE" _ORELSE LEFT$(upText, 4) = "CASE" THEN
        __IDEBuffer_ShouldIndentAfter = _TRUE
        EXIT FUNCTION
    END IF

    IF LEFT$(upText, 2) = "IF" _ANDALSO INSTR(upText, "THEN") > 0 _ANDALSO INSTR(upText, ":") = 0 THEN
        __IDEBuffer_ShouldIndentAfter = _TRUE
    END IF
END FUNCTION

FUNCTION __IDEBuffer_ShouldDedentLine%% (lineText AS STRING)
    DIM upText AS STRING

    upText = UCASE$(LTRIM$(RTRIM$(lineText)))
    IF LEN(upText) = 0 THEN EXIT FUNCTION

    IF LEFT$(upText, 3) = "END" _ORELSE LEFT$(upText, 4) = "NEXT" _ORELSE LEFT$(upText, 4) = "LOOP" _ORELSE LEFT$(upText, 4) = "WEND" THEN
        __IDEBuffer_ShouldDedentLine = _TRUE
        EXIT FUNCTION
    END IF

    IF LEFT$(upText, 4) = "ELSE" _ORELSE LEFT$(upText, 4) = "CASE" THEN
        __IDEBuffer_ShouldDedentLine = _TRUE
        EXIT FUNCTION
    END IF

    IF upText = "$ELSE" _ORELSE LEFT$(upText, 7) = "$ELSEIF" _ORELSE upText = "$END IF" _ORELSE upText = "$ENDIF" THEN
        __IDEBuffer_ShouldDedentLine = _TRUE
    END IF
END FUNCTION

SUB IDEBuffer_InsertLine
    IDEBuffer_DetachedScroll = _FALSE
    DIM leftText AS STRING
    DIM rightText AS STRING
    DIM indent AS STRING
    DIM baseIndent AS STRING
    DIM i AS LONG

    baseIndent = __IDEBuffer_LeadingWhitespace(IDEBuffer_Lines(IDEBuffer_CurLine))
    indent = baseIndent
    leftText = LEFT$(IDEBuffer_Lines(IDEBuffer_CurLine), IDEBuffer_CurCol - 1)

    IF __IDEBuffer_ShouldIndentAfter(leftText) THEN
        indent = baseIndent + SPACE$(4)
    ELSEIF __IDEBuffer_ShouldDedentLine(leftText) THEN
        IF LEN(baseIndent) >= 4 THEN
            indent = LEFT$(baseIndent, LEN(baseIndent) - 4)
        ELSE
            indent = ""
        END IF
    END IF

    rightText = indent + MID$(IDEBuffer_Lines(IDEBuffer_CurLine), IDEBuffer_CurCol)

    IDEBuffer_Lines(IDEBuffer_CurLine) = leftText
    IDEBuffer_LineCount = IDEBuffer_LineCount + 1
    REDIM _PRESERVE IDEBuffer_Lines(1 TO IDEBuffer_LineCount) AS STRING

    FOR i = IDEBuffer_LineCount TO IDEBuffer_CurLine + 2 STEP -1
        IDEBuffer_Lines(i) = IDEBuffer_Lines(i - 1)
    NEXT

    IDEBuffer_Lines(IDEBuffer_CurLine + 1) = rightText
    IDEBuffer_CurLine = IDEBuffer_CurLine + 1
    IDEBuffer_CurCol = LEN(indent) + 1
    IDEBuffer_PrefCol = IDEBuffer_CurCol
    IDEBuffer_Dirty = _TRUE
END SUB

SUB IDEBuffer_InsertText (text AS STRING)
    IDEBuffer_DetachedScroll = _FALSE
    DIM i AS LONG
    DIM lineText AS STRING
    DIM oneText AS STRING

    FOR i = 1 TO LEN(text)
        oneText = MID$(text, i, 1)
        IF oneText = CHR$(10) OR oneText = CHR$(13) THEN
            IDEBuffer_InsertLine
        ELSE
            lineText = IDEBuffer_Lines(IDEBuffer_CurLine)
            IF IDEBuffer_InsertMode _ORELSE IDEBuffer_CurCol > LEN(lineText) THEN
                lineText = LEFT$(lineText, IDEBuffer_CurCol - 1) + oneText + MID$(lineText, IDEBuffer_CurCol)
            ELSE
                MID$(lineText, IDEBuffer_CurCol, 1) = oneText
            END IF
            IDEBuffer_Lines(IDEBuffer_CurLine) = lineText
            IDEBuffer_CurCol = IDEBuffer_CurCol + 1
            IDEBuffer_PrefCol = IDEBuffer_CurCol
            IDEBuffer_Dirty = _TRUE
        END IF
    NEXT
END SUB

SUB IDEBuffer_LiveFormatLine (lineNumber AS LONG)
    DIM oldLine AS STRING
    DIM newLine AS STRING
    DIM cursorWasOnLine AS _BYTE
    DIM oldLen AS LONG
    DIM newLen AS LONG

    IF lineNumber < 1 _ORELSE lineNumber > IDEBuffer_LineCount THEN EXIT SUB

    oldLine = IDEBuffer_Lines(lineNumber)
    newLine = __IDEBuffer_LiveFormatLine(oldLine)
    IF newLine = oldLine THEN EXIT SUB

    cursorWasOnLine = _IIF(IDEBuffer_CurLine = lineNumber, _TRUE, _FALSE)
    oldLen = LEN(oldLine)
    newLen = LEN(newLine)

    IDEBuffer_Lines(lineNumber) = newLine
    IDEBuffer_Dirty = _TRUE

    IF cursorWasOnLine THEN
        IF IDEBuffer_CurCol > newLen + 1 THEN IDEBuffer_CurCol = newLen + 1
        IF IDEBuffer_CurCol < 1 THEN IDEBuffer_CurCol = 1
        IDEBuffer_PrefCol = IDEBuffer_CurCol
    END IF
END SUB

SUB IDEBuffer_Backspace
    IDEBuffer_DetachedScroll = _FALSE
    DIM mergeCol AS LONG
    DIM i AS LONG

    IF IDEBuffer_CurCol > 1 THEN
        IDEBuffer_Lines(IDEBuffer_CurLine) = LEFT$(IDEBuffer_Lines(IDEBuffer_CurLine), IDEBuffer_CurCol - 2) + MID$(IDEBuffer_Lines(IDEBuffer_CurLine), IDEBuffer_CurCol)
        IDEBuffer_CurCol = IDEBuffer_CurCol - 1
    ELSEIF IDEBuffer_CurLine > 1 THEN
        mergeCol = LEN(IDEBuffer_Lines(IDEBuffer_CurLine - 1)) + 1
        IDEBuffer_Lines(IDEBuffer_CurLine - 1) = IDEBuffer_Lines(IDEBuffer_CurLine - 1) + IDEBuffer_Lines(IDEBuffer_CurLine)
        FOR i = IDEBuffer_CurLine TO IDEBuffer_LineCount - 1
            IDEBuffer_Lines(i) = IDEBuffer_Lines(i + 1)
        NEXT
        IDEBuffer_LineCount = IDEBuffer_LineCount - 1
        REDIM _PRESERVE IDEBuffer_Lines(1 TO IDEBuffer_LineCount) AS STRING
        IDEBuffer_CurLine = IDEBuffer_CurLine - 1
        IDEBuffer_CurCol = mergeCol
    END IF

    IDEBuffer_PrefCol = IDEBuffer_CurCol
    IDEBuffer_Dirty = _TRUE
END SUB

SUB IDEBuffer_DeleteChar
    IDEBuffer_DetachedScroll = _FALSE
    DIM i AS LONG

    IF IDEBuffer_CurCol <= LEN(IDEBuffer_Lines(IDEBuffer_CurLine)) THEN
        IDEBuffer_Lines(IDEBuffer_CurLine) = LEFT$(IDEBuffer_Lines(IDEBuffer_CurLine), IDEBuffer_CurCol - 1) + MID$(IDEBuffer_Lines(IDEBuffer_CurLine), IDEBuffer_CurCol + 1)
        IDEBuffer_Dirty = _TRUE
        EXIT SUB
    END IF

    IF IDEBuffer_CurLine < IDEBuffer_LineCount THEN
        IDEBuffer_Lines(IDEBuffer_CurLine) = IDEBuffer_Lines(IDEBuffer_CurLine) + IDEBuffer_Lines(IDEBuffer_CurLine + 1)
        FOR i = IDEBuffer_CurLine + 1 TO IDEBuffer_LineCount - 1
            IDEBuffer_Lines(i) = IDEBuffer_Lines(i + 1)
        NEXT
        IDEBuffer_LineCount = IDEBuffer_LineCount - 1
        REDIM _PRESERVE IDEBuffer_Lines(1 TO IDEBuffer_LineCount) AS STRING
        IDEBuffer_Dirty = _TRUE
    END IF
END SUB

FUNCTION IDEBuffer_CurrentWord$ ()
    DIM lineText AS STRING
    DIM leftPos AS LONG
    DIM rightPos AS LONG

    lineText = IDEBuffer_Lines(IDEBuffer_CurLine)
    IF LEN(lineText) = 0 THEN EXIT FUNCTION

    leftPos = IDEBuffer_CurCol
    IF leftPos > LEN(lineText) THEN leftPos = LEN(lineText)
    IF leftPos > 1 AND __IDEBuffer_IsWordChar(MID$(lineText, leftPos, 1)) = 0 THEN leftPos = leftPos - 1
    IF leftPos < 1 THEN EXIT FUNCTION
    IF __IDEBuffer_IsWordChar(MID$(lineText, leftPos, 1)) = 0 THEN
        IF MID$(lineText, IDEBuffer_CurCol, 1) = "?" _ORELSE MID$(lineText, leftPos, 1) = "?" THEN
            IDEBuffer_CurrentWord = "PRINT"
        END IF
        EXIT FUNCTION
    END IF

    rightPos = leftPos
    DO WHILE leftPos > 1
        IF __IDEBuffer_IsWordChar(MID$(lineText, leftPos - 1, 1)) = 0 THEN EXIT DO
        leftPos = leftPos - 1
    LOOP

    DO WHILE rightPos < LEN(lineText)
        IF __IDEBuffer_IsWordChar(MID$(lineText, rightPos + 1, 1)) = 0 THEN EXIT DO
        rightPos = rightPos + 1
    LOOP

    IDEBuffer_CurrentWord = MID$(lineText, leftPos, rightPos - leftPos + 1)
END FUNCTION

SUB IDEBuffer_GotoLine (targetLine AS LONG)
    IDEBuffer_DetachedScroll = _FALSE
    IDEBuffer_CurLine = _CLAMP(targetLine, 1, IDEBuffer_LineCount)
    IDEBuffer_CurCol = _CLAMP(IDEBuffer_PrefCol, 1, LEN(IDEBuffer_Lines(IDEBuffer_CurLine)) + 1)
END SUB

SUB IDEBuffer_DupLine
    IDEBuffer_DetachedScroll = _FALSE
    DIM lineText AS STRING
    DIM curLine AS LONG

    curLine = IDEBuffer_CurLine
    lineText = IDEBuffer_Lines(curLine)
    IDEBuffer_CurCol = LEN(lineText) + 1
    IDEBuffer_InsertLine
    IDEBuffer_Lines(IDEBuffer_CurLine) = lineText
    IDEBuffer_CurCol = LEN(lineText) + 1
    IDEBuffer_Dirty = _TRUE
    IDEState_RequestDraw
END SUB

SUB IDEBuffer_ToggleComment
    IDEBuffer_DetachedScroll = _FALSE
    DIM lineText AS STRING

    lineText = IDEBuffer_Lines(IDEBuffer_CurLine)
    IF LEFT$(lineText, 1) = "'" THEN
        IDEBuffer_Lines(IDEBuffer_CurLine) = MID$(lineText, 2)
        IF IDEBuffer_CurCol > LEN(IDEBuffer_Lines(IDEBuffer_CurLine)) + 1 THEN
            IDEBuffer_CurCol = LEN(IDEBuffer_Lines(IDEBuffer_CurLine)) + 1
        END IF
    ELSE
        IDEBuffer_Lines(IDEBuffer_CurLine) = "'" + lineText
        IDEBuffer_CurCol = IDEBuffer_CurCol + 1
    END IF
    IDEBuffer_Dirty = _TRUE
    IDEState_RequestDraw
END SUB

SUB IDEBuffer_IndentLine (increase AS _BYTE)
    IDEBuffer_DetachedScroll = _FALSE
    DIM lineText AS STRING
    DIM spaces AS STRING

    spaces = SPACE$(4)
    lineText = IDEBuffer_Lines(IDEBuffer_CurLine)

    IF increase THEN
        IDEBuffer_Lines(IDEBuffer_CurLine) = spaces + lineText
        IDEBuffer_CurCol = IDEBuffer_CurCol + 4
    ELSEIF LEFT$(lineText, 4) = spaces THEN
        IDEBuffer_Lines(IDEBuffer_CurLine) = MID$(lineText, 5)
        IDEBuffer_CurCol = _CLAMP(IDEBuffer_CurCol - 4, 1, LEN(IDEBuffer_Lines(IDEBuffer_CurLine)) + 1)
    ELSEIF LEFT$(lineText, 1) = " " THEN
        IDEBuffer_Lines(IDEBuffer_CurLine) = MID$(lineText, 2)
        IDEBuffer_CurCol = _CLAMP(IDEBuffer_CurCol - 1, 1, LEN(IDEBuffer_Lines(IDEBuffer_CurLine)) + 1)
    END IF
    IDEBuffer_Dirty = _TRUE
    IDEState_RequestDraw
END SUB

SUB IDEBuffer_InsertProcStub (procName AS STRING, isFunction AS _BYTE)
    IDEBuffer_DetachedScroll = _FALSE
    IDEBuffer_GotoLine IDEBuffer_LineCount
    IDEBuffer_MoveEnd
    IDEBuffer_InsertLine
    IDEBuffer_InsertLine
    IF isFunction THEN
        IDEBuffer_InsertText "FUNCTION " + procName + "$ ()"
    ELSE
        IDEBuffer_InsertText "SUB " + procName + " ()"
    END IF
    IDEBuffer_InsertLine
    IDEBuffer_InsertText "    "
    IDEBuffer_InsertLine
    IF isFunction THEN
        IDEBuffer_InsertText "END FUNCTION"
    ELSE
        IDEBuffer_InsertText "END SUB"
    END IF
    IDEBuffer_Dirty = _TRUE
    IDEState_RequestDraw
END SUB
