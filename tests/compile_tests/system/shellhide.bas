
$Console:Only
Dim e As Integer
e = _ShellHide("echo Hello")
If e <> 0 Then Print "FAIL 1": System 1
_ShellHide "echo Hello"
Print "PASS"
System 0
