$CONSOLE:ONLY
$IF WIN THEN
    SHELL "echo shell_dontwait > qbx_shell_test.tmp", _DONTWAIT
    _DELAY 1
    IF _FILEEXISTS("qbx_shell_test.tmp") THEN KILL "qbx_shell_test.tmp"
$ELSE
    SHELL "echo shell_dontwait > /tmp/qbx_shell_test.txt", _DONTWAIT
    _DELAY 1
    IF _FILEEXISTS("/tmp/qbx_shell_test.txt") THEN KILL "/tmp/qbx_shell_test.txt"
$END IF
_ECHO "PASS"
SYSTEM
