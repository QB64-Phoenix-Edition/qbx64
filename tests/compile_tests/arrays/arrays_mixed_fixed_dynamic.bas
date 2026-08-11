'$CONSOLE:ONLY

' Test mixing fixed and dynamic arrays
REM Fixed array
DIM fixed(0 TO 3) AS LONG
fixed(0) = 10
fixed(2) = 20
PRINT "Fixed array:", fixed(0), fixed(2)

REM Dynamic array
DIM dynArr() AS LONG
REDIM dynArr(0 TO 5)
dynArr(0) = 100
dynArr(3) = 130
PRINT "Dynamic array:", dynArr(0), dynArr(3)

REM Fixed 2D
DIM fixed2d(1 TO 2, 1 TO 2) AS LONG
fixed2d(1, 1) = 11
fixed2d(2, 2) = 22
PRINT "Fixed 2D array:", fixed2d(1, 1), fixed2d(2, 2)

REM Dynamic 2D
DIM dyn2dArr() AS LONG
REDIM dyn2dArr(0 TO 2, 0 TO 2)
dyn2dArr(0, 0) = 200
dyn2dArr(2, 2) = 222
PRINT "Dynamic 2D array:", dyn2dArr(0, 0), dyn2dArr(2, 2)

REM REDIM PRESERVE on dynamic
REDIM PRESERVE dynArr(0 TO 10)
dynArr(5) = 500
PRINT "Dynamic after REDIM PRESERVE:", dynArr(5)

SYSTEM
