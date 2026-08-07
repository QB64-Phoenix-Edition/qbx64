$CONSOLE:ONLY

DEF FNSumArr% (a%())
    FNSumArr% = a%(1) + a%(2) + a%(3)
END DEF

DIM arr%(1 TO 3)
arr%(1) = 10
arr%(2) = 20
arr%(3) = 30
PRINT FNSumArr%(arr%())

SYSTEM
