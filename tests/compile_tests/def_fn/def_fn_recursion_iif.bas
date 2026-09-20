$CONSOLE:ONLY

DEF FNFact# (n%) = _IIF(n% <= 1, 1, n% * FNFact#(n% - 1))

_ECHO FNFact#(5)
SYSTEM
