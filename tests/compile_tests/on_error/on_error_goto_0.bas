$CONSOLE:ONLY

' ON ERROR GOTO 0 disables all error handling and clears the handler history.
ON ERROR GOTO myHandler
ERROR 5
PRINT "after first error, err="; ERR
ON ERROR GOTO 0
' Verify state by using RESUME NEXT to survive a subsequent error
ON ERROR RESUME NEXT
ERROR 7
PRINT "after re-enable resume next, err="; ERR
SYSTEM

myHandler:
PRINT "handler called, err="; ERR
RESUME NEXT
