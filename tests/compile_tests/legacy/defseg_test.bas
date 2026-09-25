$CONSOLE:ONLY
' DEF SEG is a legacy DOS statement that defines a memory segment.
' In QBX64 it throws runtime error 80 (Feature removed) when executed.

ON ERROR GOTO Handler

DIM trappedCount AS INTEGER
trappedCount = 0

' Test 1: DEF SEG with address
DEF SEG = &HA000

' Test 2: DEF SEG without argument (reset)
DEF SEG

IF trappedCount = 2 THEN
    _ECHO "PASS"
ELSE
    _ECHO "FAIL: trapped "; trappedCount; " times instead of 2"
END IF
SYSTEM

Handler:
IF ERR = 80 AND _ERRORMESSAGE$ = "Feature removed" THEN
    trappedCount = trappedCount + 1
    RESUME NEXT
END IF
_ECHO "Unexpected error:"; ERR; _ERRORMESSAGE$
SYSTEM 1
