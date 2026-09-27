$CONSOLE:ONLY
_DEST _CONSOLE

' Test basic LOCK and UNLOCK operations on binary file
f$ = "lock_test_bin.tmp"
IF _FILEEXISTS(f$) THEN KILL f$
OPEN f$ FOR BINARY AS #1

_ECHO "Testing single byte lock..."
LOCK #1, 10
UNLOCK #1, 10

_ECHO "Testing byte range lock..."
LOCK #1, 20 TO 50
UNLOCK #1, 20 TO 50

_ECHO "Testing lock from beginning..."
LOCK #1, TO 30
UNLOCK #1, TO 30

_ECHO "Testing whole file lock..."
LOCK #1
UNLOCK #1

_ECHO "Testing multiple active non-overlapping locks..."
LOCK #1, 1 TO 10
LOCK #1, 11 TO 20
LOCK #1, 21 TO 30
UNLOCK #1, 11 TO 20
UNLOCK #1, 1 TO 10
UNLOCK #1, 21 TO 30

CLOSE #1
IF _FILEEXISTS(f$) THEN KILL f$

_ECHO "ALL BASIC LOCK/UNLOCK TESTS PASSED"
SYSTEM
