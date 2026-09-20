'Test to prove vWatch availability and the pre-compiler state flag.

$DEBUG
$CONSOLE:ONLY

$IF _DEBUG_ THEN
    _ECHO "Compiling with $DEBUG features enabled."
$ELSE
    _ECHO "Compiling without $DEBUG features."
$END IF

SYSTEM

