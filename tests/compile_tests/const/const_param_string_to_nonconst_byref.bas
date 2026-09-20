$CONSOLE:ONLY

SUB MutateStr (s$)
    s$ = "mutated"
    _ECHO s$
END SUB

SUB ProxyStr (CONST p$)
    MutateStr p$
    _ECHO p$
END SUB

ProxyStr "original"

SYSTEM
