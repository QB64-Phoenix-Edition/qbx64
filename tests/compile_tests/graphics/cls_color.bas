$CONSOLE:ONLY
OPTION _EXPLICIT

DIM canvas AS LONG, panel AS LONG, indexedImage AS LONG
DIM pixels AS _MEM
DIM blueByte AS _UNSIGNED _BYTE, greenByte AS _UNSIGNED _BYTE, redByte AS _UNSIGNED _BYTE, alphaByte AS _UNSIGNED _BYTE
DIM SHARED clearTarget AS LONG
DIM SHARED callOrder AS STRING

canvas = _NEWIMAGE(8, 8, 32)
panel = _NEWIMAGE(8, 8, 32)
indexedImage = _NEWIMAGE(8, 8, 256)
_DEST canvas
_SOURCE canvas

CLS, _RGB32(48, 48, 48)
_ECHO "gray " + HEX$(POINT(1, 1))
LINE(0, 0) - (7, 7), _RGB32(0, 200, 0), BF
CLS, _RGB32(0, 0, 200)
_ECHO "blue " + HEX$(POINT(1, 1))

COLOR, _RGB32(18, 52, 86)
_BLEND
CLS, _RGBA32(&H11, &H22, &H33, &H80)
_ECHO "ARGB " + HEX$(POINT(1, 1))
pixels = _MEMIMAGE(canvas)
blueByte = _MEMGET (pixels, pixels.OFFSET, _UNSIGNED _BYTE)
greenByte = _MEMGET (pixels, pixels.OFFSET + 1, _UNSIGNED _BYTE)
redByte = _MEMGET (pixels, pixels.OFFSET + 2, _UNSIGNED _BYTE)
alphaByte = _MEMGET (pixels, pixels.OFFSET + 3, _UNSIGNED _BYTE)
_ECHO "BGRA " + HEX$(blueByte) + " " + HEX$(greenByte) + " " + HEX$(redByte) + " " + HEX$(alphaByte)
_MEMFREE pixels
CLS, 1
_ECHO "transparent blue " + HEX$(POINT(1, 1))
CLS, 0
_ECHO "explicit zero " + HEX$(POINT(1, 1))
_ECHO "saved background " + HEX$(_BACKGROUNDCOLOR)
CLS
_ECHO "omitted color " + HEX$(POINT(1, 1))
COLOR, 0
CLS
_ECHO "transparent background " + HEX$(POINT(1, 1))

clearTarget = panel
CLS RecordMethod, RecordColor, RecordTarget
_ECHO "operand order " + callOrder
IF _DEST = canvas AND _SOURCE = canvas THEN _ECHO "active images retained"
_SOURCE panel
_ECHO "explicit target " + HEX$(POINT(1, 1))
CLS,, panel
_ECHO "target default " + HEX$(POINT(1, 1))

CLS 0, 250, indexedImage
_SOURCE indexedImage
_ECHO "palette index " + LTRIM$(STR$(POINT(1, 1)))

ON ERROR GOTO ClearError
CLS 3
CLS 0, 256, indexedImage
CLS 0, 1, -999999
_ECHO "indexed image after errors " + LTRIM$(STR$(POINT(1, 1)))
IF _DEST = canvas THEN _ECHO "destination retained after errors"
SYSTEM

ClearError:
_ECHO "error " + LTRIM$(STR$(ERR))
RESUME NEXT

FUNCTION RecordMethod AS LONG
    callOrder = callOrder + "M"
    RecordMethod = 0
END FUNCTION

FUNCTION RecordColor AS _UNSIGNED LONG
    callOrder = callOrder + "C"
    RecordColor = _RGBA32(&H44, &H55, &H66, &H77)
END FUNCTION

FUNCTION RecordTarget AS LONG
    callOrder = callOrder + "D"
    RecordTarget = clearTarget
END FUNCTION
