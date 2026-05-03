$CONSOLE:ONLY

' ON _LOCAL ERROR GOTO is a QBX64 extension (PDS 7.1 compatibility).
' The handler label may live inside the same SUB/FUNCTION.
' The handler is automatically restored when the procedure exits.
TestLocalGoto
SYSTEM

SUB TestLocalGoto
	ON _LOCAL ERROR GOTO localHandler
	PRINT "before error"
	ERROR 9
	PRINT "after error, err="; ERR
	ON _LOCAL ERROR GOTO 0
	PRINT "handler cleared"
	EXIT SUB

	localHandler:
	PRINT "localHandler called, err="; ERR
	RESUME NEXT
END SUB
