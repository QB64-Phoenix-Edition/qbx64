$CONSOLE:ONLY

DIM SHARED g%
g% = 100

DEF FNAddGlobal% (x%)
    FNAddGlobal% = x% + g%
END DEF

PRINT FNAddGlobal%(5)

SYSTEM
