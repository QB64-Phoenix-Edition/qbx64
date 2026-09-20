'Tests all of main procedure before subprocedures
$Console:Only

s
_ECHO f$
System

Sub s
    _ECHO "sub s"
End Sub

Function f$
    f$ = "function f"
End Function
