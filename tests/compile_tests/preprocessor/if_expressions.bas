$CONSOLE:ONLY
$LET X = -5 + 3
$LET Y = NOT 0
$LET S = 'A' + 'B'
$IF X = -2 THEN
PRINT "neg"
$END IF
$IF Y = -1 THEN
PRINT "not0"
$END IF
$IF S = 'AB' THEN
PRINT "concat"
$END IF
$IF 'a' < 'b' THEN
PRINT "strlt"
$END IF
$IF (1 = 1) AND (2 = 2) OR (0 = 1) THEN
PRINT "andor"
$END IF
$IF NOT (X = 0) THEN
PRINT "notexpr"
$END IF
SYSTEM
