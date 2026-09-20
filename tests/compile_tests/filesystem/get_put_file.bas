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
GET #fh, 1, rec
CLOSE #fh

KILL "get_put_file.tmp"
SYSTEM
