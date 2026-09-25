$CONSOLE:ONLY
' CALL ABSOLUTE is a legacy DOS statement that accesses computer interrupt registers.
' In QBX64 it throws runtime error 80 (Feature removed) when executed.

ON ERROR GOTO Handler

DIM trappedCount AS INTEGER
trappedCount = 0

' Test 1: Single argument syntax
CALL ABSOLUTE(100)

' Test 2: Extended syntax with multiple arguments
DIM a AS INTEGER, b AS STRING, c AS LONG
a = 1: b = "test": c = 12345
CALL ABSOLUTE(a, b, c, 100)

' Test 3: Bare statement syntax (without CALL keyword)
ABSOLUTE a, 100

IF trappedCount = 3 THEN
    _ECHO "PASS"
ELSE
    _ECHO "FAIL: trapped "; trappedCount; " times instead of 3"
END IF
SYSTEM

Handler:
IF ERR = 80 AND _ERRORMESSAGE$ = "Feature removed" THEN
    trappedCount = trappedCount + 1
    RESUME NEXT
END IF
_ECHO "Unexpected error:"; ERR; _ERRORMESSAGE$
SYSTEM 1
