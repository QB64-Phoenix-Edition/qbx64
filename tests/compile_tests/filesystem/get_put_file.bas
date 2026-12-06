$CONSOLE:ONLY
OPTION _EXPLICIT

TYPE RecType
    value AS LONG
END TYPE

DIM fh AS LONG
DIM rec AS RecType

rec.value = 123
fh = FREEFILE
OPEN "get_put_file.tmp" FOR RANDOM AS #fh LEN = LEN(rec)
PUT #fh, 1, rec
rec.value = 0
GET #fh, 1, rec
CLOSE #fh

KILL "get_put_file.tmp"
IF rec.value = 123 THEN _ECHO "PASS" ELSE _ECHO "FAIL"; rec.value
SYSTEM
