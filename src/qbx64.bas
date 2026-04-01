' QBX64 - A limit-removing rewrite of QB64-PE

$CONSOLE
$RESIZE:ON
$SCREENHIDE
_DEFINE A-Z AS LONG
OPTION _EXPLICIT
'$STATIC
OPTION BASE 1

DECLARE LIBRARY "compiler/qbx64_api"
    FUNCTION qbx64_init% ()
    SUB qbx64_shutdown ()
    FUNCTION qbx64_check_syntax% (source AS STRING, BYVAL sourceLen AS LONG, diagOut AS STRING, BYVAL diagOutMax AS LONG)
    FUNCTION qbx64_format% (source AS STRING, BYVAL sourceLen AS LONG, outText AS STRING, BYVAL outMax AS LONG)
    FUNCTION qbx64_compile_file% (inputPath AS STRING, outputPath AS STRING, errOut AS STRING, BYVAL errOutMax AS LONG)
    FUNCTION qbx64_complete% (source AS STRING, BYVAL sourceLen AS LONG, BYVAL lineNo AS LONG, BYVAL colNo AS LONG, outText AS STRING, BYVAL outMax AS LONG)
    FUNCTION qbx64_hover% (source AS STRING, BYVAL sourceLen AS LONG, BYVAL lineNo AS LONG, BYVAL colNo AS LONG, outText AS STRING, BYVAL outMax AS LONG)
END DECLARE

'$INCLUDE:'compiler_basic/logger.bi'
'$INCLUDE:'compiler_basic/status.bi'
'$INCLUDE:'compiler_basic/cli.bi'
'$INCLUDE:'compiler_basic/formatter.bi'
'$INCLUDE:'compiler_basic/compiler.bi'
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
ELSEIF CLI_Verbose THEN
    Logger_SetLevel LOGGER_LEVEL_TRACE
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

    Formatter_Start CLI_SourceFile
    SYSTEM Compiler_GetExitCode
END IF

IF CLI_SyntaxMode THEN
    Compiler_ClearStatus
    IF LEN(CLI_SourceFile) = 0 THEN
        Logger_Error "No source file specified."
        Compiler_RequestAbort "No source file specified."
        SYSTEM Compiler_GetExitCode
    END IF

    Compiler_CheckSyntax CLI_SourceFile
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
        Compiler_Start CLI_SourceFile
        SYSTEM Compiler_GetExitCode
    END IF
END IF

SYSTEM
