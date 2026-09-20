$CONSOLE:ONLY

DEF FNSum# (n%, m%)
    STATIC Counter#
    Counter# = Counter# + 1
    FNSum# = n% + m% + Counter#
END DEF

_ECHO FNSum#(10, 20)
_ECHO FNSum#(1, 2)

SYSTEM
