$CONSOLE:ONLY

DEF FNAdd% (BYVAL x% = 1, BYVAL y% = 2)
    FNAdd% = x% + y%
END DEF

_ECHO FNAdd%()
_ECHO FNAdd%(10)
_ECHO FNAdd%(10, 20)

SYSTEM
