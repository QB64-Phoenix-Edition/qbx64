$CONSOLE:ONLY

DIM n
n = 7

DEF FNBar (x)
    FNBar = x * 2
END DEF

FNBar n

y = FNBar(8)
_ECHO y

SYSTEM

SUB FNBar (n)
    _ECHO "sub fnbar"; n
END SUB
