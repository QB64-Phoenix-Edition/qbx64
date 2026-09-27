$CONSOLE:ONLY
_DEST _CONSOLE

' Test LOCK and UNLOCK on sequential file
f$ = "lock_test_seq.tmp"
IF _FILEEXISTS(f$) THEN KILL f$
OPEN f$ FOR OUTPUT AS #1

_ECHO "Testing whole file lock on sequential file..."
LOCK #1
UNLOCK #1

_ECHO "Testing range arguments on sequential file (affects whole file)..."
LOCK #1, 10 TO 20
UNLOCK #1, 10 TO 20

CLOSE #1
IF _FILEEXISTS(f$) THEN KILL f$

_ECHO "ALL SEQUENTIAL LOCK/UNLOCK TESTS PASSED"
SYSTEM
