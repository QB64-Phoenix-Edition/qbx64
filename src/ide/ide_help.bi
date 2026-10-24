$INCLUDEONCE

'$INCLUDE:'ide_state.bi'
'$INCLUDE:'ide_buffer.bi'

FUNCTION __IDEHelp_HelpDir$ ()
    IF INSTR(UCASE$(_OS$), "WIN") > 0 THEN
        __IDEHelp_HelpDir = "internal\help\"
    ELSE
        __IDEHelp_HelpDir = "internal/help/"
    END IF
END FUNCTION

FUNCTION __IDEHelp_Hex2$ (BYVAL value AS LONG)
    DIM hexText AS STRING

    hexText = HEX$(value)
    IF LEN(hexText) < 2 THEN hexText = "0" + hexText
    __IDEHelp_Hex2 = hexText
END FUNCTION

FUNCTION __IDEHelp_Encode$ (BYVAL topic AS STRING)
    DIM result AS STRING
    DIM i AS LONG
    DIM c AS LONG
    DIM ch AS STRING

    FOR i = 1 TO LEN(topic)
        c = ASC(topic, i)
        ch = MID$(topic, i, 1)

        SELECT CASE c
            CASE 32
                result = result + "_"
            CASE 34, 36, 37, 38, 42, 43, 47, 58, 60, 62, 63, 92, 124
                result = result + "%" + __IDEHelp_Hex2(c)
            CASE ELSE
                result = result + ch
        END SELECT
    NEXT

    __IDEHelp_Encode = result
END FUNCTION

FUNCTION __IDEHelp_LastSeg$ (BYVAL body AS STRING)
    DIM splitPos AS LONG
    DIM scanPos AS LONG

    splitPos = 0
    scanPos = INSTR(body, "|")
    DO WHILE scanPos > 0
        splitPos = scanPos
        scanPos = INSTR(scanPos + 1, body, "|")
    LOOP

    IF splitPos = 0 THEN
        __IDEHelp_LastSeg = body
    ELSE
        __IDEHelp_LastSeg = MID$(body, splitPos + 1)
    END IF
END FUNCTION

FUNCTION __IDEHelp_LTrim$ (BYVAL text AS STRING)
    DIM startPos AS LONG

    startPos = 1
    DO WHILE startPos <= LEN(text)
        IF MID$(text, startPos, 1) = " " _ORELSE MID$(text, startPos, 1) = CHR$(9) THEN
            startPos = startPos + 1
        ELSE
            EXIT DO
        END IF
    LOOP

    __IDEHelp_LTrim = MID$(text, startPos)
END FUNCTION

FUNCTION __IDEHelp_RTrim$ (BYVAL text AS STRING)
    DIM endPos AS LONG

    endPos = LEN(text)
    DO WHILE endPos > 0
        IF MID$(text, endPos, 1) = " " _ORELSE MID$(text, endPos, 1) = CHR$(9) THEN
            endPos = endPos - 1
        ELSE
            EXIT DO
        END IF
    LOOP

    __IDEHelp_RTrim = LEFT$(text, endPos)
END FUNCTION

