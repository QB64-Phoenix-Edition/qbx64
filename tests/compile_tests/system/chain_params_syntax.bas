ON ERROR GOTO Handler
p$ = "arg1 arg2 " + CHR$(34) + "arg 3" + CHR$(34)
CHAIN "nonexistent_target_12345.exe", p$
_ECHO "UNREACHABLE"
SYSTEM

Handler:
_ECHO "CAUGHT ERROR: "; ERR
SYSTEM
