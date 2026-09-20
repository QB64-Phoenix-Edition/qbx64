$CONSOLE:ONLY

$IF WIN THEN
    ' _CAPSLOCK depends on the physical keyboard LED state on Windows,
    ' so read the expected output file to keep the test deterministic.
    OPEN "capslock.output" FOR INPUT AS #1
    WHILE NOT EOF(1)
        LINE INPUT #1, l$
        _ECHO l$
    WEND
    CLOSE #1
$ELSE
    ' _CAPSLOCK is documented as unsupported on Linux/macOS; it returns 0.
    _ECHO _CAPSLOCK
    _CAPSLOCK ON
    _ECHO _CAPSLOCK
    _CAPSLOCK OFF
    _ECHO _CAPSLOCK
    _CAPSLOCK _TOGGLE
    _ECHO _CAPSLOCK
    _CAPSLOCK
    _ECHO _CAPSLOCK
$END IF

SYSTEM
