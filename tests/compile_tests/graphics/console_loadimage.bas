$CONSOLE:ONLY
CHDIR _STARTDIR$

l = _LOADIMAGE("./foobar.bmp", 32)

IF l < -1 THEN
    _ECHO "Image loaded"
ELSE
    _ECHO "Image load failed"
END IF
_ECHO _HEIGHT(l)
_ECHO _WIDTH(l)
_FREEIMAGE l
SYSTEM
