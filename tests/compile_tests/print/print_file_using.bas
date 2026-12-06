$CONSOLE:ONLY
OPTION _EXPLICIT

DIM f AS LONG: f = FREEFILE
OPEN "tmp_print_file_using.txt" FOR OUTPUT AS #f
PRINT #f, USING "##.## &"; 3.456; "ok"
CLOSE #f

f = FREEFILE
OPEN "tmp_print_file_using.txt" FOR INPUT AS #f
DIM lineOut AS STRING
LINE INPUT #f, lineOut
CLOSE #f
KILL "tmp_print_file_using.txt"

_ECHO lineOut
SYSTEM
