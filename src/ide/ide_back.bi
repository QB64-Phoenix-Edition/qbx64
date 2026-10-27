$INCLUDEONCE

'$INCLUDE:'../compiler/qbc_api.bi'
'$INCLUDE:'ide_state.bi'
'$INCLUDE:'ide_buffer.bi'

DIM SHARED __IDEBack_CApiInitTried AS _BYTE
DIM SHARED __IDEBack_CApiReady AS _BYTE

FUNCTION __IDEBack_CStrTrim$ (BYVAL rawText AS STRING)
    DIM i AS LONG

    FOR i = 1 TO LEN(rawText)
        IF ASC(rawText, i) = 0 THEN
            __IDEBack_CStrTrim = LEFT$(rawText, i - 1)
            EXIT FUNCTION
        END IF
    NEXT

    __IDEBack_CStrTrim = _TRIM$(rawText)
END FUNCTION

SUB __IDEBack_EnsureCompilerApi
    DIM rc AS LONG

    IF __IDEBack_CApiInitTried THEN EXIT SUB
    __IDEBack_CApiInitTried = _TRUE

    rc = QBC_Initialize
    IF rc = 0 THEN __IDEBack_CApiReady = _TRUE
END SUB

FUNCTION __IDEBack_Quote$ (BYVAL text AS STRING)
    DIM result AS STRING
    result = CHR$(34) + text + CHR$(34)
    __IDEBack_Quote = result
END FUNCTION

FUNCTION __IDEBack_DefaultExePath$ ()
    DIM sourcePath AS STRING
    DIM dotPos AS LONG
    DIM i AS LONG
    DIM ch AS STRING

    IF IDEProject.isActive AND LEN(IDEProject.makPath) > 0 THEN
        sourcePath = IDEProject.makPath
    ELSE
        sourcePath = IDEBuffer_FilePath
    END IF

    IF LEN(sourcePath) = 0 THEN
        __IDEBack_DefaultExePath = __IDEBack_TempDir + "qbx_out"
        IF INSTR(UCASE$(_OS$), "WIN") > 0 THEN __IDEBack_DefaultExePath = __IDEBack_DefaultExePath + ".exe"
        EXIT FUNCTION
    END IF

    dotPos = 0
    FOR i = LEN(sourcePath) TO 1 STEP -1
        ch = MID$(sourcePath, i, 1)
        IF ch = "." THEN
            dotPos = i
            EXIT FOR
        END IF
        IF ch = "/" _ORELSE ch = "\" THEN EXIT FOR
    NEXT

    IF dotPos > 0 THEN
        __IDEBack_DefaultExePath = LEFT$(sourcePath, dotPos - 1)
    ELSE
        __IDEBack_DefaultExePath = sourcePath
    END IF

    IF INSTR(UCASE$(_OS$), "WIN") > 0 THEN
        IF UCASE$(RIGHT$(__IDEBack_DefaultExePath, 4)) <> ".EXE" THEN
            __IDEBack_DefaultExePath = __IDEBack_DefaultExePath + ".exe"
        END IF
    END IF
END FUNCTION

FUNCTION __IDEBack_TempDir$ ()
    DIM result AS STRING
    IF INSTR(UCASE$(_OS$), "WIN") > 0 THEN
        result = "internal\temp\ide\"
    ELSE
        result = "/tmp/qbx64_ide/"
    END IF
    __IDEBack_TempDir = result
END FUNCTION

SUB __IDEBack_EnsureTempDir
    DIM tempDir AS STRING

    tempDir = __IDEBack_TempDir
    IF _DIREXISTS(tempDir) = 0 THEN MKDIR tempDir
END SUB

FUNCTION __IDEBack_BufferText$ ()
    DIM sourceText AS STRING
    DIM i AS LONG

    FOR i = 1 TO IDEBuffer_LineCount
        IF i > 1 THEN sourceText = sourceText + CHR$(10)
        sourceText = sourceText + IDEBuffer_Lines(i)
    NEXT

    __IDEBack_BufferText = sourceText
END FUNCTION

FUNCTION IDEBack_FindExe$ ()
    DIM candidate AS STRING
    DIM result AS STRING

    candidate = _STARTDIR$ + "qbc.exe"
    IF _FILEEXISTS(candidate) THEN
        result = candidate
        GOTO IDEBack_FindExe_End
    END IF

    candidate = _STARTDIR$ + "qbc"
    IF _FILEEXISTS(candidate) THEN
        result = candidate
        GOTO IDEBack_FindExe_End
    END IF

    IF INSTR(UCASE$(_OS$), "WIN") > 0 THEN
        result = "qbc.exe"
    ELSE
        result = "qbc"
    END IF

    IDEBack_FindExe_End:
    IDEBack_FindExe = result
