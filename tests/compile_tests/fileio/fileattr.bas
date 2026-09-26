$CONSOLE:ONLY
OPTION _EXPLICIT

' Setup temporary files
DIM fOut AS STRING, fIn AS STRING, fApp AS STRING, fBin AS STRING, fRnd AS STRING
fOut = "fileattr_out.tmp"
fIn = "fileattr_in.tmp"
fApp = "fileattr_app.tmp"
fBin = "fileattr_bin.tmp"
fRnd = "fileattr_rnd.tmp"

' Pre-create input file
OPEN fIn FOR OUTPUT AS #1
PRINT #1, "test"
CLOSE #1

' Open files in all 5 modes
OPEN fOut FOR OUTPUT AS #1
OPEN fIn FOR INPUT AS #2
OPEN fApp FOR APPEND AS #3
OPEN fBin FOR BINARY AS #4
OPEN fRnd FOR RANDOM AS #5 LEN = 64

' Test 1: Attribute 1 (file modes)
_ECHO "OUTPUT mode:"; FILEATTR(1, 1)
_ECHO "OUTPUT mode #:"; FILEATTR(#1, 1)
_ECHO "INPUT mode:"; FILEATTR(2, 1)
_ECHO "INPUT mode #:"; FILEATTR(#2, 1)
_ECHO "APPEND mode:"; FILEATTR(3, 1)
_ECHO "BINARY mode:"; FILEATTR(4, 1)
_ECHO "RANDOM mode:"; FILEATTR(5, 1)

' Test 2: Assignment to various numeric variable types
DIM modeInt AS INTEGER
modeInt% = FILEATTR(1, 1)
_ECHO "INTEGER assignment:"; modeInt%

DIM modeLng AS LONG
modeLng& = FILEATTR(4, 1)
_ECHO "LONG assignment:"; modeLng&

DIM modeI64 AS _INTEGER64
modeI64&& = FILEATTR(5, 1)
_ECHO "_INTEGER64 assignment:"; modeI64&&

' Test 3: Attribute 2 (fileno)
DIM fdOut AS _INTEGER64, fdIn AS _INTEGER64
fdOut&& = FILEATTR(1, 2)
fdIn&& = FILEATTR(#2, 2)
IF fdOut&& >= 0 THEN _ECHO "FD Output: valid"
IF fdIn&& >= 0 THEN _ECHO "FD Input: valid"

' Test 4: Runtime error trapping with ON ERROR
DIM lastErr AS LONG
ON ERROR GOTO ErrTrap

' Closed file should raise Error 52 (Bad file name or number)
lastErr = 0
DIM dummy AS _INTEGER64
dummy = FILEATTR(99, 1)
IF lastErr = 52 THEN _ECHO "Closed file Error 52: OK" ELSE _ECHO "Closed file Error 52: FAILED"

' Invalid attribute should raise Error 5 (Illegal function call)
lastErr = 0
dummy = FILEATTR(1, 99)
IF lastErr = 5 THEN _ECHO "Invalid attr 99 Error 5: OK" ELSE _ECHO "Invalid attr 99 Error 5: FAILED"

lastErr = 0
dummy = FILEATTR(1, 0)
IF lastErr = 5 THEN _ECHO "Invalid attr 0 Error 5: OK" ELSE _ECHO "Invalid attr 0 Error 5: FAILED"

lastErr = 0
dummy = FILEATTR(1, -1)
IF lastErr = 5 THEN _ECHO "Invalid attr -1 Error 5: OK" ELSE _ECHO "Invalid attr -1 Error 5: FAILED"

' Cleanup
CLOSE #1, #2, #3, #4, #5
KILL fOut
KILL fIn
KILL fApp
KILL fBin
KILL fRnd

_ECHO "ALL FILEATTR TESTS PASSED"
SYSTEM

ErrTrap:
lastErr = ERR
RESUME NEXT
