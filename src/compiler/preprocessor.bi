$INCLUDEONCE

'$INCLUDE:'logger.bi'
'$INCLUDE:'version.bi'

TYPE Preprocessor_Line
    content AS STRING
    fileName AS STRING
    lineNumber AS LONG
END TYPE

TYPE Preprocessor_Define
    name AS STRING
    value AS STRING
END TYPE

TYPE Preprocessor_StackEntry
    isSkipping AS _BYTE
    hasMetCondition AS _BYTE ' True if a block in this $IF-$ELSEIF-$ELSE chain has already been processed
END TYPE

REDIM SHARED Preprocessor_Lines(0 TO 0) AS Preprocessor_Line
DIM SHARED Preprocessor_LineCount AS LONG

REDIM SHARED __Preprocessor_Defines(0 TO 100) AS Preprocessor_Define
DIM SHARED __Preprocessor_DefineCount AS LONG

REDIM SHARED __Preprocessor_Stack(0 TO 100) AS Preprocessor_StackEntry
DIM SHARED __Preprocessor_StackPtr AS LONG

REDIM SHARED __Preprocessor_IncludeOnceFiles(0 TO 100) AS STRING
DIM SHARED __Preprocessor_IncludeOnceFileCount AS LONG
DIM SHARED __Preprocessor_ColorSet AS LONG
DIM SHARED __Preprocessor_OsText AS STRING
DIM SHARED __Preprocessor_IsWindows AS _BYTE
DIM SHARED __Preprocessor_IsLinux AS _BYTE
DIM SHARED __Preprocessor_IsMac AS _BYTE
DIM SHARED __Preprocessor_Is32Bit AS _BYTE
DIM SHARED __Preprocessor_IsArm AS _BYTE
DIM SHARED __Preprocessor_ConsoleMode AS LONG
DIM SHARED __Preprocessor_ScreenHide AS _BYTE
DIM SHARED __Preprocessor_Asserts AS _BYTE
DIM SHARED __Preprocessor_Debug AS _BYTE

FUNCTION __Preprocessor_GetLastPathSeparatorPos%% (filePath AS STRING)
    DIM i AS LONG
    FOR i = LEN(filePath) TO 1 STEP -1
        DIM ch AS STRING: ch = MID$(filePath, i, 1)
        IF ch = "/" _ORELSE ch = "\" THEN
            __Preprocessor_GetLastPathSeparatorPos = i
            EXIT FUNCTION
        END IF
    NEXT
END FUNCTION

FUNCTION __Preprocessor_GetParentDir$ (path AS STRING)
    DIM normalizedPath AS STRING: normalizedPath = path

    DO WHILE LEN(normalizedPath) > 0
        DIM tail AS STRING: tail = RIGHT$(normalizedPath, 1)
        IF tail = "/" _ORELSE tail = "\" THEN
            normalizedPath = LEFT$(normalizedPath, LEN(normalizedPath) - 1)
        ELSE
            EXIT DO
        END IF
    LOOP

    DIM i AS LONG
    FOR i = LEN(normalizedPath) TO 1 STEP -1
        DIM ch AS STRING: ch = MID$(normalizedPath, i, 1)
        IF ch = "/" _ORELSE ch = "\" THEN
            __Preprocessor_GetParentDir = LEFT$(normalizedPath, i)
            EXIT FUNCTION
        END IF
    NEXT
END FUNCTION

FUNCTION __Preprocessor_NormalizePathCanonical$ (filePath AS STRING)
    ' Normalize a path to canonical form by resolving . and .. components
    ' Handles both / and \ separators, preserves drive letters on Windows
    
    IF LEN(filePath) = 0 THEN EXIT FUNCTION
    
    ' Normalize separators to forward slashes for processing
    DIM normalized AS STRING: normalized = filePath
    DIM i AS LONG
    FOR i = 1 TO LEN(normalized)
        IF MID$(normalized, i, 1) = "\" THEN
            MID$(normalized, i, 1) = "/"
        END IF
    NEXT
    
    ' Remove trailing slashes
    DO WHILE LEN(normalized) > 0 _ANDALSO RIGHT$(normalized, 1) = "/"
        normalized = LEFT$(normalized, LEN(normalized) - 1)
    LOOP
    
    ' Preserve root (/, C:/, etc.)
    DIM root AS STRING: root = ""
    IF LEFT$(normalized, 1) = "/" THEN
        root = "/"
        normalized = MID$(normalized, 2)
    ELSEIF LEN(normalized) >= 2 _ANDALSO MID$(normalized, 2, 1) = ":" THEN
        root = LEFT$(normalized, 2) + "/"
        normalized = MID$(normalized, 4)
    END IF
    
    ' Split by /, process components
    REDIM components(1 TO 500) AS STRING
    DIM compCount AS LONG: compCount = 0
    DIM currentPos AS LONG: currentPos = 1
    
    DO WHILE currentPos <= LEN(normalized)
        DIM slashPos AS LONG: slashPos = INSTR(currentPos, normalized, "/")
        DIM component AS STRING
        
        IF slashPos = 0 THEN
            component = MID$(normalized, currentPos)
            currentPos = LEN(normalized) + 1
        ELSE
            component = MID$(normalized, currentPos, slashPos - currentPos)
            currentPos = slashPos + 1
        END IF
        
        IF component = "" _ORELSE component = "." THEN
            ' Skip empty components and "."
        ELSEIF component = ".." THEN
            ' Pop previous component if not empty
            IF compCount > 0 THEN compCount = compCount - 1
        ELSE
            ' Add normal component
            compCount = compCount + 1
            IF compCount > UBOUND(components) THEN
                REDIM _PRESERVE components(1 TO UBOUND(components) + 100) AS STRING
            END IF
            components(compCount) = component
        END IF
    LOOP
    
    ' Rebuild path
    DIM result AS STRING: result = root
    FOR i = 1 TO compCount
        result = result + components(i)
        IF i < compCount THEN result = result + "/"
    NEXT
    
    __Preprocessor_NormalizePathCanonical = result
