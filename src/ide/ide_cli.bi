$INCLUDEONCE

'$INCLUDE:'ide_logger.bi'
'$INCLUDE:'ide_util.bi'

DIM SHARED CLI_SourceFile AS STRING
DIM SHARED CLI_OutputFile AS STRING
DIM SHARED CLI_NoIDE AS _BYTE
DIM SHARED CLI_ConsoleMode AS _BYTE
DIM SHARED CLI_Quiet AS _BYTE
DIM SHARED CLI_ShowWarnings AS _BYTE
DIM SHARED CLI_Help AS _BYTE
DIM SHARED CLI_Version AS _BYTE
DIM SHARED CLI_KeepCPP AS _BYTE
DIM SHARED CLI_Optimize AS _BYTE
DIM SHARED CLI_FormatMode AS _BYTE
DIM SHARED CLI_SyntaxMode AS _BYTE
DIM SHARED CLI_FormatAutoIndent AS _BYTE
DIM SHARED CLI_FormatAutoIndentSize AS LONG
DIM SHARED CLI_FormatIndentSubs AS _BYTE
DIM SHARED CLI_FormatAutoLayout AS _BYTE
DIM SHARED CLI_FormatKeywordStyle AS LONG

SUB __CLI_InitDefaults
    CLI_Help = _FALSE
    CLI_Quiet = _FALSE
    CLI_ShowWarnings = _FALSE
    CLI_Version = _FALSE
    CLI_NoIDE = _FALSE
    CLI_ConsoleMode = _FALSE
    CLI_KeepCPP = _FALSE
    CLI_Optimize = _FALSE
    CLI_FormatMode = _FALSE
    CLI_SyntaxMode = _FALSE
    CLI_FormatAutoIndent = _FALSE
    CLI_FormatAutoIndentSize = 4
    CLI_FormatIndentSubs = _FALSE
    CLI_FormatAutoLayout = _FALSE
    CLI_FormatKeywordStyle = 0
END SUB

SUB __CLI_ParseFormatSetting (BYVAL arg AS STRING)
    DIM setting AS STRING: setting = MID$(arg, 4)
    DIM eqPos AS LONG: eqPos = INSTR(setting, "=")
    IF eqPos = 0 THEN EXIT SUB

    DIM settingName AS STRING: settingName = UCASE$(LEFT$(setting, eqPos - 1))
    DIM settingValue AS STRING: settingValue = MID$(setting, eqPos + 1)
    DIM numericValue AS LONG: numericValue = VAL(settingValue)

    SELECT CASE settingName
        CASE "AUTOINDENT"
            CLI_FormatAutoIndent = (numericValue <> 0)
        CASE "AUTOINDENTSIZE"
            IF numericValue >= 1 THEN CLI_FormatAutoIndentSize = numericValue
        CASE "INDENTSUBS"
            CLI_FormatIndentSubs = (numericValue <> 0)
        CASE "AUTOLAYOUT"
            CLI_FormatAutoLayout = (numericValue <> 0)
        CASE "KEYWORDCAPITALS"
            IF numericValue <> 0 THEN
                CLI_FormatKeywordStyle = 1
            ELSEIF CLI_FormatKeywordStyle = 1 THEN
                CLI_FormatKeywordStyle = 0
            END IF
        CASE "KEYWORDLOWERCASE"
            IF numericValue <> 0 THEN
                CLI_FormatKeywordStyle = 2
            ELSEIF CLI_FormatKeywordStyle = 2 THEN
                CLI_FormatKeywordStyle = 0
            END IF
    END SELECT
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
        IF _FILEEXISTS(candidate + "lib/src/qbx.hpp") _ANDALSO _DIREXISTS(candidate + "lib") _ANDALSO _DIREXISTS(candidate + "inc") THEN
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
    __CLI_InitDefaults
    DIM i AS LONG: i = 1
    WHILE i <= _COMMANDCOUNT
        DIM arg AS STRING: arg = COMMAND$(i)
        DIM argUpper AS STRING: argUpper = UCASE$(arg)

        IF argUpper = "-X" THEN
            CLI_NoIDE = _TRUE
            CLI_ConsoleMode = _TRUE
        ELSEIF argUpper = "-C" THEN
            CLI_NoIDE = _TRUE
        ELSEIF argUpper = "-Q" THEN
            CLI_Quiet = _TRUE
        ELSEIF argUpper = "-V" _ORELSE argUpper = "--VERSION" THEN
            CLI_Version = _TRUE
        ELSEIF argUpper = "-W" THEN
            CLI_ShowWarnings = _TRUE
        ELSEIF argUpper = "-Z" _ORELSE argUpper = "-Z0" _ORELSE argUpper = "-Z1" THEN
            CLI_KeepCPP = _TRUE
        ELSEIF argUpper = "-O3" THEN
            CLI_Optimize = _TRUE
        ELSEIF argUpper = "-H" _ORELSE argUpper = "--HELP" _ORELSE argUpper = "/?" _ORELSE argUpper = "-?" THEN
            CLI_Help = _TRUE
        ELSEIF argUpper = "-Y" THEN
            CLI_FormatMode = _TRUE
            CLI_NoIDE = _TRUE
        ELSEIF argUpper = "-K" THEN
            CLI_SyntaxMode = _TRUE
            CLI_NoIDE = _TRUE
        ELSEIF argUpper = "-O" THEN
            i = i + 1
            IF i <= _COMMANDCOUNT THEN
                CLI_OutputFile = COMMAND$(i)
            END IF
        ELSEIF argUpper = "-W" _ORELSE argUpper = "-M" _ORELSE argUpper = "-P" _ORELSE argUpper = "-E" THEN
            ' -w already handled above; -m/-p/-e accepted for compatibility.
        ELSEIF argUpper = "-F" _ORELSE argUpper = "-S" THEN
            ' Consume the following value if present.
            i = i + 1
        ELSEIF LEFT$(argUpper, 3) = "-F:" THEN
            __CLI_ParseFormatSetting argUpper
        ELSEIF LEFT$(argUpper, 3) = "-S:" _ORELSE LEFT$(argUpper, 3) = "-L:" THEN
            ' Accepted for compatibility with the existing test harness.
        ELSEIF LEN(arg) > 0 _ANDALSO LEFT$(arg, 1) = "-" THEN
            ' Ignore unsupported options for now so they do not get treated as source files.
        ELSEIF LEN(CLI_SourceFile) = 0 THEN
            CLI_SourceFile = arg
        END IF
        i = i + 1
    WEND
