$CONSOLE:ONLY
DIM n AS LONG
n = 12345678

DIM addrN AS _OFFSET
addrN = VARPTR(n)

DIM offsetN AS _OFFSET
offsetN = _OFFSET(n)

IF addrN = offsetN AND addrN <> 0 THEN
    _ECHO "VARPTR MATCH"
ELSE
    _ECHO "VARPTR FAIL: "; addrN; " vs "; offsetN
END IF

DIM s AS STRING
s = "Hello World!"

DIM saddAddr AS _OFFSET
saddAddr = SADD(s)

IF saddAddr <> 0 AND PEEK(saddAddr) = ASC("H") THEN
    _ECHO "SADD MATCH"
ELSE
    _ECHO "SADD FAIL: "; saddAddr
END IF

SYSTEM
