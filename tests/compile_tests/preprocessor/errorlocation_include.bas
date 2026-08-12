$CONSOLE:ONLY
$ERRORLOCATION
ON ERROR GOTO h
$INCLUDE:'errorlocation_include_helper.bi'
PRINT "after"
END
h:
PRINT "main:"; _ERRORFILE$
IF INSTR(_INCLERRORFILE$, "errorlocation_include_helper.bi") > 0 THEN PRINT "incl:ok" ELSE PRINT "incl:bad"
PRINT "line:"; _ERRORLINE
PRINT "inclline:"; _INCLERRORLINE
RESUME NEXT
