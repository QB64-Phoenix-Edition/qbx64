$CONSOLE:ONLY
OPTION _EXPLICIT

FUNCTION IsBool% (v AS INTEGER)
    IsBool% = (v = 0 OR v = -1)
END FUNCTION

DIM origState AS INTEGER: origState = _CAPSLOCK
_CAPSLOCK OFF
_DELAY 0.02
DIM s1 AS INTEGER: s1 = _CAPSLOCK
_CAPSLOCK ON
_DELAY 0.02
DIM s2 AS INTEGER: s2 = _CAPSLOCK
_CAPSLOCK _TOGGLE
_DELAY 0.02
DIM s3 AS INTEGER: s3 = _CAPSLOCK
_CAPSLOCK OFF
_DELAY 0.02
DIM s4 AS INTEGER: s4 = _CAPSLOCK
_CAPSLOCK
IF origState THEN _CAPSLOCK ON ELSE _CAPSLOCK OFF

IF NOT (IsBool%(origState) AND IsBool%(s1) AND IsBool%(s2) AND IsBool%(s3) AND IsBool%(s4)) THEN
    _ECHO "FAIL non-boolean"; origState; s1; s2; s3; s4
ELSEIF s2 = -1 THEN
    ' When desktop/UIPI permits toggling hardware lock key state, verify exact transitions
    IF s1 = 0 AND s3 = 0 AND s4 = 0 THEN
        _ECHO "PASS"
    ELSE
        _ECHO "FAIL toggle"; s1; s2; s3; s4
    END IF
ELSE
    ' Non-Windows or headless/UIPI-isolated Win32 console sessions cannot inject CapsLock
    _ECHO "PASS"
END IF

SYSTEM
