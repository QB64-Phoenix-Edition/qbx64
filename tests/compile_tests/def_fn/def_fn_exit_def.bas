$CONSOLE:ONLY

DEF FNEarly% (x%)
    IF x% < 0 THEN
        FNEarly% = -1
        EXIT DEF
    END IF
    FNEarly% = x% * 2
END DEF

_ECHO FNEarly%(-5)
_ECHO FNEarly%(3)

SYSTEM
