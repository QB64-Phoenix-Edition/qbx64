' QBX64 - A limit-removing rewrite of QB64-PE

$CONSOLE
$SCREENHIDE
_DEFINE A-Z AS LONG
OPTION _EXPLICIT
'$STATIC
OPTION BASE 1

'$INCLUDE:'compiler/logger.bi'
'$INCLUDE:'compiler/cli.bi'
'$INCLUDE:'compiler/formatter.bi'
'$INCLUDE:'compiler/compiler.bi'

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
    IF LEN(CLI_SourceFile) = 0 THEN
        Logger_Error "No source file specified."
        SYSTEM 1
    END IF

    Formatter_Start CLI_SourceFile
    SYSTEM
END IF

Logger_Info "QB64-PE Limit-Removing Compiler & IDE Rewrite"

IF LEN(CLI_SourceFile) = 0 THEN
    IF CLI_NoIDE THEN
        Logger_Error "No source file specified."
        SYSTEM 1
    ELSE
        ' Start IDE
        _SCREENSHOW
        Logger_Info "Starting IDE..."
        ' TODO: Implement IDE entry point
    END IF
ELSE
    ' Start Compilation
    IF CLI_NoIDE = _FALSE THEN
        ' If we were called with a source file but NOT -x/-c,
        ' we might still want to open it in the IDE?
        ' gold_source opens it in the IDE if -c or -x is NOT specified.
        _SCREENSHOW
        Logger_Info "Starting IDE with file: " + CLI_SourceFile
        ' TODO: Implement IDE entry point with file
    ELSE
        ' CLI mode
        Compiler_Start CLI_SourceFile
    END IF
END IF

SYSTEM