END FUNCTION

SUB __IDEBack_ParseLog (BYVAL logText AS STRING, BYVAL fallbackText AS STRING)
    DIM msgText AS STRING
    DIM lineText AS STRING
    DIM startPos AS LONG
    DIM i AS LONG
    DIM lineNo AS LONG
    DIM colonPos AS LONG

    msgText = fallbackText
    lineNo = 0
    startPos = 1

    FOR i = 1 TO LEN(logText) + 1
        IF i > LEN(logText) _ORELSE ASC(logText, i) = 10 _ORELSE ASC(logText, i) = 13 THEN
            lineText = _TRIM$(MID$(logText, startPos, i - startPos))
            IF LEN(lineText) > 0 THEN
                IF LEFT$(lineText, 6) = "LINE  " THEN
                    lineText = "LINE " + MID$(lineText, 7)
                END IF

                IF LEFT$(lineText, 5) = "LINE " THEN
                    colonPos = INSTR(lineText, ":")
                    IF colonPos > 6 THEN lineNo = VAL(MID$(lineText, 6, colonPos - 6))
                ELSEIF LEFT$(lineText, 6) = "[INFO]" _ORELSE LEFT$(lineText, 7) = "[TRACE]" _ORELSE LEFT$(lineText, 9) = "[WARNING]" THEN
                ELSEIF LEFT$(lineText, 7) = "[ERROR]" THEN
                    msgText = _TRIM$(MID$(lineText, 8))
                ELSEIF msgText = fallbackText THEN
                    msgText = lineText
                END IF
            END IF

            DO WHILE i <= LEN(logText) AND (ASC(logText, i) = 10 _ORELSE ASC(logText, i) = 13)
                i = i + 1
            LOOP
            startPos = i
        END IF
    NEXT

    IDEState_ClearDiag
    IDEState_AddDiag IDESTATE_DIAG_ERROR, lineNo, msgText
    IDEState_SetStatus msgText
    IDEState_ShowPaneMode IDESTATE_PANE_DIAG
END SUB

FUNCTION __IDEBack_RunCmd& (BYVAL cmd AS STRING)
    __IDEBack_RunCmd = SHELL(cmd)
    Tui_Init IDEState_ScreenW, IDEState_ScreenH
    IF IDESettings_CustomFont THEN
        Tui_SetConsoleFont IDESettings_CustomFontFile
        IF IDESettings_CustomFontSize > 0 THEN Tui_SetFontHeight IDESettings_CustomFontSize
    ELSEIF IDESettings_UseFont8 THEN
        Tui_SetFontHeight 8
    ELSE
        Tui_SetFontHeight 16
    END IF
END FUNCTION

SUB IDEBack_CheckSyntax
    DIM sourceText AS STRING
    DIM sourceName AS STRING
    DIM statusMsg AS STRING
    DIM rc AS LONG
    DIM diagJson AS STRING

    sourceText = __IDEBack_BufferText
    sourceName = IDEBuffer_FilePath
    IF LEN(sourceName) = 0 THEN sourceName = "untitled.bas"

    __IDEBack_EnsureCompilerApi
    IF __IDEBack_CApiReady THEN
        diagJson = SPACE$(16384)
        rc = QBC_CheckSyntax(sourceText, LEN(sourceText), diagJson, LEN(diagJson))

        IDEState_SyntaxReady = _TRUE
        IF rc = 0 THEN
            IDEState_SyntaxOk = _TRUE
            IDEState_ClearDiag
            IDEState_AddDiag IDESTATE_DIAG_INFO, 0, "Syntax OK"
            IDEState_SetStatus "Syntax check passed"
            IDEState_ShowPaneMode IDESTATE_PANE_DIAG
            EXIT SUB
        ELSE
            IDEState_SyntaxOk = _FALSE
            statusMsg = __IDEBack_CStrTrim(diagJson)
            IF LEN(statusMsg) = 0 THEN statusMsg = "Syntax check failed"
            IDEState_ClearDiag
            IDEState_AddDiag IDESTATE_DIAG_ERROR, 0, statusMsg
            IDEState_SetStatus statusMsg
            IDEState_ShowPaneMode IDESTATE_PANE_DIAG
            EXIT SUB
        END IF
    END IF

    IDEState_SyntaxReady = _TRUE
    IDEState_SyntaxOk = _FALSE
    statusMsg = "Compiler API unavailable"
    IDEState_ClearDiag
    IDEState_AddDiag IDESTATE_DIAG_ERROR, 0, statusMsg
    IDEState_SetStatus statusMsg
    IDEState_ShowPaneMode IDESTATE_PANE_DIAG
