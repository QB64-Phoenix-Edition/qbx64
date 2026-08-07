$CONSOLE:ONLY

DEF FNInc% (BYREF x%)
    x% = x% + 1
    FNInc% = x%
END DEF

DIM a%
a% = 5
PRINT FNInc%(a%)
PRINT a%

SYSTEM
