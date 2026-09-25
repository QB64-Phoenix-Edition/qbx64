$CONSOLE:ONLY
DIM a AS STRING
a = "Hello"
ASC(a, 1) = 67
_ECHO a
ASC(a) = 74
_ECHO a
DIM b AS STRING * 5
b = "Hello"
ASC(b, 5) = 33
_ECHO b
DIM arr(2) AS STRING
arr(1) = "XYZ"
ASC(arr(1), 2) = 65
_ECHO arr(1)
LET ASC(a, 2) = 111
_ECHO a
SYSTEM
