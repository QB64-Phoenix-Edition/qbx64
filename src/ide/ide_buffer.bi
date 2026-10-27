$INCLUDEONCE

'$INCLUDE:'../compiler/qbc_api.bi'
'$INCLUDE:'ide_state.bi'

CONST IDEDOC_MAX = 32
CONST IDEDOC_MAX_UNDO = 20
CONST IDEPROJ_MAX_FILES = 64

TYPE IDE_Document
    isOpen AS _BYTE
    filePath AS STRING
    fileName AS STRING
    windowNumber AS LONG
    isMainModule AS _BYTE

    curLine AS LONG
    curCol AS LONG
    prefCol AS LONG
    scrollLine AS LONG
    scrollCol AS LONG
    detachedScroll AS _BYTE
    dirty AS _BYTE
    insertMode AS _BYTE

    lineCount AS LONG
    lines() _DYNAMIC AS STRING

    selActive AS _BYTE
    selStartLine AS LONG
    selStartCol AS LONG
    selEndLine AS LONG
    selEndCol AS LONG

    rect AS Tui_Rect
    normalRect AS Tui_Rect
    isMaximized AS _BYTE
    zOrder AS LONG

    undoCount AS LONG
    undoTexts() _DYNAMIC AS STRING
    undoLines() _DYNAMIC AS LONG
    undoCols() _DYNAMIC AS LONG

    redoCount AS LONG
    redoTexts() _DYNAMIC AS STRING
    redoLines() _DYNAMIC AS LONG
    redoCols() _DYNAMIC AS LONG
END TYPE

TYPE IDE_Project
    isActive AS _BYTE
    makPath AS STRING
    makName AS STRING
    fileCount AS LONG
    filePaths() _DYNAMIC AS STRING
END TYPE

REDIM SHARED IDEDocs(1 TO IDEDOC_MAX) AS IDE_Document
DIM SHARED IDEDoc_Count AS LONG
DIM SHARED IDEDoc_Active AS LONG
DIM SHARED IDEDoc_NextWinNum AS LONG
DIM SHARED IDEDoc_NextZOrder AS LONG
DIM SHARED IDEDoc_DragSlot AS LONG
DIM SHARED IDEDoc_DragMode AS LONG ' 0=none, 1=move, 2=resize
DIM SHARED IDEDoc_DragAnchorCol AS LONG
DIM SHARED IDEDoc_DragAnchorRow AS LONG
DIM SHARED IDEDoc_DragOrigRect AS Tui_Rect

DIM SHARED IDEProject AS IDE_Project

DIM SHARED IDESearch_LastFindText AS STRING
DIM SHARED IDESearch_LastReplaceText AS STRING
DIM SHARED IDESearch_MatchCase AS _BYTE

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

FUNCTION __IDEBuffer_BaseName$ (BYVAL filePath AS STRING)
    DIM i AS LONG

    FOR i = LEN(filePath) TO 1 STEP -1
        IF MID$(filePath, i, 1) = "/" _ORELSE MID$(filePath, i, 1) = "\" THEN
            __IDEBuffer_BaseName = MID$(filePath, i + 1)
            EXIT FUNCTION
        END IF
    NEXT

    __IDEBuffer_BaseName = filePath
END FUNCTION

FUNCTION __IDEBuffer_NormalizeText$ (BYVAL fileText AS STRING)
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

FUNCTION IDEBuffer_ExpandTabs$ (BYVAL lineText AS STRING)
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

FUNCTION __IDEBuffer_IsWordChar%% (BYVAL ch AS STRING)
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

FUNCTION __IDEBuffer_LiveFormatLine$ (BYVAL lineText AS STRING)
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

SUB IDEDoc_SyncToBuffer (BYVAL idx AS LONG)
    IF idx < 1 OR idx > IDEDOC_MAX THEN EXIT SUB
    IF NOT IDEDocs(idx).isOpen THEN EXIT SUB

    IDEBuffer_FilePath = IDEDocs(idx).filePath
    IDEBuffer_FileName = IDEDocs(idx).fileName
    IDEBuffer_CurLine = IDEDocs(idx).curLine
    IDEBuffer_CurCol = IDEDocs(idx).curCol
    IDEBuffer_PrefCol = IDEDocs(idx).prefCol
    IDEBuffer_ScrollLine = IDEDocs(idx).scrollLine
    IDEBuffer_ScrollCol = IDEDocs(idx).scrollCol
    IDEBuffer_DetachedScroll = IDEDocs(idx).detachedScroll
    IDEBuffer_Dirty = IDEDocs(idx).dirty
    IDEBuffer_InsertMode = IDEDocs(idx).insertMode
    IDEBuffer_LineCount = IDEDocs(idx).lineCount

    REDIM IDEBuffer_Lines(1 TO IDEDocs(idx).lineCount) AS STRING
    DIM i AS LONG
    FOR i = 1 TO IDEDocs(idx).lineCount
        IDEBuffer_Lines(i) = IDEDocs(idx).lines(i)
    NEXT
END SUB

SUB IDEDoc_SyncFromBuffer (BYVAL idx AS LONG)
    IF idx < 1 OR idx > IDEDOC_MAX THEN EXIT SUB
    IF NOT IDEDocs(idx).isOpen THEN EXIT SUB

    IDEDocs(idx).filePath = IDEBuffer_FilePath
    IDEDocs(idx).fileName = IDEBuffer_FileName
    IDEDocs(idx).curLine = IDEBuffer_CurLine
    IDEDocs(idx).curCol = IDEBuffer_CurCol
    IDEDocs(idx).prefCol = IDEBuffer_PrefCol
    IDEDocs(idx).scrollLine = IDEBuffer_ScrollLine
    IDEDocs(idx).scrollCol = IDEBuffer_ScrollCol
    IDEDocs(idx).detachedScroll = IDEBuffer_DetachedScroll
    IDEDocs(idx).dirty = IDEBuffer_Dirty
    IDEDocs(idx).insertMode = IDEBuffer_InsertMode
    IDEDocs(idx).lineCount = IDEBuffer_LineCount

    REDIM IDEDocs(idx).lines(1 TO IDEBuffer_LineCount) AS STRING
    DIM i AS LONG
    FOR i = 1 TO IDEBuffer_LineCount
        IDEDocs(idx).lines(i) = IDEBuffer_Lines(i)
    NEXT
END SUB

SUB IDEDoc_Activate (BYVAL idx AS LONG)
    IF idx < 1 OR idx > IDEDOC_MAX THEN EXIT SUB
    IF NOT IDEDocs(idx).isOpen THEN EXIT SUB

    IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
        IF IDEDocs(IDEDoc_Active).isOpen THEN
            IDEDoc_SyncFromBuffer IDEDoc_Active
        END IF
    END IF

    IDEDoc_Active = idx
    IDEDoc_NextZOrder = IDEDoc_NextZOrder + 1
    IDEDocs(idx).zOrder = IDEDoc_NextZOrder
    IDEDoc_SyncToBuffer idx
    IDEState_RequestDraw
END SUB

SUB IDEDoc_ActivateByWindowNumber (BYVAL winNum AS LONG)
    DIM i AS LONG
    FOR i = 1 TO IDEDOC_MAX
        IF IDEDocs(i).isOpen AND IDEDocs(i).windowNumber = winNum THEN
            IDEDoc_Activate i
            EXIT SUB
        END IF
    NEXT
END SUB

