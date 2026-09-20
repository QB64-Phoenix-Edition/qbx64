$CONSOLE:ONLY

DEF FNFactorial# (X%)
    STATIC Tmp#, I%
    Tmp# = 1
    FOR I% = 2 TO X%
        Tmp# = Tmp# * I%
    NEXT I%
    FNFactorial# = Tmp#
END DEF

Num% = 5
_ECHO Num%; "factorial is"; FNFactorial#(Num%)

SYSTEM