FUNCTION __IDEHelp_FormatTpl$ (BYVAL body AS STRING)
    DIM upperBody AS STRING
    DIM splitPos AS LONG
    DIM secondPos AS LONG

    upperBody = UCASE$(body)

    SELECT CASE upperBody
        CASE "QBDLDATE", "QBDLTIME"
            EXIT FUNCTION
        CASE "PAGESYNTAX"
            __IDEHelp_FormatTpl = "Syntax"
            EXIT FUNCTION
        CASE "PAGEPARAMETERS"
            __IDEHelp_FormatTpl = "Parameters"
            EXIT FUNCTION
        CASE "PAGEDESCRIPTION"
            __IDEHelp_FormatTpl = "Description"
            EXIT FUNCTION
        CASE "PAGEEXAMPLES"
            __IDEHelp_FormatTpl = "Examples"
            EXIT FUNCTION
        CASE "PAGESEEALSO"
            __IDEHelp_FormatTpl = "See Also"
            EXIT FUNCTION
        CASE "PAGENAVIGATION"
            __IDEHelp_FormatTpl = "Navigation"
            EXIT FUNCTION
        CASE "CODESTART", "OUTPUTSTART"
            __IDEHelp_FormatTpl = "-----"
            EXIT FUNCTION
        CASE "CODEEND", "OUTPUTEND"
            __IDEHelp_FormatTpl = "-----"
            EXIT FUNCTION
    END SELECT

    splitPos = INSTR(body, "|")
    IF splitPos = 0 THEN EXIT FUNCTION

    IF LEFT$(upperBody, 5) = "TEXT|" THEN
        secondPos = INSTR(splitPos + 1, body, "|")
        IF secondPos > splitPos THEN
            __IDEHelp_FormatTpl = MID$(body, splitPos + 1, secondPos - splitPos - 1)
        ELSE
            __IDEHelp_FormatTpl = MID$(body, splitPos + 1)
        END IF
        EXIT FUNCTION
    END IF

    __IDEHelp_FormatTpl = __IDEHelp_LastSeg(body)
END FUNCTION

FUNCTION __IDEHelp_FormatLink$ (BYVAL body AS STRING)
    DIM splitPos AS LONG

    splitPos = INSTR(body, "|")
    IF splitPos > 0 THEN
        __IDEHelp_FormatLink = MID$(body, splitPos + 1)
    ELSE
        __IDEHelp_FormatLink = body
    END IF
END FUNCTION

FUNCTION __IDEHelp_ReplaceAll$ (BYVAL text AS STRING, BYVAL findText AS STRING, BYVAL replText AS STRING)
    DIM result AS STRING
    DIM startPos AS LONG
    DIM foundPos AS LONG

    IF LEN(findText) = 0 THEN
        __IDEHelp_ReplaceAll = text
        EXIT FUNCTION
    END IF

    startPos = 1
    foundPos = INSTR(startPos, text, findText)
    DO WHILE foundPos > 0
        result = result + MID$(text, startPos, foundPos - startPos) + replText
        startPos = foundPos + LEN(findText)
        foundPos = INSTR(startPos, text, findText)
    LOOP

    result = result + MID$(text, startPos)
    __IDEHelp_ReplaceAll = result
END FUNCTION

FUNCTION __IDEHelp_StripMarkup$ (BYVAL rawText AS STRING)
    DIM result AS STRING
    DIM i AS LONG
    DIM closePos AS LONG
    DIM tokenBody AS STRING
    DIM ch AS STRING

    i = 1
    DO WHILE i <= LEN(rawText)
        IF i < LEN(rawText) AND MID$(rawText, i, 2) = "{{" THEN
            closePos = INSTR(i + 2, rawText, "}}")
            IF closePos > 0 THEN
                tokenBody = MID$(rawText, i + 2, closePos - i - 2)
                result = result + __IDEHelp_FormatTpl(tokenBody)
                i = closePos + 2
                _CONTINUE
            END IF
        END IF

        IF i < LEN(rawText) AND MID$(rawText, i, 2) = "[[" THEN
            closePos = INSTR(i + 2, rawText, "]]")
            IF closePos > 0 THEN
                tokenBody = MID$(rawText, i + 2, closePos - i - 2)
                result = result + __IDEHelp_FormatLink(tokenBody)
                i = closePos + 2
                _CONTINUE
            END IF
        END IF

        IF i <= LEN(rawText) - 2 AND MID$(rawText, i, 3) = "'''" THEN
            i = i + 3
            _CONTINUE
        END IF

        IF i <= LEN(rawText) - 1 AND MID$(rawText, i, 2) = "''" THEN
            i = i + 2
            _CONTINUE
        END IF

        ch = MID$(rawText, i, 1)
        result = result + ch
        i = i + 1
    LOOP

    result = __IDEHelp_ReplaceAll(result, "&pi;", "pi")
    result = __IDEHelp_ReplaceAll(result, "&nbsp;", " ")
    result = __IDEHelp_ReplaceAll(result, CHR$(13), "")
    __IDEHelp_StripMarkup = result