FUNCTION IDEDoc_New& (BYVAL filePath AS STRING)
    DIM slot AS LONG
    DIM i AS LONG

    FOR i = 1 TO IDEDOC_MAX
        IF NOT IDEDocs(i).isOpen THEN
            slot = i
            EXIT FOR
        END IF
    NEXT
    IF slot = 0 THEN
        IDEDoc_New = 0
        EXIT FUNCTION
    END IF

    IDEDoc_NextWinNum = IDEDoc_NextWinNum + 1
    IDEDoc_NextZOrder = IDEDoc_NextZOrder + 1

    IDEDocs(slot).isOpen = _TRUE
    IDEDocs(slot).filePath = filePath
    IDEDocs(slot).fileName = __IDEBuffer_BaseName(filePath)
    IF LEN(IDEDocs(slot).fileName) = 0 THEN
        IDEDocs(slot).fileName = "Untitled" + _TOSTR$(IDEDoc_NextWinNum) + ".bas"
    END IF
    IDEDocs(slot).windowNumber = IDEDoc_NextWinNum
    IDEDocs(slot).isMainModule = _FALSE

    IDEDocs(slot).curLine = 1
    IDEDocs(slot).curCol = 1
    IDEDocs(slot).prefCol = 1
    IDEDocs(slot).scrollLine = 1
    IDEDocs(slot).scrollCol = 1
    IDEDocs(slot).detachedScroll = _FALSE
    IDEDocs(slot).dirty = _FALSE
    IDEDocs(slot).insertMode = _TRUE
    IDEDocs(slot).lineCount = 1
    REDIM IDEDocs(slot).lines(1 TO 1) AS STRING
    IDEDocs(slot).lines(1) = ""

    IDEDocs(slot).selActive = _FALSE
    IDEDocs(slot).selStartLine = 1
    IDEDocs(slot).selStartCol = 1
    IDEDocs(slot).selEndLine = 1
    IDEDocs(slot).selEndCol = 1

    DIM count AS LONG
    count = 0
    FOR i = 1 TO IDEDOC_MAX
        IF IDEDocs(i).isOpen THEN count = count + 1
    NEXT

    IDEDocs(slot).normalRect.x = 2 + ((count - 1) MOD 6) * 3
    IDEDocs(slot).normalRect.y = 3 + ((count - 1) MOD 5) * 2
    IDEDocs(slot).normalRect.w = IDEState_ScreenW - 10
    IF IDEDocs(slot).normalRect.w < 30 THEN IDEDocs(slot).normalRect.w = 30
    IDEDocs(slot).normalRect.h = IDEState_EditRect.h - 4
    IF IDEDocs(slot).normalRect.h < 10 THEN IDEDocs(slot).normalRect.h = 10

    DIM startMaximized AS _BYTE
    startMaximized = _FALSE
    IF count = 1 THEN
        startMaximized = _TRUE
    ELSEIF IDEDoc_Active >= 1 _ANDALSO IDEDoc_Active <= IDEDOC_MAX THEN
        IF IDEDocs(IDEDoc_Active).isOpen THEN
            IF IDEDocs(IDEDoc_Active).isMaximized THEN startMaximized = _TRUE
        END IF
    END IF

    IF startMaximized THEN
        IDEDocs(slot).isMaximized = _TRUE
        IDEDocs(slot).rect.x = 1
        IDEDocs(slot).rect.y = 2
        IDEDocs(slot).rect.w = IDEState_ScreenW
        IDEDocs(slot).rect.h = IDEState_EditRect.h
    ELSE
        IDEDocs(slot).isMaximized = _FALSE
        IDEDocs(slot).rect = IDEDocs(slot).normalRect
    END IF

    IDEDocs(slot).zOrder = IDEDoc_NextZOrder
    IDEDocs(slot).undoCount = 0
    IDEDocs(slot).redoCount = 0
    REDIM IDEDocs(slot).undoTexts(1 TO IDEDOC_MAX_UNDO) AS STRING
    REDIM IDEDocs(slot).undoLines(1 TO IDEDOC_MAX_UNDO) AS LONG
    REDIM IDEDocs(slot).undoCols(1 TO IDEDOC_MAX_UNDO) AS LONG
    REDIM IDEDocs(slot).redoTexts(1 TO IDEDOC_MAX_UNDO) AS STRING
    REDIM IDEDocs(slot).redoLines(1 TO IDEDOC_MAX_UNDO) AS LONG
    REDIM IDEDocs(slot).redoCols(1 TO IDEDOC_MAX_UNDO) AS LONG

    IDEDoc_Count = count
    IDEDoc_Activate slot

    IDEDoc_New = slot
END FUNCTION

SUB IDEBuffer_New (BYVAL filePath AS STRING)
    DIM dummy AS LONG
    dummy = IDEDoc_New(filePath)
END SUB

SUB IDEBuffer_LoadText (BYVAL fileText AS STRING, BYVAL filePath AS STRING, BYVAL markDirty AS _BYTE)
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

    IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
        IDEDoc_SyncFromBuffer IDEDoc_Active
    END IF
END SUB

FUNCTION IDEBuffer_LoadPath%% (BYVAL filePath AS STRING)
    DIM fileText AS STRING
    DIM errText AS STRING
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
END FUNCTION

FUNCTION IDEDoc_Open& (BYVAL filePath AS STRING)
    DIM i AS LONG
    DIM trimmedPath AS STRING
    trimmedPath = _TRIM$(filePath)
    IF LEN(trimmedPath) = 0 THEN EXIT FUNCTION

    FOR i = 1 TO IDEDOC_MAX
        IF IDEDocs(i).isOpen THEN
            IF UCASE$(IDEDocs(i).filePath) = UCASE$(trimmedPath) THEN
                IDEDoc_Activate i
                IDEDoc_Open = i
                EXIT FUNCTION
            END IF
        END IF
    NEXT

    DIM slot AS LONG
    slot = IDEDoc_New(trimmedPath)
    IF slot = 0 THEN EXIT FUNCTION

    IF IDEBuffer_LoadPath(trimmedPath) THEN
        IDEDoc_SyncFromBuffer slot
        IDEDocs(slot).dirty = _FALSE
        IDEBuffer_Dirty = _FALSE
        IDEDoc_Open = slot
    ELSE
        IDEDoc_Close slot
        IDEDoc_Open = 0
    END IF
END FUNCTION

SUB IDEDoc_Close (BYVAL idx AS LONG)
    IF idx < 1 OR idx > IDEDOC_MAX THEN EXIT SUB
    IF NOT IDEDocs(idx).isOpen THEN EXIT SUB

    IF IDEDocs(idx).dirty THEN
        DIM confirmRes AS LONG
        confirmRes = _MESSAGEBOX("Save Changes?", "Document '" + IDEDocs(idx).fileName + "' has unsaved changes. Discard?", "yesno", "warning")
        IF confirmRes <> 1 THEN EXIT SUB
    END IF

    IDEDocs(idx).isOpen = _FALSE
    IDEDocs(idx).dirty = _FALSE
    IDEDocs(idx).lineCount = 0
    REDIM IDEDocs(idx).lines(1 TO 1) AS STRING
    REDIM IDEDocs(idx).undoTexts(1 TO 1) AS STRING
    REDIM IDEDocs(idx).redoTexts(1 TO 1) AS STRING

    DIM remainingCount AS LONG
    DIM bestSlot AS LONG
    DIM bestZ AS LONG
    DIM i AS LONG
    remainingCount = 0
    bestSlot = 0
    bestZ = -1

    FOR i = 1 TO IDEDOC_MAX
        IF IDEDocs(i).isOpen THEN
            remainingCount = remainingCount + 1
            IF IDEDocs(i).zOrder > bestZ THEN
                bestZ = IDEDocs(i).zOrder
                bestSlot = i
            END IF
        END IF
    NEXT

    IDEDoc_Count = remainingCount

    IF remainingCount > 0 THEN
        IDEDoc_Activate bestSlot
    ELSE
        DIM dummy AS LONG
        dummy = IDEDoc_New("")
    END IF

    IDEState_RequestDraw
END SUB

SUB IDEDoc_CloseAll ()
    DIM i AS LONG
    FOR i = 1 TO IDEDOC_MAX
        IF IDEDocs(i).isOpen THEN
            IDEDoc_Close i
        END IF
    NEXT
END SUB

