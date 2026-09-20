$CONSOLE:ONLY

$INCLUDE:'../../../src/compiler/qbc_api.bi'

DIM result AS LONG
DIM word AS STRING

word = "PRINT"
result = QBC_IsKeyword&(word, 5)
_ECHO result

result = QBC_IsKeyword&("IF", 2)
_ECHO result

result = QBC_IsKeyword&("notakeyword", 11)
_ECHO result

SYSTEM
