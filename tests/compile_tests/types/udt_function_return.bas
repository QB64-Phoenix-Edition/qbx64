$Console:Only
_Define A-Z As Long
Option _Explicit

' Test three styles of returning a UDT from a function.

Type Qux
    alpha As Long
    beta As String
End Type

' Style 1: assign to a local variable, then return it
Function foo() As Qux
    Dim zeta As Qux
    zeta.alpha = 1
    zeta.beta = "one"
    foo = zeta
End Function

' Style 2: assign directly via the function return variable's fields
Function bar() As Qux
    bar.alpha = 2
    bar.beta = "two"
End Function

' Style 3: brace-initializer list on the return variable
Function baz() As Qux
    baz = {3, "three"}
End Function

' Assign result to a variable first, then access fields — function called once each.
Dim gamma As Qux

gamma = foo
_Echo gamma.alpha; gamma.beta

gamma = bar
_Echo gamma.alpha; gamma.beta

' We should get the same output twice and baz() is called 4 times
_Echo baz.alpha; baz.beta
_Echo baz().alpha; baz().beta

System
