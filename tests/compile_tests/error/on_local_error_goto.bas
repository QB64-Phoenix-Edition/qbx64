$CONSOLE:ONLY

' ON LOCAL ERROR GOTO is a QBX64 extension (PDS 7.1 compatibility).
' The handler label may live inside the same SUB/FUNCTION.
' The handler is automatically restored when the procedure exits.
TestLocalGoto
SYSTEM

SUB TestLocalGoto
	ON LOCAL ERROR GOTO localHandler
	_ECHO "before error"
	ERROR 9
	_ECHO "after error, err="; ERR
	ON LOCAL ERROR GOTO 0
	_ECHO "handler cleared"
	EXIT SUB

	localHandler:
	_ECHO "localHandler called, err="; ERR
	RESUME NEXT
END SUB
