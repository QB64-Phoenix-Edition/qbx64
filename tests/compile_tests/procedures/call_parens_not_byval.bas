$CONSOLE:ONLY

DIM SHARED subSide AS INTEGER
DIM SHARED fnSide AS INTEGER

SUB TouchSub (BYREF n AS INTEGER)
    subSide = subSide + 1
    n = n + 1
END SUB

FUNCTION TouchFn (BYREF n AS INTEGER) AS INTEGER
    fnSide = fnSide + 1
    n = n + 1
    TouchFn = n
END FUNCTION

DIM x AS INTEGER
DIM y AS INTEGER
x = 10
y = 20
subSide = 0
fnSide = 0
CALL TouchSub(x)
CALL TouchFn(y)
CALL TouchSub((x))
CALL TouchFn((y))
_ECHO x; y; subSide; fnSide
SYSTEM
