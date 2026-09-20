$CONSOLE:ONLY
canvas& = _NEWIMAGE(10, 10, 32)
_DEST canvas&
PSET (5, 5), _RGB(255, 0, 0)
_CLIPBOARDIMAGE = canvas&
pasted& = _CLIPBOARDIMAGE
IF pasted& < -1 THEN
    _SOURCE pasted&
    c = POINT(5, 5)
    IF c = _RGB(255, 0, 0) THEN
        _ECHO "PASS"
    ELSE
        _ECHO "FAIL"; c
    END IF
ELSE
    _ECHO "NOIMAGE"
END IF
SYSTEM
