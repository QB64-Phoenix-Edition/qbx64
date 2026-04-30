'$CONSOLE:ONLY

REM Test fixed-size array with compile-time bounds known
DIM arr(0 TO 2) AS LONG
arr(0) = 10
arr(1) = 20
arr(2) = 30

REM Test fixed-size 2D array
DIM matrix(1 TO 2, 1 TO 2) AS LONG
matrix(1, 1) = 100
matrix(1, 2) = 101
matrix(2, 1) = 102
matrix(2, 2) = 103

REM Test with negative bounds
DIM negArr(-2 TO 2) AS LONG
negArr(-2) = 1
negArr(-1) = 2
negArr(0) = 3
negArr(1) = 4
negArr(2) = 5

REM Test dynamic array (should still work with old logic)
DIM dynArr() AS LONG
REDIM dynArr(0 TO 5)
dynArr(3) = 333

PRINT "Fixed 1D:", arr(0), arr(1), arr(2)
PRINT "Fixed 2D:", matrix(1, 1), matrix(2, 2)
PRINT "Negative bounds:", negArr(-2), negArr(0), negArr(2)
PRINT "Dynamic:", dynArr(3)

SYSTEM
