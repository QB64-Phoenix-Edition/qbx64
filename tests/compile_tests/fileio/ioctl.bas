$CONSOLE:ONLY
' Test IOCTL statement and IOCTL$ function legacy handling
DIM fileNum AS LONG
fileNum = FREEFILE

DIM lastErr AS LONG
ON ERROR GOTO ErrHandler

' 1. Test closed file raises Error 52 (Bad file name or number)
lastErr = 0
IOCTL fileNum, "TEST"
IF lastErr <> 52 THEN
    PRINT "FAILED: IOCTL on closed file did not raise Error 52, got: "; lastErr
    SYSTEM 1
END IF

lastErr = 0
IOCTL #fileNum, "TEST"
IF lastErr <> 52 THEN
    PRINT "FAILED: IOCTL # on closed file did not raise Error 52, got: "; lastErr
    SYSTEM 1
END IF

lastErr = 0
DIM s AS STRING
s = IOCTL$(fileNum)
IF lastErr <> 52 THEN
    PRINT "FAILED: IOCTL$ on closed file did not raise Error 52, got: "; lastErr
    SYSTEM 1
END IF

lastErr = 0
s = IOCTL$(#fileNum)
IF lastErr <> 52 THEN
    PRINT "FAILED: IOCTL$ # on closed file did not raise Error 52, got: "; lastErr
    SYSTEM 1
END IF

' 2. Test open file raises Error 80 (Feature removed)
OPEN "ioctl_test_tmp.txt" FOR OUTPUT AS #fileNum
PRINT #fileNum, "hello"

lastErr = 0
IOCTL fileNum, "CONFIG"
IF lastErr <> 80 THEN
    PRINT "FAILED: IOCTL on open file did not raise Error 80, got: "; lastErr
    SYSTEM 1
END IF

lastErr = 0
IOCTL #fileNum, "CONFIG"
IF lastErr <> 80 THEN
    PRINT "FAILED: IOCTL # on open file did not raise Error 80, got: "; lastErr
    SYSTEM 1
END IF

lastErr = 0
s = IOCTL$(fileNum)
IF lastErr <> 80 THEN
    PRINT "FAILED: IOCTL$ on open file did not raise Error 80, got: "; lastErr
    SYSTEM 1
END IF
IF s <> "" THEN
    PRINT "FAILED: IOCTL$ did not return empty string"
    SYSTEM 1
END IF

lastErr = 0
s = IOCTL$(#fileNum)
IF lastErr <> 80 THEN
    PRINT "FAILED: IOCTL$ # on open file did not raise Error 80, got: "; lastErr
    SYSTEM 1
END IF
IF s <> "" THEN
    PRINT "FAILED: IOCTL$ # did not return empty string"
    SYSTEM 1
END IF

CLOSE #fileNum
KILL "ioctl_test_tmp.txt"

PRINT "OK: IOCTL and IOCTL$ tests passed"
SYSTEM 0

ErrHandler:
lastErr = ERR
RESUME NEXT
