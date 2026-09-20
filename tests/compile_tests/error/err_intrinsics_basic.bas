$CONSOLE:ONLY

' Test basic error intrinsics: _ERRORMESSAGE$, _ERRORFILE$
ON ERROR GOTO handler

' Trigger an explicit error (code 5 is "Illegal function call")
ERROR 5

handler:
    _ECHO "Error message (_ERRORMESSAGE$):"; _ERRORMESSAGE$
    _ECHO "Error message code 6:"; _ERRORMESSAGE$(6)
    SYSTEM

SYSTEM
