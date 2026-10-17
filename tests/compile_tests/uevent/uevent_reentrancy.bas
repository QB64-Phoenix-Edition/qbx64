$CONSOLE:ONLY

DIM SHARED hitCount AS INTEGER
hitCount = 0

ON UEVENT(1) GOSUB H1
UEVENT(1) ON

_ECHO "Starting reentrancy test"
SETUEVENT 1

_ECHO "Main finished, total hits:" + STR$(hitCount)
SYSTEM

H1:
hitCount = hitCount + 1
_ECHO "Entering H1:" + STR$(hitCount)
IF hitCount = 1 THEN
    _ECHO "Triggering nested SETUEVENT 1"
    SETUEVENT 1
    _ECHO "After nested trigger, still in H1: 1"
END IF
_ECHO "Exiting H1:" + STR$(hitCount)
RETURN
