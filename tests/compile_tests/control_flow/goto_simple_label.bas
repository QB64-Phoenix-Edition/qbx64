$CONSOLE:ONLY

PRINT "Testing simple GOTO"
x% = 5
GOTO skip_calc

PRINT "This should be skipped"
x% = x% + 10

skip_calc:
PRINT "x = "; x%

SYSTEM
