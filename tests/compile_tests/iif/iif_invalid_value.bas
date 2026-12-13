$CONSOLE:ONLY
DIM a AS INTEGER, b AS INTEGER
_ECHO _IIF(-1, "text", 2)
_ECHO _OFFSET(_IIF(-1, a, b))
_ECHO VARPTR(_IIF(-1, a, b))
_ECHO VARPTR$(_IIF(-1, a, b))
_ECHO _OFFSET(a + b)
CALL _OFFSET(_IIF(-1, a, b))
_ECHO _OFFSET(NewRecord().value)
SYSTEM

TYPE AddrRecord
    value AS INTEGER
END TYPE

FUNCTION NewRecord AS AddrRecord
END FUNCTION
