$CONSOLE:ONLY

DIM SHARED hitCount AS INTEGER
hitCount = 0

ON UEVENT GOSUB MyHandler
UEVENT ON

_ECHO "Triggering legacy SETUEVENT"
SETUEVENT

_ECHO "Triggering legacy SETUEVENT again"
SETUEVENT

_ECHO "Done, hits:" + STR$(hitCount)
SYSTEM

MyHandler:
hitCount = hitCount + 1
_ECHO "In MyHandler:" + STR$(hitCount)
RETURN
