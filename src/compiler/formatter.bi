$INCLUDEONCE

'$INCLUDE:'logger.bi'
'$INCLUDE:'cli.bi'

FUNCTION __Formatter_Quote$ (value AS STRING)
    __Formatter_Quote = _CHR_QUOTE + value + _CHR_QUOTE
END FUNCTION

FUNCTION __Formatter_BoolText$ (value AS _BYTE)
    IF value THEN
        __Formatter_BoolText = "1"
    ELSE
        __Formatter_BoolText = "0"
    END IF
END FUNCTION

FUNCTION __Formatter_BuildFlags$ ()
    DIM keywordCapitals AS STRING: keywordCapitals = "0"
    DIM keywordLowercase AS STRING: keywordLowercase = "0"

    IF CLI_FormatKeywordStyle = 1 THEN
        keywordCapitals = "1"
    ELSEIF CLI_FormatKeywordStyle = 2 THEN
        keywordLowercase = "1"
    END IF

    __Formatter_BuildFlags = _
        "-f:autoindent=" + __Formatter_BoolText(CLI_FormatAutoIndent) + " " + _
        "-f:autoindentsize=" + _TRIM$(STR$(CLI_FormatAutoIndentSize)) + " " + _
        "-f:indentsubs=" + __Formatter_BoolText(CLI_FormatIndentSubs) + " " + _
        "-f:autolayout=" + __Formatter_BoolText(CLI_FormatAutoLayout) + " " + _
        "-f:keywordcapitals=" + keywordCapitals + " " + _
        "-f:keywordlowercase=" + keywordLowercase
END FUNCTION

FUNCTION __Formatter_FindBootstrapExe$ ()
    DIM sep AS STRING
    DIM basePath AS STRING
    DIM candidate AS STRING

    IF INSTR(UCASE$(_OS$), "WIN") > 0 THEN sep = "\" ELSE sep = "/"

    ' Prefer the rewrite binary itself at repo root (self-hosting once ready)
    basePath = _STARTDIR$
    candidate = basePath + sep + "qbx64"
    IF _FILEEXISTS(candidate) THEN __Formatter_FindBootstrapExe = candidate: EXIT FUNCTION
    candidate = basePath + sep + "qbx64.exe"
    IF _FILEEXISTS(candidate) THEN __Formatter_FindBootstrapExe = candidate: EXIT FUNCTION

    ' Fall back to og/qb64pe bootstrap compiler
    candidate = basePath + sep + "og" + sep + "qb64pe" + sep + "qb64pe"
    IF _FILEEXISTS(candidate) THEN __Formatter_FindBootstrapExe = candidate: EXIT FUNCTION
    candidate = basePath + sep + "og" + sep + "qb64pe" + sep + "qb64pe.exe"
    IF _FILEEXISTS(candidate) THEN __Formatter_FindBootstrapExe = candidate: EXIT FUNCTION

    __Formatter_FindBootstrapExe = ""
END FUNCTION

SUB Formatter_Start (sourceFile AS STRING)
    Logger_Info "Formatter_Start: " + sourceFile

    IF _FILEEXISTS(sourceFile) = 0 THEN
        Logger_Error "Source file not found: " + sourceFile
        Compiler_RequestAbort "Source file not found: " + sourceFile
        EXIT SUB
    END IF

    DIM outputFile AS STRING
    IF LEN(CLI_OutputFile) > 0 THEN
        outputFile = CLI_OutputFile
    ELSE
        outputFile = sourceFile + "-output"
    END IF

    DIM goldExe AS STRING: goldExe = __Formatter_FindBootstrapExe
    IF _FILEEXISTS(goldExe) = 0 THEN
        Logger_Error "Formatter backend not found: " + goldExe
        Compiler_RequestAbort "Formatter backend not found"
        EXIT SUB
    END IF

    DIM cmd AS STRING
    cmd = __Formatter_Quote(goldExe) + " -y -m " + __Formatter_BuildFlags + " " + __Formatter_Quote(sourceFile) + " -o " + __Formatter_Quote(outputFile)

    Logger_Info "Executing formatter: " + cmd

    DIM result AS LONG: result = SHELL(cmd)
    IF result <> 0 THEN
        Logger_Error "Formatting failed with code" + STR$(result)
        Compiler_RequestAbort "Formatting failed"
        EXIT SUB
    END IF

    Logger_Info "Formatting finished successfully."
END SUB
