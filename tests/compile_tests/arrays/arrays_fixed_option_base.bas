'$CONSOLE:ONLY

' Test fixed arrays with OPTION BASE 1
OPTION BASE 1

REM With OPTION BASE 1, implicit arrays like arr(5) become arr(1 TO 5)
DIM arr1(5) AS LONG
arr1(1) = 10
arr1(3) = 30
arr1(5) = 50
PRINT "OPTION BASE 1 - implicit:", arr1(1), arr1(3), arr1(5)

REM Explicit bounds still work
DIM arr2(1 TO 3) AS LONG
arr2(1) = 100
arr2(2) = 200
arr2(3) = 300
PRINT "OPTION BASE 1 - explicit 1-based:", arr2(1), arr2(2), arr2(3)

REM 2D with OPTION BASE 1
DIM matrix(2, 2) AS LONG
matrix(1, 1) = 11
matrix(1, 2) = 12
matrix(2, 2) = 22
PRINT "OPTION BASE 1 - 2D implicit:", matrix(1, 1), matrix(2, 2)

SYSTEM
