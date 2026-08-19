$CONSOLE:ONLY
DIM osInfo$
osInfo$ = _OS$
PRINT "Has brackets:"; (INSTR(osInfo$, "[") > 0 AND INSTR(osInfo$, "]") > 0)
PRINT "Has bits:"; (INSTR(osInfo$, "64BIT") > 0 OR INSTR(osInfo$, "32BIT") > 0)
PRINT "OS test OK"
