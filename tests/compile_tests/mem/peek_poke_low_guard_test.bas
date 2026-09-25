$CONSOLE:ONLY
' Verify that PEEK and POKE with low/legacy DOS addresses (< 0x10000)
' raise Error 80 (Feature removed) instead of crashing with a hardware segfault.

ON ERROR GOTO Handler

DIM trappedCount AS INTEGER
trappedCount = 0

' Test 1: PEEK on legacy BIOS keyboard flag address (&H417)
DIM b AS INTEGER
b = PEEK(&H417)

' Test 2: POKE on legacy VGA address (&HA000)
POKE &HA000, 15

' Test 3: PEEK on address 0
b = PEEK(0)

' Test 4: POKE on address 0
POKE 0, 0

IF trappedCount = 4 THEN
    _ECHO "PASS"
ELSE
    _ECHO "FAIL: trapped "; trappedCount; " times instead of 4"
END IF
SYSTEM

Handler:
IF ERR = 80 AND _ERRORMESSAGE$ = "Feature removed" THEN
    trappedCount = trappedCount + 1
    RESUME NEXT
END IF
_ECHO "Unexpected error:"; ERR; _ERRORMESSAGE$
SYSTEM 1
