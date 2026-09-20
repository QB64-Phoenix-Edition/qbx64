$CONSOLE:ONLY
DIM a AS STRING, b AS STRING, n1 AS INTEGER, n2 AS INTEGER, n3 AS INTEGER, c AS STRING
READ a, b, n1, n2, n3, c
_ECHO "[" + a + "]"
_ECHO "[" + b + "]"
_ECHO "[" + LTRIM$(STR$(n1)) + "]"
_ECHO "[" + LTRIM$(STR$(n2)) + "]"
_ECHO "[" + LTRIM$(STR$(n3)) + "]"
_ECHO "[" + c + "]"
DATA some,  "thing", 4,  5,6,thend : ' this is a comment
SYSTEM
