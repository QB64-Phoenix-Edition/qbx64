$CONSOLE:ONLY

ON SIGNAL(5) GOSUB sighand
SIGNAL(5) OFF

_ECHO "Signaling while OFF"
SIGNAL 5
_ECHO "Still running"
SIGNAL(5) ON
_ECHO "Nothing fired"
SYSTEM

sighand:
_ECHO "Should not appear!"
RETURN
