$CONSOLE:ONLY

DIM SHARED order$
order$ = ""

ON UEVENT(1) GOSUB H1
ON UEVENT(2) GOSUB H2
ON UEVENT(42) GOSUB H42
ON UEVENT(100000) GOSUB H100K

UEVENT STOP

_ECHO "Queueing events while STOPPED"
SETUEVENT 42
SETUEVENT 1
SETUEVENT 100000
SETUEVENT 2

_ECHO "Unstopping all channels"
UEVENT ON

_ECHO "Order received: " + order$
SYSTEM

H1:
order$ = order$ + "1 "
_ECHO "Handled 1"
RETURN

H2:
order$ = order$ + "2 "
_ECHO "Handled 2"
RETURN

H42:
order$ = order$ + "42 "
_ECHO "Handled 42"
RETURN

H100K:
order$ = order$ + "100000 "
_ECHO "Handled 100000"
RETURN
