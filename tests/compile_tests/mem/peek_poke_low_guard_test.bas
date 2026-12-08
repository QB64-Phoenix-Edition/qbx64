$CONSOLE:ONLY
' Verify that PEEK and POKE raise Error 80 (Feature removed) for legacy DOS
' offsets in both unsigned and sign-extended forms.

ON ERROR GOTO Handler

DIM trappedCount AS INTEGER
trappedCount = 0

' Legacy BIOS keyboard flag offset.
DIM b AS INTEGER
b = PEEK(&H417)

' The VGA word can be written as a signed INTEGER or a positive LONG.
DIM legacyOffset AS INTEGER
legacyOffset = &HA000
b = PEEK(legacyOffset)
POKE &HA000, 15
POKE &HA000&, 15

' Boundaries of the sign-extended range and the largest unsigned DOS offset.
b = PEEK(&H8000)
POKE &HFFFF, 15
b = PEEK(&HFFFF&)

' Null address in both operations.
b = PEEK(0)
POKE 0, 0

IF trappedCount = 9 THEN
    _ECHO "PASS"
ELSE
    _ECHO "FAIL: trapped "; trappedCount; " times instead of 9"
    SYSTEM 1
END IF
SYSTEM

Handler:
IF ERR = 80 AND _ERRORMESSAGE$ = "Feature removed" THEN
    trappedCount = trappedCount + 1
    RESUME NEXT
END IF
_ECHO "Unexpected error:"; ERR; _ERRORMESSAGE$
SYSTEM 1
