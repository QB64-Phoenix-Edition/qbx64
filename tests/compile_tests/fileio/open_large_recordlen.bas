$CONSOLE:ONLY
OPTION _EXPLICIT

DIM tmpFile AS STRING
tmpFile = _DIR$("TEMP") + "qbx_large_reclen_test.dat"

TYPE BigRecord
    header AS LONG
    payload AS STRING * 65532
END TYPE

DIM outRec AS BigRecord
DIM inRec AS BigRecord
outRec.header = 424242
outRec.payload = "LARGE_RECORD_OK"

OPEN tmpFile FOR RANDOM AS #1 LEN = 65536
PUT #1, 1, outRec
GET #1, 1, inRec
CLOSE #1
KILL tmpFile

_ECHO inRec.header; RTRIM$(inRec.payload)
SYSTEM
