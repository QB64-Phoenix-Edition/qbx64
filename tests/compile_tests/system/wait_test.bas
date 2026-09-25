$CONSOLE:ONLY
OPTION _EXPLICIT

ON ERROR GOTO TrapError

DIM SHARED sideEffect AS INTEGER
FUNCTION GetVal% (v AS INTEGER)
    sideEffect = sideEffect + v
    GetVal% = v
END FUNCTION

WAIT GetVal%(1), GetVal%(2), GetVal%(4)
_ECHO "FAIL: did not raise Error 80"
SYSTEM 1

TrapError:
IF ERR = 80 AND sideEffect = 7 THEN
    _ECHO "PASS"
    SYSTEM
END IF
_ECHO "FAIL: unexpected error"; ERR
SYSTEM 1
