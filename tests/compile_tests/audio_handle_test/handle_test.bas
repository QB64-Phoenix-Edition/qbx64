Option _Explicit
$Console
$ScreenHide
_Dest _Console

' Try to open a non-existent file
Dim handle As Long

handle = _SndOpen("dummy.flac")
If handle > 0 Then
    Print "Handle Valid!"
Else
    Print "This failure was expected!"
End If


handle = _SndCopy(handle)
If handle > 0 Then
    Print "Handle Valid!"
Else
    Print "So was this!"
End If

System
