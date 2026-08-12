$CONSOLE:ONLY

$INCLUDE:'../../../src/compiler/qbc_api.bi'

DIM result AS LONG
DIM word AS STRING

word = "PRINT"
result = QBC_IsKeyword&(word, 5)
PRINT result

result = QBC_IsKeyword&("IF", 2)
PRINT result

result = QBC_IsKeyword&("notakeyword", 11)
PRINT result

SYSTEM