END SUB

SUB CLI_NormalizePaths
    DIM projectRoot AS STRING: projectRoot = __CLI_GetProjectRoot

    IF LEN(CLI_SourceFile) > 0 _ANDALSO __CLI_IsAbsolutePath(CLI_SourceFile) = 0 THEN
        IF _FILEEXISTS(_STARTDIR$ + CLI_SourceFile) THEN
            CLI_SourceFile = _STARTDIR$ + CLI_SourceFile
        ELSEIF _FILEEXISTS(projectRoot + CLI_SourceFile) THEN
            CLI_SourceFile = projectRoot + CLI_SourceFile
        END IF
    END IF

    IF LEN(CLI_OutputFile) > 0 _ANDALSO __CLI_IsAbsolutePath(CLI_OutputFile) = 0 THEN
        DIM outputDir AS STRING: outputDir = __CLI_GetDirectoryPath(CLI_OutputFile)
        IF LEN(outputDir) > 0 _ANDALSO _DIREXISTS(_STARTDIR$ + outputDir) THEN
            CLI_OutputFile = _STARTDIR$ + CLI_OutputFile
        ELSEIF LEN(outputDir) > 0 _ANDALSO _DIREXISTS(projectRoot + outputDir) THEN
            CLI_OutputFile = projectRoot + CLI_OutputFile
        END IF
    END IF
END SUB

SUB CLI_ShowHelp
    _ECHO "Usage: qbx64 [options] [source.bas]"
    _ECHO ""
    _ECHO "Options:"
    _ECHO "  -?, -h, --help  Show help text"
    _ECHO "  -v, --version   Show version information"
    _ECHO "  -l:<line>       Load source in IDE and move cursor to line"
    _ECHO "  -x, -c          Compile-only mode (headless)"
    _ECHO "  -o <output>     Specify output executable name"
    _ECHO "  -w              Show warnings"
    _ECHO "  -q              Quiet mode"
    _ECHO "  -y              Format BASIC source instead of compiling (-o required)"
    _ECHO "  -k              Syntax-check only"
    _ECHO "  -z, -z0, -z1    Generate/keep C++ output"
    _ECHO "  -f:<name>=<v>   Compiler/formatter setting"
    _ECHO ""
    _ECHO "Compiler/formatter settings (-f:<name>=<v>):"
    _ECHO "  -f:AutoIndent=[true|false]          Enable auto-indentation"
    _ECHO "  -f:AutoIndentSize=[integer]         Formatter indent width (default: 4)"
    _ECHO "  -f:IndentSubs=[true|false]          Indent sub/function bodies"
    _ECHO "  -f:AutoLayout=[true|false]          Formatter auto single-spacing"
    _ECHO "  -f:KeywordCapitals=[true|false]     Upper-case keywords"
    _ECHO "  -f:KeywordLowercase=[true|false]    Lower-case keywords"
END SUB
