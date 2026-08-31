$INCLUDEONCE

' Simple INI file reader/writer for settings/config.ini.
' Path is set by IDESettings_Init via IDEConfig_SetFile.
' Falls back to _STARTDIR$ + "settings/config.ini" if not set.

DIM SHARED __IDEConfig_FilePath AS STRING

SUB IDEConfig_SetFile (BYVAL filePath AS STRING)
    __IDEConfig_FilePath = filePath
END SUB

FUNCTION __IDEConfig_ResolvedPath$ ()
    DIM sep AS STRING
    DIM result AS STRING

    IF LEN(__IDEConfig_FilePath) > 0 THEN
        result = __IDEConfig_FilePath
    ELSE
        IF INSTR(UCASE$(_OS$), "WIN") > 0 THEN
            sep = "\"
        ELSE
            sep = "/"
        END IF
        result = _STARTDIR$ + sep + "settings" + sep + "config.ini"
    END IF
    __IDEConfig_ResolvedPath = result
END FUNCTION

' Reads a key from a section.  Returns _TRUE if found; value is set to
' the trimmed, unquoted value.  Returns _FALSE and leaves value="" otherwise.
FUNCTION IDEConfig_Read%% (BYVAL section AS STRING, BYVAL cfgKey AS STRING, BYVAL value AS STRING)
    DIM filePath AS STRING
    DIM fh AS LONG
    DIM lineText AS STRING
    DIM sectionHdr AS STRING
    DIM inSect AS _BYTE
    DIM eqPos AS LONG
    DIM lineKey AS STRING

    value = ""
    filePath = __IDEConfig_ResolvedPath
    IF NOT _FILEEXISTS(filePath) THEN EXIT FUNCTION

    sectionHdr = UCASE$("[" + section + "]")
    inSect = _FALSE

    fh = FREEFILE
    OPEN filePath FOR INPUT AS #fh

    DO WHILE NOT EOF(fh)
        LINE INPUT #fh, lineText
        lineText = _TRIM$(lineText)

        IF LEN(lineText) = 0 THEN
            ' blank line — continue
        ELSEIF LEFT$(lineText, 1) = ";" _ORELSE LEFT$(lineText, 1) = "'" THEN
            ' comment — continue
        ELSEIF LEFT$(lineText, 1) = "[" THEN
            IF UCASE$(lineText) = sectionHdr THEN
                inSect = _TRUE
            ELSEIF inSect THEN
                EXIT DO
            END IF
        ELSEIF inSect THEN
            eqPos = INSTR(lineText, "=")
            IF eqPos > 0 THEN
                lineKey = _TRIM$(LEFT$(lineText, eqPos - 1))
                IF UCASE$(lineKey) = UCASE$(cfgKey) THEN
                    value = _TRIM$(MID$(lineText, eqPos + 1))
                    IF LEFT$(value, 1) = CHR$(34) _ANDALSO RIGHT$(value, 1) = CHR$(34) THEN
                        value = MID$(value, 2, LEN(value) - 2)
                    END IF
                    CLOSE #fh
                    IDEConfig_Read = _TRUE
                    EXIT FUNCTION
                END IF
            END IF
        END IF
    LOOP

    CLOSE #fh
END FUNCTION

' Writes key=value in section.  Creates file/section/key as needed.
' Existing key is updated in-place.
SUB IDEConfig_Write (BYVAL section AS STRING, BYVAL cfgKey AS STRING, BYVAL value AS STRING)
    DIM filePath AS STRING
    DIM fh AS LONG
    DIM lineText AS STRING
    DIM trimLine AS STRING
    DIM sectionHdr AS STRING
    DIM lineCount AS LONG
    DIM i AS LONG
    DIM sectionLine AS LONG
    DIM keyLine AS LONG
    DIM nextSectLine AS LONG
    DIM eqPos AS LONG
    DIM lineKey AS STRING
    DIM newEntry AS STRING
    DIM insertAt AS LONG
    REDIM allLines(1 TO 512) AS STRING

    filePath = __IDEConfig_ResolvedPath
    sectionHdr = "[" + section + "]"
    lineCount = 0

    IF _FILEEXISTS(filePath) THEN
        fh = FREEFILE
        OPEN filePath FOR INPUT AS #fh
        DO WHILE NOT EOF(fh)
            LINE INPUT #fh, lineText
            lineCount = lineCount + 1
            IF lineCount > UBOUND(allLines) THEN
                REDIM _PRESERVE allLines(1 TO lineCount + 256) AS STRING
            END IF
            allLines(lineCount) = lineText
        LOOP
        CLOSE #fh
    END IF

    sectionLine = 0
    keyLine = 0
    nextSectLine = 0

    FOR i = 1 TO lineCount
        trimLine = _TRIM$(allLines(i))

        IF LEFT$(trimLine, 1) = "[" THEN
            IF UCASE$(trimLine) = UCASE$(sectionHdr) THEN
                sectionLine = i
            ELSEIF sectionLine > 0 _ANDALSO nextSectLine = 0 THEN
                nextSectLine = i
            END IF
        END IF

        IF sectionLine > 0 _ANDALSO keyLine = 0 _ANDALSO (nextSectLine = 0 _ORELSE i < nextSectLine) THEN
            eqPos = INSTR(trimLine, "=")
            IF eqPos > 0 THEN
                lineKey = _TRIM$(LEFT$(trimLine, eqPos - 1))
                IF UCASE$(lineKey) = UCASE$(cfgKey) THEN
                    keyLine = i
                END IF
            END IF
        END IF
    NEXT

    newEntry = cfgKey + "=" + value

    IF keyLine > 0 THEN
        allLines(keyLine) = newEntry
    ELSEIF sectionLine > 0 THEN
        insertAt = _IIF(nextSectLine > 0, nextSectLine, lineCount + 1)
        lineCount = lineCount + 1
        REDIM _PRESERVE allLines(1 TO lineCount + 4) AS STRING
        FOR i = lineCount TO insertAt + 1 STEP -1
            allLines(i) = allLines(i - 1)
        NEXT
        allLines(insertAt) = newEntry
    ELSE
        IF lineCount > 0 _ANDALSO LEN(_TRIM$(allLines(lineCount))) > 0 THEN
            lineCount = lineCount + 1
            IF lineCount > UBOUND(allLines) THEN REDIM _PRESERVE allLines(1 TO lineCount + 4) AS STRING
            allLines(lineCount) = ""
        END IF
        lineCount = lineCount + 1
        IF lineCount > UBOUND(allLines) THEN REDIM _PRESERVE allLines(1 TO lineCount + 4) AS STRING
        allLines(lineCount) = sectionHdr
        lineCount = lineCount + 1
        IF lineCount > UBOUND(allLines) THEN REDIM _PRESERVE allLines(1 TO lineCount + 4) AS STRING
        allLines(lineCount) = newEntry
    END IF

    fh = FREEFILE
    OPEN filePath FOR OUTPUT AS #fh
    FOR i = 1 TO lineCount
        PRINT #fh, allLines(i)
    NEXT
    CLOSE #fh
END SUB
