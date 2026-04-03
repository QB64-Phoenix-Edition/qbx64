PRINT "Start"
x% = 5

IF x% > 3 THEN GOTO skip_calculation

PRINT "Computing..."
x% = x% + 10

skip_calculation:
PRINT "X = "; x%
PRINT "Done"
