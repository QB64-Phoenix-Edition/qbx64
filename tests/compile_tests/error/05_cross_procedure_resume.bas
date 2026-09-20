$CONSOLE:ONLY
OPTION _EXPLICIT
DIM SHARED errCaught AS INTEGER

_ECHO "Starting test..."
ON ERROR GOTO handler

CALL TriggerError
_ECHO "errCaught ="; errCaught

_ECHO "Falling through to handler..."
handler:
_ECHO "Inside handler!"
errCaught = errCaught + 1
RESUME NEXT

SYSTEM

SUB TriggerError ()
    ERROR 5
END SUB
