$CONSOLE:ONLY

ON SIGNAL(5) GOSUB sighand
SIGNAL(5) ON

_ECHO "Triggering signal 5"
SIGNAL 5
_ECHO "Back in main"
SYSTEM

sighand:
_ECHO "Signal 5 handled!"
RETURN
