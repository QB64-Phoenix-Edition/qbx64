$CONSOLE:ONLY

SUB Mutate (BYREF x%)
    x% = x% + 1
    PRINT "inside:"; x%
END SUB

SUB Proxy (CONST BYREF p%)
    Mutate p%
    PRINT "after:"; p%
END SUB

Proxy 10

SYSTEM
