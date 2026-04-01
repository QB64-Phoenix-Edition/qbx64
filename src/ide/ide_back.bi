$INCLUDEONCE

'$INCLUDE:'ide_state.bi'
'$INCLUDE:'ide_buffer.bi'

FUNCTION __IDEBack_Quote$ (text AS STRING)
    DIM result AS STRING
    result = CHR$(34) + text + CHR$(34)
    __IDEBack_Quote = result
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

FUNCTION __IDEBack_IsGoldBackend%% ()
    DIM result AS _BYTE
    result = (INSTR(UCASE$(IDEState_CompilerExe), "GOLD") > 0)
    __IDEBack_IsGoldBackend = result
END FUNCTION

FUNCTION IDEBack_FindExe$ ()
    DIM candidate AS STRING
    DIM result AS STRING

    candidate = _STARTDIR$ + "qb64pe_gold.exe"
    IF _FILEEXISTS(candidate) THEN
        result = candidate
        GOTO IDEBack_FindExe_End
    END IF

    candidate = _STARTDIR$ + "qb64pe"
    IF _FILEEXISTS(candidate) THEN
        result = candidate
        GOTO IDEBack_FindExe_End
    END IF

    candidate = _STARTDIR$ + "qb64pe.exe"
    IF _FILEEXISTS(candidate) THEN
        result = candidate
        GOTO IDEBack_FindExe_End
    END IF

    candidate = _STARTDIR$ + "source/qb64pe"
    IF _FILEEXISTS(candidate) THEN
        result = candidate
        GOTO IDEBack_FindExe_End
    END IF

    candidate = _STARTDIR$ + "source/qb64pe.exe"
    IF _FILEEXISTS(candidate) THEN
        result = candidate
        GOTO IDEBack_FindExe_End
    END IF

    candidate = _STARTDIR$ + "qb64pe_bootstrap"
    IF _FILEEXISTS(candidate) THEN
        result = candidate
        GOTO IDEBack_FindExe_End
    END IF

    result = "qb64pe"

    IDEBack_FindExe_End:
    IDEBack_FindExe = result
END FUNCTION

SUB __IDEBack_ParseLog (logText AS STRING, fallbackText AS STRING)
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

FUNCTION __IDEBack_RunCmd& (cmd AS STRING)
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
    DIM tempDir AS STRING
    DIM srcPath AS STRING
    DIM logPath AS STRING
    DIM cmd AS STRING
    DIM result AS LONG
    DIM logText AS STRING
    DIM savedOk AS _BYTE

    __IDEBack_EnsureTempDir
    tempDir = __IDEBack_TempDir
    srcPath = tempDir + "buffer.bas"
    logPath = tempDir + "syntax.log"

    savedOk = IDEBuffer_SaveCopy(srcPath)
    IF __IDEBack_IsGoldBackend THEN
        cmd = __IDEBack_Quote(IDEState_CompilerExe) + " -q -z " + __IDEBack_Quote(srcPath) + " > " + __IDEBack_Quote(logPath) + " 2>&1"
    ELSE
        cmd = __IDEBack_Quote(IDEState_CompilerExe) + " -q -k " + __IDEBack_Quote(srcPath) + " > " + __IDEBack_Quote(logPath) + " 2>&1"
    END IF
    result = __IDEBack_RunCmd(cmd)

    IDEState_SyntaxReady = _TRUE
    IDEState_SyntaxOk = (result = 0)
    IDEState_PaneMode = IDESTATE_PANE_DIAG
    IDEState_PaneScroll = 1

    IF result = 0 THEN
        IDEState_ClearDiag
        IDEState_AddDiag IDESTATE_DIAG_INFO, 0, "Syntax OK"
        IDEState_SetStatus "Syntax check passed"
        IDEState_ShowPaneMode IDESTATE_PANE_DIAG
        EXIT SUB
    END IF

    logText = _READFILE$(logPath)
    __IDEBack_ParseLog logText, "Syntax check failed"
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
    DIM tempDir AS STRING
    DIM srcPath AS STRING
    DIM outPath AS STRING
    DIM logPath AS STRING
    DIM cmd AS STRING
    DIM result AS LONG
    DIM logText AS STRING
    DIM savedOk AS _BYTE
    DIM formattedText AS STRING

    __IDEBack_EnsureTempDir
    tempDir = __IDEBack_TempDir
    srcPath = tempDir + "format_input.bas"
    outPath = tempDir + "format_output.bas"
    logPath = tempDir + "format.log"

    savedOk = IDEBuffer_SaveCopy(srcPath)
    cmd = __IDEBack_Quote(IDEState_CompilerExe) + " -q -y " + __IDEBack_Quote(srcPath) + " -o " + __IDEBack_Quote(outPath) + " > " + __IDEBack_Quote(logPath) + " 2>&1"
    result = __IDEBack_RunCmd(cmd)

    IF result <> 0 THEN
        logText = _READFILE$(logPath)
        __IDEBack_ParseLog logText, "Format failed"
        EXIT SUB
    END IF

    formattedText = _READFILE$(outPath)
    IDEBuffer_LoadText formattedText, IDEBuffer_FilePath, _TRUE
    IDEState_SetStatus "Formatting complete"
END SUB

SUB IDEBack_RunProgram
    DIM tempDir AS STRING
    DIM srcPath AS STRING
    DIM exePath AS STRING
    DIM logPath AS STRING
    DIM cmd AS STRING
    DIM result AS LONG
    DIM logText AS STRING
    DIM savedOk AS _BYTE

    __IDEBack_EnsureTempDir
    tempDir = __IDEBack_TempDir
    srcPath = tempDir + "run_input.bas"
    exePath = tempDir + "run_target"
    logPath = tempDir + "run_build.log"

    IF INSTR(UCASE$(_OS$), "WIN") > 0 THEN exePath = exePath + ".exe"

    savedOk = IDEBuffer_SaveCopy(srcPath)
    cmd = __IDEBack_Quote(IDEState_CompilerExe) + " -q -x " + __IDEBack_Quote(srcPath) + " -o " + __IDEBack_Quote(exePath) + " > " + __IDEBack_Quote(logPath) + " 2>&1"
    result = __IDEBack_RunCmd(cmd)

    IF result <> 0 THEN
        logText = _READFILE$(logPath)
        __IDEBack_ParseLog logText, "Build failed"
        EXIT SUB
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

SUB IDEBack_ShowDebug
    IDEState_ShowPaneMode IDESTATE_PANE_DEBUG
    IDEState_SetStatus "Debugger controls are scaffolded; runtime stepping is pending."
END SUB