END FUNCTION

FUNCTION __Preprocessor_GetProjectRoot$ ()
    DIM candidate AS STRING: candidate = _CWD$
    IF LEN(candidate) = 0 THEN candidate = _STARTDIR$
    DIM i AS LONG

    FOR i = 1 TO 10
        DIM probeCandidate AS STRING: probeCandidate = candidate
        IF LEN(probeCandidate) > 0 THEN
            DIM tail AS STRING: tail = RIGHT$(probeCandidate, 1)
            IF tail <> "/" _ANDALSO tail <> "\" THEN probeCandidate = probeCandidate + "/"
        END IF

        IF _FILEEXISTS(probeCandidate + "lib/src/qbx64.hpp") _ANDALSO _DIREXISTS(probeCandidate + "lib/rtl") _ANDALSO _DIREXISTS(probeCandidate + "inc") THEN
            __Preprocessor_GetProjectRoot = probeCandidate
            EXIT FUNCTION
        END IF

        DIM parentDir AS STRING: parentDir = __Preprocessor_GetParentDir(candidate)
        IF LEN(parentDir) = 0 _ORELSE parentDir = candidate THEN EXIT FOR
        candidate = parentDir
    NEXT

    __Preprocessor_GetProjectRoot = _CWD$
    IF LEN(__Preprocessor_GetProjectRoot) = 0 THEN __Preprocessor_GetProjectRoot = _STARTDIR$
    IF LEN(__Preprocessor_GetProjectRoot) > 0 THEN
        DIM finalTail AS STRING: finalTail = RIGHT$(__Preprocessor_GetProjectRoot, 1)
        IF finalTail <> "/" _ANDALSO finalTail <> "\" THEN __Preprocessor_GetProjectRoot = __Preprocessor_GetProjectRoot + "/"
    END IF
END FUNCTION

FUNCTION __Preprocessor_ResolveIncludePath$ (includeFile AS STRING, includingFile AS STRING)
    IF LEN(includeFile) = 0 THEN EXIT FUNCTION

    DIM firstChar AS STRING: firstChar = LEFT$(includeFile, 1)
    IF firstChar = "/" _ORELSE firstChar = "\" THEN
        __Preprocessor_ResolveIncludePath = includeFile
        EXIT FUNCTION
    END IF

    IF LEN(includeFile) >= 2 THEN
        DIM driveSep AS STRING: driveSep = MID$(includeFile, 2, 1)
        IF driveSep = ":" THEN
            __Preprocessor_ResolveIncludePath = includeFile
            EXIT FUNCTION
        END IF
    END IF

    DIM lastSep AS LONG: lastSep = __Preprocessor_GetLastPathSeparatorPos(includingFile)
    IF lastSep > 0 THEN
        DIM baseDir AS STRING: baseDir = LEFT$(includingFile, lastSep)
        DIM candidate AS STRING: candidate = baseDir + includeFile
        IF _FILEEXISTS(candidate) THEN
            __Preprocessor_ResolveIncludePath = candidate
            EXIT FUNCTION
        END IF
    END IF

    IF _FILEEXISTS(includeFile) THEN
        __Preprocessor_ResolveIncludePath = includeFile
        EXIT FUNCTION
    END IF

    DIM includeForRoot AS STRING: includeForRoot = includeFile
    IF LEN(includeForRoot) >= 2 THEN
        DIM leadTwo AS STRING: leadTwo = LEFT$(includeForRoot, 2)
        IF leadTwo = "./" _ORELSE leadTwo = ".\" THEN includeForRoot = MID$(includeForRoot, 3)
    END IF

    DIM projectRoot AS STRING: projectRoot = __Preprocessor_GetProjectRoot
    IF _FILEEXISTS(projectRoot + includeForRoot) THEN
        __Preprocessor_ResolveIncludePath = projectRoot + includeForRoot
        EXIT FUNCTION
    END IF

    ' Fallback: search from _STARTDIR$ and its parents for compiler-relative include paths.
    DIM searchDir AS STRING: searchDir = _CWD$
    IF LEN(searchDir) = 0 THEN searchDir = _STARTDIR$
    DIM i AS LONG
    FOR i = 1 TO 10
        DIM probeDir AS STRING: probeDir = searchDir
        IF LEN(probeDir) > 0 THEN
            DIM probeTail AS STRING: probeTail = RIGHT$(probeDir, 1)
            IF probeTail <> "/" _ANDALSO probeTail <> "\" THEN probeDir = probeDir + "/"
        END IF

        DIM probePath AS STRING: probePath = probeDir + includeForRoot
        IF _FILEEXISTS(probePath) THEN
            __Preprocessor_ResolveIncludePath = probePath
            EXIT FUNCTION
        END IF

        DIM parentDir AS STRING: parentDir = __Preprocessor_GetParentDir(searchDir)
        IF LEN(parentDir) = 0 _ORELSE parentDir = searchDir THEN EXIT FOR
        searchDir = parentDir
    NEXT

    __Preprocessor_ResolveIncludePath = includeFile
END FUNCTION

