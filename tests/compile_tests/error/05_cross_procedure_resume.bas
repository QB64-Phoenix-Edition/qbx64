$CONSOLE:ONLY
OPTION _EXPLICIT
DIM SHARED errCaught AS INTEGER

PRINT "Starting test..."
ON ERROR GOTO handler

CALL TriggerError
PRINT "errCaught ="; errCaught

PRINT "Falling through to handler..."
handler:
PRINT "Inside handler!"
errCaught = errCaught + 1
RESUME NEXT

SYSTEM

SUB TriggerError ()
    ERROR 5
END SUB
