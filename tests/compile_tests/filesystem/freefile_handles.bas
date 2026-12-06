$CONSOLE:ONLY
OPTION _EXPLICIT

DIM tfile AS STRING
tfile = "freefile_test_tmp.dat"

DIM f1 AS LONG: f1 = FREEFILE
OPEN tfile + ".1" FOR OUTPUT AS #f1
DIM f2 AS LONG: f2 = FREEFILE
OPEN tfile + ".2" FOR OUTPUT AS #f2
DIM f3 AS LONG: f3 = FREEFILE
OPEN tfile + ".3" FOR OUTPUT AS #f3

' Handles beyond QBasic's old 255/511 limits must also open cleanly without errors
OPEN tfile + ".high" FOR OUTPUT AS #10000

CLOSE #f1
DIM fReused AS LONG: fReused = FREEFILE

CLOSE #f2
CLOSE #f3
CLOSE #10000
KILL tfile + ".1"
KILL tfile + ".2"
KILL tfile + ".3"
KILL tfile + ".high"

ON ERROR GOTO errHandler
DIM badOpen AS LONG
badOpen = 0
OPEN "Z", #10, tfile + ".bad"
ON ERROR GOTO 0

DIM f10 AS LONG
f10 = FREEFILE
IF f1 = 1 AND f2 = 2 AND f3 = 3 AND fReused = 1 AND badOpen = 64 AND f10 = 1 THEN
    _ECHO "PASS"
ELSE
    _ECHO "FAIL"; f1; f2; f3; fReused; badOpen; f10
END IF
SYSTEM

errHandler:
badOpen = ERR
RESUME NEXT
