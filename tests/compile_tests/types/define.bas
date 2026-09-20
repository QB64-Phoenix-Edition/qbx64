$Console:Only
_DEFINE A-C, F AS _UNSIGNED INTEGER
_ECHO Add2(-1.1, -2.2)
a = -1
b = 256
f = -2
_ECHO a
_ECHO b
_ECHO f
SYSTEM

FUNCTION Add2 (one, two)
    Add2 = one + two
END FUNCTION
