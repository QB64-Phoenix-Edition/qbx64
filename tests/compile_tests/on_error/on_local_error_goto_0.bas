$CONSOLE:ONLY

' ON _LOCAL ERROR GOTO 0 is a QBX64 extension (PDS 7.1 compatibility).
' Disables the active local error handler without clearing the global handler history stack.
TestLocalGoto0
SYSTEM

SUB TestLocalGoto0
	ON _LOCAL ERROR GOTO myHandler
	ERROR 6
	PRINT "handler fired, err="; ERR
	ON _LOCAL ERROR GOTO 0
	' Re-enable with RESUME NEXT to confirm the clear took effect
	ON ERROR RESUME NEXT
	ERROR 62
	PRINT "after clear, err="; ERR
	EXIT SUB

	myHandler:
	PRINT "myHandler called, err="; ERR
	RESUME NEXT
END SUB
