$CONSOLE:ONLY
OPTION _EXPLICIT

DIM h AS STRING: h = _DIR$("home")
DIM t AS STRING: t = _DIR$("temp")
DIM d1 AS STRING: d1 = _DIR$("documents")
DIM d2 AS STRING: d2 = _DIR$("desktop")
DIM d3 AS STRING: d3 = _DIR$("downloads")
DIM a1 AS STRING: a1 = _DIR$("appdata")
DIM a2 AS STRING: a2 = _DIR$("localappdata")

IF LEN(h) > 0 AND LEN(t) > 0 AND LEN(d1) > 0 AND LEN(d2) > 0 AND LEN(d3) > 0 AND LEN(a1) > 0 AND LEN(a2) > 0 THEN
    _ECHO "PASS dirs"
ELSE
    _ECHO "FAIL dirs"
END IF
IF _DIREXISTS(h) AND _DIREXISTS(t) THEN
    _ECHO "PASS exist"
ELSE
    _ECHO "FAIL exist"
END IF
SYSTEM