FUNCTION __Preprocessor_HasOsTag%% (osTag AS STRING)
    __Preprocessor_HasOsTag = (INSTR(__Preprocessor_OsText, "[" + UCASE$(osTag) + "]") > 0)
END FUNCTION

SUB __Preprocessor_DetectPlatform
    __Preprocessor_OsText = UCASE$(_OS$)
    __Preprocessor_IsWindows = __Preprocessor_HasOsTag("WINDOWS")
    __Preprocessor_IsLinux = __Preprocessor_HasOsTag("LINUX")
    __Preprocessor_IsMac = __Preprocessor_HasOsTag("MACOSX")
    __Preprocessor_Is32Bit = __Preprocessor_HasOsTag("32BIT")
    __Preprocessor_IsArm = __Preprocessor_HasOsTag("ARM")
END SUB

SUB __Preprocessor_SetConsoleMode (mode AS LONG)
    IF mode > __Preprocessor_ConsoleMode THEN
        __Preprocessor_ConsoleMode = mode
    END IF

    __Preprocessor_SetDefine "_CONSOLE_", _TOSTR$(__Preprocessor_ConsoleMode)
END SUB

SUB __Preprocessor_SetScreenHideState (enabled AS _BYTE)
    __Preprocessor_ScreenHide = enabled
END SUB

SUB __Preprocessor_SetAssertsState (enabled AS _BYTE)
    __Preprocessor_Asserts = enabled
    __Preprocessor_SetDefine "_ASSERTS_", _IIF(enabled, "-1", "0")
END SUB

SUB Preprocessor_SetSocketsState (enabled AS _BYTE)
    __Preprocessor_SetDefine "_SOCKETS_", _IIF(enabled, "-1", "0")
END SUB

SUB __Preprocessor_SetDebugState (enabled AS _BYTE)
    __Preprocessor_Debug = enabled
    __Preprocessor_SetDefine "_DEBUG_", _IIF(enabled, "-1", "0")
END SUB

SUB Preprocessor_Reset
    Preprocessor_LineCount = 0
    REDIM Preprocessor_Lines(0 TO 1000) AS Preprocessor_Line
    __Preprocessor_DefineCount = 0
    REDIM __Preprocessor_Defines(0 TO 100) AS Preprocessor_Define
    __Preprocessor_StackPtr = 0
    __Preprocessor_Stack(0).isSkipping = _FALSE
    __Preprocessor_Stack(0).hasMetCondition = _TRUE
    __Preprocessor_IncludeOnceFileCount = 0
    REDIM __Preprocessor_IncludeOnceFiles(0 TO 100) AS STRING
    __Preprocessor_ColorSet = 0
    __Preprocessor_ConsoleMode = 0
    __Preprocessor_ScreenHide = _FALSE
    __Preprocessor_Asserts = _FALSE
    __Preprocessor_Debug = _FALSE

    ' Set default defines
    __Preprocessor_SetDefine "VERSION", Version_GetValue
    __Preprocessor_SetDefine "_QB64PE_", "-1"
    __Preprocessor_DetectPlatform
    __Preprocessor_SetConsoleMode 0
    __Preprocessor_SetAssertsState _FALSE
    __Preprocessor_SetDebugState _FALSE
    Preprocessor_SetSocketsState _FALSE

    __Preprocessor_SetDefine "WINDOWS", _IIF(__Preprocessor_IsWindows, "-1", "0")
    __Preprocessor_SetDefine "WIN", _IIF(__Preprocessor_IsWindows, "-1", "0")
    __Preprocessor_SetDefine "LINUX", _IIF(__Preprocessor_IsLinux, "-1", "0")
    __Preprocessor_SetDefine "MAC", _IIF(__Preprocessor_IsMac, "-1", "0")
    __Preprocessor_SetDefine "MACOSX", _IIF(__Preprocessor_IsMac, "-1", "0")
    __Preprocessor_SetDefine "32BIT", _IIF(__Preprocessor_Is32Bit, "-1", "0")
    __Preprocessor_SetDefine "64BIT", _IIF(__Preprocessor_Is32Bit, "0", "-1")
    __Preprocessor_SetDefine "_ARM_", _IIF(__Preprocessor_IsArm, "-1", "0")
END SUB

SUB __Preprocessor_RegisterIncludeOnce (normFileName AS STRING)
    IF LEN(normFileName) = 0 THEN EXIT SUB

    DIM i AS LONG
    FOR i = 1 TO __Preprocessor_IncludeOnceFileCount
        IF __Preprocessor_IncludeOnceFiles(i) = normFileName THEN EXIT SUB
    NEXT

    __Preprocessor_IncludeOnceFileCount = __Preprocessor_IncludeOnceFileCount + 1
    IF __Preprocessor_IncludeOnceFileCount > UBOUND(__Preprocessor_IncludeOnceFiles) THEN
        REDIM _PRESERVE __Preprocessor_IncludeOnceFiles(0 TO UBOUND(__Preprocessor_IncludeOnceFiles) + 100) AS STRING
    END IF

    __Preprocessor_IncludeOnceFiles(__Preprocessor_IncludeOnceFileCount) = normFileName
END SUB

FUNCTION __Preprocessor_PathEndsWith%% (fileName AS STRING, leafName AS STRING)
    DIM fileUpper AS STRING: fileUpper = UCASE$(fileName)
    DIM leafUpper AS STRING: leafUpper = UCASE$(leafName)

    IF LEN(fileUpper) >= LEN(leafUpper) THEN
        IF RIGHT$(fileUpper, LEN(leafUpper)) = leafUpper THEN
            __Preprocessor_PathEndsWith = _TRUE
            EXIT FUNCTION
        END IF
    END IF

    __Preprocessor_PathEndsWith = _FALSE
