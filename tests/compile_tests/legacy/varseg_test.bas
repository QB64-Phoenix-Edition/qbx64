$CONSOLE:ONLY
' VARSEG is a legacy DOS function that returns the segment of a variable.
' In QBX64 it throws runtime error 80 (Feature removed) when executed.

ON ERROR GOTO Handler

DIM trappedCount AS INTEGER
trappedCount = 0

DIM x AS INTEGER
x = 42

DIM s AS _OFFSET
s = VARSEG(x)

IF trappedCount = 1 THEN
    _ECHO "PASS"
ELSE
    _ECHO "FAIL: trapped "; trappedCount; " times instead of 1"
END IF
SYSTEM

Handler:
IF ERR = 80 AND _ERRORMESSAGE$ = "Feature removed" THEN
    trappedCount = trappedCount + 1
    RESUME NEXT
END IF
_ECHO "Unexpected error:"; ERR; _ERRORMESSAGE$
SYSTEM 1
