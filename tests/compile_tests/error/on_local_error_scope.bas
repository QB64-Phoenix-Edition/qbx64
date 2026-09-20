$CONSOLE:ONLY

' Verify ON _LOCAL ERROR semantics: the handler is automatically restored
' when the procedure that installed it returns.
' After TestSub returns, the module-level ON ERROR handler must be active again.

ON ERROR GOTO moduleHandler

_ECHO "before TestSub call"
TestSub
_ECHO "after TestSub call"

' This error should be caught by the module-level handler (local was auto-restored).
ERROR 5
_ECHO "after module error, err="; ERR

SYSTEM

moduleHandler:
_ECHO "moduleHandler caught err="; ERR
RESUME NEXT

SUB TestSub
    ON _LOCAL ERROR GOTO localHandler
    _ECHO "inside TestSub before error"
    ERROR 7
    _ECHO "inside TestSub after error, err="; ERR
    EXIT SUB

    localHandler:
    _ECHO "localHandler caught err="; ERR
    RESUME NEXT
END SUB