END FUNCTION

FUNCTION __Preprocessor_GetMetaContent$ (lineContent AS STRING)
    DIM trimmedLine AS STRING: trimmedLine = _TRIM$(lineContent)
    DIM upperLine AS STRING: upperLine = UCASE$(trimmedLine)

    IF LEFT$(trimmedLine, 1) = "$" THEN
        __Preprocessor_GetMetaContent = _TRIM$(MID$(trimmedLine, 2))
    ELSEIF LEFT$(upperLine, 3) = "REM" THEN
        DIM remRest AS STRING: remRest = _TRIM$(MID$(trimmedLine, 4))
        IF LEFT$(remRest, 1) = "$" THEN
            __Preprocessor_GetMetaContent = _TRIM$(MID$(remRest, 2))
        END IF
    ELSEIF LEFT$(trimmedLine, 1) = _CHR_APOSTROPHE THEN
        DIM commentRest AS STRING: commentRest = _TRIM$(MID$(trimmedLine, 2))
        IF LEFT$(commentRest, 1) = "$" THEN
            __Preprocessor_GetMetaContent = _TRIM$(MID$(commentRest, 2))
        END IF
    END IF
END FUNCTION

SUB __Preprocessor_AppendLine (fileName AS STRING, lineNumber AS LONG, lineContent AS STRING)
    Preprocessor_LineCount = Preprocessor_LineCount + 1
    IF Preprocessor_LineCount > UBOUND(Preprocessor_Lines) THEN
        REDIM _PRESERVE Preprocessor_Lines(0 TO UBOUND(Preprocessor_Lines) + 1000) AS Preprocessor_Line
    END IF
    Preprocessor_Lines(Preprocessor_LineCount).content = lineContent
    Preprocessor_Lines(Preprocessor_LineCount).fileName = fileName
    Preprocessor_Lines(Preprocessor_LineCount).lineNumber = lineNumber
END SUB

FUNCTION __Preprocessor_GetIndent$ (lineContent AS STRING)
    DIM i AS LONG
    FOR i = 1 TO LEN(lineContent)
        DIM c AS STRING: c = MID$(lineContent, i, 1)
        IF c <> _CHR_SPACE _ANDALSO c <> _CHR_HT THEN EXIT FOR
    NEXT

    __Preprocessor_GetIndent = LEFT$(lineContent, i - 1)
END FUNCTION

FUNCTION __Preprocessor_StripComment$ (lineContent AS STRING)
    DIM inString AS _BYTE: inString = _FALSE
    DIM i AS LONG
    FOR i = 1 TO LEN(lineContent)
        DIM c AS STRING: c = MID$(lineContent, i, 1)
        IF c = _CHR_QUOTE THEN
            inString = NOT inString
        ELSEIF c = _CHR_APOSTROPHE _ANDALSO NOT inString THEN
            __Preprocessor_StripComment = LEFT$(lineContent, i - 1)
            EXIT FUNCTION
        END IF
    NEXT

    __Preprocessor_StripComment = lineContent
END FUNCTION

FUNCTION __Preprocessor_GetContinuationBase$ (lineContent AS STRING)
    DIM codePart AS STRING: codePart = __Preprocessor_StripComment(lineContent)
    DIM lastCodePos AS LONG: lastCodePos = LEN(codePart)

    WHILE lastCodePos > 0
        DIM c AS STRING: c = MID$(codePart, lastCodePos, 1)
        IF c <> _CHR_SPACE _ANDALSO c <> _CHR_HT THEN EXIT WHILE
        lastCodePos = lastCodePos - 1
    WEND

    IF lastCodePos > 1 THEN
        IF MID$(codePart, lastCodePos, 1) = "_" THEN
            DIM prevChar AS STRING: prevChar = MID$(codePart, lastCodePos - 1, 1)
            IF prevChar = _CHR_SPACE _ORELSE prevChar = _CHR_HT THEN
                __Preprocessor_GetContinuationBase = RTRIM$(LEFT$(codePart, lastCodePos - 1))
            END IF
        END IF
    END IF
END FUNCTION

FUNCTION __Preprocessor_ReplaceIkw$ (lineContent AS STRING)
    DIM result AS STRING: result = lineContent
    DIM matchPos AS LONG: matchPos = INSTR(UCASE$(result), "_IKW_")
    WHILE matchPos > 0
        result = LEFT$(result, matchPos - 1) + "_" + MID$(result, matchPos + 5)
        matchPos = INSTR(UCASE$(result), "_IKW_")
    WEND
    __Preprocessor_ReplaceIkw = result
END FUNCTION

SUB __Preprocessor_EmitColonStatements (fileName AS STRING, lineNumber AS LONG, indent AS STRING, statementText AS STRING)
    DIM inString AS _BYTE: inString = _FALSE
    DIM currentStatement AS STRING
    DIM i AS LONG

    FOR i = 1 TO LEN(statementText)
        DIM c AS STRING: c = MID$(statementText, i, 1)
        IF c = _CHR_QUOTE THEN
            inString = NOT inString
        END IF

        IF c = _CHR_COLON _ANDALSO NOT inString THEN
            currentStatement = _TRIM$(currentStatement)
            IF LEN(currentStatement) > 0 THEN
                __Preprocessor_AppendLine fileName, lineNumber, indent + currentStatement
            END IF
            currentStatement = ""
        ELSE
            currentStatement = currentStatement + c
        END IF
    NEXT

    currentStatement = _TRIM$(currentStatement)
    IF LEN(currentStatement) > 0 THEN
        __Preprocessor_AppendLine fileName, lineNumber, indent + currentStatement
    END IF