SUB IDEDoc_Next ()
    IF IDEDoc_Count <= 1 THEN EXIT SUB
    DIM startSlot AS LONG
    DIM i AS LONG
    startSlot = IDEDoc_Active
    FOR i = 1 TO IDEDOC_MAX
        startSlot = startSlot + 1
        IF startSlot > IDEDOC_MAX THEN startSlot = 1
        IF IDEDocs(startSlot).isOpen THEN
            IDEDoc_Activate startSlot
            EXIT SUB
        END IF
    NEXT
END SUB

SUB IDEDoc_Prev ()
    IF IDEDoc_Count <= 1 THEN EXIT SUB
    DIM startSlot AS LONG
    DIM i AS LONG
    startSlot = IDEDoc_Active
    FOR i = 1 TO IDEDOC_MAX
        startSlot = startSlot - 1
        IF startSlot < 1 THEN startSlot = IDEDOC_MAX
        IF IDEDocs(startSlot).isOpen THEN
            IDEDoc_Activate startSlot
            EXIT SUB
        END IF
    NEXT
END SUB

SUB IDEDoc_ToggleZoom (BYVAL idx AS LONG)
    IF idx < 1 OR idx > IDEDOC_MAX THEN EXIT SUB
    IF NOT IDEDocs(idx).isOpen THEN EXIT SUB

    IF IDEDocs(idx).isMaximized THEN
        IDEDocs(idx).isMaximized = _FALSE
        IDEDocs(idx).rect = IDEDocs(idx).normalRect
    ELSE
        IDEDocs(idx).normalRect = IDEDocs(idx).rect
        IDEDocs(idx).isMaximized = _TRUE
        IDEDocs(idx).rect.x = 1
        IDEDocs(idx).rect.y = 2
        IDEDocs(idx).rect.w = IDEState_ScreenW
        IDEDocs(idx).rect.h = IDEState_EditRect.h
    END IF
    IDEState_RequestDraw
END SUB

SUB IDEDoc_Cascade ()
    DIM openIndices(1 TO IDEDOC_MAX) AS LONG
    DIM openCount AS LONG
    DIM i AS LONG

    openCount = 0
    FOR i = 1 TO IDEDOC_MAX
        IF IDEDocs(i).isOpen THEN
            openCount = openCount + 1
            openIndices(openCount) = i
        END IF
    NEXT
    IF openCount = 0 THEN EXIT SUB

    DIM baseW AS LONG
    DIM baseH AS LONG
    baseW = IDEState_ScreenW - 14
    IF baseW < 30 THEN baseW = 30
    baseH = IDEState_EditRect.h - 6
    IF baseH < 10 THEN baseH = 10

    FOR i = 1 TO openCount
        DIM slot AS LONG
        slot = openIndices(i)
        IDEDocs(slot).isMaximized = _FALSE
        IDEDocs(slot).rect.x = 2 + ((i - 1) MOD 8) * 3
        IDEDocs(slot).rect.y = 3 + ((i - 1) MOD 6) * 2
        IDEDocs(slot).rect.w = baseW
        IDEDocs(slot).rect.h = baseH
        IDEDocs(slot).normalRect = IDEDocs(slot).rect
        IDEDoc_NextZOrder = IDEDoc_NextZOrder + 1
        IDEDocs(slot).zOrder = IDEDoc_NextZOrder
    NEXT

    IDEDoc_Activate openIndices(openCount)
    IDEState_RequestDraw
END SUB

SUB IDEDoc_Tile ()
    DIM openIndices(1 TO IDEDOC_MAX) AS LONG
    DIM openCount AS LONG
    DIM i AS LONG

    openCount = 0
    FOR i = 1 TO IDEDOC_MAX
        IF IDEDocs(i).isOpen THEN
            openCount = openCount + 1
            openIndices(openCount) = i
        END IF
    NEXT
    IF openCount = 0 THEN EXIT SUB

    DIM workW AS LONG
    DIM workH AS LONG
    workW = IDEState_ScreenW
    workH = IDEState_EditRect.h

    IF openCount = 1 THEN
        IDEDocs(openIndices(1)).isMaximized = _TRUE
        IDEDocs(openIndices(1)).rect.x = 1
        IDEDocs(openIndices(1)).rect.y = 2
        IDEDocs(openIndices(1)).rect.w = workW
        IDEDocs(openIndices(1)).rect.h = workH
    ELSEIF openCount = 2 THEN
        DIM halfW AS LONG
        halfW = workW \ 2
        IDEDocs(openIndices(1)).isMaximized = _FALSE
        IDEDocs(openIndices(1)).rect.x = 1
        IDEDocs(openIndices(1)).rect.y = 2
        IDEDocs(openIndices(1)).rect.w = halfW
        IDEDocs(openIndices(1)).rect.h = workH
        IDEDocs(openIndices(1)).normalRect = IDEDocs(openIndices(1)).rect

        IDEDocs(openIndices(2)).isMaximized = _FALSE
        IDEDocs(openIndices(2)).rect.x = 1 + halfW
        IDEDocs(openIndices(2)).rect.y = 2
        IDEDocs(openIndices(2)).rect.w = workW - halfW
        IDEDocs(openIndices(2)).rect.h = workH
        IDEDocs(openIndices(2)).normalRect = IDEDocs(openIndices(2)).rect
    ELSE
        DIM rows AS LONG
        rows = (openCount + 1) \ 2
        DIM rowH AS LONG
        rowH = workH \ rows
        DIM colW AS LONG
        colW = workW \ 2

        FOR i = 1 TO openCount
            DIM colIdx AS LONG
            DIM rowIdx AS LONG
            colIdx = (i - 1) MOD 2
            rowIdx = (i - 1) \ 2

            DIM curSlot AS LONG
            curSlot = openIndices(i)
            IDEDocs(curSlot).isMaximized = _FALSE
            IDEDocs(curSlot).rect.x = 1 + colIdx * colW
            IDEDocs(curSlot).rect.y = 2 + rowIdx * rowH
            IDEDocs(curSlot).rect.w = _IIF(colIdx = 0, colW, workW - colW)
            IDEDocs(curSlot).rect.h = _IIF(rowIdx = rows - 1, workH - (rowIdx * rowH), rowH)
            IDEDocs(curSlot).normalRect = IDEDocs(curSlot).rect
        NEXT
    END IF

    IDEState_RequestDraw
END SUB

FUNCTION IDEDoc_Save%% (BYVAL idx AS LONG)
    IF idx < 1 OR idx > IDEDOC_MAX THEN EXIT FUNCTION
    IF NOT IDEDocs(idx).isOpen THEN EXIT FUNCTION
    IF idx = IDEDoc_Active THEN IDEDoc_SyncFromBuffer idx
    IF LEN(IDEDocs(idx).filePath) = 0 THEN EXIT FUNCTION

    DIM f AS LONG
    DIM i AS LONG
    f = FREEFILE
    OPEN IDEDocs(idx).filePath FOR OUTPUT AS #f
    FOR i = 1 TO IDEDocs(idx).lineCount
        PRINT #f, IDEDocs(idx).lines(i);
        IF i < IDEDocs(idx).lineCount THEN PRINT #f,
    NEXT
    CLOSE #f

    IDEDocs(idx).dirty = _FALSE
    IF idx = IDEDoc_Active THEN IDEBuffer_Dirty = _FALSE
    IDEDoc_Save = _TRUE
END FUNCTION

