$CONSOLE:ONLY
OPTION _EXPLICIT

DIM fh AS LONG
DIM lineText AS STRING

fh = FREEFILE
OPEN "line_input_hash.tmp" FOR OUTPUT AS #fh
PRINT #fh, "hello"
CLOSE #fh

fh = FREEFILE
OPEN "line_input_hash.tmp" FOR INPUT AS #fh
LINE INPUT #fh, lineText
CLOSE #fh

KILL "line_input_hash.tmp"
IF lineText = "hello" THEN _ECHO "PASS" ELSE _ECHO "FAIL: "; lineText
SYSTEM
