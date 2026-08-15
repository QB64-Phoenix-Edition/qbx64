$CONSOLE:ONLY

$IF WIN THEN

i& = _SCREENIMAGE
IF i& < -1 THEN
    PRINT "Screen image handle valid"
ELSE
    PRINT "Screen image handle invalid"
END IF
SYSTEM

$ELSE

' We can't do _SCREENIMAGE on Linux or Mac OS build agents, but we can still test
' that it compiles.
PRINT "Screen image handle valid"
SYSTEM

$END IF
