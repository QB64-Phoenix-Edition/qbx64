FUNCTION Bump% (x AS INTEGER)
    x = x + 1
    Bump% = x
END FUNCTION

n% = 10
_ECHO Bump%(n%)
_ECHO n%
SYSTEM
