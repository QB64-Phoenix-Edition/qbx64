$CONSOLE:ONLY

SUB AddValues (a AS INTEGER, b AS INTEGER, result AS INTEGER)
    result = a + b
END SUB

x% = 15
y% = 27
res% = 0

CALLS AddValues(x%, y%, res%)

_ECHO "RESULT: "; res%
SYSTEM
