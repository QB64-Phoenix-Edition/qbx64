$CONSOLE:ONLY

ON TIMER(0.1) GOSUB MyBaseTimer
TIMER ON

DIM SHARED fired AS INTEGER
fired = 0

DIM start AS DOUBLE
start = TIMER
DO
    IF fired > 0 THEN EXIT DO
    IF TIMER - start > 2 THEN EXIT DO
    _LIMIT 100
LOOP

TIMER OFF
TIMER STOP

IF fired > 0 THEN
    PRINT "Base timer fired"
ELSE
    PRINT "Base timer failed"
END IF
SYSTEM

MyBaseTimer:
fired = fired + 1
RETURN
