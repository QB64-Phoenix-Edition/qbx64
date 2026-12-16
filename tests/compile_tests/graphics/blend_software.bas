$CONSOLE:ONLY
OPTION _EXPLICIT

DIM sourceImage AS LONG, targetImage AS LONG, scaledImage AS LONG
DIM singleSource AS LONG, singleTarget AS LONG
sourceImage = _NEWIMAGE(4, 4, 32)
targetImage = _NEWIMAGE(4, 4, 32)
scaledImage = _NEWIMAGE(8, 8, 32)
singleSource = _NEWIMAGE(1, 1, 32)
singleTarget = _NEWIMAGE(1, 1, 32)

_DEST sourceImage
_SOURCE sourceImage
_ECHO "fresh " + HEX$(POINT(1, 1))
LINE(0, 0) - (3, 3), _RGBA32(0, 0, 255, 128), BF
_ECHO "line " + HEX$(POINT(1, 1))

_DEST targetImage
_SOURCE targetImage
CLS, _RGB32(255, 0, 0)
_PUTIMAGE, sourceImage, targetImage
_ECHO "line then whole image " + HEX$(POINT(1, 1))

_DEST sourceImage
_SOURCE sourceImage
CLS, 0
PSET (1, 1), _RGBA32(0, 0, 255, 127)
_ECHO "alpha 127 " + HEX$(POINT(1, 1))
CLS, _RGBA32(32, 96, 160, 64)
PSET (1, 1), _RGBA32(224, 64, 16, 96)
_ECHO "partial over partial " + HEX$(POINT(1, 1))

CLS, _RGB32(255, 0, 0)
PSET (1, 1), _RGBA32(0, 0, 1, 0)
_ECHO "alpha zero " + HEX$(POINT(1, 1))
CLS, _RGBA32(0, 0, 255, 128)
_DONTBLEND
PSET (0, 0), _RGBA32(0, 0, 1, 0)
_ECHO "raw alpha zero " + HEX$(POINT(0, 0))
_BLEND
PSET (3, 3), _RGB32(0, 200, 0)

_DEST targetImage
_SOURCE targetImage
CLS, _RGB32(255, 0, 0)
_PUTIMAGE, sourceImage, targetImage
_ECHO "whole image " + HEX$(POINT(0, 0)) + " " + HEX$(POINT(1, 1)) + " " + HEX$(POINT(3, 3))
CLS, _RGB32(255, 0, 0)
_PUTIMAGE (0, 0), sourceImage, targetImage
_ECHO "positioned image " + HEX$(POINT(1, 1))

_DEST scaledImage
_SOURCE scaledImage
CLS, _RGB32(255, 0, 0)
_PUTIMAGE (0, 0) - (7, 7), sourceImage, scaledImage
_ECHO "scaled image " + HEX$(POINT(3, 3))

_DEST targetImage
_SOURCE targetImage
_DONTBLEND sourceImage
CLS, _RGB32(255, 0, 0)
_PUTIMAGE, sourceImage, targetImage
_ECHO "source disables blend " + HEX$(POINT(0, 0)) + " " + HEX$(POINT(1, 1))
_BLEND sourceImage
_DONTBLEND targetImage
CLS, _RGB32(255, 0, 0)
_PUTIMAGE (0, 0), sourceImage, targetImage
_ECHO "destination disables blend " + HEX$(POINT(0, 0)) + " " + HEX$(POINT(1, 1))

CLS 0, _RGBA32(0, 0, 255, 128), singleSource
CLS 0, _RGB32(255, 0, 0), singleTarget
_PUTIMAGE, singleSource, singleTarget
_SOURCE singleTarget
_ECHO "single pixel image " + HEX$(POINT(0, 0))
SYSTEM
