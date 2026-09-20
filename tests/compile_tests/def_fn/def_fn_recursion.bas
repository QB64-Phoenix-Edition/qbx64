$CONSOLE:ONLY

DEF FNFact# (n%)
    IF n% <= 1 THEN
        FNFact# = 1
    ELSE
        FNFact# = n% * FNFact#(n% - 1)
    END IF
END DEF

_ECHO FNFact#(5)
SYSTEM
