$CONSOLE:ONLY

_ECHO "Testing simple GOTO"
x% = 5
GOTO skip_calc

_ECHO "This should be skipped"
x% = x% + 10

skip_calc:
_ECHO "x = "; x%

SYSTEM
