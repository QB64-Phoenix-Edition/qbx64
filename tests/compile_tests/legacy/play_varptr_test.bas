$CONSOLE:ONLY
' Test PLAY with VARPTR$ for substring recursion ("X") and dynamic parameter ("=")

DIM melody$ AS STRING
melody$ = "C D E"

' Test X + VARPTR$(melody$)
PLAY "X" + VARPTR$(melody$)

' Test tempo parameter with '=' and VARPTR$
DIM t AS INTEGER
t = 120
PLAY "T=" + VARPTR$(t) + " C"

_ECHO "PLAY VARPTR PASS"
SYSTEM
