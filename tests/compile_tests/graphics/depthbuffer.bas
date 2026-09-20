$Console:Only

dest = _NEWIMAGE(16, 16, 32)

redSrc = _NEWIMAGE(16, 16, 32)
_DEST redSrc
LINE (0, 0)-(15, 15), _RGB32(255, 0, 0), BF

blueSrc = _NEWIMAGE(16, 16, 32)
_DEST blueSrc
LINE (0, 0)-(15, 15), _RGB32(0, 0, 255), BF

_DEST dest
_SOURCE dest

_DEPTHBUFFER ON, dest
_MAPTRIANGLE (0, 0)-(15, 0)-(0, 15), redSrc TO (-1, -1, -1)-(1, -1, -1)-(-1, 1, -1), dest
_MAPTRIANGLE (0, 0)-(15, 0)-(0, 15), blueSrc TO (-1, -1, -2)-(1, -1, -2)-(-1, 1, -2), dest
_ECHO "ON:"; HEX$(POINT(8, 8))

_DEPTHBUFFER OFF, dest
_MAPTRIANGLE (0, 0)-(15, 0)-(0, 15), redSrc TO (-1, -1, -1)-(1, -1, -1)-(-1, 1, -1), dest
_MAPTRIANGLE (0, 0)-(15, 0)-(0, 15), blueSrc TO (-1, -1, -2)-(1, -1, -2)-(-1, 1, -2), dest
_ECHO "OFF:"; HEX$(POINT(8, 8))
SYSTEM
