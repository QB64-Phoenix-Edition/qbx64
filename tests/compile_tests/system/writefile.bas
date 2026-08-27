$CONSOLE:ONLY
_DEST _CONSOLE
DIM fileSpec$
DIM contents$
fileSpec$ = "test_writefile.txt"
contents$ = "Hello, QBX64!" + CHR$(0) + "This is a test."

_WRITEFILE fileSpec$, contents$

DIM readBack$
readBack$ = _READFILE$(fileSpec$)

IF readBack$ = contents$ THEN
    PRINT "PASS"
ELSE
    PRINT "FAIL"
END IF

KILL fileSpec$
SYSTEM