END SUB

SUB __Preprocessor_AddRegularLine (fileName AS STRING, lineNumber AS LONG, lineContent AS STRING)
    IF __Preprocessor_PathEndsWith(fileName, "afterlastline.bm") THEN
        DIM codePart AS STRING: codePart = __Preprocessor_StripComment(lineContent)
        codePart = __Preprocessor_ReplaceIkw(codePart)
        DIM ffPos AS LONG: ffPos = INSTR(UCASE$(codePart), "&HFF~%%")
        WHILE ffPos > 0
            codePart = LEFT$(codePart, ffPos - 1) + "255~%%" + MID$(codePart, ffPos + 7)
            ffPos = INSTR(UCASE$(codePart), "&HFF~%%")
        WEND
        DIM maskPos AS LONG: maskPos = INSTR(UCASE$(codePart), " AND 255~%%")
        WHILE maskPos > 0
            codePart = LEFT$(codePart, maskPos - 1) + MID$(codePart, maskPos + 11)
            maskPos = INSTR(UCASE$(codePart), " AND 255~%%")
        WEND

        IF LEN(_TRIM$(codePart)) = 0 THEN EXIT SUB

        DIM indent AS STRING: indent = __Preprocessor_GetIndent(codePart)
        DIM trimmedLine AS STRING: trimmedLine = _TRIM$(codePart)
        DIM upperTrimmed AS STRING: upperTrimmed = UCASE$(trimmedLine)

        IF LEFT$(upperTrimmed, 4) = "DIM " _ANDALSO INSTR(trimmedLine, ",") > 0 THEN
            DIM dimItems AS STRING: dimItems = MID$(trimmedLine, 5)
            DIM currentItem AS STRING
            DIM j AS LONG

            FOR j = 1 TO LEN(dimItems)
                DIM dimChar AS STRING: dimChar = MID$(dimItems, j, 1)
                IF dimChar = "," THEN
                    currentItem = _TRIM$(currentItem)
                    IF LEN(currentItem) > 0 THEN
                        __Preprocessor_AppendLine fileName, lineNumber, indent + "DIM " + currentItem
                    END IF
                    currentItem = ""
                ELSE
                    currentItem = currentItem + dimChar
                END IF
            NEXT

            currentItem = _TRIM$(currentItem)
            IF LEN(currentItem) > 0 THEN
                __Preprocessor_AppendLine fileName, lineNumber, indent + "DIM " + currentItem
            END IF
            EXIT SUB
        END IF

        IF LEFT$(upperTrimmed, 3) = "IF " THEN
            DIM thenPos AS LONG: thenPos = INSTR(upperTrimmed, " THEN ")
            IF thenPos > 0 THEN
                DIM inlineBody AS STRING: inlineBody = _TRIM$(MID$(trimmedLine, thenPos + 6))
                IF LEN(inlineBody) > 0 THEN
                    __Preprocessor_AppendLine fileName, lineNumber, indent + _TRIM$(LEFT$(trimmedLine, thenPos + 4))
                    __Preprocessor_EmitColonStatements fileName, lineNumber, indent + "    ", inlineBody
                    __Preprocessor_AppendLine fileName, lineNumber, indent + "END IF"
                    EXIT SUB
                END IF
            END IF
        END IF

        __Preprocessor_EmitColonStatements fileName, lineNumber, indent, trimmedLine
        EXIT SUB
    END IF

    __Preprocessor_AppendLine fileName, lineNumber, lineContent
END SUB

FUNCTION __Preprocessor_ReadNextLineFromText$ (textBuffer AS STRING, cursorPos AS LONG)
    DIM textLength AS LONG
    DIM lineStart AS LONG
    DIM c AS LONG

    textLength = LEN(textBuffer)
    IF cursorPos < 1 THEN cursorPos = 1
    IF cursorPos > textLength THEN EXIT FUNCTION

    lineStart = cursorPos
    WHILE cursorPos <= textLength
        c = ASC(textBuffer, cursorPos)
        IF c = 10 _ORELSE c = 13 THEN EXIT WHILE
        cursorPos = cursorPos + 1
    WEND

    __Preprocessor_ReadNextLineFromText = MID$(textBuffer, lineStart, cursorPos - lineStart)

    IF cursorPos <= textLength THEN
        c = ASC(textBuffer, cursorPos)
        cursorPos = cursorPos + 1
        IF c = 13 _ANDALSO cursorPos <= textLength THEN
            IF ASC(textBuffer, cursorPos) = 10 THEN cursorPos = cursorPos + 1
        END IF
    END IF
END FUNCTION

