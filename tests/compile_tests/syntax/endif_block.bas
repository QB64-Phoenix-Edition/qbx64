$CONSOLE:ONLY
DIM x AS LONG: x = 5
IF x > 0 THEN
    _ECHO "positive"
ENDIF
IF x < 0 THEN
    _ECHO "neg"
ELSE
    _ECHO "nonneg"
ENDIF
SYSTEM
