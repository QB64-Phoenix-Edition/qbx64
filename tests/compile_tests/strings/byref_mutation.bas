$CONSOLE:ONLY
OPTION _EXPLICIT

' Verify that STRING parameters are passed by value (DString copy semantics).
' Mutations inside the sub do NOT affect the caller.

SUB AppendBang (BYVAL s AS STRING)
    s = s + "!"
    PRINT s
END SUB

SUB DoubleIt (BYVAL s AS STRING)
    s = s + s
    PRINT s
END SUB

DIM a AS STRING
a = "hello"
CALL AppendBang(a)
PRINT a

a = "go"
CALL DoubleIt(a)
PRINT a

SYSTEM
