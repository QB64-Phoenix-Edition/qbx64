$CONSOLE:ONLY

DIM SHARED hitCount AS INTEGER
hitCount = 0

ON UEVENT(1) GOSUB H1
UEVENT(1) ON

_ECHO "Firing with ON"
SETUEVENT 1
_ECHO "Hits so far:" + STR$(hitCount)

_ECHO "Stopping channel 1"
UEVENT(1) STOP
SETUEVENT 1
_ECHO "Hits during STOP:" + STR$(hitCount)

_ECHO "Re-enabling channel 1"
UEVENT(1) ON
_ECHO "Hits after re-enabling ON:" + STR$(hitCount)
SYSTEM

H1:
hitCount = hitCount + 1
_ECHO "H1 executed, count:" + STR$(hitCount)
RETURN
