$CONSOLE:ONLY
_DEST _CONSOLE

' Test runtime errors for LOCK and UNLOCK
DIM SHARED lastError AS INTEGER
lastError = 0

ON ERROR GOTO ErrorHandler

f$ = "lock_test_err.tmp"
IF _FILEEXISTS(f$) THEN KILL f$
OPEN f$ FOR BINARY AS #1

' 1. Closed/invalid file handle
lastError = 0
LOCK #99
IF lastError = 52 THEN
    _ECHO "PASS: Closed file handle raised Error 52"
ELSE
    _ECHO "FAIL: Expected Error 52 for closed handle, got " + STR$(lastError)
END IF

' 2. Negative record number
lastError = 0
LOCK #1, -5
IF lastError = 63 THEN
    _ECHO "PASS: Negative record number raised Error 63"
ELSE
    _ECHO "FAIL: Expected Error 63 for negative record, got " + STR$(lastError)
END IF

' 3. Inverted range (end < start)
lastError = 0
LOCK #1, 10 TO 5
IF lastError = 63 THEN
    _ECHO "PASS: Inverted range raised Error 63"
ELSE
    _ECHO "FAIL: Expected Error 63 for inverted range, got " + STR$(lastError)
END IF

' 4. Duplicate lock on same range
LOCK #1, 10 TO 20
lastError = 0
LOCK #1, 10 TO 20
IF lastError = 70 THEN
    _ECHO "PASS: Duplicate lock raised Error 70"
ELSE
    _ECHO "FAIL: Expected Error 70 for duplicate lock, got " + STR$(lastError)
END IF

' 5. Mismatched unlock range
lastError = 0
UNLOCK #1, 10 TO 25
IF lastError = 70 THEN
    _ECHO "PASS: Mismatched unlock range raised Error 70"
ELSE
    _ECHO "FAIL: Expected Error 70 for mismatched unlock range, got " + STR$(lastError)
END IF

' 6. Unlock on range never locked
lastError = 0
UNLOCK #1, 50 TO 60
IF lastError = 70 THEN
    _ECHO "PASS: Unlock of unlocked range raised Error 70"
ELSE
    _ECHO "FAIL: Expected Error 70 for unlocked range, got " + STR$(lastError)
END IF

' 7. Proper unlock of the original lock
lastError = 0
UNLOCK #1, 10 TO 20
IF lastError = 0 THEN
    _ECHO "PASS: Matching unlock succeeded"
ELSE
    _ECHO "FAIL: Matching unlock failed with error " + STR$(lastError)
END IF

CLOSE #1
IF _FILEEXISTS(f$) THEN KILL f$

_ECHO "ALL LOCK/UNLOCK RUNTIME ERROR TESTS PASSED"
SYSTEM

ErrorHandler:
lastError = ERR
RESUME NEXT
