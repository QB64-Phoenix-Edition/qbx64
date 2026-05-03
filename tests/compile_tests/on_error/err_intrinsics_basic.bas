$CONSOLE:ONLY

' Test basic error intrinsics: _ERRORMESSAGE$, _ERROR$, _ERRORFILE$
ON ERROR GOTO handler

' Trigger an explicit error (code 5 is "Illegal function call")
ERROR 5

handler:
    PRINT "Error message (_ERRORMESSAGE$):"; _ERRORMESSAGE$
    PRINT "Error message (_ERROR$):"; _ERROR$
    PRINT "Error message code 6:"; _ERRORMESSAGE$(6)
    END

SYSTEM
