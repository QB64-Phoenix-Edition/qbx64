$CONSOLE:ONLY

ON SIGNAL(5) GOSUB sighand
SIGNAL(5) ON

SIGNAL 5
_ECHO "Unregistering handler"
ON SIGNAL(5) GOSUB 0
SIGNAL 5
_ECHO "Done"
SYSTEM

sighand:
_ECHO "Handled once"
RETURN
