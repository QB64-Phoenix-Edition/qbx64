$CONSOLE:ONLY
CONST TestColor~& = 4294964303
CONST MaxVal% = 100

SUB PrintColor (c AS _UNSIGNED LONG)
    _ECHO STR$(c)
END SUB

SUB AddToMax (v AS INTEGER)
    _ECHO STR$(v + 10)
END SUB

PrintColor TestColor
PrintColor TestColor~&
AddToMax MaxVal
AddToMax MaxVal%
SYSTEM
