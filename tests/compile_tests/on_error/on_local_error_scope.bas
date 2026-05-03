$CONSOLE:ONLY

' Verify ON _LOCAL ERROR semantics: the handler is automatically restored
' when the procedure that installed it returns.
' After TestSub returns, the module-level ON ERROR handler must be active again.

ON ERROR GOTO moduleHandler

PRINT "before TestSub call"
TestSub
PRINT "after TestSub call"

' This error should be caught by the module-level handler (local was auto-restored).
ERROR 5
PRINT "after module error, err="; ERR

SYSTEM

moduleHandler:
PRINT "moduleHandler caught err="; ERR
RESUME NEXT

SUB TestSub
    ON _LOCAL ERROR GOTO localHandler
    PRINT "inside TestSub before error"
    ERROR 7
    PRINT "inside TestSub after error, err="; ERR
    EXIT SUB

    localHandler:
    PRINT "localHandler caught err="; ERR
    RESUME NEXT
END SUB
