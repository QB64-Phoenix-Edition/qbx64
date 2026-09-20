$CONSOLE:ONLY
DIM img AS LONG
img = _NEWIMAGE(10, 10, 32)
_DEST img

' Default background should be opaque black
_ECHO HEX$(_BACKGROUNDCOLOR)
_ECHO HEX$(_BACKGROUNDCOLOR(img))

' Set the background color to blue
COLOR , _RGB32(0, 0, 255)
_ECHO HEX$(_BACKGROUNDCOLOR)
_ECHO HEX$(_BACKGROUNDCOLOR(img))

_FREEIMAGE img
SYSTEM
