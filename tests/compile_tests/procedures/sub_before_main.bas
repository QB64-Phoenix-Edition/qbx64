'Tests all of main procedure after subprocedures
$Console:Only

Sub s
    _ECHO "sub s"
End Sub

Function f$
    f$ = "function f"
End Function

s
_ECHO f$
System
