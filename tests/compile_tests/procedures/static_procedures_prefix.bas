$CONSOLE:ONLY
OPTION _EXPLICIT

' Test STATIC SUB with prefix STATIC keyword
STATIC SUB CounterSub ()
    DIM c AS INTEGER
    c = c + 1
    PRINT "Sub c="; c
END SUB

' Test STATIC FUNCTION with prefix STATIC keyword
STATIC FUNCTION CounterFunc% ()
    DIM f AS INTEGER
    f = f + 1
    CounterFunc% = f
END FUNCTION

' Test STATIC DEF FN single-line with prefix STATIC keyword
STATIC DEF FNDouble (x AS INTEGER) = x * 2

' Call multiple times to verify static variable persistence
CounterSub
CounterSub
CounterSub

PRINT "Func f="; CounterFunc%()
PRINT "Func f="; CounterFunc%()
PRINT "Func f="; CounterFunc%()

PRINT "FNDouble="; FNDouble(21)

SYSTEM 0
