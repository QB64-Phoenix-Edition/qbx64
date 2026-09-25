$CONSOLE:ONLY
OPTION _EXPLICIT

ON ERROR GOTO TrapError

DIM SHARED sideEffect AS INTEGER
FUNCTION GetPort% ()
    sideEffect = sideEffect + 1
    GetPort% = &H60
END FUNCTION

DIM portValue AS INTEGER
portValue = INP(GetPort%())
_ECHO "FAIL: did not raise Error 80"
SYSTEM 1

TrapError:
IF ERR = 80 AND sideEffect = 1 THEN
    _ECHO "PASS"
    SYSTEM
END IF
_ECHO "FAIL: unexpected error"; ERR
SYSTEM 1
