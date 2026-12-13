$CONSOLE:ONLY

$LET AT_MOST = 2 = < 3
$LET AT_LEAST = 2 >	= 3
$LET DISTINCT = 'a < = b' > < 'a <= b'
$IF AT_MOST <> TRUE OR AT_LEAST <> FALSE OR DISTINCT <> TRUE THEN
    $ERROR 'Incorrect comparison result'
$END IF
$IF 2 > = 3 THEN
    $ERROR 'Incorrect comparison in $IF'
$ELSEIF 2 <   = 3 AND 3 =	  > 2 AND 'a' < > 'b' AND VERSION > = 4.7.0 THEN
    _ECHO "preprocessor comparisons"
$ELSE
    $ERROR 'Incorrect comparison in $ELSEIF'
$END IF

CONST belowCap = 2 = < 3
CONST aboveCap = 2 >    = 3
IF belowCap <> -1 OR aboveCap <> 0 THEN SYSTEM 1

DIM a AS INTEGER
a = 2
IF a <	= 3 THEN _ECHO "numeric comparison"
IF (a = > 1) <> -1 OR (a >	< 2) <> 0 THEN SYSTEM 1
IF ("a" < > "b") <> -1 THEN SYSTEM 1 ' < = and = >

SELECT CASE a
    CASE IS =	 > 1
        _ECHO "CASE IS comparison"
    CASE ELSE
        SYSTEM 1
END SELECT

DATA < 	=, _
    ><, "a < = b": IF a =< 3 THEN _ECHO "inline comparison"
READ rawSpaced$, rawReversed$, literal$
IF rawSpaced$ <> "< " + CHR$(9) + "=" OR rawReversed$ <> "><" OR literal$ <> "a < = b" THEN SYSTEM 1
DATA value _ ' underscore belongs to the DATA item
IF a = > 1 THEN READ rawUnderscore$
IF rawUnderscore$ <> "value _" THEN SYSTEM 1
REM Keep < = and = > in this comment
IF (1 << 2) <> 4 OR (8 >> 1) <> 4 THEN SYSTEM 1
SYSTEM
