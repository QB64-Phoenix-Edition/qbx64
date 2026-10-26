$INCLUDEONCE

'$INCLUDE:'ide_util.bi'

DIM SHARED CLI_Help AS _BYTE
DIM SHARED CLI_Version AS _BYTE
DIM SHARED CLI_SourceFilesCount AS LONG
REDIM SHARED CLI_SourceFiles(1 TO 10) AS STRING

FUNCTION CLI_GetInitialFile$ ()
    IF CLI_SourceFilesCount > 0 THEN
        CLI_GetInitialFile = CLI_SourceFiles(1)
    ELSE
        CLI_GetInitialFile = ""
    END IF
END FUNCTION

FUNCTION CLI_GetHelpString$ ()
    DIM msg AS STRING
    msg = "QBX64 IDE " + QBX64_GetVersionInfo(0) + " " + _OS$ + CHR$(10) + CHR$(10)
    msg = msg + "Usage:" + CHR$(10)
    msg = msg + "  qbx64 [options] [source1.bas] [source2.bas] ..." + CHR$(10) + CHR$(10)
    msg = msg + "Options:" + CHR$(10)
    msg = msg + "  -?, -h, --help  Show this help message" + CHR$(10)
    msg = msg + "  -v, --version   Show version information"
    CLI_GetHelpString = msg
END FUNCTION

SUB CLI_ShowHelp
    _MESSAGEBOX "QBX64 IDE", CLI_GetHelpString, "info"
END SUB

SUB CLI_ShowVersion
    _MESSAGEBOX "About QBX64", "QBX64 IDE " + QBX64_GetVersionInfo(0) + " " + _OS$, "info"
END SUB

FUNCTION __CLI_GetDirectoryPath$ (BYVAL filePath AS STRING)
    DIM i AS LONG
    FOR i = LEN(filePath) TO 1 STEP -1
        DIM c AS STRING: c = MID$(filePath, i, 1)
        IF c = "/" _ORELSE c = "\" THEN
            __CLI_GetDirectoryPath = LEFT$(filePath, i)
            EXIT FUNCTION
        END IF
    NEXT
    __CLI_GetDirectoryPath = ""
END FUNCTION

FUNCTION __CLI_IsAbsolutePath%% (BYVAL filePath AS STRING)
    IF LEN(filePath) = 0 THEN EXIT FUNCTION

    DIM firstChar AS STRING: firstChar = LEFT$(filePath, 1)
    IF firstChar = "/" _ORELSE firstChar = "\" THEN
        __CLI_IsAbsolutePath = _TRUE
        EXIT FUNCTION
    END IF

    IF LEN(filePath) >= 2 THEN
        IF MID$(filePath, 2, 1) = ":" THEN __CLI_IsAbsolutePath = _TRUE
    END IF
END FUNCTION

FUNCTION __CLI_GetParentDir$ (BYVAL path AS STRING)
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
        DIM c AS STRING: c = MID$(normalizedPath, i, 1)
        IF c = "/" _ORELSE c = "\" THEN
            __CLI_GetParentDir = LEFT$(normalizedPath, i)
            EXIT FUNCTION
        END IF
    NEXT
END FUNCTION

FUNCTION __CLI_GetProjectRoot$ ()
    DIM candidate AS STRING: candidate = _STARTDIR$
    DIM i AS LONG

    FOR i = 1 TO 10
        IF _FILEEXISTS(candidate + "src/runtime/qbx.hpp") _ANDALSO _DIREXISTS(candidate + "lib") _ANDALSO _DIREXISTS(candidate + "inc") THEN
            __CLI_GetProjectRoot = candidate
            EXIT FUNCTION
        END IF

        DIM parentDir AS STRING: parentDir = __CLI_GetParentDir(candidate)
        IF LEN(parentDir) = 0 _ORELSE parentDir = candidate THEN EXIT FOR
        candidate = parentDir
    NEXT

    __CLI_GetProjectRoot = _STARTDIR$
END FUNCTION

SUB CLI_Parse
    CLI_Help = _FALSE
    CLI_Version = _FALSE
    CLI_SourceFilesCount = 0

    DIM unknownOpt AS STRING: unknownOpt = ""

    DIM i AS LONG: i = 1
    WHILE i <= _COMMANDCOUNT
        DIM arg AS STRING: arg = COMMAND$(i)
        DIM argUpper AS STRING: argUpper = UCASE$(arg)

        IF argUpper = "-H" _ORELSE argUpper = "--HELP" _ORELSE argUpper = "-?" _ORELSE argUpper = "/?" THEN
            CLI_Help = _TRUE
        ELSEIF argUpper = "-V" _ORELSE argUpper = "--VERSION" THEN
            CLI_Version = _TRUE
        ELSEIF LEN(arg) > 0 _ANDALSO LEFT$(arg, 1) = "-" THEN
            IF LEN(unknownOpt) = 0 THEN unknownOpt = arg
        ELSEIF LEN(arg) > 0 THEN
            CLI_SourceFilesCount = CLI_SourceFilesCount + 1
            IF CLI_SourceFilesCount > UBOUND(CLI_SourceFiles) THEN
                REDIM _PRESERVE CLI_SourceFiles(1 TO CLI_SourceFilesCount + 10) AS STRING
            END IF
            CLI_SourceFiles(CLI_SourceFilesCount) = arg
        END IF
        i = i + 1
    WEND

    IF CLI_Help THEN
        CLI_ShowHelp
        SYSTEM
    END IF

    IF CLI_Version THEN
        CLI_ShowVersion
        SYSTEM
    END IF

    IF LEN(unknownOpt) > 0 THEN
        _MESSAGEBOX "QBX64 IDE", "Unknown option: " + unknownOpt + CHR$(10) + CHR$(10) + CLI_GetHelpString, "error"
        SYSTEM 1
    END IF
END SUB

SUB CLI_NormalizePaths
    DIM projectRoot AS STRING: projectRoot = __CLI_GetProjectRoot
    DIM i AS LONG

    FOR i = 1 TO CLI_SourceFilesCount
        IF LEN(CLI_SourceFiles(i)) > 0 _ANDALSO __CLI_IsAbsolutePath(CLI_SourceFiles(i)) = 0 THEN
            IF _FILEEXISTS(_STARTDIR$ + CLI_SourceFiles(i)) THEN
                CLI_SourceFiles(i) = _STARTDIR$ + CLI_SourceFiles(i)
            ELSEIF _FILEEXISTS(projectRoot + CLI_SourceFiles(i)) THEN
                CLI_SourceFiles(i) = projectRoot + CLI_SourceFiles(i)
            END IF
        END IF
    NEXT
END SUB
