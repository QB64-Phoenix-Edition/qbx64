$CONSOLE:ONLY

' ON _LOCAL ERROR RESUME NEXT is a QBX64 extension (PDS 7.1 compatibility).
' Equivalent to ON ERROR RESUME NEXT, but the setting is procedure-scoped.
TestLocalResumeNext
SYSTEM

SUB TestLocalResumeNext
	ON _LOCAL ERROR RESUME NEXT
	ERROR 11
	_ECHO "survived error 11, err="; ERR
	ERROR 3
	_ECHO "survived error 3, err="; ERR
END SUB
