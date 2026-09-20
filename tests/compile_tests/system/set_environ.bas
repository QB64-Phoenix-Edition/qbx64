$CONSOLE:ONLY
ON ERROR GOTO ehandler

'Test setting with =
ENVIRON "FOO=BAR"
_ECHO ENVIRON$("FOO")


'Test settings with space
ENVIRON "VAR VAL"
_ECHO ENVIRON$("VAR")


'Test setting value with spaces with = separator
ENVIRON "ABC=DEF GHI"
_ECHO ENVIRON$("ABC")


'Test setting value with spaces with space separator
ENVIRON "JKL MNO PQR"
_ECHO ENVIRON$("JKL")


'Test overwriting existing
ENVIRON "X=XY"
ENVIRON "X=ZZZ"
_ECHO ENVIRON$("X")


'Test unset variable with = separator
ENVIRON "NAME=LUKE"
ENVIRON "NAME="
_ECHO "["; ENVIRON$("NAME"); "]"


'Test unset variable with space separator
ENVIRON "TEXT BOO"
ENVIRON "TEXT "
_ECHO "["; ENVIRON$("TEXT"); "]"

'Test no separator
ENVIRON "NOSEP"

SYSTEM

ehandler:
_ECHO "Error"; ERR; "line"; _ERRORLINE
RESUME NEXT
