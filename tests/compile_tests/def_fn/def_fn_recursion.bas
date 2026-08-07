DEF FNFact# (n%)
    FNFact# = n% * FNFact#(n% - 1)
END DEF

PRINT FNFact#(5)
