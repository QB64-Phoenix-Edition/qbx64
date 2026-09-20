$CONSOLE:ONLY

CONST x% = 5

SUB Mutate (BYREF y%)
    y% = y% + 1
    _ECHO "inside:"; y%
END SUB

Mutate x%
_ECHO "after:"; x%

SYSTEM