SUB IDEProj_OpenMak (BYVAL makPath AS STRING)
    DIM f AS LONG
    DIM lineText AS STRING
    DIM makDir AS STRING
    DIM resolvedPath AS STRING
    DIM i AS LONG
    DIM isFirst AS _BYTE

    IF NOT _FILEEXISTS(makPath) THEN
        IDEState_SetStatus "Project file not found: " + makPath
        EXIT SUB
    END IF

    makDir = ""
    FOR i = LEN(makPath) TO 1 STEP -1
        IF MID$(makPath, i, 1) = "/" _ORELSE MID$(makPath, i, 1) = "\" THEN
            makDir = LEFT$(makPath, i)
            EXIT FOR
        END IF
    NEXT

    f = FREEFILE
    OPEN makPath FOR INPUT AS #f

    IDEProject.isActive = _TRUE
    IDEProject.makPath = makPath
    IDEProject.makName = __IDEBuffer_BaseName(makPath)
    IDEProject.fileCount = 0
    REDIM IDEProject.filePaths(1 TO IDEPROJ_MAX_FILES) AS STRING

    isFirst = _TRUE

    DO WHILE NOT EOF(f)
        LINE INPUT #f, lineText
        lineText = _TRIM$(lineText)
        IF LEN(lineText) > 0 AND LEFT$(lineText, 1) <> "'" AND LEFT$(lineText, 1) <> "#" THEN
            IF INSTR(lineText, ":") > 0 OR LEFT$(lineText, 1) = "/" OR LEFT$(lineText, 1) = "\" THEN
                resolvedPath = lineText
            ELSE
                resolvedPath = makDir + lineText
            END IF

            DIM openedSlot AS LONG
            openedSlot = IDEDoc_Open(resolvedPath)
            IF openedSlot > 0 THEN
                IDEProject.fileCount = IDEProject.fileCount + 1
                IF IDEProject.fileCount <= IDEPROJ_MAX_FILES THEN
                    IDEProject.filePaths(IDEProject.fileCount) = resolvedPath
                END IF
                IF isFirst THEN
                    IDEDocs(openedSlot).isMainModule = _TRUE
                    isFirst = _FALSE
                ELSE
                    IDEDocs(openedSlot).isMainModule = _FALSE
                END IF
            END IF
        END IF
    LOOP
    CLOSE #f

    IDEDoc_Tile
    IDEState_SetStatus "Loaded project " + IDEProject.makName + " (" + _TOSTR$(IDEProject.fileCount) + " files)"
    IDEState_RequestDraw
END SUB

SUB IDEProj_SaveMak ()
    IF NOT IDEProject.isActive THEN EXIT SUB
    IF LEN(IDEProject.makPath) = 0 THEN EXIT SUB

    DIM f AS LONG
    DIM i AS LONG
    DIM makDir AS STRING

    makDir = ""
    FOR i = LEN(IDEProject.makPath) TO 1 STEP -1
        IF MID$(IDEProject.makPath, i, 1) = "/" _ORELSE MID$(IDEProject.makPath, i, 1) = "\" THEN
            makDir = LEFT$(IDEProject.makPath, i)
            EXIT FOR
        END IF
    NEXT

    f = FREEFILE
    OPEN IDEProject.makPath FOR OUTPUT AS #f

    FOR i = 1 TO IDEDOC_MAX
        IF IDEDocs(i).isOpen AND IDEDocs(i).isMainModule THEN
            DIM relPath AS STRING
            relPath = IDEDocs(i).filePath
            IF LEN(makDir) > 0 AND LEFT$(UCASE$(relPath), LEN(makDir)) = UCASE$(makDir) THEN
                relPath = MID$(relPath, LEN(makDir) + 1)
            END IF
            PRINT #f, relPath
            EXIT FOR
        END IF
    NEXT

    FOR i = 1 TO IDEDOC_MAX
        IF IDEDocs(i).isOpen AND NOT IDEDocs(i).isMainModule THEN
            relPath = IDEDocs(i).filePath
            IF LEN(relPath) > 0 THEN
                IF LEN(makDir) > 0 AND LEFT$(UCASE$(relPath), LEN(makDir)) = UCASE$(makDir) THEN
                    relPath = MID$(relPath, LEN(makDir) + 1)
                END IF
                PRINT #f, relPath
            END IF
        END IF
    NEXT
    CLOSE #f

    IDEState_SetStatus "Project saved: " + IDEProject.makName
    IDEState_RequestDraw
END SUB

SUB IDEProj_Close ()
    IF NOT IDEProject.isActive THEN EXIT SUB
    IDEProject.isActive = _FALSE
    IDEProject.makPath = ""
    IDEProject.makName = ""
    IDEProject.fileCount = 0
    DIM i AS LONG
    FOR i = 1 TO IDEDOC_MAX
        IDEDocs(i).isMainModule = _FALSE
    NEXT
    IDEState_SetStatus "Project closed"
    IDEState_RequestDraw
END SUB

FUNCTION IDEProject_GetCompilePaths$ ()
    IF NOT IDEProject.isActive THEN EXIT FUNCTION
    DIM result AS STRING
    DIM i AS LONG

    FOR i = 1 TO IDEDOC_MAX
        IF IDEDocs(i).isOpen AND IDEDocs(i).isMainModule THEN
            IF IDEDocs(i).dirty THEN
                IF i = IDEDoc_Active THEN IDEDoc_SyncFromBuffer i
                CALL IDEBuffer_SaveCopy(IDEDocs(i).filePath)
                IDEDocs(i).dirty = _FALSE
                IF i = IDEDoc_Active THEN IDEBuffer_Dirty = _FALSE
            END IF
            result = IDEDocs(i).filePath
            EXIT FOR
        END IF
    NEXT

    IF LEN(result) = 0 THEN
        FOR i = 1 TO IDEDOC_MAX
            IF IDEDocs(i).isOpen THEN
                IF IDEDocs(i).dirty THEN
                    IF i = IDEDoc_Active THEN IDEDoc_SyncFromBuffer i
                    CALL IDEBuffer_SaveCopy(IDEDocs(i).filePath)
                    IDEDocs(i).dirty = _FALSE
                    IF i = IDEDoc_Active THEN IDEBuffer_Dirty = _FALSE
                END IF
                result = IDEDocs(i).filePath
                EXIT FOR
            END IF
        NEXT
    END IF

    FOR i = 1 TO IDEDOC_MAX
        IF IDEDocs(i).isOpen AND IDEDocs(i).filePath <> result THEN
            IF LEN(IDEDocs(i).filePath) > 0 THEN
                IF IDEDocs(i).dirty THEN
                    IF i = IDEDoc_Active THEN IDEDoc_SyncFromBuffer i
                    CALL IDEBuffer_SaveCopy(IDEDocs(i).filePath)
                    IDEDocs(i).dirty = _FALSE
                    IF i = IDEDoc_Active THEN IDEBuffer_Dirty = _FALSE
                END IF
                result = result + ";" + IDEDocs(i).filePath
            END IF
        END IF
    NEXT
    IDEProject_GetCompilePaths = result
END FUNCTION

SUB IDEBuffer_Init (BYVAL filePath AS STRING)
    DIM trimmed AS STRING
    trimmed = _TRIM$(filePath)
    IF LEN(trimmed) = 0 THEN
        IDEBuffer_New ""
    ELSEIF UCASE$(RIGHT$(trimmed, 4)) = ".MAK" THEN
        IDEProj_OpenMak trimmed
    ELSE
        DIM dummy AS LONG
        dummy = IDEDoc_Open(trimmed)
    END IF
END SUB

FUNCTION IDEBuffer_SaveCopy%% (BYVAL filePath AS STRING)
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
    IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
        IDEDoc_SyncFromBuffer IDEDoc_Active
        IDEBuffer_Save = IDEDoc_Save(IDEDoc_Active)
    ELSE
        IF LEN(IDEBuffer_FilePath) = 0 THEN EXIT FUNCTION
        IF IDEBuffer_SaveCopy(IDEBuffer_FilePath) = 0 THEN EXIT FUNCTION
        IDEBuffer_Dirty = _FALSE
        IDEBuffer_Save = _TRUE
    END IF
END FUNCTION

SUB IDEBuffer_EnsureView (BYVAL viewW AS LONG, BYVAL viewH AS LONG)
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

    IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
        IDEDocs(IDEDoc_Active).scrollLine = IDEBuffer_ScrollLine
        IDEDocs(IDEDoc_Active).scrollCol = IDEBuffer_ScrollCol
        IDEDocs(IDEDoc_Active).curLine = IDEBuffer_CurLine
        IDEDocs(IDEDoc_Active).curCol = IDEBuffer_CurCol
    END IF
