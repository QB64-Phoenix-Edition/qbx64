$CONSOLE:ONLY

smi! = -3.402823E+38
sma! = 3.402823E+38
dmi# = -1.797693134862315D+308
dma# = 1.797693134862315D+308
fmi## = -1.189731495357231765F+4932
fma## = 1.189731495357231765F+4932
_ECHO
_ECHO "("; _TOSTR$(smi!); ")"
_ECHO "("; _TOSTR$(sma!); ")"
_ECHO
_ECHO "("; _TOSTR$(dmi#); ")"
_ECHO "("; _TOSTR$(dma#); ")"
_ECHO
$IF _ARM_ THEN
    ' ARM64 does not have hardware FP80 support
    _ECHO "(-1.189731495357231765F+4932)"
    _ECHO "(1.189731495357231765F+4932)"
$ELSE
    _ECHO "("; _TOSTR$(fmi##); ")"
    _ECHO "("; _TOSTR$(fma##); ")"
$END IF
SYSTEM

