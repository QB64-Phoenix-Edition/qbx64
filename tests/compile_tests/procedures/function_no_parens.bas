$CONSOLE:ONLY

DIM SHARED counter AS INTEGER

FUNCTION NoArgs%
    counter = counter + 1
    NoArgs% = 10
END FUNCTION

FUNCTION DefaultArgs% (BYVAL a AS INTEGER = 2, BYVAL b AS INTEGER = 3)
    counter = counter + 1
    DefaultArgs% = a + b
END FUNCTION

DEF FNDefNoArgs%
    counter = counter + 1
    FNDefNoArgs% = 20
END DEF

DEF FNDefDefault% (BYVAL a AS INTEGER = 4)
    counter = counter + 1
    FNDefDefault% = a
END DEF

counter = 0

_ECHO NoArgs%
_ECHO DefaultArgs%
_ECHO FNDefNoArgs%
_ECHO FNDefDefault%

CALL NoArgs%
CALL DefaultArgs%
CALL FNDefNoArgs%
CALL FNDefDefault%

_ECHO counter
SYSTEM
