$CONSOLE:ONLY

SUB Mutate (BYREF x%)
    x% = x% + 1
    _ECHO "inside:"; x%
END SUB

SUB Proxy (CONST BYREF p%)
    Mutate p%
    _ECHO "after:"; p%
END SUB

Proxy 10

SYSTEM
