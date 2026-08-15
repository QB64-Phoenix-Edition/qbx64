$ASSERTS:CONSOLE
_DEST _CONSOLE
ON ERROR GOTO handler
_ASSERT 1 = 2, "assert message"
PRINT "after"
SYSTEM
handler:
PRINT "caught"
RESUME NEXT
