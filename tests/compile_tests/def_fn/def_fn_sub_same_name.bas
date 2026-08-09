$CONSOLE:ONLY

DIM n
n = 7

DEF FNBar (x)
    FNBar = x * 2
END DEF

FNBar n

y = FNBar(8)
PRINT y

SYSTEM

SUB FNBar (n)
    PRINT "sub fnbar"; n
END SUB