END SUB

FUNCTION IDEDoc_HasSelection%% (BYVAL idx AS LONG)
    IF idx < 1 OR idx > IDEDOC_MAX THEN EXIT FUNCTION
    IF NOT IDEDocs(idx).isOpen THEN EXIT FUNCTION
    IF NOT IDEDocs(idx).selActive THEN EXIT FUNCTION
    IF IDEDocs(idx).selStartLine = IDEDocs(idx).selEndLine AND IDEDocs(idx).selStartCol = IDEDocs(idx).selEndCol THEN
        EXIT FUNCTION
    END IF
    IDEDoc_HasSelection = _TRUE
END FUNCTION

SUB IDEDoc_NormalizeSelection (BYVAL idx AS LONG, sLine AS LONG, sCol AS LONG, eLine AS LONG, eCol AS LONG)
    IF IDEDocs(idx).selStartLine < IDEDocs(idx).selEndLine THEN
        sLine = IDEDocs(idx).selStartLine: sCol = IDEDocs(idx).selStartCol
        eLine = IDEDocs(idx).selEndLine: eCol = IDEDocs(idx).selEndCol
    ELSEIF IDEDocs(idx).selStartLine > IDEDocs(idx).selEndLine THEN
        sLine = IDEDocs(idx).selEndLine: sCol = IDEDocs(idx).selEndCol
        eLine = IDEDocs(idx).selStartLine: eCol = IDEDocs(idx).selStartCol
    ELSE
        sLine = IDEDocs(idx).selStartLine: eLine = IDEDocs(idx).selEndLine
        IF IDEDocs(idx).selStartCol <= IDEDocs(idx).selEndCol THEN
            sCol = IDEDocs(idx).selStartCol: eCol = IDEDocs(idx).selEndCol
        ELSE
            sCol = IDEDocs(idx).selEndCol: eCol = IDEDocs(idx).selStartCol
        END IF
    END IF
END SUB

FUNCTION IDEDoc_GetSelectedText$ (BYVAL idx AS LONG)
    IF NOT IDEDoc_HasSelection(idx) THEN EXIT FUNCTION
    IF idx = IDEDoc_Active THEN IDEDoc_SyncFromBuffer idx
    DIM sLine AS LONG, sCol AS LONG, eLine AS LONG, eCol AS LONG
    IDEDoc_NormalizeSelection idx, sLine, sCol, eLine, eCol

    DIM result AS STRING
    DIM i AS LONG
    IF sLine = eLine THEN
        result = MID$(IDEDocs(idx).lines(sLine), sCol, eCol - sCol)
    ELSE
        result = MID$(IDEDocs(idx).lines(sLine), sCol) + CHR$(10)
        FOR i = sLine + 1 TO eLine - 1
            result = result + IDEDocs(idx).lines(i) + CHR$(10)
        NEXT
        IF eCol > 1 THEN
            result = result + LEFT$(IDEDocs(idx).lines(eLine), eCol - 1)
        END IF
    END IF
    IDEDoc_GetSelectedText = result
END FUNCTION

SUB IDEDoc_DeleteSelection (BYVAL idx AS LONG)
    IF NOT IDEDoc_HasSelection(idx) THEN EXIT SUB
    IF idx = IDEDoc_Active THEN IDEDoc_SyncFromBuffer idx
    DIM sLine AS LONG, sCol AS LONG, eLine AS LONG, eCol AS LONG
    IDEDoc_NormalizeSelection idx, sLine, sCol, eLine, eCol

    DIM beforeText AS STRING
    DIM afterText AS STRING
    beforeText = LEFT$(IDEDocs(idx).lines(sLine), sCol - 1)
    afterText = MID$(IDEDocs(idx).lines(eLine), eCol)

    IF sLine = eLine THEN
        IDEDocs(idx).lines(sLine) = beforeText + afterText
    ELSE
        IDEDocs(idx).lines(sLine) = beforeText + afterText
        DIM linesToRemove AS LONG
        linesToRemove = eLine - sLine
        DIM i AS LONG
        FOR i = sLine + 1 TO IDEDocs(idx).lineCount - linesToRemove
            IDEDocs(idx).lines(i) = IDEDocs(idx).lines(i + linesToRemove)
        NEXT
        IDEDocs(idx).lineCount = IDEDocs(idx).lineCount - linesToRemove
        REDIM _PRESERVE IDEDocs(idx).lines(1 TO IDEDocs(idx).lineCount) AS STRING
    END IF

    IDEDocs(idx).curLine = sLine
    IDEDocs(idx).curCol = sCol
    IDEDocs(idx).prefCol = sCol
    IDEDocs(idx).selActive = _FALSE
    IDEDocs(idx).dirty = _TRUE
    IF idx = IDEDoc_Active THEN IDEDoc_SyncToBuffer idx
    IDEState_RequestDraw
END SUB

SUB IDEDoc_PushUndo (BYVAL idx AS LONG)
    IF idx < 1 OR idx > IDEDOC_MAX THEN EXIT SUB
    IF NOT IDEDocs(idx).isOpen THEN EXIT SUB
    IF idx = IDEDoc_Active THEN IDEDoc_SyncFromBuffer idx

    DIM fullText AS STRING
    DIM i AS LONG
    FOR i = 1 TO IDEDocs(idx).lineCount
        IF i > 1 THEN fullText = fullText + CHR$(10)
        fullText = fullText + IDEDocs(idx).lines(i)
    NEXT

    IF IDEDocs(idx).undoCount > 0 THEN
        IF IDEDocs(idx).undoTexts(IDEDocs(idx).undoCount) = fullText THEN EXIT SUB
    END IF

    IF IDEDocs(idx).undoCount >= IDEDOC_MAX_UNDO THEN
        FOR i = 1 TO IDEDOC_MAX_UNDO - 1
            IDEDocs(idx).undoTexts(i) = IDEDocs(idx).undoTexts(i + 1)
            IDEDocs(idx).undoLines(i) = IDEDocs(idx).undoLines(i + 1)
            IDEDocs(idx).undoCols(i) = IDEDocs(idx).undoCols(i + 1)
        NEXT
        IDEDocs(idx).undoCount = IDEDOC_MAX_UNDO - 1
    END IF

    IDEDocs(idx).undoCount = IDEDocs(idx).undoCount + 1
    IDEDocs(idx).undoTexts(IDEDocs(idx).undoCount) = fullText
    IDEDocs(idx).undoLines(IDEDocs(idx).undoCount) = IDEDocs(idx).curLine
    IDEDocs(idx).undoCols(IDEDocs(idx).undoCount) = IDEDocs(idx).curCol
    IDEDocs(idx).redoCount = 0
END SUB

