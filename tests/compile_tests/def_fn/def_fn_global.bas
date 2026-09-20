$CONSOLE:ONLY

DIM SHARED g%
g% = 100

DEF FNAddGlobal% (x%)
    FNAddGlobal% = x% + g%
END DEF

_ECHO FNAddGlobal%(5)

SYSTEM
