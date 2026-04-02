' QBX64 - A limit-removing rewrite of QB64-PE

$CONSOLE
$RESIZE:ON
$SCREENHIDE
_DEFINE A-Z AS LONG
OPTION _EXPLICIT
'$STATIC
OPTION BASE 1

DIM SHARED __QBX64_CApiInitTried AS _BYTE
DIM SHARED __QBX64_CApiReady AS _BYTE

FUNCTION __QBX64_CStrTrim$ (rawText AS STRING)
    DIM i AS LONG

    FOR i = 1 TO LEN(rawText)
        IF ASC(rawText, i) = 0 THEN
            __QBX64_CStrTrim = LEFT$(rawText, i - 1)
            EXIT FUNCTION
        END IF
    NEXT

    __QBX64_CStrTrim = _TRIM$(rawText)
END FUNCTION

SUB __QBX64_EnsureCompilerApi
    DIM rc AS LONG

    IF __QBX64_CApiInitTried THEN EXIT SUB
    __QBX64_CApiInitTried = _TRUE

    rc = QBC_Initialize
    IF rc = 0 THEN __QBX64_CApiReady = _TRUE
END SUB

DECLARE LIBRARY "compiler/qbc_api"
    FUNCTION QBC_Initialize% ()
    SUB QBC_Shutdown ()
    FUNCTION QBC_GetHelpText% (driverName AS STRING, extraOptions AS STRING, outBuffer AS STRING, BYVAL outBufferMax AS LONG)
    FUNCTION QBC_CheckSyntax% (source AS STRING, BYVAL sourceLen AS LONG, diagOut AS STRING, BYVAL diagOutMax AS LONG)
    FUNCTION QBC_Format% (source AS STRING, BYVAL sourceLen AS LONG, outText AS STRING, BYVAL outMax AS LONG)
    FUNCTION QBC_CompileFile% (inputPath AS STRING, outputPath AS STRING, errOut AS STRING, BYVAL errOutMax AS LONG)
    FUNCTION QBC_CompileFileEx% (inputPath AS STRING, BYVAL inputPathLen AS LONG, outputPath AS STRING, BYVAL outputPathLen AS LONG, errOut AS STRING, BYVAL errOutMax AS LONG)
    FUNCTION QBC_Complete% (source AS STRING, BYVAL sourceLen AS LONG, BYVAL lineNo AS LONG, BYVAL colNo AS LONG, outText AS STRING, BYVAL outMax AS LONG)
    FUNCTION QBC_Hover% (source AS STRING, BYVAL sourceLen AS LONG, BYVAL lineNo AS LONG, BYVAL colNo AS LONG, outText AS STRING, BYVAL outMax AS LONG)
END DECLARE

'$INCLUDE:'compiler_basic/logger.bi'
'$INCLUDE:'compiler_basic/status.bi'
'$INCLUDE:'compiler_basic/cli.bi'
'$INCLUDE:'ide/ide_tui.bi'
'$INCLUDE:'ide/ide_state.bi'
'$INCLUDE:'ide/ide_buffer.bi'
'$INCLUDE:'ide/ide_help.bi'
'$INCLUDE:'ide/ide_back.bi'
'$INCLUDE:'ide/ide_render.bi'
'$INCLUDE:'ide/ide_input.bi'
'$INCLUDE:'ide/ide_main.bi'

' Entry point for the QB64-PE compiler & IDE
CLI_Parse
CLI_NormalizePaths

IF CLI_Quiet THEN
    Logger_SetLevel LOGGER_LEVEL_ERROR
END IF

IF CLI_Version THEN
    _ECHO "qbx64 0.1.0"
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

Logger_Info "QB64-PE Limit-Removing Compiler & IDE Rewrite"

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
