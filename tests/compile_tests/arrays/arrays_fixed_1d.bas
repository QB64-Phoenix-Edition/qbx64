'$CONSOLE:ONLY

' Test 1D fixed arrays with various bounds
REM Test basic 0-based indexing
DIM arr1(0 TO 4) AS LONG
arr1(0) = 100
arr1(2) = 200
arr1(4) = 400
PRINT "1D fixed (0-based):", arr1(0), arr1(2), arr1(4)

REM Test negative bounds
DIM arr2(-3 TO 2) AS LONG
arr2(-3) = -300
arr2(0) = 0
arr2(2) = 200
PRINT "1D fixed (negative):", arr2(-3), arr2(0), arr2(2)

REM Test with loop (variable indexing)
DIM arr3(1 TO 5) AS LONG
FOR i = 1 TO 5
    arr3(i) = i * 10
NEXT i
PRINT "1D fixed (loop):", arr3(1), arr3(3), arr3(5)

SYSTEM
