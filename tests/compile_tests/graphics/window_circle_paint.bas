$CONSOLE:ONLY
DIM img AS LONG: img = _NEWIMAGE(320, 200, 13)
_DEST img
_SOURCE img

' Test 1: CIRCLE and PAINT with WINDOW
WINDOW (0, 0)-(100, 100)
CIRCLE (50, 50), 20, 14
PAINT (50, 50), 12, 14
WINDOW

' Center is at (160, 100), should be fill color 12
' Background at (10, 10) should be 0
PRINT POINT(160, 100); POINT(10, 10);

' Test 2: VIEW and POINT
VIEW (50, 50)-(150, 150), 1, 9
' Relative point (10, 10) inside view should be fill color 1
PRINT POINT(10, 10);
' Out of bounds points relative to view should return -1
PRINT POINT(-5, 0); POINT(200, 200);

' Test 3: CIRCLE clipped to VIEW
CIRCLE (0, 0), 20, 15
VIEW
' Point outside view at physical (40, 40) should not have been drawn (0)
PRINT POINT(40, 40);

' Test 4: GET and PUT with WINDOW
WINDOW (0, 0)-(100, 100)
LINE (10, 10)-(20, 20), 15, BF
DIM p%(500)
GET (10, 10)-(20, 20), p%(0)
PUT (30, 30), p%(0), PSET
WINDOW

' (35, 35) in 0..100 maps to physical (112, 70), should be color 15
PRINT POINT(112, 70);

_FREEIMAGE img
SYSTEM
