$CONSOLE:ONLY

DEF FNAdd% (a%, b%) = a% + b%

DIM result%
result% = Test%
PRINT result%

SYSTEM

FUNCTION Test%
    Test% = FNAdd%(2, 3)
END FUNCTION
