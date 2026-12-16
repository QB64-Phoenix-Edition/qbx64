$CONSOLE:ONLY

DIM SHARED evaluations AS LONG

IF 0 THEN _MOUSESHOW "DEFAULT"
_MOUSESHOW CursorStyle$
IF evaluations <> 1 THEN SYSTEM 1

_ECHO "ok"
SYSTEM

FUNCTION CursorStyle$
    evaluations = evaluations + 1
    CursorStyle$ = "unrecognized cursor"
END FUNCTION
