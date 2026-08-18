$CONSOLE:ONLY
DIM t1 AS LONG
DIM t2 AS LONG

t1 = _FREETIMER
PRINT t1
t2 = _FREETIMER
PRINT t2

ON TIMER(t1, 0.1) GOSUB MyTimer1
ON TIMER(t2, 0.1) GOSUB MyTimer2

TIMER(t1) ON
TIMER(t2) ON

DIM SHARED fired1 AS INTEGER
DIM SHARED fired2 AS INTEGER
fired1 = 0
fired2 = 0

' Wait for timers to fire
DIM start AS DOUBLE
start = TIMER
DO
    _LIMIT 100
    IF fired1 > 0 AND fired2 > 0 THEN EXIT DO
    IF TIMER - start > 2 THEN EXIT DO
    _LIMIT 100
LOOP

TIMER(t1) OFF
TIMER(t2) OFF

TIMER(t1) FREE
TIMER(t2) FREE

IF fired1 > 0 AND fired2 > 0 THEN
    PRINT "Timers fired"
ELSE
    PRINT "Timers failed"
END IF
SYSTEM

MyTimer1:
fired1 = fired1 + 1
RETURN

MyTimer2:
fired2 = fired2 + 1
RETURN
