$CONSOLE:ONLY

TYPE Pair
    a AS INTEGER
    b AS INTEGER
END TYPE

FUNCTION MakePair (BYVAL x AS INTEGER, BYVAL y AS INTEGER = 9) AS Pair STATIC
    DIM p AS Pair
    p.a = x
    p.b = y
    MakePair = p
    EXIT FUNCTION
END FUNCTION

FUNCTION SumDefault (BYVAL n AS INTEGER, BYVAL m AS INTEGER = 7) AS INTEGER
    SumDefault = n + m
END FUNCTION

FUNCTION RefStyle BYREF AS INTEGER
    RefStyle = 21
END FUNCTION

FUNCTION Legacy$
    Legacy$ = "ok"
END FUNCTION

SUB ShowVal (BYVAL n AS INTEGER, BYVAL suffix$ = "!") STATIC
    _ECHO n; suffix$
    EXIT SUB
END SUB

DIM t AS Pair
t = MakePair(3)
_ECHO t.a; t.b
_ECHO SumDefault(5)
_ECHO RefStyle()
_ECHO Legacy$()
CALL ShowVal(4)
CALL ShowVal(6, "?")

SYSTEM