END SUB

SUB IDEBack_RunLint
    DIM i AS LONG
    DIM lineText AS STRING
    DIM sawWarn AS _BYTE
    DIM wordText AS STRING
    DIM j AS LONG

    IDEState_ClearDiag
    IDEState_LintReady = _TRUE
    sawWarn = _FALSE

    FOR i = 1 TO IDEBuffer_LineCount
        lineText = IDEBuffer_Lines(i)

        IF LEN(lineText) > 120 THEN
            IDEState_AddDiag IDESTATE_DIAG_WARN, i, "Line exceeds 120 columns"
            sawWarn = _TRUE
        END IF

        IF LEN(lineText) > 0 THEN
            IF RIGHT$(lineText, 1) = " " _ORELSE RIGHT$(lineText, 1) = CHR$(9) THEN
                IDEState_AddDiag IDESTATE_DIAG_WARN, i, "Trailing whitespace"
                sawWarn = _TRUE
            END IF
        END IF

        IF INSTR(lineText, CHR$(9)) > 0 THEN
            IDEState_AddDiag IDESTATE_DIAG_WARN, i, "Tab character found; prefer spaces"
            sawWarn = _TRUE
        END IF

        wordText = ""
        FOR j = 1 TO LEN(lineText)
            IF __IDEBuffer_IsWordChar(MID$(lineText, j, 1)) THEN
                wordText = wordText + MID$(lineText, j, 1)
            ELSE
                IF LEN(wordText) > 40 THEN
                    IDEState_AddDiag IDESTATE_DIAG_WARN, i, "Identifier exceeds 40 characters: " + LEFT$(wordText, 24) + "..."
                    sawWarn = _TRUE
                    EXIT FOR
                END IF
                wordText = ""
            END IF
        NEXT
        IF LEN(wordText) > 40 THEN
            IDEState_AddDiag IDESTATE_DIAG_WARN, i, "Identifier exceeds 40 characters: " + LEFT$(wordText, 24) + "..."
            sawWarn = _TRUE
        END IF
    NEXT

    IF sawWarn = _FALSE THEN
        IDEState_AddDiag IDESTATE_DIAG_INFO, 0, "No lint warnings"
        IDEState_SetStatus "Lint passed"
    ELSE
        IDEState_SetStatus "Lint finished with warnings"
    END IF

    IDEState_ShowPaneMode IDESTATE_PANE_DIAG
END SUB

SUB IDEBack_Format
    DIM i AS LONG
    DIM sourceText AS STRING
    DIM formattedText AS STRING
    DIM outText AS STRING
    DIM rc AS LONG
    DIM formatAllowed AS LONG

    FOR i = 1 TO IDEBuffer_LineCount
        IF i > 1 THEN sourceText = sourceText + CHR$(10)
        sourceText = sourceText + IDEBuffer_Lines(i)
    NEXT

    __IDEBack_EnsureCompilerApi
    IF __IDEBack_CApiReady THEN
        formatAllowed = QBC_ShouldFormat(sourceText, LEN(sourceText))
        IF formatAllowed = 0 THEN
            IDEState_SetStatus "$FORMAT disabled compiler formatting"
            EXIT SUB
        END IF
        outText = SPACE$(LEN(sourceText) * 2 + 4096)
        rc = QBC_Format(sourceText, LEN(sourceText), outText, LEN(outText))
        IF rc = 0 THEN
            formattedText = __IDEBack_CStrTrim(outText)
            IF LEN(formattedText) = 0 THEN formattedText = sourceText
        END IF
    END IF

    IF LEN(formattedText) = 0 THEN
        IDEState_SetStatus "Compiler API unavailable"
        EXIT SUB
    END IF

    IDEBuffer_LoadText formattedText, IDEBuffer_FilePath, _TRUE
    IDEState_SetStatus "Formatting complete"
END SUB

