$CONSOLE:ONLY

' ON ERROR RESUME NEXT silently swallows errors and continues at the next statement.
ON ERROR RESUME NEXT
ERROR 5
PRINT "survived error 5, err="; ERR
ERROR 13
PRINT "survived error 13, err="; ERR
' After multiple errors ERR holds the last one
PRINT "final err="; ERR
SYSTEM
