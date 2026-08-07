$CONSOLE:ONLY

DEF FNSum# (n%, m%)
    STATIC Counter#
    Counter# = Counter# + 1
    FNSum# = n% + m% + Counter#
END DEF

PRINT FNSum#(10, 20)
PRINT FNSum#(1, 2)

SYSTEM