END FUNCTION

FUNCTION __IDEHelp_FindFile$ (BYVAL topic AS STRING)
    DIM helpDir AS STRING
    DIM encoded AS STRING
    DIM fileName AS STRING
    DIM needle AS STRING

    helpDir = __IDEHelp_HelpDir
    encoded = __IDEHelp_Encode(UCASE$(topic))

    fileName = _FILES$(helpDir + encoded + "*.txt")
    IF LEN(fileName) > 0 THEN
        __IDEHelp_FindFile = helpDir + fileName
        EXIT FUNCTION
    END IF

    needle = UCASE$(encoded)
    fileName = _FILES$(helpDir + "*.txt")
    DO WHILE LEN(fileName) > 0
        IF LEFT$(UCASE$(fileName), LEN(needle)) = needle THEN
            __IDEHelp_FindFile = helpDir + fileName
            EXIT FUNCTION
        END IF
        fileName = _FILES$
    LOOP
END FUNCTION

SUB __IDEHelp_AddWrapped (BYVAL text AS STRING, BYVAL maxCols AS LONG)
    DIM workText AS STRING
    DIM cutPos AS LONG
    DIM i AS LONG
    DIM tempText AS STRING

    workText = _TRIM$(text)
    IF LEN(workText) = 0 THEN
        IDEState_AddHelpLine ""
        EXIT SUB
    END IF

    DO WHILE LEN(workText) > maxCols
        cutPos = 0
        FOR i = maxCols TO 1 STEP -1
            IF MID$(workText, i, 1) = " " THEN
                cutPos = i
                EXIT FOR
            END IF
        NEXT
        IF cutPos = 0 THEN cutPos = maxCols
        tempText = __IDEHelp_RTrim(LEFT$(workText, cutPos))
        IDEState_AddHelpLine tempText
        tempText = MID$(workText, cutPos + 1)
        workText = __IDEHelp_LTrim(tempText)
    LOOP

    IDEState_AddHelpLine workText
END SUB

SUB IDEHelp_ShowTopic (BYVAL topic AS STRING)
    DIM helpFile AS STRING
    DIM rawText AS STRING
    DIM cleanText AS STRING
    DIM startPos AS LONG
    DIM i AS LONG
    DIM pageLine AS STRING

    IDEState_ClearHelp
    IDEState_ShowPaneMode IDESTATE_PANE_HELP
    IDEState_HelpTopic = topic

    helpFile = __IDEHelp_FindFile(topic)
    IF LEN(helpFile) = 0 THEN
        IDEState_AddHelpLine "No local help found for: " + topic
        IDEState_AddHelpLine ""
        IDEState_AddHelpLine "The cached help set lives in internal/help."
        IDEState_SetStatus "No local help found for " + topic
        EXIT SUB
    END IF

    rawText = _READFILE$(helpFile)
    cleanText = __IDEHelp_StripMarkup(rawText)

    startPos = 1
    FOR i = 1 TO LEN(cleanText)
        IF ASC(cleanText, i) = 10 THEN
            pageLine = MID$(cleanText, startPos, i - startPos)
            __IDEHelp_AddWrapped pageLine, IDEState_PaneRect.w - 4
            startPos = i + 1
        END IF
    NEXT

    IF startPos <= LEN(cleanText) THEN
        pageLine = MID$(cleanText, startPos)
        __IDEHelp_AddWrapped pageLine, IDEState_PaneRect.w - 4
    END IF

    IDEState_SetStatus "Loaded help for " + topic
END SUB

SUB IDEHelp_ShowCurrent
    DIM topic AS STRING

    topic = IDEBuffer_CurrentWord
    IF LEN(topic) = 0 THEN
        topic = _TRIM$(_INPUTBOX$("Help Topic", "Enter a QB64 keyword or topic", ""))
    END IF

    IF LEN(topic) = 0 THEN EXIT SUB
    IDEHelp_ShowTopic topic
END SUB