SUB IDEDoc_Undo (BYVAL idx AS LONG)
    IF idx < 1 OR idx > IDEDOC_MAX THEN EXIT SUB
    IF NOT IDEDocs(idx).isOpen THEN EXIT SUB
    IF IDEDocs(idx).undoCount < 1 THEN
        IDEState_SetStatus "Nothing to undo"
        EXIT SUB
    END IF

    IF idx = IDEDoc_Active THEN IDEDoc_SyncFromBuffer idx

    DIM fullText AS STRING
    DIM i AS LONG
    FOR i = 1 TO IDEDocs(idx).lineCount
        IF i > 1 THEN fullText = fullText + CHR$(10)
        fullText = fullText + IDEDocs(idx).lines(i)
    NEXT

    IF IDEDocs(idx).redoCount < IDEDOC_MAX_UNDO THEN
        IDEDocs(idx).redoCount = IDEDocs(idx).redoCount + 1
        IDEDocs(idx).redoTexts(IDEDocs(idx).redoCount) = fullText
        IDEDocs(idx).redoLines(IDEDocs(idx).redoCount) = IDEDocs(idx).curLine
        IDEDocs(idx).redoCols(IDEDocs(idx).redoCount) = IDEDocs(idx).curCol
    END IF

    DIM undoText AS STRING
    DIM undoLine AS LONG
    DIM undoCol AS LONG
    undoText = IDEDocs(idx).undoTexts(IDEDocs(idx).undoCount)
    undoLine = IDEDocs(idx).undoLines(IDEDocs(idx).undoCount)
    undoCol = IDEDocs(idx).undoCols(IDEDocs(idx).undoCount)
    IDEDocs(idx).undoCount = IDEDocs(idx).undoCount - 1

    IDEBuffer_LoadText undoText, IDEDocs(idx).filePath, _TRUE
    IDEDoc_SyncFromBuffer idx
    IDEDocs(idx).curLine = undoLine
    IDEDocs(idx).curCol = undoCol
    IDEDocs(idx).prefCol = undoCol
    IF idx = IDEDoc_Active THEN IDEDoc_SyncToBuffer idx
    IDEState_SetStatus "Undo"
    IDEState_RequestDraw
END SUB

SUB IDEDoc_Redo (BYVAL idx AS LONG)
    IF idx < 1 OR idx > IDEDOC_MAX THEN EXIT SUB
    IF NOT IDEDocs(idx).isOpen THEN EXIT SUB
    IF IDEDocs(idx).redoCount < 1 THEN
        IDEState_SetStatus "Nothing to redo"
        EXIT SUB
    END IF

    IF idx = IDEDoc_Active THEN IDEDoc_SyncFromBuffer idx

    DIM fullText AS STRING
    DIM i AS LONG
    FOR i = 1 TO IDEDocs(idx).lineCount
        IF i > 1 THEN fullText = fullText + CHR$(10)
        fullText = fullText + IDEDocs(idx).lines(i)
    NEXT

    IF IDEDocs(idx).undoCount < IDEDOC_MAX_UNDO THEN
        IDEDocs(idx).undoCount = IDEDocs(idx).undoCount + 1
        IDEDocs(idx).undoTexts(IDEDocs(idx).undoCount) = fullText
        IDEDocs(idx).undoLines(IDEDocs(idx).undoCount) = IDEDocs(idx).curLine
        IDEDocs(idx).undoCols(IDEDocs(idx).undoCount) = IDEDocs(idx).curCol
    END IF

    DIM redoText AS STRING
    DIM redoLine AS LONG
    DIM redoCol AS LONG
    redoText = IDEDocs(idx).redoTexts(IDEDocs(idx).redoCount)
    redoLine = IDEDocs(idx).redoLines(IDEDocs(idx).redoCount)
    redoCol = IDEDocs(idx).redoCols(IDEDocs(idx).redoCount)
    IDEDocs(idx).redoCount = IDEDocs(idx).redoCount - 1

    IDEBuffer_LoadText redoText, IDEDocs(idx).filePath, _TRUE
    IDEDoc_SyncFromBuffer idx
    IDEDocs(idx).curLine = redoLine
    IDEDocs(idx).curCol = redoCol
    IDEDocs(idx).prefCol = redoCol
    IF idx = IDEDoc_Active THEN IDEDoc_SyncToBuffer idx
    IDEState_SetStatus "Redo"
    IDEState_RequestDraw
END SUB

SUB IDEDoc_Copy (BYVAL idx AS LONG)
    IF idx < 1 OR idx > IDEDOC_MAX THEN EXIT SUB
    IF NOT IDEDocs(idx).isOpen THEN EXIT SUB
    IF idx = IDEDoc_Active THEN IDEDoc_SyncFromBuffer idx

    IF IDEDoc_HasSelection(idx) THEN
        _CLIPBOARD$ = IDEDoc_GetSelectedText(idx)
        IDEState_SetStatus "Copied selection to clipboard"
    ELSE
        IF IDEDocs(idx).curLine >= 1 AND IDEDocs(idx).curLine <= IDEDocs(idx).lineCount THEN
            _CLIPBOARD$ = IDEDocs(idx).lines(IDEDocs(idx).curLine) + CHR$(10)
            IDEState_SetStatus "Copied line to clipboard"
        END IF
    END IF
END SUB

SUB IDEDoc_Cut (BYVAL idx AS LONG)
    IF idx < 1 OR idx > IDEDOC_MAX THEN EXIT SUB
    IF NOT IDEDocs(idx).isOpen THEN EXIT SUB
    IDEDoc_PushUndo idx

    IF IDEDoc_HasSelection(idx) THEN
        _CLIPBOARD$ = IDEDoc_GetSelectedText(idx)
        IDEDoc_DeleteSelection idx
        IDEState_SetStatus "Cut selection to clipboard"
    ELSE
        IF IDEDocs(idx).curLine >= 1 AND IDEDocs(idx).curLine <= IDEDocs(idx).lineCount THEN
            _CLIPBOARD$ = IDEDocs(idx).lines(IDEDocs(idx).curLine) + CHR$(10)
            IF idx = IDEDoc_Active THEN
                DIM i AS LONG
                FOR i = IDEBuffer_CurLine TO IDEBuffer_LineCount - 1
                    IDEBuffer_Lines(i) = IDEBuffer_Lines(i + 1)
                NEXT
                IF IDEBuffer_LineCount > 1 THEN
                    IDEBuffer_LineCount = IDEBuffer_LineCount - 1
                    REDIM _PRESERVE IDEBuffer_Lines(1 TO IDEBuffer_LineCount) AS STRING
                    IF IDEBuffer_CurLine > IDEBuffer_LineCount THEN IDEBuffer_CurLine = IDEBuffer_LineCount
                ELSE
                    IDEBuffer_Lines(1) = ""
                END IF
                IDEBuffer_CurCol = 1
                IDEBuffer_PrefCol = 1
                IDEBuffer_Dirty = _TRUE
                IDEDoc_SyncFromBuffer idx
            END IF
            IDEState_SetStatus "Cut line to clipboard"
            IDEState_RequestDraw
        END IF
    END IF
END SUB

SUB IDEDoc_Paste (BYVAL idx AS LONG)
    IF idx < 1 OR idx > IDEDOC_MAX THEN EXIT SUB
    IF NOT IDEDocs(idx).isOpen THEN EXIT SUB
    DIM clipText AS STRING
    clipText = _CLIPBOARD$
    IF LEN(clipText) = 0 THEN EXIT SUB

    IDEDoc_PushUndo idx
    IF IDEDoc_HasSelection(idx) THEN
        IDEDoc_DeleteSelection idx
    END IF

    IDEBuffer_InsertText clipText
    IDEState_SetStatus "Pasted from clipboard"
    IDEState_RequestDraw
END SUB

SUB IDEDoc_SelectAll (BYVAL idx AS LONG)
    IF idx < 1 OR idx > IDEDOC_MAX THEN EXIT SUB
    IF NOT IDEDocs(idx).isOpen THEN EXIT SUB
    IF idx = IDEDoc_Active THEN IDEDoc_SyncFromBuffer idx

    IDEDocs(idx).selActive = _TRUE
    IDEDocs(idx).selStartLine = 1
    IDEDocs(idx).selStartCol = 1
    IDEDocs(idx).selEndLine = IDEDocs(idx).lineCount
    IDEDocs(idx).selEndCol = LEN(IDEDocs(idx).lines(IDEDocs(idx).lineCount)) + 1
    IDEDocs(idx).curLine = IDEDocs(idx).selEndLine
    IDEDocs(idx).curCol = IDEDocs(idx).selEndCol
    IF idx = IDEDoc_Active THEN IDEDoc_SyncToBuffer idx
    IDEState_SetStatus "Selected all text"
    IDEState_RequestDraw
END SUB

