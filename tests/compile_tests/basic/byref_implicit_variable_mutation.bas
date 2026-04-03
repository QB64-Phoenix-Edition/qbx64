FUNCTION Bump% (x AS INTEGER)
    x = x + 1
    Bump% = x
END FUNCTION

n% = 10
PRINT Bump%(n%)
PRINT n%
SYSTEM
