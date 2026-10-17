$CONSOLE:ONLY

DIM SHARED hits AS INTEGER
hits = 0

ON SIGNAL(5) GOSUB sighand
SIGNAL(5) ON

_ECHO "Testing SIGNAL 5"
SIGNAL 5

_ECHO "Testing CALL SIGNAL(5)"
CALL SIGNAL(5)

_ECHO "Testing SIGNAL 5, 0"
SIGNAL 5, 0

_ECHO "Testing CALL SIGNAL(5, 0)"
CALL SIGNAL(5, 0)

_ECHO "Testing CALLS SIGNAL(5)"
CALLS SIGNAL(5)

_ECHO "All done, total hits:" + STR$(hits)
SYSTEM

sighand:
hits = hits + 1
_ECHO "Hit" + STR$(hits)
RETURN