FUNCTION IDEDoc_FindNext%% ()
    IF IDEDoc_Active < 1 OR IDEDoc_Active > IDEDOC_MAX THEN EXIT FUNCTION
    IF LEN(IDESearch_LastFindText) = 0 THEN EXIT FUNCTION

    IDEDoc_SyncFromBuffer IDEDoc_Active
    DIM doc AS LONG
    doc = IDEDoc_Active

    DIM searchLen AS LONG
    searchLen = LEN(IDESearch_LastFindText)
    DIM target AS STRING
    target = _IIF(IDESearch_MatchCase, IDESearch_LastFindText, UCASE$(IDESearch_LastFindText))

    DIM startL AS LONG, startC AS LONG
    startL = IDEDocs(doc).curLine
    startC = IDEDocs(doc).curCol + 1

    DIM l AS LONG
    DIM colFound AS LONG
    DIM lineText AS STRING

    FOR l = startL TO IDEDocs(doc).lineCount
        lineText = _IIF(IDESearch_MatchCase, IDEDocs(doc).lines(l), UCASE$(IDEDocs(doc).lines(l)))
        DIM fromCol AS LONG
        fromCol = _IIF(l = startL, startC, 1)
        IF fromCol <= LEN(lineText) THEN
            colFound = INSTR(fromCol, lineText, target)
            IF colFound > 0 THEN
                IDEDocs(doc).curLine = l
                IDEDocs(doc).curCol = colFound
                IDEDocs(doc).prefCol = colFound
                IDEDocs(doc).selActive = _TRUE
                IDEDocs(doc).selStartLine = l
                IDEDocs(doc).selStartCol = colFound
                IDEDocs(doc).selEndLine = l
                IDEDocs(doc).selEndCol = colFound + searchLen
                IDEDoc_SyncToBuffer doc
                IDEState_SetStatus "Found at line " + _TOSTR$(l) + ", col " + _TOSTR$(colFound)
                IDEState_RequestDraw
                IDEDoc_FindNext = _TRUE
                EXIT FUNCTION
            END IF
        END IF
    NEXT

    FOR l = 1 TO startL
        lineText = _IIF(IDESearch_MatchCase, IDEDocs(doc).lines(l), UCASE$(IDEDocs(doc).lines(l)))
        colFound = INSTR(1, lineText, target)
        IF colFound > 0 AND (l < startL OR colFound < startC) THEN
            IDEDocs(doc).curLine = l
            IDEDocs(doc).curCol = colFound
            IDEDocs(doc).prefCol = colFound
            IDEDocs(doc).selActive = _TRUE
            IDEDocs(doc).selStartLine = l
            IDEDocs(doc).selStartCol = colFound
            IDEDocs(doc).selEndLine = l
            IDEDocs(doc).selEndCol = colFound + searchLen
            IDEDoc_SyncToBuffer doc
            IDEState_SetStatus "Found (wrapped) at line " + _TOSTR$(l) + ", col " + _TOSTR$(colFound)
            IDEState_RequestDraw
            IDEDoc_FindNext = _TRUE
            EXIT FUNCTION
        END IF
    NEXT

    IDEState_SetStatus "'" + IDESearch_LastFindText + "' not found"
    IDEState_RequestDraw
END FUNCTION

SUB IDEDoc_ReplaceAll (BYVAL findText AS STRING, BYVAL replaceText AS STRING, BYVAL matchCase AS _BYTE)
    IF IDEDoc_Active < 1 OR IDEDoc_Active > IDEDOC_MAX THEN EXIT SUB
    IF LEN(findText) = 0 THEN EXIT SUB

    IDEDoc_PushUndo IDEDoc_Active
    IDEDoc_SyncFromBuffer IDEDoc_Active
    DIM doc AS LONG
    doc = IDEDoc_Active

    DIM replacedCount AS LONG
    DIM l AS LONG
    DIM lineText AS STRING
    DIM searchLine AS STRING
    DIM target AS STRING
    DIM posFind AS LONG
    DIM findLen AS LONG
    DIM repLen AS LONG

    findLen = LEN(findText)
    repLen = LEN(replaceText)
    target = _IIF(matchCase, findText, UCASE$(findText))
    replacedCount = 0

    FOR l = 1 TO IDEDocs(doc).lineCount
        lineText = IDEDocs(doc).lines(l)
        posFind = 1
        DO
            searchLine = _IIF(matchCase, lineText, UCASE$(lineText))
            posFind = INSTR(posFind, searchLine, target)
            IF posFind = 0 THEN EXIT DO
            lineText = LEFT$(lineText, posFind - 1) + replaceText + MID$(lineText, posFind + findLen)
            posFind = posFind + repLen
            replacedCount = replacedCount + 1
        LOOP
        IDEDocs(doc).lines(l) = lineText
    NEXT

    IF replacedCount > 0 THEN
        IDEDocs(doc).dirty = _TRUE
        IDEDoc_SyncToBuffer doc
        IDEState_SetStatus "Replaced " + _TOSTR$(replacedCount) + " occurrence(s)"
    ELSE
        IDEState_SetStatus "'" + findText + "' not found"
    END IF
    IDEState_RequestDraw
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
    IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
        IDEDocs(IDEDoc_Active).curLine = IDEBuffer_CurLine
        IDEDocs(IDEDoc_Active).curCol = IDEBuffer_CurCol
        IDEDocs(IDEDoc_Active).prefCol = IDEBuffer_PrefCol
    END IF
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
    IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
        IDEDocs(IDEDoc_Active).curLine = IDEBuffer_CurLine
        IDEDocs(IDEDoc_Active).curCol = IDEBuffer_CurCol
        IDEDocs(IDEDoc_Active).prefCol = IDEBuffer_PrefCol
    END IF
END SUB

SUB IDEBuffer_MoveUp
    IDEBuffer_DetachedScroll = _FALSE
    IF IDEBuffer_CurLine > 1 THEN IDEBuffer_CurLine = IDEBuffer_CurLine - 1
    IF IDEBuffer_PrefCol < 1 THEN IDEBuffer_PrefCol = IDEBuffer_CurCol
    IDEBuffer_CurCol = _CLAMP(IDEBuffer_PrefCol, 1, LEN(IDEBuffer_Lines(IDEBuffer_CurLine)) + 1)
    IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
        IDEDocs(IDEDoc_Active).curLine = IDEBuffer_CurLine
        IDEDocs(IDEDoc_Active).curCol = IDEBuffer_CurCol
        IDEDocs(IDEDoc_Active).prefCol = IDEBuffer_PrefCol
    END IF
END SUB

SUB IDEBuffer_MoveDown
    IDEBuffer_DetachedScroll = _FALSE
    IF IDEBuffer_CurLine < IDEBuffer_LineCount THEN IDEBuffer_CurLine = IDEBuffer_CurLine + 1
    IF IDEBuffer_PrefCol < 1 THEN IDEBuffer_PrefCol = IDEBuffer_CurCol
    IDEBuffer_CurCol = _CLAMP(IDEBuffer_PrefCol, 1, LEN(IDEBuffer_Lines(IDEBuffer_CurLine)) + 1)
    IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
        IDEDocs(IDEDoc_Active).curLine = IDEBuffer_CurLine
        IDEDocs(IDEDoc_Active).curCol = IDEBuffer_CurCol
        IDEDocs(IDEDoc_Active).prefCol = IDEBuffer_PrefCol
    END IF
END SUB

SUB IDEBuffer_MoveHome
    IDEBuffer_DetachedScroll = _FALSE
    IDEBuffer_CurCol = 1
    IDEBuffer_PrefCol = IDEBuffer_CurCol
    IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
        IDEDocs(IDEDoc_Active).curCol = 1
        IDEDocs(IDEDoc_Active).prefCol = 1
    END IF
END SUB

