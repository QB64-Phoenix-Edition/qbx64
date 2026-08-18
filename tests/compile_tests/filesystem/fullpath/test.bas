$CONSOLE:ONLY
DIM p$
p$ = _FULLPATH$("hello.txt")
IF INSTR(p$, "hello.txt") > 0 THEN
    PRINT "PASS"
ELSE
    PRINT "FAIL"
END IF
