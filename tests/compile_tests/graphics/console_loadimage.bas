$CONSOLE:ONLY
CHDIR _STARTDIR$

l = _LOADIMAGE("./foobar.bmp", 32)

IF l < -1 THEN
    PRINT "Image loaded"
ELSE
    PRINT "Image load failed"
END IF
PRINT _HEIGHT(l)
PRINT _WIDTH(l)
_FREEIMAGE l
SYSTEM
