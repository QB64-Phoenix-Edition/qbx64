$CONSOLE:ONLY
DIM s1 AS STRING, n1 AS LONG, s2 AS STRING
RESTORE section2
READ s1, n1
RESTORE section1
READ s2
_ECHO "[" + s1 + "]"
_ECHO "[" + LTRIM$(STR$(n1)) + "]"
_ECHO "[" + s2 + "]"
DATA ignored
section1:
DATA alpha, beta
section2:
DATA hello, 42
SYSTEM
