$CONSOLE:ONLY
OPTION _EXPLICIT

DIM canvas AS LONG, textImage AS LONG
canvas = _NEWIMAGE(32, 80, 32)
textImage = _NEWIMAGE(6, 5, 0)
_DEST canvas
_SOURCE canvas

CLS 0, _RGB32(0, 200, 0)
VIEW SCREEN(8, 8) - (15, 15)
CLS, _RGB32(48, 48, 48)
VIEW
_ECHO "active graphics viewport " + HEX$(POINT(1, 1)) + " " + HEX$(POINT(9, 9))

VIEW SCREEN(8, 8) - (15, 15)
CLS 1, _RGB32(0, 0, 200)
VIEW
_ECHO "graphics viewport " + HEX$(POINT(1, 1)) + " " + HEX$(POINT(9, 9))

VIEW SCREEN(8, 8) - (15, 15)
CLS 0, _RGB32(200, 0, 0)
VIEW
_ECHO "whole page " + HEX$(POINT(1, 1)) + " " + HEX$(POINT(9, 9))

VIEW PRINT 2 TO 3
CLS 2, _RGB32(0, 200, 0)
_ECHO "graphics text viewport " + HEX$(POINT(1, 1)) + " " + HEX$(POINT(1, 17)) + " " + HEX$(POINT(1, 33)) + " " + HEX$(POINT(1, 49))

CLS 0, 1, textImage
_DEST textImage
VIEW PRINT 2 TO 5
CLS 2, 4
_ECHO "text viewport " + CellHex(textImage, 1) + " " + CellHex(textImage, 2) + " " + CellHex(textImage, 5)
_ECHO "text cursor " + LTRIM$(STR$(CSRLIN))

LOCATE 3, 2
CLS 1, 6
_ECHO "text after CLS 1 " + CellHex(textImage, 3) + " " + LTRIM$(STR$(CSRLIN))

COLOR 7, 2
CLS
_ECHO "active text viewport " + CellHex(textImage, 1) + " " + CellHex(textImage, 2) + " " + CellHex(textImage, 5)
CLS 0, 3
_ECHO "whole text page " + CellHex(textImage, 1) + " " + CellHex(textImage, 5)
_ECHO "home cursor " + LTRIM$(STR$(CSRLIN))
SYSTEM

FUNCTION CellHex$ (img AS LONG, row AS LONG)
    DIM pixels AS _MEM
    pixels = _MEMIMAGE(img)
    CellHex$ = HEX$(_MEMGET (pixels, pixels.OFFSET + (row - 1) * _WIDTH(img) * 2, _UNSIGNED INTEGER))
    _MEMFREE pixels
END FUNCTION
