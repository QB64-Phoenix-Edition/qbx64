$Console:Only
Dim img As Long
img = _NewImage(10, 10, 32)
_Dest img
_Source img

Line (0, 0)-(9, 9), _RGB32(255, 0, 0), BF
Line (2, 2)-(7, 7), _RGB32(0, 255, 0), BF

Dim c1 As _Unsigned Long, c2 As _Unsigned Long
c1 = Point(1, 1)
c2 = Point(5, 5)

If c1 <> _RGB32(255, 0, 0) Then Print "FAIL 1": System 1
If c2 <> _RGB32(0, 255, 0) Then Print "FAIL 2": System 1

' Apply alpha to all
_SetAlpha 128, , img
c1 = Point(1, 1)
If c1 <> _RGBA32(255, 0, 0, 128) Then Print "FAIL 3 " + Hex$(c1): System 1

' Apply alpha to green only
_SetAlpha 64, _RGBA32(0, 255, 0, 128), img
c2 = Point(5, 5)
If c2 <> _RGBA32(0, 255, 0, 64) Then Print "FAIL 4 " + Hex$(c2): System 1

' Apply alpha to range
_SetAlpha 200, _RGBA32(255, 0, 0, 0) TO _RGBA32(255, 0, 0, 255), img
c1 = Point(1, 1)
If c1 <> _RGBA32(255, 0, 0, 200) Then _Echo "FAIL 5 " + Hex$(c1): System 1

_Echo "PASS"
System 0