SUB IDEBack_RunProgram
    DIM tempDir AS STRING
    DIM srcPath AS STRING
    DIM exePath AS STRING
    DIM result AS LONG
    DIM statusMsg AS STRING
    DIM savedOk AS _BYTE
    DIM rc AS LONG
    DIM errText AS STRING
    DIM projPaths AS STRING

    __IDEBack_EnsureTempDir
    tempDir = __IDEBack_TempDir
    srcPath = tempDir + "run_input.bas"
    exePath = tempDir + "run_target"

    IF INSTR(UCASE$(_OS$), "WIN") > 0 THEN exePath = exePath + ".exe"

    IF IDEProject.isActive THEN
        projPaths = IDEProject_GetCompilePaths
        IF LEN(projPaths) > 0 THEN
            __IDEBack_EnsureCompilerApi
            IF __IDEBack_CApiReady THEN
                errText = SPACE$(8192)
                rc = QBC_CompileFilesEx(projPaths, LEN(projPaths), exePath, LEN(exePath), errText, LEN(errText))
                IF rc <> 0 THEN
                    statusMsg = __IDEBack_CStrTrim(errText)
                    IF LEN(statusMsg) = 0 THEN statusMsg = "Build failed"
                    IDEState_ClearDiag
                    IDEState_AddDiag IDESTATE_DIAG_ERROR, 0, statusMsg
                    IDEState_SetStatus statusMsg
                    IDEState_ShowPaneMode IDESTATE_PANE_DIAG
                    EXIT SUB
                END IF
            ELSE
                statusMsg = "Compiler API unavailable"
                IDEState_ClearDiag
                IDEState_AddDiag IDESTATE_DIAG_ERROR, 0, statusMsg
                IDEState_SetStatus statusMsg
                IDEState_ShowPaneMode IDESTATE_PANE_DIAG
                EXIT SUB
            END IF
        END IF
    ELSE
        savedOk = IDEBuffer_SaveCopy(srcPath)
        __IDEBack_EnsureCompilerApi
        IF __IDEBack_CApiReady THEN
            errText = SPACE$(8192)
            rc = QBC_CompileFileEx(srcPath, LEN(srcPath), exePath, LEN(exePath), errText, LEN(errText))
            IF rc <> 0 THEN
                statusMsg = __IDEBack_CStrTrim(errText)
                IF LEN(statusMsg) = 0 THEN statusMsg = "Build failed"
                IDEState_ClearDiag
                IDEState_AddDiag IDESTATE_DIAG_ERROR, 0, statusMsg
                IDEState_SetStatus statusMsg
                IDEState_ShowPaneMode IDESTATE_PANE_DIAG
                EXIT SUB
            END IF
        ELSE
            statusMsg = "Compiler API unavailable"
            IDEState_ClearDiag
            IDEState_AddDiag IDESTATE_DIAG_ERROR, 0, statusMsg
            IDEState_SetStatus statusMsg
            IDEState_ShowPaneMode IDESTATE_PANE_DIAG
            EXIT SUB
        END IF
    END IF

    IDEState_RunBinary = exePath
    COLOR TUI_CLR_TEXT, 0
    CLS
    _PRINTSTRING (1, 1), "Running " + IDEState_RunBinary
    result = SHELL(__IDEBack_Quote(IDEState_RunBinary))
    Tui_Init IDEState_ScreenW, IDEState_ScreenH
    IF IDESettings_CustomFont THEN
        Tui_SetConsoleFont IDESettings_CustomFontFile
        IF IDESettings_CustomFontSize > 0 THEN Tui_SetFontHeight IDESettings_CustomFontSize
    ELSEIF IDESettings_UseFont8 THEN
        Tui_SetFontHeight 8
    ELSE
        Tui_SetFontHeight 16
    END IF

    IDEState_SetStatus "Program exited with code " + _TOSTR$(result)
END SUB

