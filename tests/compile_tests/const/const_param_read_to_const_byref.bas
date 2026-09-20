$CONSOLE:ONLY

SUB Inner (CONST BYREF x%)
    _ECHO "inner:"; x%
END SUB

SUB Outer (CONST BYREF p%)
    Inner p%
    _ECHO "outer:"; p%
END SUB

Outer 99

SYSTEM
