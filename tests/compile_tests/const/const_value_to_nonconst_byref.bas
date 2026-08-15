$CONSOLE:ONLY

CONST x% = 5

SUB Mutate (BYREF y%)
    y% = y% + 1
    PRINT "inside:"; y%
END SUB

Mutate x%
PRINT "after:"; x%

SYSTEM
