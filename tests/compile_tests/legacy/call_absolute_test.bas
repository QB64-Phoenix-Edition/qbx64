$CONSOLE:ONLY
' CALL ABSOLUTE is a legacy DOS statement that accesses computer interrupt registers.
' In QBX64 it is accepted for compatibility but is a no-op on modern platforms.
CALL ABSOLUTE(100)
_ECHO "PASS"
SYSTEM
