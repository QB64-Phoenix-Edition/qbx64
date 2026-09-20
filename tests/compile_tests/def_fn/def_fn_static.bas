$CONSOLE:ONLY

DEF FNCount%
    STATIC c%
    c% = c% + 1
    FNCount% = c%
END DEF

_ECHO FNCount%
_ECHO FNCount%
_ECHO FNCount%

SYSTEM
