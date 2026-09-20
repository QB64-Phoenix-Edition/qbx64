$CONSOLE:ONLY
DIM src AS LONG, dst AS LONG
src = _NEWIMAGE(64, 64, 32)
dst = _NEWIMAGE(64, 64, 32)

_DEST src
LINE (0, 0)-(63, 63), _RGB32(255, 0, 0), BF
_DEST dst
LINE (0, 0)-(63, 63), _RGB32(0, 0, 0), BF

_MAPTRIANGLE (0, 0)-(63, 0)-(31, 63), src TO (0, 0)-(63, 0)-(31, 63), dst

_SOURCE dst
_ECHO "Pixel at (31, 20) is red:"; _RED32(POINT(31, 20)) = 255
_FREEIMAGE src
_FREEIMAGE dst
_ECHO "MapTriangle OK"
SYSTEM
