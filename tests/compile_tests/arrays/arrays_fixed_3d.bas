'$CONSOLE:ONLY

' Test 3D fixed arrays with triple nesting
DIM cube(0 TO 1, 0 TO 1, 0 TO 1) AS LONG
cube(0, 0, 0) = 100
cube(0, 0, 1) = 101
cube(0, 1, 0) = 110
cube(0, 1, 1) = 111
cube(1, 0, 0) = 200
cube(1, 0, 1) = 201
cube(1, 1, 0) = 210
cube(1, 1, 1) = 211
PRINT "3D fixed:", cube(0, 0, 0), cube(1, 1, 1)

REM Test 3D with variable indices
DIM cube2(-1 TO 1, -1 TO 1, -1 TO 1) AS LONG
FOR i = -1 TO 1
    FOR j = -1 TO 1
        FOR k = -1 TO 1
            cube2(i, j, k) = (i + 2) * 100 + (j + 2) * 10 + (k + 2)
        NEXT k
    NEXT j
NEXT i
PRINT "3D fixed (loops):", cube2(-1, -1, -1), cube2(1, 1, 1)

SYSTEM
