$CONSOLE:ONLY
DIM arr(0 TO 3) AS _UNSIGNED _BYTE
arr(0) = 10
arr(1) = 20
arr(2) = 30
arr(3) = 40

DIM p AS _OFFSET
p = VARPTR(arr(0))

' Verify PEEK
IF PEEK(p) = 10 AND PEEK(p + 1) = 20 AND PEEK(p + 2) = 30 AND PEEK(p + 3) = 40 THEN
    _ECHO "PEEK PASS"
ELSE
    _ECHO "PEEK FAIL"
END IF

' Verify POKE
POKE p + 1, 99
POKE p + 3, 200

IF arr(1) = 99 AND arr(3) = 200 AND PEEK(p + 1) = 99 AND PEEK(p + 3) = 200 THEN
    _ECHO "POKE PASS"
ELSE
    _ECHO "POKE FAIL: "; arr(1); " "; arr(3)
END IF

SYSTEM