SUB __Preprocessor_ProcessResolvedText (resolvedFileName AS STRING, sourceText AS STRING, normFileName AS STRING)
    DIM currentLineNumber AS LONG
    DIM textCursor AS LONG
    DIM textLength AS LONG

    textCursor = 1
    textLength = LEN(sourceText)

    WHILE textCursor <= textLength
        DIM lineContent AS STRING
        DIM logicalLineNumber AS LONG
        DIM continuationBase AS STRING

        lineContent = __Preprocessor_ReadNextLineFromText(sourceText, textCursor)
        currentLineNumber = currentLineNumber + 1
        logicalLineNumber = currentLineNumber
        continuationBase = __Preprocessor_GetContinuationBase(lineContent)

        IF LEN(continuationBase) > 0 THEN
            lineContent = continuationBase
            WHILE LEN(continuationBase) > 0 _ANDALSO textCursor <= textLength
                DIM continuedLine AS STRING
                continuedLine = __Preprocessor_ReadNextLineFromText(sourceText, textCursor)
                currentLineNumber = currentLineNumber + 1
                continuationBase = __Preprocessor_GetContinuationBase(continuedLine)
                IF LEN(continuationBase) > 0 THEN
                    lineContent = lineContent + _CHR_SPACE + LTRIM$(continuationBase)
                ELSE
                    lineContent = lineContent + _CHR_SPACE + LTRIM$(continuedLine)
                END IF
            WEND
        END IF

        DIM metaContent AS STRING: metaContent = __Preprocessor_GetMetaContent(lineContent)

        IF LEN(metaContent) > 0 THEN
            ' Process metacommand
            ' Remove any spaces after $
            ' We need a case-insensitive version for command matching, but case-sensitive for content
            DIM metaContentUpper AS STRING: metaContentUpper = UCASE$(metaContent)

            IF LEFT$(metaContentUpper, 4) = "LET " THEN
                IF NOT __Preprocessor_Stack(__Preprocessor_StackPtr).isSkipping THEN
                    DIM letRest AS STRING: letRest = _TRIM$(MID$(metaContent, 5))
                    DIM eqPos AS LONG: eqPos = INSTR(letRest, "=")
                    IF eqPos > 0 THEN
                        DIM vName AS STRING: vName = _TRIM$(LEFT$(letRest, eqPos - 1))
                        DIM vVal AS STRING: vVal = _TRIM$(MID$(letRest, eqPos + 1))
                        __Preprocessor_SetDefine vName, vVal
                    END IF
                END IF
            ELSEIF LEFT$(metaContentUpper, 3) = "IF " THEN
                __Preprocessor_StackPtr = __Preprocessor_StackPtr + 1
                IF __Preprocessor_StackPtr > UBOUND(__Preprocessor_Stack) THEN
                    REDIM _PRESERVE __Preprocessor_Stack(0 TO UBOUND(__Preprocessor_Stack) + 100) AS Preprocessor_StackEntry
                END IF

                IF __Preprocessor_Stack(__Preprocessor_StackPtr - 1).isSkipping THEN
                    __Preprocessor_Stack(__Preprocessor_StackPtr).isSkipping = _TRUE
                    __Preprocessor_Stack(__Preprocessor_StackPtr).hasMetCondition = _TRUE ' Don't care
                ELSE
                    DIM ifCond AS STRING: ifCond = _TRIM$(MID$(metaContent, 4))
                    ' Remove " THEN" if present (case insensitive)
                    IF UCASE$(RIGHT$(ifCond, 5)) = " THEN" THEN ifCond = LEFT$(ifCond, LEN(ifCond) - 5)

                    IF __Preprocessor_EvaluateCondition(ifCond) THEN
                        __Preprocessor_Stack(__Preprocessor_StackPtr).isSkipping = _FALSE
                        __Preprocessor_Stack(__Preprocessor_StackPtr).hasMetCondition = _TRUE
                    ELSE
                        __Preprocessor_Stack(__Preprocessor_StackPtr).isSkipping = _TRUE
                        __Preprocessor_Stack(__Preprocessor_StackPtr).hasMetCondition = _FALSE
                    END IF
                END IF
            ELSEIF LEFT$(metaContentUpper, 7) = "ELSEIF " THEN
                IF NOT __Preprocessor_Stack(__Preprocessor_StackPtr - 1).isSkipping THEN
                    IF __Preprocessor_Stack(__Preprocessor_StackPtr).hasMetCondition THEN
                        __Preprocessor_Stack(__Preprocessor_StackPtr).isSkipping = _TRUE
                    ELSE
                        DIM elseifCond AS STRING: elseifCond = _TRIM$(MID$(metaContent, 8))
                        ' Remove " THEN" if present (case insensitive)
                        IF UCASE$(RIGHT$(elseifCond, 5)) = " THEN" THEN elseifCond = LEFT$(elseifCond, LEN(elseifCond) - 5)

                        IF __Preprocessor_EvaluateCondition(elseifCond) THEN
                            __Preprocessor_Stack(__Preprocessor_StackPtr).isSkipping = _FALSE
                            __Preprocessor_Stack(__Preprocessor_StackPtr).hasMetCondition = _TRUE
                        END IF
                    END IF
                END IF
            ELSEIF metaContentUpper = "ELSE" THEN
                IF NOT __Preprocessor_Stack(__Preprocessor_StackPtr - 1).isSkipping THEN
                    IF __Preprocessor_Stack(__Preprocessor_StackPtr).hasMetCondition THEN
                        __Preprocessor_Stack(__Preprocessor_StackPtr).isSkipping = _TRUE
                    ELSE
                        __Preprocessor_Stack(__Preprocessor_StackPtr).isSkipping = _FALSE
                        __Preprocessor_Stack(__Preprocessor_StackPtr).hasMetCondition = _TRUE
                    END IF
                END IF
            ELSEIF metaContentUpper = "END IF" OR metaContentUpper = "ENDIF" THEN
                IF __Preprocessor_StackPtr > 0 THEN
                    __Preprocessor_StackPtr = __Preprocessor_StackPtr - 1
                ELSE
                    Logger_Error "Mismatched $END IF in " + resolvedFileName + " at line" + STR$(currentLineNumber)
                END IF
            ELSEIF metaContentUpper = "COLOR:0" THEN
                IF NOT __Preprocessor_Stack(__Preprocessor_StackPtr).isSkipping THEN
                    IF __Preprocessor_ColorSet = 2 THEN
                        Logger_Error "$COLOR:32 already set, cannot use both color sets together"
                        Compiler_RequestAbort "$COLOR:32 already set, cannot use both color sets together"
                        EXIT SUB
                    END IF
                    __Preprocessor_ColorSet = 1
                END IF
            ELSEIF metaContentUpper = "COLOR:32" THEN
                IF NOT __Preprocessor_Stack(__Preprocessor_StackPtr).isSkipping THEN
                    IF __Preprocessor_ColorSet = 1 THEN
                        Logger_Error "$COLOR:0 already set, cannot use both color sets together"
                        Compiler_RequestAbort "$COLOR:0 already set, cannot use both color sets together"
                        EXIT SUB
                    END IF
                    __Preprocessor_ColorSet = 2
                END IF
            ELSEIF metaContentUpper = "CONSOLE" THEN
                IF NOT __Preprocessor_Stack(__Preprocessor_StackPtr).isSkipping THEN
                    __Preprocessor_SetConsoleMode 1
                END IF
            ELSEIF metaContentUpper = "CONSOLE:ONLY" THEN
                IF NOT __Preprocessor_Stack(__Preprocessor_StackPtr).isSkipping THEN
                    __Preprocessor_SetConsoleMode 2
                END IF
            ELSEIF metaContentUpper = "SCREENHIDE" THEN
                IF NOT __Preprocessor_Stack(__Preprocessor_StackPtr).isSkipping THEN
                    __Preprocessor_SetScreenHideState _TRUE
                END IF
            ELSEIF metaContentUpper = "SCREENSHOW" THEN
                IF NOT __Preprocessor_Stack(__Preprocessor_StackPtr).isSkipping THEN
                    __Preprocessor_SetScreenHideState _FALSE
                END IF
            ELSEIF metaContentUpper = "ASSERTS" THEN
                IF NOT __Preprocessor_Stack(__Preprocessor_StackPtr).isSkipping THEN
                    __Preprocessor_SetAssertsState _TRUE
                END IF
            ELSEIF metaContentUpper = "ASSERTS:CONSOLE" THEN
                IF NOT __Preprocessor_Stack(__Preprocessor_StackPtr).isSkipping THEN
                    __Preprocessor_SetAssertsState _TRUE
                    __Preprocessor_SetConsoleMode 1
                END IF
            ELSEIF metaContentUpper = "DEBUG" THEN
                IF NOT __Preprocessor_Stack(__Preprocessor_StackPtr).isSkipping THEN
                    __Preprocessor_SetDebugState _TRUE
                END IF
            ELSEIF LEFT$(metaContentUpper, 7) = "INCLUDE" AND MID$(metaContentUpper, 8, 4) <> "ONCE" THEN
                IF NOT __Preprocessor_Stack(__Preprocessor_StackPtr).isSkipping THEN
                    ' Find the start of the filename (after : or space)
                    DIM startPos AS LONG: startPos = 8
                    WHILE startPos <= LEN(metaContent)
                        DIM includeChar AS STRING: includeChar = MID$(metaContent, startPos, 1)
                        IF includeChar = _CHR_COLON OR includeChar = _CHR_SPACE OR includeChar = _CHR_HT THEN
                            startPos = startPos + 1
                        ELSE
                            EXIT WHILE
                        END IF
                    WEND

                    DIM includeFile AS STRING: includeFile = _TRIM$(MID$(metaContent, startPos))
                    ' Handle both 'file' and "file"
                    IF (LEFT$(includeFile, 1) = _CHR_APOSTROPHE AND RIGHT$(includeFile, 1) = _CHR_APOSTROPHE) OR (LEFT$(includeFile, 1) = _CHR_QUOTE AND RIGHT$(includeFile, 1) = _CHR_QUOTE) THEN
                        includeFile = MID$(includeFile, 2, LEN(includeFile) - 2)
                    END IF

                    DIM resolvedInclude AS STRING: resolvedInclude = __Preprocessor_ResolveIncludePath(includeFile, resolvedFileName)
                    IF _FILEEXISTS(resolvedInclude) THEN
                        Preprocessor_Process resolvedInclude
                    ELSE
                        Logger_Warning "Could not find include file: " + includeFile
                    END IF
                END IF
            ELSEIF metaContentUpper = "INCLUDEONCE" THEN
                IF NOT __Preprocessor_Stack(__Preprocessor_StackPtr).isSkipping THEN
                    __Preprocessor_RegisterIncludeOnce normFileName
                END IF
            END IF
        ELSE
            ' Regular line
            IF NOT __Preprocessor_Stack(__Preprocessor_StackPtr).isSkipping THEN
                __Preprocessor_AddRegularLine resolvedFileName, logicalLineNumber, lineContent
            END IF
        END IF
    WEND
