$CONSOLE:ONLY

SUB Inner (CONST BYREF x%)
    PRINT "inner:"; x%
END SUB

SUB Outer (CONST BYREF p%)
    Inner p%
    PRINT "outer:"; p%
END SUB

Outer 99

SYSTEM
