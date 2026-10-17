$CONSOLE:ONLY

DIM SHARED count AS INTEGER
count = 0

ON SIGNAL(5) GOSUB sighand
SIGNAL(5) ON

SIGNAL 5
_ECHO "Total handled:" + STR$(count)
SYSTEM

sighand:
count = count + 1
_ECHO "Inside handler:" + STR$(count)
IF count = 1 THEN
    SIGNAL 5
    _ECHO "Queued second signal inside handler"
END IF
_ECHO "Exiting handler:" + STR$(count)
RETURN