END SUB

SUB Preprocessor_ProcessProgram (sourceFile AS STRING, colorSet AS LONG)
    IF NOT __Preprocessor_PathEndsWith(sourceFile, "constants.bi") THEN
        Preprocessor_Process "inc/internal/constants.bi"

        IF colorSet = 1 THEN
            IF NOT __Preprocessor_PathEndsWith(sourceFile, "color0.bi") AND NOT __Preprocessor_PathEndsWith(sourceFile, "color32.bi") THEN
                Preprocessor_Process "inc/internal/color0.bi"
            END IF
        ELSEIF colorSet = 2 THEN
            IF NOT __Preprocessor_PathEndsWith(sourceFile, "color0.bi") AND NOT __Preprocessor_PathEndsWith(sourceFile, "color32.bi") THEN
                Preprocessor_Process "inc/internal/color32.bi"
            END IF
        END IF
    END IF

    Preprocessor_Process sourceFile
END SUB

SUB Preprocessor_ProcessProgramText (sourceText AS STRING, virtualFileName AS STRING, colorSet AS LONG)
    IF NOT __Preprocessor_PathEndsWith(virtualFileName, "constants.bi") THEN
        Preprocessor_Process "inc/internal/constants.bi"

        IF colorSet = 1 THEN
            IF NOT __Preprocessor_PathEndsWith(virtualFileName, "color0.bi") AND NOT __Preprocessor_PathEndsWith(virtualFileName, "color32.bi") THEN
                Preprocessor_Process "inc/internal/color0.bi"
            END IF
        ELSEIF colorSet = 2 THEN
            IF NOT __Preprocessor_PathEndsWith(virtualFileName, "color0.bi") AND NOT __Preprocessor_PathEndsWith(virtualFileName, "color32.bi") THEN
                Preprocessor_Process "inc/internal/color32.bi"
            END IF
        END IF
    END IF

    Preprocessor_ProcessText sourceText, virtualFileName
