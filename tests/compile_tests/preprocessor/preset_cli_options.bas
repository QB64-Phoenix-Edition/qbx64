$IF _EXPLICIT_ <> TRUE OR _EXPLICITARRAY_ <> TRUE OR _DEBUG_ <> TRUE THEN
    $ERROR Compiler options should define their presets before any source statement
$END IF

$CONSOLE:ONLY
_ECHO "ok"
SYSTEM
