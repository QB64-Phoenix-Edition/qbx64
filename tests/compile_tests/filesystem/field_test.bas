$CONSOLE:ONLY
OPTION _EXPLICIT
DIM filename AS STRING
DIM A$, B$, X$, Y$
filename = "test_field.dat"
OPEN filename FOR RANDOM AS #1 LEN = 12
FIELD #1, 4 AS A$, 8 AS B$
LSET A$ = "QB"
RSET B$ = "64"
PUT #1, 1

LSET A$ = "AB"
RSET B$ = "CD"
PUT #1, 2

CLOSE #1

OPEN filename FOR RANDOM AS #1 LEN = 12
FIELD #1, 4 AS X$, 8 AS Y$
GET #1, 2
IF X$ <> "AB  " THEN _ASSERT 0
IF Y$ <> "      CD" THEN _ASSERT 0

GET #1, 1
IF X$ <> "QB  " THEN _ASSERT 0
IF Y$ <> "      64" THEN _ASSERT 0

CLOSE #1
KILL filename
_ECHO "PASS"
SYSTEM
