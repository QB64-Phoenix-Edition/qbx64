$CONSOLE:ONLY

STATIC DEF FNCount%
    STATIC c%
    c% = c% + 1
    FNCount% = c%
END DEF

PRINT FNCount%
PRINT FNCount%
PRINT FNCount%

SYSTEM
