$CONSOLE:ONLY

SUB ModifyArray(a() AS LONG)
    a(LBOUND(a)) = 100
    a(UBOUND(a)) = 999
END SUB

DIM fixedArr(0 TO 2) AS LONG
fixedArr(0) = 1
fixedArr(1) = 2
fixedArr(2) = 3
ModifyArray fixedArr()
_ECHO fixedArr(0)
_ECHO fixedArr(2)

DIM dynArr() AS LONG
REDIM dynArr(1 TO 3) AS LONG
dynArr(1) = 10
dynArr(2) = 20
dynArr(3) = 30
ModifyArray dynArr()
_ECHO dynArr(1)
_ECHO dynArr(3)
_ECHO STR$(LBOUND(dynArr))
_ECHO STR$(UBOUND(dynArr))

SYSTEM
