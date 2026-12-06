$CONSOLE:ONLY
OPTION _EXPLICIT
DIM SHARED lastErr AS LONG
ON ERROR GOTO err_handler

$CHECKING:OFF
DIM uninit AS _MEM
DIM v AS LONG
v = _MEMGET(uninit, 0, LONG)
_ECHO "off_err=" + LTRIM$(STR$(lastErr)) + " v=" + LTRIM$(STR$(v))
$CHECKING:ON

lastErr = 0
v = _MEMGET(uninit, 0, LONG)
_ECHO "on_err=" + LTRIM$(STR$(lastErr))
SYSTEM

err_handler:
lastErr = ERR
RESUME NEXT