END SUB

FUNCTION __Preprocessor_GetDefineValue$ (defName AS STRING)
    DIM i AS LONG
    DIM nameUpper AS STRING: nameUpper = UCASE$(defName)
    FOR i = 1 TO __Preprocessor_DefineCount
        IF UCASE$(__Preprocessor_Defines(i).name) = nameUpper THEN
            __Preprocessor_GetDefineValue = __Preprocessor_Defines(i).value
            EXIT FUNCTION
        END IF
    NEXT
    __Preprocessor_GetDefineValue = "0" ' Default to 0/False
END FUNCTION

SUB __Preprocessor_SetDefine (defName AS STRING, value AS STRING)
    DIM i AS LONG
    DIM nameUpper AS STRING: nameUpper = UCASE$(defName)
    FOR i = 1 TO __Preprocessor_DefineCount
        IF UCASE$(__Preprocessor_Defines(i).name) = nameUpper THEN
            __Preprocessor_Defines(i).value = value
            EXIT SUB
        END IF
    NEXT
    __Preprocessor_DefineCount = __Preprocessor_DefineCount + 1
    IF __Preprocessor_DefineCount > UBOUND(__Preprocessor_Defines) THEN
        REDIM _PRESERVE __Preprocessor_Defines(0 TO UBOUND(__Preprocessor_Defines) + 100) AS Preprocessor_Define
    END IF
    __Preprocessor_Defines(__Preprocessor_DefineCount).name = defName
    __Preprocessor_Defines(__Preprocessor_DefineCount).value = value
END SUB

FUNCTION __Preprocessor_EvaluateCondition%% (condition AS STRING)
    ' Simple condition evaluator: "VAR = VAL" or "VAR"
    DIM cond AS STRING: cond = _TRIM$(UCASE$(condition))
    DIM equalPos AS LONG: equalPos = INSTR(cond, "=")
    
    IF equalPos > 0 THEN
        DIM varName AS STRING: varName = _TRIM$(LEFT$(cond, equalPos - 1))
        DIM value AS STRING: value = _TRIM$(MID$(cond, equalPos + 1))
        IF __Preprocessor_GetDefineValue(varName) = value THEN
            __Preprocessor_EvaluateCondition = _TRUE
        ELSE
            __Preprocessor_EvaluateCondition = _FALSE
        END IF
    ELSE
        ' Treat as boolean (non-zero is true)
        IF VAL(__Preprocessor_GetDefineValue(cond)) <> 0 THEN
            __Preprocessor_EvaluateCondition = _TRUE
        ELSE
            __Preprocessor_EvaluateCondition = _FALSE
        END IF
    END IF
END FUNCTION

SUB Preprocessor_Process (fileName AS STRING)
    DIM resolvedFileName AS STRING: resolvedFileName = __Preprocessor_ResolveIncludePath(fileName, "")

    ' Normalize path to canonical form for $INCLUDEONCE checking
    DIM normFileName AS STRING: normFileName = __Preprocessor_NormalizePathCanonical(resolvedFileName)

    ' Skip only files that previously declared $INCLUDEONCE
    DIM i AS LONG
    FOR i = 1 TO __Preprocessor_IncludeOnceFileCount
        IF __Preprocessor_IncludeOnceFiles(i) = normFileName THEN
            Logger_Trace "Skipping already included file: " + normFileName
            EXIT SUB
        END IF
    NEXT

    Logger_Trace "Preprocessing: " + resolvedFileName

    __Preprocessor_ProcessResolvedText resolvedFileName, _READFILE$(resolvedFileName), normFileName
END SUB

SUB Preprocessor_ProcessText (sourceText AS STRING, virtualFileName AS STRING)
    DIM resolvedFileName AS STRING
    DIM normFileName AS STRING
    DIM i AS LONG

    IF LEN(virtualFileName) > 0 THEN
        resolvedFileName = virtualFileName
    ELSE
        resolvedFileName = "__memory__.bas"
    END IF

    normFileName = resolvedFileName

    FOR i = 1 TO __Preprocessor_IncludeOnceFileCount
        IF __Preprocessor_IncludeOnceFiles(i) = normFileName THEN
            Logger_Trace "Skipping already included file: " + normFileName
            EXIT SUB
        END IF
    NEXT

    Logger_Trace "Preprocessing (in-memory): " + resolvedFileName
    __Preprocessor_ProcessResolvedText resolvedFileName, sourceText, normFileName
END SUB
