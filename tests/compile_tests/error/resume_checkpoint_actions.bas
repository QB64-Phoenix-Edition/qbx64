$CONSOLE:ONLY
OPTION _EXPLICIT

DIM divisor AS LONG, quotient AS LONG
ON ERROR GOTO Recover
quotient = 10 \ divisor
_ECHO "result:" + STR$(quotient)
ERROR 5: _ECHO "after ERROR on the same line"
ERROR 9
_ECHO "unexpected fall-through"
Finished:
_ECHO "after labelled resume"
SYSTEM

Recover:
_ECHO "handled:" + STR$(ERR)
IF ERR = 11 THEN
    divisor = 2
    RESUME
END IF
IF ERR = 9 THEN RESUME Finished
RESUME NEXT
