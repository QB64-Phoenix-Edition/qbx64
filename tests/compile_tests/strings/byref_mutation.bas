$CONSOLE:ONLY
OPTION _EXPLICIT

' Verify that STRING parameters are passed by value (DString copy semantics).
' Mutations inside the sub do NOT affect the caller.

SUB AppendBang (BYVAL s AS STRING)
    s = s + "!"
    _ECHO s
END SUB

SUB DoubleIt (BYVAL s AS STRING)
    s = s + s
    _ECHO s
END SUB

DIM a AS STRING
a = "hello"
CALL AppendBang(a)
_ECHO a

a = "go"
CALL DoubleIt(a)
_ECHO a

SYSTEM