SUB IDEBack_CreateExecutableOnly
    DIM tempDir AS STRING
    DIM srcPath AS STRING
    DIM exePath AS STRING
    DIM statusMsg AS STRING
    DIM savedOk AS _BYTE
    DIM rc AS LONG
    DIM errText AS STRING
    DIM projPaths AS STRING

    __IDEBack_EnsureTempDir
    tempDir = __IDEBack_TempDir
    srcPath = tempDir + "build_only_input.bas"
    exePath = __IDEBack_DefaultExePath

    IF IDEProject.isActive THEN
        projPaths = IDEProject_GetCompilePaths
        IF LEN(projPaths) > 0 THEN
            __IDEBack_EnsureCompilerApi
            IF __IDEBack_CApiReady THEN
                errText = SPACE$(8192)
                rc = QBC_CompileFilesEx(projPaths, LEN(projPaths), exePath, LEN(exePath), errText, LEN(errText))
                IF rc <> 0 THEN
                    statusMsg = __IDEBack_CStrTrim(errText)
                    IF LEN(statusMsg) = 0 THEN statusMsg = "Build failed"
                    IDEState_ClearDiag
                    IDEState_AddDiag IDESTATE_DIAG_ERROR, 0, statusMsg
                    IDEState_SetStatus statusMsg
                    IDEState_ShowPaneMode IDESTATE_PANE_DIAG
                    EXIT SUB
                END IF
            ELSE
                statusMsg = "Compiler API unavailable"
                IDEState_ClearDiag
                IDEState_AddDiag IDESTATE_DIAG_ERROR, 0, statusMsg
                IDEState_SetStatus statusMsg
                IDEState_ShowPaneMode IDESTATE_PANE_DIAG
                EXIT SUB
            END IF
        END IF
    ELSE
        savedOk = IDEBuffer_SaveCopy(srcPath)
        __IDEBack_EnsureCompilerApi
        IF __IDEBack_CApiReady THEN
            errText = SPACE$(8192)
            rc = QBC_CompileFileEx(srcPath, LEN(srcPath), exePath, LEN(exePath), errText, LEN(errText))
            IF rc <> 0 THEN
                statusMsg = __IDEBack_CStrTrim(errText)
                IF LEN(statusMsg) = 0 THEN statusMsg = "Build failed"
                IDEState_ClearDiag
                IDEState_AddDiag IDESTATE_DIAG_ERROR, 0, statusMsg
                IDEState_SetStatus statusMsg
                IDEState_ShowPaneMode IDESTATE_PANE_DIAG
                EXIT SUB
            END IF
        ELSE
            statusMsg = "Compiler API unavailable"
            IDEState_ClearDiag
            IDEState_AddDiag IDESTATE_DIAG_ERROR, 0, statusMsg
            IDEState_SetStatus statusMsg
            IDEState_ShowPaneMode IDESTATE_PANE_DIAG
            EXIT SUB
        END IF
    END IF

    IDEState_RunBinary = exePath
    IDEState_SetStatus "Created executable: " + exePath
END SUB

SUB IDEBack_LiveSyntaxCheck
    STATIC triggerCounter AS LONG
    DIM sourceText AS STRING
    DIM sourceName AS STRING
    DIM statusMsg AS STRING
    DIM wasSyntaxOk AS _BYTE
    DIM rc AS LONG
    DIM diagJson AS STRING

    triggerCounter = triggerCounter + 1
    IF triggerCounter < 2 THEN EXIT SUB
    triggerCounter = 0

    sourceText = __IDEBack_BufferText
    sourceName = IDEBuffer_FilePath
    IF LEN(sourceName) = 0 THEN sourceName = "untitled.bas"

    wasSyntaxOk = IDEState_SyntaxOk

    __IDEBack_EnsureCompilerApi
    IF __IDEBack_CApiReady THEN
        diagJson = SPACE$(8192)
        rc = QBC_CheckSyntax(sourceText, LEN(sourceText), diagJson, LEN(diagJson))

        IDEState_SyntaxReady = _TRUE
        IF rc = 0 THEN
            IDEState_SyntaxOk = _TRUE
            IF wasSyntaxOk = _FALSE THEN
                IDEState_ClearDiag
                IDEState_SetStatus "Syntax OK"
            END IF
            EXIT SUB
        END IF

        IDEState_SyntaxOk = _FALSE
        statusMsg = __IDEBack_CStrTrim(diagJson)
        IF LEN(statusMsg) = 0 THEN statusMsg = "Syntax issue"
        IDEState_ClearDiag
        IDEState_AddDiag IDESTATE_DIAG_ERROR, 0, statusMsg
        IDEState_SetStatus "Syntax issue: " + statusMsg
        EXIT SUB
    END IF

    IDEState_SyntaxReady = _TRUE
    IDEState_SyntaxOk = _FALSE
    IF wasSyntaxOk = _TRUE THEN
        IDEState_SetStatus "Compiler API unavailable"
    END IF
END SUB

SUB IDEBack_ShowDebug
    IDEState_ShowPaneMode IDESTATE_PANE_DEBUG
    IDEState_SetStatus "Debugger controls are scaffolded; runtime stepping is pending."
END SUB
