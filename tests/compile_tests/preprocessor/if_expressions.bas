$CONSOLE:ONLY
$LET X = -5 + 3
$LET Y = NOT 0
$LET S = 'A' + 'B'
$IF X = -2 THEN
_ECHO "neg"
$END IF
$IF Y = -1 THEN
_ECHO "not0"
$END IF
$IF S = 'AB' THEN
_ECHO "concat"
$END IF
$IF 'a' < 'b' THEN
_ECHO "strlt"
$END IF
$IF (1 = 1) AND (2 = 2) OR (0 = 1) THEN
_ECHO "andor"
$END IF
$IF NOT (X = 0) THEN
_ECHO "notexpr"
$END IF
SYSTEM
