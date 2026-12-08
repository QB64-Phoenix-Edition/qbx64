$CONSOLE:ONLY
OPTION _EXPLICIT

'$INCLUDE: 'predefined_booleans_guard.bi'
'$INCLUDE: 'predefined_booleans_guard.bi'

$IF TRUE = DEFINED AND FALSE = DEFINED AND DEFINED(True) AND DEFINED(False) THEN
$ELSE
    $ERROR Expected TRUE and FALSE to be defined
$END IF

$IF TRUE = UNDEFINED OR FALSE = UNDEFINED OR UNDEFINED(TRUE) OR UNDEFINED(FALSE) THEN
    $ERROR Unexpected undefined Boolean constant
$END IF

$IF TRUE <> -1 OR FALSE <> 0 THEN
    $ERROR Unexpected preprocessor Boolean value
$END IF

$IF TRUE = DEFINED(FALSE) AND FALSE = UNDEFINED(TRUE) THEN
$ELSE
    $ERROR Definition functions must work as comparison operands
$END IF

CONST FALSE = 0, TRUE = NOT FALSE
IF TRUE = -1 AND FALSE = 0 THEN _ECHO "ok"
SYSTEM
