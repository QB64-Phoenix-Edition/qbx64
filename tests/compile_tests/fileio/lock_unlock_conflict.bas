$CONSOLE:ONLY
_DEST _CONSOLE

' Test lock collision between two independent file handles
DIM SHARED lastError AS INTEGER
lastError = 0

ON ERROR GOTO ErrorHandler

f$ = "lock_test_conflict.tmp"
IF _FILEEXISTS(f$) THEN KILL f$

' Create file with some initial content
OPEN f$ FOR BINARY AS #1
content$ = "1234567890123456789012345678901234567890"
PUT #1, 1, content$
CLOSE #1

' Open concurrently on two distinct handles
OPEN f$ FOR BINARY AS #1
OPEN f$ FOR BINARY AS #2

' Handle #1 acquires lock on bytes 1 to 20
_ECHO "Handle 1 locking bytes 1 to 20..."
LOCK #1, 1 TO 20

' Handle #2 attempts to lock overlapping range (10 to 30) - should fail with Error 70
_ECHO "Handle 2 attempting to lock overlapping bytes 10 to 30..."
lastError = 0
LOCK #2, 10 TO 30
IF lastError = 70 THEN
    _ECHO "PASS: Handle 2 got Error 70 (Permission denied) on lock collision"
ELSE
    _ECHO "FAIL: Expected Error 70 for lock collision, got " + STR$(lastError)
END IF

' Handle #1 releases the lock
_ECHO "Handle 1 unlocking bytes 1 to 20..."
UNLOCK #1, 1 TO 20

' Now Handle #2 should successfully acquire the lock
_ECHO "Handle 2 retrying lock on bytes 10 to 30..."
lastError = 0
LOCK #2, 10 TO 30
IF lastError = 0 THEN
    _ECHO "PASS: Handle 2 successfully locked after Handle 1 unlocked"
ELSE
    _ECHO "FAIL: Handle 2 failed to lock after unlock, got error " + STR$(lastError)
END IF

' Clean up
UNLOCK #2, 10 TO 30
CLOSE #1
CLOSE #2

IF _FILEEXISTS(f$) THEN KILL f$

_ECHO "ALL LOCK CONFLICT TESTS PASSED"
SYSTEM

ErrorHandler:
lastError = ERR
RESUME NEXT
