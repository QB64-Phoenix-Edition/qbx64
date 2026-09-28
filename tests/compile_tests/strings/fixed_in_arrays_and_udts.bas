$CONSOLE:ONLY
OPTION _EXPLICIT

' Verify fixed-length strings in arrays and UDTs

TYPE Person
    PersonName AS STRING * 10
    Tag AS STRING * 3
END TYPE

DIM p AS Person
p.PersonName = "Alice"
p.Tag = "QB"

_ECHO p.PersonName    ' "Alice     " (padded to 10)
_ECHO LEN(p.PersonName) '  10
_ECHO p.Tag         ' "QB " (padded to 3)
_ECHO LEN(p.Tag)    '  3

' Array of fixed-length strings
DIM arr(1 TO 3) AS STRING * 4
arr(1) = "AB"
arr(2) = "WXYZ"
arr(3) = "LONG_TRUNCATED"

_ECHO arr(1)        ' "AB  " (padded)
_ECHO arr(2)        ' "WXYZ"
_ECHO arr(3)        ' "LONG" (truncated)

' ERASE resets fixed-string array elements to NUL (per QB64-PE: resets to empty/NUL)
ERASE arr
_ECHO LEN(arr(1))   '  4 (fixed length unchanged)

SYSTEM
