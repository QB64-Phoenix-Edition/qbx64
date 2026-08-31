$INCLUDEONCE

'$INCLUDE:'ide_tui.bi'

FUNCTION Tui_AccelStrip$ (BYVAL caption AS STRING)
    DIM i AS LONG
    DIM result AS STRING

    result = ""
    i = 1
    DO WHILE i <= LEN(caption)
        IF MID$(caption, i, 1) = "&" AND i < LEN(caption) THEN
            i = i + 1
            result = result + MID$(caption, i, 1)
        ELSE
            result = result + MID$(caption, i, 1)
        END IF
        i = i + 1
    LOOP
    Tui_AccelStrip = result
END FUNCTION

FUNCTION Tui_AccelChar$ (BYVAL caption AS STRING)
    DIM i AS LONG

    i = 1
    DO WHILE i <= LEN(caption)
        IF MID$(caption, i, 1) = "&" AND i < LEN(caption) THEN
            Tui_AccelChar = MID$(caption, i + 1, 1)
            EXIT FUNCTION
        END IF
        i = i + 1
    LOOP
    Tui_AccelChar = ""
END FUNCTION

SUB Tui_DrawAccelLabel (BYVAL x AS LONG, BYVAL y AS LONG, BYVAL caption AS STRING, BYVAL fg AS LONG, BYVAL accelFg AS LONG, BYVAL bg AS LONG)
    DIM i AS LONG
    DIM cx AS LONG
    DIM ch AS STRING
    DIM skipAmp AS _BYTE

    cx = x
    skipAmp = _FALSE

    FOR i = 1 TO LEN(caption)
        ch = MID$(caption, i, 1)
        IF skipAmp THEN
            Tui_WriteAt cx, y, ch, accelFg, bg
            cx = cx + 1
            skipAmp = _FALSE
        ELSEIF ch = "&" THEN
            skipAmp = _TRUE
        ELSE
            Tui_WriteAt cx, y, ch, fg, bg
            cx = cx + 1
        END IF
    NEXT
END SUB

FUNCTION __Tui_ShortcutToken$ (BYVAL rawText AS STRING)
    DIM i AS LONG
    DIM ch AS STRING
    DIM result AS STRING

    result = ""
    FOR i = 1 TO LEN(rawText)
        ch = MID$(rawText, i, 1)
        IF ch <> " " THEN result = result + ch
    NEXT
    __Tui_ShortcutToken = UCASE$(result)
END FUNCTION

FUNCTION __Tui_ShortcutKeyCodeFromName& (BYVAL keyName AS STRING)
    DIM keyNum AS LONG

    keyName = __Tui_ShortcutToken(keyName)
    IF LEN(keyName) = 0 THEN EXIT FUNCTION

    IF LEFT$(keyName, 1) = "F" AND LEN(keyName) <= 3 THEN
        keyNum = VAL(MID$(keyName, 2))
        SELECT CASE keyNum
            CASE 1: __Tui_ShortcutKeyCodeFromName = _KEY_F1
            CASE 2: __Tui_ShortcutKeyCodeFromName = _KEY_F2
            CASE 3: __Tui_ShortcutKeyCodeFromName = _KEY_F3
            CASE 4: __Tui_ShortcutKeyCodeFromName = _KEY_F4
            CASE 5: __Tui_ShortcutKeyCodeFromName = _KEY_F5
            CASE 6: __Tui_ShortcutKeyCodeFromName = _KEY_F6
            CASE 7: __Tui_ShortcutKeyCodeFromName = _KEY_F7
            CASE 8: __Tui_ShortcutKeyCodeFromName = _KEY_F8
            CASE 9: __Tui_ShortcutKeyCodeFromName = _KEY_F9
            CASE 10: __Tui_ShortcutKeyCodeFromName = _KEY_F10
            CASE 11: __Tui_ShortcutKeyCodeFromName = _KEY_F11
            CASE 12: __Tui_ShortcutKeyCodeFromName = _KEY_F12
        END SELECT
        EXIT FUNCTION
    END IF

    SELECT CASE keyName
        CASE "ESC", "ESCAPE"
            __Tui_ShortcutKeyCodeFromName = 27
        CASE "ENTER", "RETURN"
            __Tui_ShortcutKeyCodeFromName = 13
        CASE "TAB"
            __Tui_ShortcutKeyCodeFromName = 9
        CASE "SPACE"
            __Tui_ShortcutKeyCodeFromName = 32
        CASE "LEFT"
            __Tui_ShortcutKeyCodeFromName = _KEY_LEFT
        CASE "RIGHT"
            __Tui_ShortcutKeyCodeFromName = _KEY_RIGHT
        CASE "UP"
            __Tui_ShortcutKeyCodeFromName = _KEY_UP
        CASE "DOWN"
            __Tui_ShortcutKeyCodeFromName = _KEY_DOWN
        CASE "HOME"
            __Tui_ShortcutKeyCodeFromName = _KEY_HOME
        CASE "END"
            __Tui_ShortcutKeyCodeFromName = _KEY_END
        CASE "PGUP", "PAGEUP"
            __Tui_ShortcutKeyCodeFromName = _KEY_PAGEUP
        CASE "PGDN", "PAGEDOWN"
            __Tui_ShortcutKeyCodeFromName = _KEY_PAGEDOWN
        CASE "INS", "INSERT"
            __Tui_ShortcutKeyCodeFromName = _KEY_INSERT
        CASE "DEL", "DELETE"
            __Tui_ShortcutKeyCodeFromName = _KEY_DELETE
        CASE ELSE
            IF LEN(keyName) = 1 THEN __Tui_ShortcutKeyCodeFromName = ASC(keyName)
    END SELECT
