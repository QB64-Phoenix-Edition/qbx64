$INCLUDEONCE

'$INCLUDE:'logger.bi'
'$INCLUDE:'cli.bi'
'$INCLUDE:'keywords.bi'

FUNCTION __Formatter_Quote$ (value AS STRING)
    __Formatter_Quote = _CHR_QUOTE + value + _CHR_QUOTE
END FUNCTION

FUNCTION __Formatter_IsWordChar%% (ch AS STRING)
    DIM code AS LONG

    IF LEN(ch) = 0 THEN EXIT FUNCTION
    code = ASC(ch)

    IF (code >= 48 AND code <= 57) _ORELSE (code >= 65 AND code <= 90) _ORELSE (code >= 97 AND code <= 122) THEN
        __Formatter_IsWordChar = _TRUE
        EXIT FUNCTION
    END IF

    IF ch = "_" _ORELSE ch = "$" _ORELSE ch = "%" _ORELSE ch = "&" _ORELSE ch = "!" _ORELSE ch = "#" THEN
        __Formatter_IsWordChar = _TRUE
    END IF
END FUNCTION

FUNCTION __Formatter_ApplyKeywordStyle$ (wordText AS STRING, keywordStyle AS LONG)
    IF Keywords_IsKeyword(wordText) = 0 THEN
        __Formatter_ApplyKeywordStyle = wordText
        EXIT FUNCTION
    END IF

    IF keywordStyle = 2 THEN
        __Formatter_ApplyKeywordStyle = LCASE$(wordText)
    ELSE
        __Formatter_ApplyKeywordStyle = UCASE$(wordText)
    END IF
END FUNCTION

FUNCTION Formatter_FormatLineLive$ (lineText AS STRING, keywordStyle AS LONG)
    DIM i AS LONG
    DIM j AS LONG
    DIM wordText AS STRING
    DIM result AS STRING
    DIM inString AS _BYTE
    DIM ch AS STRING
    DIM prevCh AS STRING
    DIM nextCh AS STRING

    i = 1
    DO WHILE i <= LEN(lineText)
        ch = MID$(lineText, i, 1)

        IF inString THEN
            result = result + ch
            IF ch = _CHR_QUOTE THEN inString = _FALSE
            i = i + 1
            _CONTINUE
        END IF

        IF ch = _CHR_QUOTE THEN
            inString = _TRUE
            result = result + ch
            i = i + 1
            _CONTINUE
        END IF

        IF ch = "'" THEN
            result = result + MID$(lineText, i)
            EXIT DO
        END IF

        IF __Formatter_IsWordChar(ch) THEN
            j = i
            DO WHILE j <= LEN(lineText)
                IF __Formatter_IsWordChar(MID$(lineText, j, 1)) = 0 THEN EXIT DO
                j = j + 1
            LOOP

            wordText = MID$(lineText, i, j - i)
            result = result + __Formatter_ApplyKeywordStyle(wordText, keywordStyle)

            IF UCASE$(wordText) = "REM" THEN
                prevCh = " "
                nextCh = " "
                IF i > 1 THEN prevCh = MID$(lineText, i - 1, 1)
                IF j <= LEN(lineText) THEN nextCh = MID$(lineText, j, 1)
                IF __Formatter_IsWordChar(prevCh) = 0 _ANDALSO __Formatter_IsWordChar(nextCh) = 0 THEN
                    result = result + MID$(lineText, j)
                    EXIT DO
                END IF
            END IF

            i = j
        ELSE
            result = result + ch
            i = i + 1
        END IF
    LOOP

    Formatter_FormatLineLive = result
END FUNCTION

FUNCTION __Formatter_ShouldDedent%% (lineText AS STRING)
    DIM upText AS STRING
    upText = UCASE$(LTRIM$(lineText))

    IF LEFT$(upText, 3) = "END" _ORELSE LEFT$(upText, 4) = "NEXT" _ORELSE LEFT$(upText, 4) = "LOOP" _ORELSE LEFT$(upText, 4) = "WEND" THEN
        __Formatter_ShouldDedent = _TRUE
        EXIT FUNCTION
    END IF

    IF LEFT$(upText, 4) = "ELSE" _ORELSE LEFT$(upText, 4) = "CASE" THEN
        __Formatter_ShouldDedent = _TRUE
    END IF
END FUNCTION

FUNCTION __Formatter_ShouldIndentAfter%% (lineText AS STRING)
    DIM upText AS STRING
    upText = UCASE$(LTRIM$(lineText))

    IF LEFT$(upText, 3) = "FOR" _ORELSE LEFT$(upText, 2) = "DO" _ORELSE LEFT$(upText, 5) = "WHILE" _ORELSE LEFT$(upText, 6) = "SELECT" _ORELSE LEFT$(upText, 3) = "SUB" _ORELSE LEFT$(upText, 8) = "FUNCTION" _ORELSE LEFT$(upText, 4) = "TYPE" THEN
        __Formatter_ShouldIndentAfter = _TRUE
        EXIT FUNCTION
    END IF

    IF LEFT$(upText, 4) = "ELSE" _ORELSE LEFT$(upText, 4) = "CASE" THEN
        __Formatter_ShouldIndentAfter = _TRUE
        EXIT FUNCTION
    END IF

    IF LEFT$(upText, 2) = "IF" _ANDALSO INSTR(upText, "THEN") > 0 _ANDALSO INSTR(upText, ":") = 0 THEN
        __Formatter_ShouldIndentAfter = _TRUE
    END IF
END FUNCTION

