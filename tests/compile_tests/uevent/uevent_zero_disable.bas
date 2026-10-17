$CONSOLE:ONLY

DIM SHARED hitCount AS INTEGER
hitCount = 0

ON UEVENT(1) GOSUB H1
UEVENT(1) ON

_ECHO "Firing before disable"
SETUEVENT 1
_ECHO "Hits so far:" + STR$(hitCount)

_ECHO "Disabling handler with GOSUB 0"
ON UEVENT(1) GOSUB 0
SETUEVENT 1
_ECHO "Hits after GOSUB 0:" + STR$(hitCount)
SYSTEM

H1:
hitCount = hitCount + 1
_ECHO "In H1:" + STR$(hitCount)
RETURN
