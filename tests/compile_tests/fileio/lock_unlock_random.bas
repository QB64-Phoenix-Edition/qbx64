$CONSOLE:ONLY
_DEST _CONSOLE

' Test LOCK and UNLOCK operations on random file with custom record length
f$ = "lock_test_rand.tmp"
IF _FILEEXISTS(f$) THEN KILL f$
OPEN f$ FOR RANDOM AS #1 LEN = 64

_ECHO "Testing random mode record locking..."
LOCK #1, 1
UNLOCK #1, 1

LOCK #1, 2 TO 5
UNLOCK #1, 2 TO 5

LOCK #1, TO 10
UNLOCK #1, TO 10

LOCK #1
UNLOCK #1

CLOSE #1
IF _FILEEXISTS(f$) THEN KILL f$

_ECHO "ALL RANDOM LOCK/UNLOCK TESTS PASSED"
SYSTEM
