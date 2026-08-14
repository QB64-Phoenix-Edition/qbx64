$CONSOLE:ONLY

' Test paletted image setup and palette builtins.
img& = _NEWIMAGE(32, 32, 9)
_DEST img&
_SOURCE img&

PRINT "pixelsize"; _PixelSize(img&)
PRINT "default7"; HEX$(_PaletteColor(7, img&))

_PALETTECOLOR 8, _RGB32(255, 0, 0), img&
PRINT "palette8"; HEX$(_PaletteColor(8, img&))

' Direct PALETTE statement on current image.
PALETTE 9, _RGB32(0, 255, 0)
PRINT "palette9"; HEX$(_PaletteColor(9, img&))

' PALETTE USING with a LONG array.
DIM pal&(15)
FOR i& = 0 TO 15
    pal&(i&) = _PaletteColor(i&, img&)
NEXT i&
pal&(1) = _RGB32(0, 0, 255)
PALETTE USING pal&(0)
PRINT "palette1using"; HEX$(_PaletteColor(1, img&))

' _CLEARCOLOR and _DEFAULTCOLOR getters.
PRINT "clearcolor"; _CLEARCOLOR(img&)
PRINT "defaultcolor"; _DEFAULTCOLOR(img&)

' _COPYPALETTE between images.
img2& = _NEWIMAGE(32, 32, 9)
_PALETTECOLOR 1, _RGB32(255, 255, 0), img2&
_COPYPALETTE img&, img2&
PRINT "copied1"; HEX$(_PaletteColor(1, img2&))

SYSTEM
