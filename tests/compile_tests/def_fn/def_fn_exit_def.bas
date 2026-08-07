$CONSOLE:ONLY

DEF FNEarly% (x%)
    IF x% < 0 THEN
        FNEarly% = -1
        EXIT DEF
    END IF
    FNEarly% = x% * 2
END DEF

PRINT FNEarly%(-5)
PRINT FNEarly%(3)

SYSTEM