FUNCTION __Formatter_IsPreprocessorLine%% (lineText AS STRING)
    DIM trimmed AS STRING
    trimmed = LTRIM$(lineText)
    IF LEN(trimmed) = 0 THEN EXIT FUNCTION
    __Formatter_IsPreprocessorLine = _IIF(LEFT$(trimmed, 1) = "$", _TRUE, _FALSE)
END FUNCTION

FUNCTION __Formatter_ShouldPreprocDedent%% (lineText AS STRING)
    DIM upText AS STRING
    upText = UCASE$(LTRIM$(RTRIM$(lineText)))

    IF upText = "$ELSE" _ORELSE LEFT$(upText, 7) = "$ELSEIF" _ORELSE upText = "$END IF" _ORELSE upText = "$ENDIF" THEN
        __Formatter_ShouldPreprocDedent = _TRUE
    END IF
END FUNCTION

FUNCTION __Formatter_ShouldPreprocIndentAfter%% (lineText AS STRING)
    DIM upText AS STRING
    upText = UCASE$(LTRIM$(RTRIM$(lineText)))

    IF LEFT$(upText, 3) = "$IF" _ORELSE upText = "$ELSE" _ORELSE LEFT$(upText, 7) = "$ELSEIF" THEN
        __Formatter_ShouldPreprocIndentAfter = _TRUE
    END IF
END FUNCTION

FUNCTION Formatter_FormatText$ (sourceText AS STRING, keywordStyle AS LONG, autoIndent AS _BYTE, indentSize AS LONG)
    DIM normalized AS STRING
    DIM i AS LONG
    DIM c AS LONG
    DIM lines(1 TO 1) AS STRING
    DIM lineCount AS LONG
    DIM startPos AS LONG
    DIM lineText AS STRING
    DIM codeIndentLevel AS LONG
    DIM ppIndentLevel AS LONG
    DIM currentIndent AS LONG
    DIM currentCodeIndent AS LONG
    DIM currentPPIndent AS LONG
    DIM formatted AS STRING
    DIM isPreproc AS _BYTE

    IF indentSize < 1 THEN indentSize = 4
    IF keywordStyle = 0 THEN keywordStyle = 1

    FOR i = 1 TO LEN(sourceText)
        c = ASC(sourceText, i)
        IF c = 13 THEN
            IF i < LEN(sourceText) _ANDALSO ASC(sourceText, i + 1) = 10 THEN i = i + 1
            normalized = normalized + CHR$(10)
        ELSE
            normalized = normalized + CHR$(c)
        END IF
    NEXT

    lineCount = 0
    REDIM lines(1 TO 32) AS STRING
    startPos = 1
    FOR i = 1 TO LEN(normalized)
        IF ASC(normalized, i) = 10 THEN
            lineCount = lineCount + 1
            IF lineCount > UBOUND(lines) THEN REDIM _PRESERVE lines(1 TO UBOUND(lines) + 32) AS STRING
            lines(lineCount) = MID$(normalized, startPos, i - startPos)
            startPos = i + 1
        END IF
    NEXT
    lineCount = lineCount + 1
    IF lineCount > UBOUND(lines) THEN REDIM _PRESERVE lines(1 TO lineCount) AS STRING
    lines(lineCount) = MID$(normalized, startPos)

    codeIndentLevel = 0
    ppIndentLevel = 0
    FOR i = 1 TO lineCount
        lineText = RTRIM$(lines(i))
        lineText = LTRIM$(lineText)
        isPreproc = __Formatter_IsPreprocessorLine(lineText)

        IF autoIndent THEN
            currentCodeIndent = codeIndentLevel
            currentPPIndent = ppIndentLevel

            IF isPreproc THEN
                IF __Formatter_ShouldPreprocDedent(lineText) THEN currentPPIndent = currentPPIndent - 1
            ELSE
                IF __Formatter_ShouldDedent(lineText) THEN currentCodeIndent = currentCodeIndent - 1
            END IF

            IF currentCodeIndent < 0 THEN currentCodeIndent = 0
            IF currentPPIndent < 0 THEN currentPPIndent = 0
            currentIndent = currentCodeIndent + currentPPIndent
        ELSE
            currentIndent = 0
        END IF

        lineText = Formatter_FormatLineLive(lineText, keywordStyle)

        IF LEN(formatted) > 0 THEN formatted = formatted + CHR$(10)
        IF LEN(lineText) > 0 THEN
            formatted = formatted + SPACE$(currentIndent * indentSize) + lineText
        END IF

        IF autoIndent THEN
            IF isPreproc THEN
                ppIndentLevel = currentPPIndent
                IF __Formatter_ShouldPreprocIndentAfter(lineText) THEN ppIndentLevel = ppIndentLevel + 1
            ELSE
                codeIndentLevel = currentCodeIndent
                IF __Formatter_ShouldIndentAfter(lineText) THEN codeIndentLevel = codeIndentLevel + 1
            END IF
        END IF
    NEXT

    Formatter_FormatText = formatted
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

    DIM sourceText AS STRING
    DIM formattedText AS STRING
    DIM f AS LONG

    sourceText = _READFILE$(sourceFile)
    formattedText = Formatter_FormatText(sourceText, _IIF(CLI_FormatKeywordStyle = 0, 1, CLI_FormatKeywordStyle), CLI_FormatAutoIndent, CLI_FormatAutoIndentSize)

    f = FREEFILE
    OPEN outputFile FOR OUTPUT AS #f
    PRINT #f, formattedText;
    CLOSE #f

    Logger_Info "Formatting finished successfully."
END SUB
