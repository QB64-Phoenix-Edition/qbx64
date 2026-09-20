$CONSOLE:ONLY
DIM h AS LONG
h = _NEWIMAGE(320, 200, 32)
_ECHO "NewImage handle valid:"; (h < -1)
_ECHO "Width:"; _WIDTH(h)
_ECHO "Height:"; _HEIGHT(h)
_FREEIMAGE h
_ECHO "NewImage OK"
SYSTEM
