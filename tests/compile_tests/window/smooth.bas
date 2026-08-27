$Console:Only
Dim s As Integer
s = _Smooth()
If s <> 0 Then Print "FAIL 1 ": System 1
_FullScreen _SquarePixels, _Smooth
s = _Smooth()
If s <> -1 Then Print "FAIL 2 " + Str$(s): System 1
_FullScreen _SquarePixels, 0
s = _Smooth()
If s <> 0 Then Print "FAIL 3 " + Str$(s): System 1
Print "PASS"
System 0
