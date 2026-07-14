' QBX64 IDE
' Copyright (c) 2026 Samuel Gomes

$CONSOLE
$RESIZE:ON
$SCREENHIDE
_DEFINE A-Z AS LONG
OPTION _EXPLICIT
'$STATIC
OPTION BASE 1

'$INCLUDE:'compiler/qbc_api.bi'
'$INCLUDE:'ide/ide_logger.bi'
'$INCLUDE:'ide/ide_status.bi'
'$INCLUDE:'ide/ide_cli.bi'
'$INCLUDE:'ide/ide_tui.bi'
'$INCLUDE:'ide/ide_shortcut.bi'
'$INCLUDE:'ide/ide_dialog.bi'
'$INCLUDE:'ide/ide_menubar.bi'
'$INCLUDE:'ide/ide_state.bi'
'$INCLUDE:'ide/ide_buffer.bi'
'$INCLUDE:'ide/ide_help.bi'
'$INCLUDE:'ide/ide_back.bi'
'$INCLUDE:'ide/ide_render.bi'
'$INCLUDE:'ide/ide_wm.bi'
'$INCLUDE:'ide/ide_input.bi'
'$INCLUDE:'ide/ide_main.bi'
'$INCLUDE:'ide/ide_util.bi'

' Entry point for the QBX64 IDE
CLI_Parse
CLI_NormalizePaths

IF CLI_Quiet THEN
    Logger_SetLevel LOGGER_LEVEL_ERROR
END IF

IF CLI_Version THEN
    _ECHO "QBX64 version " + QBX64_GetVersionInfo(0) + " " + _OS$
    SYSTEM
END IF

IF CLI_Help THEN
    CLI_ShowHelp
    SYSTEM
END IF

IF CLI_FormatMode THEN
    Compiler_ClearStatus
    IF LEN(CLI_SourceFile) = 0 THEN
        Logger_Error "No source file specified."
        Compiler_RequestAbort "No source file specified."
        SYSTEM Compiler_GetExitCode
    END IF

    __QBX64_EnsureCompilerApi
    IF __QBX64_CApiReady THEN
        DIM formatSrcText AS STRING
        DIM formatOutText AS STRING
        DIM formatRc AS LONG
        DIM formatInFile AS LONG
        DIM formatOutFile AS LONG

        formatInFile = FREEFILE
        OPEN CLI_SourceFile FOR BINARY AS #formatInFile
        IF LOF(formatInFile) > 0 THEN
            formatSrcText = SPACE$(LOF(formatInFile))
            GET #formatInFile, 1, formatSrcText
        END IF
        CLOSE #formatInFile

        formatOutText = SPACE$(LEN(formatSrcText) * 2 + 4096)
        formatRc = QBC_Format(formatSrcText, LEN(formatSrcText), formatOutText, LEN(formatOutText))

        IF formatRc < 0 THEN
            Logger_Error "Format failed"
            Compiler_RequestAbort "Format failed"
            SYSTEM Compiler_GetExitCode
        END IF

        formatOutText = __QBX64_CStrTrim(formatOutText)
        formatOutFile = FREEFILE
        OPEN CLI_SourceFile FOR OUTPUT AS #formatOutFile
        PRINT #formatOutFile, formatOutText;
        CLOSE #formatOutFile
    ELSE
        Logger_Error "Compiler API unavailable"
        Compiler_RequestAbort "Compiler API unavailable"
    END IF
    SYSTEM Compiler_GetExitCode
END IF

IF CLI_SyntaxMode THEN
    Compiler_ClearStatus
    IF LEN(CLI_SourceFile) = 0 THEN
        Logger_Error "No source file specified."
        Compiler_RequestAbort "No source file specified."
        SYSTEM Compiler_GetExitCode
    END IF

    __QBX64_EnsureCompilerApi
    IF __QBX64_CApiReady THEN
        DIM syntaxSrcText AS STRING
        DIM syntaxDiagText AS STRING
        DIM syntaxRc AS LONG
        DIM syntaxInFile AS LONG

        syntaxInFile = FREEFILE
        OPEN CLI_SourceFile FOR BINARY AS #syntaxInFile
        IF LOF(syntaxInFile) > 0 THEN
            syntaxSrcText = SPACE$(LOF(syntaxInFile))
            GET #syntaxInFile, 1, syntaxSrcText
        END IF
        CLOSE #syntaxInFile

        syntaxDiagText = SPACE$(16384)
        syntaxRc = QBC_CheckSyntax(syntaxSrcText, LEN(syntaxSrcText), syntaxDiagText, LEN(syntaxDiagText))
        IF syntaxRc <> 0 THEN
            Logger_Error __QBX64_CStrTrim(syntaxDiagText)
            Compiler_RequestAbort "Syntax check failed"
        END IF
    ELSE
        Logger_Error "Compiler API unavailable"
        Compiler_RequestAbort "Compiler API unavailable"
    END IF
    SYSTEM Compiler_GetExitCode
END IF

Logger_Info "QBX64 version " + QBX64_GetVersionInfo(0) + " " + _OS$

IF LEN(CLI_SourceFile) = 0 THEN
    IF CLI_NoIDE THEN
        Logger_Error "No source file specified."
        Compiler_RequestAbort "No source file specified."
        SYSTEM Compiler_GetExitCode
    ELSE
        IDE_Start ""
    END IF
ELSE
    IF CLI_NoIDE = _FALSE THEN
        IDE_Start CLI_SourceFile
    ELSE
        Compiler_ClearStatus
        __QBX64_EnsureCompilerApi
        IF __QBX64_CApiReady THEN
            DIM compileErrText AS STRING
            DIM compileRc AS LONG

            compileErrText = SPACE$(8192)
            compileRc = QBC_CompileFileEx(CLI_SourceFile, LEN(CLI_SourceFile), CLI_OutputFile, LEN(CLI_OutputFile), compileErrText, LEN(compileErrText))
            IF compileRc <> 0 THEN
                Logger_Error __QBX64_CStrTrim(compileErrText)
                Compiler_RequestAbort "Build failed"
            END IF
        ELSE
            Logger_Error "Compiler API unavailable"
            Compiler_RequestAbort "Compiler API unavailable"
        END IF
        SYSTEM Compiler_GetExitCode
    END IF
END IF

SYSTEM
