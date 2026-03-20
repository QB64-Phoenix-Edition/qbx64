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

FUNCTION __Formatter_FindGoldExe$ ()
    DIM currentDir AS STRING: currentDir = _STARTDIR$
    DIM candidate AS STRING

    DO WHILE LEN(currentDir) > 0
        candidate = currentDir + "qb64pe_gold.exe"
        IF _FILEEXISTS(candidate) THEN
            __Formatter_FindGoldExe = candidate
            EXIT FUNCTION
        END IF

        IF RIGHT$(currentDir, 1) = "/" _ORELSE RIGHT$(currentDir, 1) = "\" THEN
            currentDir = LEFT$(currentDir, LEN(currentDir) - 1)
        END IF
        currentDir = __CLI_GetDirectoryPath(currentDir)
    LOOP

    __Formatter_FindGoldExe = ""
END FUNCTION

SUB Formatter_Start (sourceFile AS STRING)
    Logger_Info "Formatter_Start: " + sourceFile

    IF _FILEEXISTS(sourceFile) = 0 THEN
        Logger_Error "Source file not found: " + sourceFile
        SYSTEM 1
    END IF

    DIM outputFile AS STRING
    IF LEN(CLI_OutputFile) > 0 THEN
        outputFile = CLI_OutputFile
    ELSE
        outputFile = sourceFile + "-output"
    END IF

    DIM goldExe AS STRING: goldExe = __Formatter_FindGoldExe
    IF _FILEEXISTS(goldExe) = 0 THEN
        Logger_Error "Formatter backend not found: " + goldExe
        SYSTEM 1
    END IF

    DIM cmd AS STRING
    cmd = __Formatter_Quote(goldExe) + " -y -m " + __Formatter_BuildFlags + " " + __Formatter_Quote(sourceFile) + " -o " + __Formatter_Quote(outputFile)

    Logger_Info "Executing formatter: " + cmd

    DIM result AS LONG: result = SHELL(cmd)
    IF result <> 0 THEN
        Logger_Error "Formatting failed with code" + STR$(result)
        SYSTEM 1
    END IF

    Logger_Info "Formatting finished successfully."
END SUB
