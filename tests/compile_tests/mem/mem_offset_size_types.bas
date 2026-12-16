$CONSOLE:ONLY
DIM address AS LONG, x AS LONG, m AS _MEM
m = _MEM(address, 4)
m = _MEM(_OFFSET(x), "four")
m = _MEM(_OFFSET(x), 4, 1)
SYSTEM
