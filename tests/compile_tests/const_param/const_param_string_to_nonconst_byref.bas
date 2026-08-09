$CONSOLE:ONLY

SUB MutateStr (s$)
    s$ = "mutated"
    PRINT s$
END SUB

SUB ProxyStr (CONST p$)
    MutateStr p$
    PRINT p$
END SUB

ProxyStr "original"

SYSTEM
