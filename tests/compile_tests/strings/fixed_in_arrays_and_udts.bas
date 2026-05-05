$CONSOLE:ONLY
OPTION _EXPLICIT

' Verify fixed-length strings in arrays and UDTs

TYPE Person
    Name AS STRING * 10
    Tag AS STRING * 3
END TYPE

DIM p AS Person
p.Name = "Alice"
p.Tag = "QB"

PRINT p.Name        ' "Alice     " (padded to 10)
PRINT LEN(p.Name)   '  10
PRINT p.Tag         ' "QB " (padded to 3)
PRINT LEN(p.Tag)    '  3

' Array of fixed-length strings
DIM arr(1 TO 3) AS STRING * 4
arr(1) = "AB"
arr(2) = "WXYZ"
arr(3) = "LONG_TRUNCATED"

PRINT arr(1)        ' "AB  " (padded)
PRINT arr(2)        ' "WXYZ"
PRINT arr(3)        ' "LONG" (truncated)

' ERASE resets fixed-string array elements to NUL (per QB64-PE: resets to empty/NUL)
ERASE arr
PRINT LEN(arr(1))   '  4 (fixed length unchanged)

SYSTEM
