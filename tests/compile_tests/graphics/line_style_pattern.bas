$CONSOLE:ONLY
OPTION _EXPLICIT

DIM img AS LONG
img = _NEWIMAGE(64, 32, 32)
_DEST img
_SOURCE img
CLS , _RGB32(0, 0, 0)

' Alternating 16-bit style pattern &HAAAA (bits 1010101010101010 MSB first -> even x on, odd x off)
LINE (0, 4)-(15, 4), _RGB32(255, 255, 255), , &HAAAA
_ECHO "STYLE_0:"; _RED32(POINT(0, 4)); "STYLE_1:"; _RED32(POINT(1, 4)); "STYLE_2:"; _RED32(POINT(2, 4)); "STYLE_3:"; _RED32(POINT(3, 4))

' BF ignores style and fills solid
LINE (0, 8)-(15, 15), _RGB32(0, 255, 0), BF, &HAAAA
_ECHO "BF_INTERIOR:"; _GREEN32(POINT(5, 11)); "BF_EDGE:"; _GREEN32(POINT(1, 8))

_FREEIMAGE img
SYSTEM
