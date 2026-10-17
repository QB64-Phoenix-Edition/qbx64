$CONSOLE:ONLY

DIM SHARED hitCount AS INTEGER
hitCount = 0

ON UEVENT(1) GOSUB H1
UEVENT(1) OFF

_ECHO "Firing during OFF"
SETUEVENT 1
_ECHO "Hits during OFF:" + STR$(hitCount)

_ECHO "Enabling channel 1"
UEVENT(1) ON
_ECHO "Hits after enabling ON:" + STR$(hitCount)

_ECHO "Firing after ON"
SETUEVENT 1
_ECHO "Hits after firing:" + STR$(hitCount)
SYSTEM

H1:
hitCount = hitCount + 1
_ECHO "H1 executed, count:" + STR$(hitCount)
RETURN
