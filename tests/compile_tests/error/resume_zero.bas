$CONSOLE:ONLY
OPTION _EXPLICIT

DIM divisor AS LONG, quotient AS LONG
ON ERROR GOTO RetryGlobal
quotient = 10 \ divisor
_ECHO "global:" + STR$(quotient)
CheckLocal
SYSTEM

RetryGlobal:
divisor = 2
RESUME 0

SUB CheckLocal
    DIM divisor AS LONG, quotient AS LONG
    ON LOCAL ERROR GOTO RetryLocal
    quotient = 21 \ divisor
    _ECHO "local:" + STR$(quotient)
    EXIT SUB
    RetryLocal:
    divisor = 3
    RESUME 0
END SUB