SUB IDEBuffer_MoveEnd
    IDEBuffer_DetachedScroll = _FALSE
    IDEBuffer_CurCol = LEN(IDEBuffer_Lines(IDEBuffer_CurLine)) + 1
    IDEBuffer_PrefCol = IDEBuffer_CurCol
    IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
        IDEDocs(IDEDoc_Active).curCol = IDEBuffer_CurCol
        IDEDocs(IDEDoc_Active).prefCol = IDEBuffer_CurCol
    END IF
END SUB

SUB IDEBuffer_PageUp (BYVAL pageSize AS LONG)
    IDEBuffer_DetachedScroll = _FALSE
    IDEBuffer_CurLine = IDEBuffer_CurLine - pageSize
    IF IDEBuffer_CurLine < 1 THEN IDEBuffer_CurLine = 1
    IDEBuffer_CurCol = _CLAMP(IDEBuffer_PrefCol, 1, LEN(IDEBuffer_Lines(IDEBuffer_CurLine)) + 1)
    IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
        IDEDocs(IDEDoc_Active).curLine = IDEBuffer_CurLine
        IDEDocs(IDEDoc_Active).curCol = IDEBuffer_CurCol
    END IF
END SUB

SUB IDEBuffer_PageDown (BYVAL pageSize AS LONG)
    IDEBuffer_DetachedScroll = _FALSE
    IDEBuffer_CurLine = IDEBuffer_CurLine + pageSize
    IF IDEBuffer_CurLine > IDEBuffer_LineCount THEN IDEBuffer_CurLine = IDEBuffer_LineCount
    IDEBuffer_CurCol = _CLAMP(IDEBuffer_PrefCol, 1, LEN(IDEBuffer_Lines(IDEBuffer_CurLine)) + 1)
    IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
        IDEDocs(IDEDoc_Active).curLine = IDEBuffer_CurLine
        IDEDocs(IDEDoc_Active).curCol = IDEBuffer_CurCol
    END IF
END SUB

FUNCTION __IDEBuffer_LeadingWhitespace$ (BYVAL lineText AS STRING)
    DIM i AS LONG

    FOR i = 1 TO LEN(lineText)
        IF MID$(lineText, i, 1) <> " " AND MID$(lineText, i, 1) <> CHR$(9) THEN
            __IDEBuffer_LeadingWhitespace = LEFT$(lineText, i - 1)
            EXIT FUNCTION
        END IF
    NEXT

    __IDEBuffer_LeadingWhitespace = lineText
END FUNCTION

FUNCTION __IDEBuffer_ShouldIndentAfter%% (BYVAL lineText AS STRING)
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

FUNCTION __IDEBuffer_ShouldDedentLine%% (BYVAL lineText AS STRING)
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

    IF IDEDoc_Active > 0 THEN IDEDoc_PushUndo IDEDoc_Active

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

    IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
        IDEDoc_SyncFromBuffer IDEDoc_Active
    END IF
END SUB

SUB IDEBuffer_InsertText (BYVAL text AS STRING)
    IDEBuffer_DetachedScroll = _FALSE
    DIM i AS LONG
    DIM lineText AS STRING
    DIM oneText AS STRING

    FOR i = 1 TO LEN(text)
        oneText = MID$(text, i, 1)
        IF oneText = CHR$(10) OR oneText = CHR$(13) THEN
            IDEBuffer_InsertLine
            IF i < LEN(text) AND oneText = CHR$(13) AND MID$(text, i + 1, 1) = CHR$(10) THEN
                i = i + 1
            END IF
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

    IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
        IDEDoc_SyncFromBuffer IDEDoc_Active
    END IF
END SUB

SUB IDEBuffer_LiveFormatLine (BYVAL lineNumber AS LONG)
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

    IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
        IDEDoc_SyncFromBuffer IDEDoc_Active
    END IF
END SUB

SUB IDEBuffer_Backspace
    IDEBuffer_DetachedScroll = _FALSE
    DIM mergeCol AS LONG
    DIM i AS LONG

    IF IDEDoc_Active > 0 _ANDALSO IDEDoc_HasSelection(IDEDoc_Active) THEN
        IDEDoc_PushUndo IDEDoc_Active
        IDEDoc_DeleteSelection IDEDoc_Active
        EXIT SUB
    END IF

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

    IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
        IDEDoc_SyncFromBuffer IDEDoc_Active
    END IF
END SUB

SUB IDEBuffer_DeleteChar
    IDEBuffer_DetachedScroll = _FALSE
    DIM i AS LONG

    IF IDEDoc_Active > 0 _ANDALSO IDEDoc_HasSelection(IDEDoc_Active) THEN
        IDEDoc_PushUndo IDEDoc_Active
        IDEDoc_DeleteSelection IDEDoc_Active
        EXIT SUB
    END IF

    IF IDEBuffer_CurCol <= LEN(IDEBuffer_Lines(IDEBuffer_CurLine)) THEN
        IDEBuffer_Lines(IDEBuffer_CurLine) = LEFT$(IDEBuffer_Lines(IDEBuffer_CurLine), IDEBuffer_CurCol - 1) + MID$(IDEBuffer_Lines(IDEBuffer_CurLine), IDEBuffer_CurCol + 1)
        IDEBuffer_Dirty = _TRUE
        IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
            IDEDoc_SyncFromBuffer IDEDoc_Active
        END IF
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
        IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
            IDEDoc_SyncFromBuffer IDEDoc_Active
        END IF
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

SUB IDEBuffer_GotoLine (BYVAL targetLine AS LONG)
    IDEBuffer_DetachedScroll = _FALSE
    IDEBuffer_CurLine = _CLAMP(targetLine, 1, IDEBuffer_LineCount)
    IDEBuffer_CurCol = _CLAMP(IDEBuffer_PrefCol, 1, LEN(IDEBuffer_Lines(IDEBuffer_CurLine)) + 1)
    IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
        IDEDocs(IDEDoc_Active).curLine = IDEBuffer_CurLine
        IDEDocs(IDEDoc_Active).curCol = IDEBuffer_CurCol
    END IF
END SUB

SUB IDEBuffer_DupLine
    IDEBuffer_DetachedScroll = _FALSE
    DIM lineText AS STRING
    DIM curLine AS LONG

    IF IDEDoc_Active > 0 THEN IDEDoc_PushUndo IDEDoc_Active

    curLine = IDEBuffer_CurLine
    lineText = IDEBuffer_Lines(curLine)
    IDEBuffer_CurCol = LEN(lineText) + 1
    IDEBuffer_InsertLine
    IDEBuffer_Lines(IDEBuffer_CurLine) = lineText
    IDEBuffer_CurCol = LEN(lineText) + 1
    IDEBuffer_Dirty = _TRUE
    IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
        IDEDoc_SyncFromBuffer IDEDoc_Active
    END IF
    IDEState_RequestDraw
END SUB

SUB IDEBuffer_ToggleComment
    IDEBuffer_DetachedScroll = _FALSE
    DIM lineText AS STRING

    IF IDEDoc_Active > 0 THEN IDEDoc_PushUndo IDEDoc_Active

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
    IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
        IDEDoc_SyncFromBuffer IDEDoc_Active
    END IF
    IDEState_RequestDraw
END SUB

SUB IDEBuffer_IndentLine (BYVAL increase AS _BYTE)
    IDEBuffer_DetachedScroll = _FALSE
    DIM lineText AS STRING
    DIM spaces AS STRING

    IF IDEDoc_Active > 0 THEN IDEDoc_PushUndo IDEDoc_Active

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
    IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
        IDEDoc_SyncFromBuffer IDEDoc_Active
    END IF
    IDEState_RequestDraw
END SUB

SUB IDEBuffer_InsertProcStub (BYVAL procName AS STRING, BYVAL isFunction AS _BYTE)
    IDEBuffer_DetachedScroll = _FALSE
    IF IDEDoc_Active > 0 THEN IDEDoc_PushUndo IDEDoc_Active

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
    IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
        IDEDoc_SyncFromBuffer IDEDoc_Active
    END IF
    IDEState_RequestDraw
END SUB
