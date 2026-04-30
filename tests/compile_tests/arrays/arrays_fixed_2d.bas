'$CONSOLE:ONLY

' Test 2D fixed arrays with nested indexing
DIM matrix(1 TO 3, 1 TO 2) AS LONG
matrix(1, 1) = 11
matrix(1, 2) = 12
matrix(2, 1) = 21
matrix(2, 2) = 22
matrix(3, 1) = 31
matrix(3, 2) = 32
PRINT "2D fixed:", matrix(1, 1), matrix(2, 2), matrix(3, 1)

REM Test with negative bounds on one dimension
DIM matrix2(-1 TO 1, 0 TO 2) AS LONG
matrix2(-1, 0) = 100
matrix2(0, 1) = 101
matrix2(1, 2) = 102
PRINT "2D fixed (mixed bounds):", matrix2(-1, 0), matrix2(0, 1), matrix2(1, 2)

REM Test with nested loops
DIM matrix3(0 TO 2, 0 TO 2) AS LONG
FOR i = 0 TO 2
    FOR j = 0 TO 2
        matrix3(i, j) = i * 10 + j
    NEXT j
NEXT i
PRINT "2D fixed (loops):", matrix3(0, 0), matrix3(1, 1), matrix3(2, 2)

SYSTEM