END FUNCTION

SUB Tui_ShortcutParse (BYVAL shortcutText AS STRING, BYVAL keyCode AS LONG, BYVAL altKeyCode AS LONG, BYVAL ctrlRequired AS _BYTE, BYVAL altRequired AS _BYTE, BYVAL shiftRequired AS _BYTE, BYVAL isValid AS _BYTE)
    DIM token AS STRING
    DIM keyName AS STRING
    DIM partStart AS LONG
    DIM partEnd AS LONG

    keyCode = 0
    altKeyCode = 0
    ctrlRequired = _FALSE
    altRequired = _FALSE
    shiftRequired = _FALSE
    isValid = _FALSE

    shortcutText = _TRIM$(shortcutText)
    IF LEN(shortcutText) = 0 THEN EXIT SUB

    partStart = 1
    DO
        partEnd = INSTR(partStart, shortcutText, "+")
        IF partEnd > 0 THEN
            token = MID$(shortcutText, partStart, partEnd - partStart)
        ELSE
            token = MID$(shortcutText, partStart)
        END IF

        token = __Tui_ShortcutToken(token)
        IF token = "CTRL" OR token = "CONTROL" THEN
            ctrlRequired = _TRUE
        ELSEIF token = "ALT" THEN
            altRequired = _TRUE
        ELSEIF token = "SHIFT" THEN
            shiftRequired = _TRUE
        ELSEIF LEN(token) > 0 THEN
            keyName = token
        END IF

        IF partEnd = 0 THEN EXIT DO
        partStart = partEnd + 1
    LOOP

    IF LEN(keyName) = 0 THEN EXIT SUB

    IF ctrlRequired AND LEN(keyName) = 1 THEN
        IF ASC(keyName) >= 65 AND ASC(keyName) <= 90 THEN
            keyCode = ASC(keyName) - 64
        ELSE
            keyCode = __Tui_ShortcutKeyCodeFromName(keyName)
        END IF
    ELSE
        keyCode = __Tui_ShortcutKeyCodeFromName(keyName)
    END IF

    IF altRequired AND LEN(keyName) = 1 THEN altKeyCode = -ASC(UCASE$(keyName))
    IF keyCode <> 0 THEN isValid = _TRUE
END SUB

FUNCTION Tui_ShortcutMatches%% (BYVAL eventKeyCode AS LONG, BYVAL shortcutKeyCode AS LONG, BYVAL shortcutAltKeyCode AS LONG, BYVAL ctrlRequired AS _BYTE, BYVAL altRequired AS _BYTE, BYVAL shiftRequired AS _BYTE, BYVAL ctrlHeld AS _BYTE, BYVAL altHeld AS _BYTE, BYVAL shiftHeld AS _BYTE)
    DIM shortcutChar AS STRING
    DIM eventChar AS STRING

    IF shortcutKeyCode = 0 AND shortcutAltKeyCode = 0 THEN EXIT FUNCTION

    IF altRequired THEN
        IF shortcutAltKeyCode <> 0 _ANDALSO eventKeyCode = shortcutAltKeyCode THEN
            IF ctrlRequired _ANDALSO NOT ctrlHeld THEN EXIT FUNCTION
            IF shiftHeld <> shiftRequired THEN EXIT FUNCTION
            Tui_ShortcutMatches = _TRUE
            EXIT FUNCTION
        END IF
        IF NOT altHeld THEN EXIT FUNCTION
    ELSEIF altHeld THEN
        EXIT FUNCTION
    END IF

    IF ctrlRequired THEN
        IF NOT ctrlHeld THEN
            IF shortcutKeyCode < 1 _ORELSE shortcutKeyCode > 26 THEN EXIT FUNCTION
        END IF
    ELSEIF ctrlHeld THEN
        EXIT FUNCTION
    END IF

    IF shiftHeld <> shiftRequired THEN
        IF shortcutKeyCode >= 65 _ANDALSO shortcutKeyCode <= 90 AND NOT ctrlRequired AND NOT altRequired THEN
            ' Plain alpha keys are matched case-insensitively below.
        ELSE
            EXIT FUNCTION
        END IF
    END IF

    IF eventKeyCode = shortcutKeyCode THEN
        Tui_ShortcutMatches = _TRUE
        EXIT FUNCTION
    END IF

    IF shortcutKeyCode >= 65 _ANDALSO shortcutKeyCode <= 90 _ANDALSO eventKeyCode >= 65 _ANDALSO eventKeyCode <= 122 THEN
        shortcutChar = CHR$(shortcutKeyCode)
        eventChar = UCASE$(CHR$(eventKeyCode))
        IF eventChar = shortcutChar THEN Tui_ShortcutMatches = _TRUE
    END IF
END FUNCTION
