$CONSOLE:ONLY
DIM osInfo$
osInfo$ = _OS$
_ECHO "Has brackets:"; (INSTR(osInfo$, "[") > 0 AND INSTR(osInfo$, "]") > 0)
_ECHO "Has bits:"; (INSTR(osInfo$, "64BIT") > 0 OR INSTR(osInfo$, "32BIT") > 0)
_ECHO "OS test OK"
SYSTEM
