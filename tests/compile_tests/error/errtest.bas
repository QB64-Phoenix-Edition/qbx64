$CONSOLE:ONLY

' Tests ON ERROR GOTO _NEWHANDLER / _LASTHANDLER push-pop semantics.
' Each handler announces which handler was active when the error fired.
' All error handlers are placed after SYSTEM to avoid confusing the code generator.

ON ERROR GOTO mainHandler
_ECHO "main: before error"
ERROR 5
_ECHO "main: after error"

NormalTest
_ECHO "main: after NormalTest"
ERROR 5
_ECHO "main: back to main handler"

RecursiveTest 3
_ECHO "main: after RecursiveTest"
ERROR 5
_ECHO "main: back to main handler again"

SYSTEM

'-----------------------------------------------------------------------
mainHandler:
_ECHO "  handler=main"
RESUME NEXT

nSubHandler:
_ECHO "  handler=nSub"
RESUME NEXT

rSubHandler:
_ECHO "  handler=rSub"
RESUME NEXT

'-----------------------------------------------------------------------
SUB NormalTest
    _ECHO "NormalTest: start"
    ON ERROR GOTO _NEWHANDLER nSubHandler
    ERROR 5
    _ECHO "NormalTest: after nSub"
    ON ERROR GOTO _LASTHANDLER
    ERROR 5
    _ECHO "NormalTest: end"
END SUB

SUB RecursiveTest (n AS INTEGER)
    ON ERROR GOTO _NEWHANDLER rSubHandler
    _ECHO "RecursiveTest("; n; "): start"
    ERROR 5
    _ECHO "RecursiveTest("; n; "): after rSub"
    IF n > 1 THEN RecursiveTest n - 1
    ON ERROR GOTO _LASTHANDLER
    ERROR 5
    _ECHO "RecursiveTest("; n; "): end"
END SUB

