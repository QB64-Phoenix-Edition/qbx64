$CONSOLE:ONLY

$IF WIN THEN

i& = _SCREENIMAGE
IF i& < -1 THEN
    _ECHO "Screen image handle valid"
ELSE
    _ECHO "Screen image handle invalid"
END IF
SYSTEM

$ELSE

' We can't do _SCREENIMAGE on Linux or Mac OS build agents, but we can still test
' that it compiles.
_ECHO "Screen image handle valid"
SYSTEM

$END IF
