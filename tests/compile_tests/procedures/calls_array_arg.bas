$CONSOLE:ONLY

SUB DoubleElements (arr() AS INTEGER)
    FOR i = 1 TO 3
        arr(i) = arr(i) * 2
    NEXT i
END SUB

DIM numbers(1 TO 3) AS INTEGER
numbers(1) = 10
numbers(2) = 20
numbers(3) = 30

CALLS DoubleElements(numbers())

FOR i = 1 TO 3
    _ECHO numbers(i);
NEXT i
_ECHO
SYSTEM
