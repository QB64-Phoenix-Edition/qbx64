$CONSOLE:ONLY
DIM a AS LONG: a = 100
SELECT EVERYCASE a
    CASE 10
        _ECHO "10"
    CASE 100
        _ECHO "100-first"
        EXIT CASE
        _ECHO "unreachable-case"
    CASE IS < 150
        _ECHO "<150"
    CASE 50 TO 150
        _ECHO "50..150"
    CASE ELSE
        _ECHO "else"
END SELECT

DIM b AS LONG: b = 1
SELECT EVERYCASE b
    CASE 1
        _ECHO "b1"
        DIM i AS LONG
        FOR i = 1 TO 5
            IF i = 2 THEN EXIT SELECT
        NEXT
    CASE IS > 0
        _ECHO "should-not-run-after-exit-select"
    CASE ELSE
        _ECHO "should-not-run-else"
END SELECT

DIM c AS LONG: c = 999
SELECT EVERYCASE c
    CASE 1 TO 10
        _ECHO "range"
    CASE ELSE
        _ECHO "c-else"
END SELECT
SYSTEM
