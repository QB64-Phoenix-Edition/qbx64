$CONSOLE:ONLY
DIM h AS LONG
h = _NEWIMAGE(320, 200, 32)
PRINT "NewImage handle valid:"; (h < -1)
PRINT "Width:"; _WIDTH(h)
PRINT "Height:"; _HEIGHT(h)
_FREEIMAGE h
PRINT "NewImage OK"
