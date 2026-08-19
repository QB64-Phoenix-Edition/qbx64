$CONSOLE:ONLY
DIM img1 AS LONG, img2 AS LONG

PRINT "_KEEPBACKGROUND ="; _KEEPBACKGROUND
PRINT "_ONLYBACKGROUND ="; _ONLYBACKGROUND
PRINT "_FILLBACKGROUND ="; _FILLBACKGROUND

img1 = _NEWIMAGE(80, 20, 32)
img2 = _NEWIMAGE(80, 20, 32)

_DEST img1
PRINT "Initial _PRINTMODE ="; _PRINTMODE
PRINT "Initial _PRINTMODE(img1) ="; _PRINTMODE(img1)
PRINT "Initial _PRINTMODE(img2) ="; _PRINTMODE(img2)

_PRINTMODE _KEEPBACKGROUND
PRINT "After _PRINTMODE _KEEPBACKGROUND:"; _PRINTMODE
PRINT "_PRINTMODE(img1) ="; _PRINTMODE(img1); "_PRINTMODE(img2) ="; _PRINTMODE(img2)

_PRINTMODE _ONLYBACKGROUND, img2
PRINT "After _PRINTMODE _ONLYBACKGROUND, img2:"
PRINT "_PRINTMODE(img1) ="; _PRINTMODE(img1); "_PRINTMODE(img2) ="; _PRINTMODE(img2)

_PRINTMODE _FILLBACKGROUND
PRINT "After _PRINTMODE _FILLBACKGROUND:"; _PRINTMODE

' Verify pixel rendering in different print modes
' Fill img1 with red
_DEST img1
LINE (0, 0)-(79, 19), _RGB32(255, 0, 0), BF

' Mode 1: _KEEPBACKGROUND - only foreground drawn (green), background unchanged (red)
_PRINTMODE _KEEPBACKGROUND, img1
COLOR _RGB32(0, 255, 0), _RGB32(0, 0, 255)
_PRINTSTRING (0, 0), "A", img1
' Letter 'A' has foreground at (3, 2) in standard 8x16 font, and background at (0, 0)
DIM p1 AS _UNSIGNED LONG, p2 AS _UNSIGNED LONG
_SOURCE img1
p1 = POINT(0, 0) ' should be background red since background is kept transparent
PRINT "Mode 1 (0,0) red kept:"; (p1 = _RGB32(255, 0, 0))

' Mode 2: _ONLYBACKGROUND - background drawn (blue), foreground glyph kept red
LINE (0, 0)-(79, 19), _RGB32(255, 0, 0), BF
_PRINTMODE _ONLYBACKGROUND, img1
_PRINTSTRING (0, 0), "A", img1
p1 = POINT(0, 0) ' should be blue
PRINT "Mode 2 (0,0) blue drawn:"; (p1 = _RGB32(0, 0, 255))

' Mode 3: _FILLBACKGROUND - both drawn
LINE (0, 0)-(79, 19), _RGB32(255, 0, 0), BF
_PRINTMODE _FILLBACKGROUND, img1
_PRINTSTRING (0, 0), "A", img1
p1 = POINT(0, 0) ' should be blue
PRINT "Mode 3 (0,0) blue drawn:"; (p1 = _RGB32(0, 0, 255))

' Test _COPYIMAGE copies _PRINTMODE
_PRINTMODE _KEEPBACKGROUND, img1
DIM img3 AS LONG
img3 = _COPYIMAGE(img1)
PRINT "_COPYIMAGE preserves printmode:"; (_PRINTMODE(img3) = _KEEPBACKGROUND)
_FREEIMAGE img3

_FREEIMAGE img1
_FREEIMAGE img2

PRINT "DONE"
SYSTEM
