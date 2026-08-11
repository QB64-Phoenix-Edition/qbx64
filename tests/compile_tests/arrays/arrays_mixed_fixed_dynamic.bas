'$CONSOLE:ONLY

' Test mixing fixed and dynamic arrays
REM Fixed array
DIM fixed(0 TO 3) AS LONG
fixed(0) = 10
fixed(2) = 20
PRINT "Fixed array:", fixed(0), fixed(2)

REM Dynamic array
DIM dynamic() AS LONG
REDIM dynamic(0 TO 5)
dynamic(0) = 100
dynamic(3) = 130
PRINT "Dynamic array:", dynamic(0), dynamic(3)

REM Fixed 2D
DIM fixed2d(1 TO 2, 1 TO 2) AS LONG
fixed2d(1, 1) = 11
fixed2d(2, 2) = 22
PRINT "Fixed 2D array:", fixed2d(1, 1), fixed2d(2, 2)

REM Dynamic 2D
DIM dynamic2d() AS LONG
REDIM dynamic2d(0 TO 2, 0 TO 2)
dynamic2d(0, 0) = 200
dynamic2d(2, 2) = 222
PRINT "Dynamic 2D array:", dynamic2d(0, 0), dynamic2d(2, 2)

REM REDIM PRESERVE on dynamic
REDIM PRESERVE dynamic(0 TO 10)
dynamic(5) = 500
PRINT "Dynamic after REDIM PRESERVE:", dynamic(5)

SYSTEM
