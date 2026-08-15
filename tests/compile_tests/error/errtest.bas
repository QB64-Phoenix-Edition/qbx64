$CONSOLE:ONLY

' Tests ON ERROR GOTO _NEWHANDLER / _LASTHANDLER push-pop semantics.
' Each handler announces which handler was active when the error fired.
' All error handlers are placed after SYSTEM to avoid confusing the code generator.

ON ERROR GOTO mainHandler
PRINT "main: before error"
ERROR 5
PRINT "main: after error"

NormalTest
PRINT "main: after NormalTest"
ERROR 5
PRINT "main: back to main handler"

RecursiveTest 3
PRINT "main: after RecursiveTest"
ERROR 5
PRINT "main: back to main handler again"

SYSTEM

'-----------------------------------------------------------------------
mainHandler:
PRINT "  handler=main"
RESUME NEXT

nSubHandler:
PRINT "  handler=nSub"
RESUME NEXT

rSubHandler:
PRINT "  handler=rSub"
RESUME NEXT

'-----------------------------------------------------------------------
SUB NormalTest
    PRINT "NormalTest: start"
    ON ERROR GOTO _NEWHANDLER nSubHandler
    ERROR 5
    PRINT "NormalTest: after nSub"
    ON ERROR GOTO _LASTHANDLER
    ERROR 5
    PRINT "NormalTest: end"
END SUB

SUB RecursiveTest (n AS INTEGER)
    ON ERROR GOTO _NEWHANDLER rSubHandler
    PRINT "RecursiveTest("; n; "): start"
    ERROR 5
    PRINT "RecursiveTest("; n; "): after rSub"
    IF n > 1 THEN RecursiveTest n - 1
    ON ERROR GOTO _LASTHANDLER
    ERROR 5
    PRINT "RecursiveTest("; n; "): end"
END SUB

