'Tests GOTO and GOSUB behave as expected
$Console:Only

label1:
s
GoTo skip

top:
t
Return

Sub s
    _ECHO "Start"
    GoSub s_g
    Exit Sub

    s_g:
    _ECHO "Start's gosub"
    Return
End Sub

skip:
If x = 0 Then
    x = 1
    GoTo label1
End If

Sub t
    _ECHO "Top"
End Sub

GoSub top
GoSub bottom
_ECHO "End"
System

bottom:
_ECHO "Bottom"
Return
