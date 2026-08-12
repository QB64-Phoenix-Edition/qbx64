$CONSOLE:ONLY

DECLARE LIBRARY
    SUB memset(a() AS LONG, BYVAL c AS LONG, BYVAL n AS _OFFSET)
END DECLARE

DIM arr(0 TO 2) AS LONG
arr(0) = 1
arr(1) = 2
arr(2) = 3
memset arr(), 0, 12
PRINT STR$(arr(0))
PRINT STR$(arr(1))
PRINT STR$(arr(2))
SYSTEM
