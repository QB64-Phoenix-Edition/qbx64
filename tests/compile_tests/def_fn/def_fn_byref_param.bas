$CONSOLE:ONLY

DEF FNInc% (BYREF x%)
    x% = x% + 1
    FNInc% = x%
END DEF

DIM a%
a% = 5
_ECHO FNInc%(a%)
_ECHO a%

SYSTEM
