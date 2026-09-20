$CONSOLE:ONLY

_ECHO "RGB functions forward"
_ECHO "Grey, max alpha: "; HEX$(_RGB32(127))
_ECHO "Grey, half alpha: "; HEX$(_RGB32(127, 127))
_ECHO "Grey, max alpha: "; HEX$(_RGB32(127, 127, 127))
_ECHO "Grey, half alpha: "; HEX$(_RGB32(127, 127, 127, 127))

c~& = _RGBA32(80, 128, 160, 32)
_ECHO
_ECHO "RGB functions backward _RGBA32(80, 128, 160, 32)"
_ECHO "Red..:"; _RED32(c~&)
_ECHO "Green:"; _GREEN32(c~&)
_ECHO "Blue.:"; _BLUE32(c~&)
_ECHO "Alpha:"; _ALPHA32(c~&)

_ECHO
_ECHO "HSB functions forward"
_ECHO "Red, max alpha: "; HEX$(_HSB32(0, 100, 100))
_ECHO "Red, half alpha: "; HEX$(_HSBA32(0, 100, 100, 50))
_ECHO "Midgreen, max alpha: "; HEX$(_HSB32(120, 75, 75))
_ECHO "Midgreen, 3/4 alpha: "; HEX$(_HSBA32(120, 75, 75, 75))

c~& = _HSBA32(90, 75, 65, 55)
_ECHO
_ECHO "HSB functions backward _HSBA32(90, 75, 65, 55)"
_ECHO "Hue.......:"; CINT(_HUE32(c~&))
_ECHO "Saturation:"; CINT(_SATURATION32(c~&))
_ECHO "Brightness:"; CINT(_BRIGHTNESS32(c~&))
_ECHO "Alpha.....:"; CINT(_ALPHA32(c~&) / 255 * 100)

SYSTEM

