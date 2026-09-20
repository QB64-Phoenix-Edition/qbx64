$CONSOLE:ONLY

DEF FNAdd% (a%, b%) = a% + b%

DIM result%
result% = Test%
_ECHO result%

SYSTEM

FUNCTION Test%
    Test% = FNAdd%(2, 3)
END FUNCTION
