$CONSOLE:ONLY
OPTION _EXPLICIT

DIM lastErr AS LONG
ON ERROR GOTO ErrHandler

DIM tmpFile AS STRING
tmpFile = _DIR$("TEMP") + "qbx_open_modes_test.dat"

' 1. OUTPUT then INPUT ACCESS READ SHARED
OPEN tmpFile FOR OUTPUT AS #1
PRINT #1, "HELLO_ACCESS"
CLOSE #1

DIM lineVal AS STRING
OPEN tmpFile FOR INPUT ACCESS READ SHARED AS #1
LINE INPUT #1, lineVal
CLOSE #1
_ECHO "READ_SHARED:"; lineVal

' 2. RANDOM ACCESS READ WRITE SHARED LEN = 16
TYPE RecType
    a AS LONG
    b AS STRING * 12
END TYPE
DIM rOut AS RecType
DIM rIn AS RecType
rOut.a = 777
rOut.b = "REC_OK"

OPEN tmpFile FOR RANDOM ACCESS READ WRITE SHARED AS #2 LEN = 16
PUT #2, 1, rOut
GET #2, 1, rIn
CLOSE #2
_ECHO "RANDOM_LEN16:"; rIn.a; RTRIM$(rIn.b)

KILL tmpFile

' 3. Invalid record length raises BadRecordLength (59)
lastErr = 0
OPEN tmpFile FOR RANDOM AS #3 LEN = 0
_ECHO "ERR_LEN0:"; lastErr

' 4. Legacy device raises FeatureUnavailable (73)
lastErr = 0
OPEN "COM1:" FOR OUTPUT AS #4
_ECHO "ERR_COM1:"; lastErr

SYSTEM

ErrHandler:
lastErr = ERR
RESUME NEXT
