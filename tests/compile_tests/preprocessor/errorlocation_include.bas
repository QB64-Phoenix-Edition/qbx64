$CONSOLE:ONLY
$ERRORLOCATION
ON ERROR GOTO h
$INCLUDE:'errorlocation_include_helper.bi'
_ECHO "after"
SYSTEM
h:
_ECHO "main:"; _ERRORFILE$
IF INSTR(_INCLERRORFILE$, "errorlocation_include_helper.bi") > 0 THEN _ECHO "incl:ok" ELSE _ECHO "incl:bad"
_ECHO "line:"; _ERRORLINE
_ECHO "inclline:"; _INCLERRORLINE
RESUME NEXT
