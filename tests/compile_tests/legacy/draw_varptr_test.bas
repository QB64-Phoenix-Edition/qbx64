$CONSOLE:ONLY
' Test DRAW with VARPTR$ for substring recursion ("X") and numeric dynamic variable ("=")

DIM box$ AS STRING
box$ = "U10 R10 D10 L10"

' Test X + VARPTR$(stringVar$)
DRAW "X" + VARPTR$(box$)

' Test command with '=' and VARPTR$(numericVar)
DIM d AS INTEGER
d = 20
DRAW "R=" + VARPTR$(d) + " D=" + VARPTR$(d)

' Test TA= and relative moves
DIM angle AS INTEGER
angle = 90
DRAW "TA=" + VARPTR$(angle) + " U10"

_ECHO "DRAW VARPTR PASS"
SYSTEM
