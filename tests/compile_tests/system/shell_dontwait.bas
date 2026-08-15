$CONSOLE:ONLY
SHELL "echo shell_dontwait > /tmp/qbx_shell_test.txt", _DONTWAIT
_DELAY 1
PRINT "PASS"
SYSTEM
