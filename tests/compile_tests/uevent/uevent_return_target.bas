$CONSOLE:ONLY
OPTION _EXPLICIT

DIM SHARED hits AS LONG
ON UEVENT (1) GOSUB Handler
UEVENT (1) ON
GOSUB Start
_ECHO "caller GOSUB returned"
SYSTEM

Start:
Trigger
_ECHO "first event fell through"
Arrived:
_ECHO "named target:" + STR$(hits)
Trigger
_ECHO "second event fell through"
100 _ECHO "numbered target:" + STR$(hits)
RETURN

Handler:
hits = hits + 1
GOSUB ReportHit
IF hits = 1 THEN GOSUB ChooseNamedTarget
RETURN 100

ReportHit:
_ECHO "handler:" + STR$(hits)
RETURN

ChooseNamedTarget:
RETURN NamedTarget

NamedTarget:
RETURN Arrived

SUB Trigger
    SETUEVENT 1
    _ECHO "procedure fell through"
    EXIT SUB
    Arrived:
    _ECHO "procedure label reached"
    100 _ECHO "procedure line reached"
END SUB
