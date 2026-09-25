$CONSOLE:ONLY
DIM s AS STRING
s = "Hello World"
MID$(s, 7) = "Earth"
_ECHO s

s = "Hello World"
MID$(s, 7, 3) = "Universe"
_ECHO s

s = "ABCDEFGHIJ"
MID$(s, 9) = "XXXX"
_ECHO s

DIM arr(2) AS STRING
arr(1) = "Testing"
MID$(arr(1), 5) = "123"
_ECHO arr(1)

DIM f AS STRING * 8
f = "12345678"
MID$(f, 3, 4) = "ABCD"
_ECHO f

LET MID$(s, 1, 2) = "ZZ"
_ECHO s

SYSTEM
