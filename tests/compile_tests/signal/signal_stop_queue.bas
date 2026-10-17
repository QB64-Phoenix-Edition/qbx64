$CONSOLE:ONLY

ON SIGNAL(5) GOSUB sighand
SIGNAL(5) STOP

_ECHO "Signaling while STOP"
SIGNAL 5
_ECHO "Not handled yet"
SIGNAL(5) ON
_ECHO "After ON"
SYSTEM

sighand:
_ECHO "Signal 5 handled from queue!"
RETURN
