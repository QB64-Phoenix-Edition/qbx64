$CONSOLE:ONLY
DIM SHARED lastErr AS LONG

ON ERROR GOTO ErrHandler

DIM s AS STRING
s = "Hello"

' Test 1: MID$ start 0
lastErr = 0
MID$(s, 0) = "A"
_ECHO "MID start 0 Err:"; lastErr

' Test 2: MID$ start beyond length
lastErr = 0
MID$(s, 10) = "A"
_ECHO "MID start 10 Err:"; lastErr

' Test 3: ASC position 0
lastErr = 0
ASC(s, 0) = 65
_ECHO "ASC pos 0 Err:"; lastErr

' Test 4: ASC position beyond length
lastErr = 0
ASC(s, 10) = 65
_ECHO "ASC pos 10 Err:"; lastErr

' Test 5: ASC code > 255
lastErr = 0
ASC(s, 1) = 300
_ECHO "ASC code 300 Err:"; lastErr

' Test 6: File errors
DIM testFile AS STRING
testFile = "test_err_temp_unique_12345.bin"
OPEN testFile FOR BINARY AS #1
PUT #1, , "ABC"

' Test 7: SEEK pos 0
lastErr = 0
SEEK #1, 0
_ECHO "SEEK pos 0 Err:"; lastErr

' Test 8: INPUT$ count 0
lastErr = 0
DIM dummy AS STRING
dummy = INPUT$(0, #1)
_ECHO "INPUT$ count 0 Err:"; lastErr

' Test 9: INPUT$ past EOF
lastErr = 0
dummy = INPUT$(10, #1)
_ECHO "INPUT$ past EOF Err:"; lastErr

CLOSE #1
KILL testFile

' Test 10: Closed file operations
lastErr = 0
dummy = INPUT$(1, 99)
_ECHO "INPUT$ closed Err:"; lastErr

lastErr = 0
SEEK #99, 1
_ECHO "SEEK closed Err:"; lastErr

SYSTEM

ErrHandler:
lastErr = ERR
RESUME NEXT
