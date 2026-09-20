$CONSOLE:ONLY
DIM p$
p$ = _FULLPATH$("hello.txt")
IF INSTR(p$, "hello.txt") > 0 THEN
    _ECHO "PASS"
ELSE
    _ECHO "FAIL"
END IF
SYSTEM
