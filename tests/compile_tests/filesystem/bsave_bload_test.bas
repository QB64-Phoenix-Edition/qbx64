DIM a(1 TO 10) AS LONG
FOR i = 1 TO 10
    a(i) = i * 100
NEXT

BSAVE "test_bsave.bin", a()
DIM b(1 TO 10) AS LONG
BLOAD "test_bsave.bin", b()

FOR i = 1 TO 10
    IF a(i) <> b(i) THEN
        _ECHO "FAILED: ", i, a(i), b(i)
        SYSTEM 1
    END IF
NEXT

' Clean up
KILL "test_bsave.bin"
_ECHO "PASS"
SYSTEM
