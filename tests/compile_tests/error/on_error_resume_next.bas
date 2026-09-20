$CONSOLE:ONLY

' ON ERROR RESUME NEXT silently swallows errors and continues at the next statement.
ON ERROR RESUME NEXT
ERROR 5
_ECHO "survived error 5, err="; ERR
ERROR 13
_ECHO "survived error 13, err="; ERR
' After multiple errors ERR holds the last one
_ECHO "final err="; ERR
SYSTEM
