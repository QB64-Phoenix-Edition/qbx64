$CONSOLE:ONLY
OPTION _EXPLICIT

ON ERROR GOTO TrapError

DIM SHARED sideEffect AS INTEGER
FUNCTION GetPort% ()
    sideEffect = sideEffect + 1
    GetPort% = &H3C8
END FUNCTION

FUNCTION GetData% ()
    sideEffect = sideEffect + 10
    GetData% = 0
END FUNCTION

OUT GetPort%(), GetData%()
_ECHO "FAIL: did not raise Error 80"
SYSTEM 1

TrapError:
IF ERR = 80 AND sideEffect = 11 THEN
    _ECHO "PASS"
    SYSTEM
END IF
_ECHO "FAIL: unexpected error"; ERR
SYSTEM 1
