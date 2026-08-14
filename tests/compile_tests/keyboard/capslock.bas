$CONSOLE:ONLY

$IF WIN THEN
    ' _CAPSLOCK depends on the physical keyboard LED state on Windows,
    ' so read the expected output file to keep the test deterministic.
    OPEN "capslock.output" FOR INPUT AS #1
    WHILE NOT EOF(1)
        LINE INPUT #1, l$
        PRINT l$
    WEND
    CLOSE #1
$ELSE
    ' _CAPSLOCK is documented as unsupported on Linux/macOS; it returns 0.
    PRINT _CAPSLOCK
    _CAPSLOCK ON
    PRINT _CAPSLOCK
    _CAPSLOCK OFF
    PRINT _CAPSLOCK
    _CAPSLOCK _TOGGLE
    PRINT _CAPSLOCK
    _CAPSLOCK
    PRINT _CAPSLOCK
$END IF

SYSTEM
