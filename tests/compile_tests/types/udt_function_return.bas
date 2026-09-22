$Console:Only
_Define a-z As Long
Option _Explicit

' Test three styles of returning a UDT from a function.

Type Qux
    alpha As Long
    beta As String
End Type

' Style 1: assign to a local variable, then return it
Function foo() As Qux
    _Echo "In foo()"
    Dim zeta As Qux
    zeta.alpha = 1
    zeta.beta = "one"
    foo = zeta
End Function

' Style 2: assign directly via the function return variable's fields
Function bar() As Qux
    _Echo "In bar()"
    bar.alpha = 2
    bar.beta = "two"
End Function

' Style 3: brace-initializer list on the return variable
Function baz() As Qux
    _Echo "In baz()"
    baz = {3, "three"}
End Function

_Echo "Hello, world!"

' Assign result to a variable first, then access fields — function called once each.
Dim gamma As Qux

gamma = foo
_Echo gamma.alpha; gamma.beta

gamma = bar
_Echo gamma.alpha; gamma.beta

' Access fields directly on the call expression.
' Each field access is an independent expression evaluation, so baz() is
' called once per field — this is standard BASIC expression semantics.
gamma = baz
_Echo gamma.alpha; gamma.beta

System
