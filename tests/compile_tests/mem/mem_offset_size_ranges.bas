$CONSOLE:ONLY
OPTION _EXPLICIT
DIM SHARED lastErr AS LONG
DIM x AS LONG, result AS LONG
DIM nullAddress AS _OFFSET, lastAddress AS _UNSIGNED _OFFSET
DIM m AS _MEM

lastAddress = &HFFFFFFFFFFFFFFFF~&&
ON ERROR GOTO CaptureError
lastErr = 0
m = _MEM(nullAddress, 1)
_ECHO "Null range " + LTRIM$(STR$(lastErr))
lastErr = 0
m = _MEM(lastAddress, 2)
_ECHO "Wrapped range " + LTRIM$(STR$(lastErr))
lastErr = 0
m = _MEM(_OFFSET(x), -1)
_ECHO "Negative count " + LTRIM$(STR$(lastErr))
lastErr = 0
m = _MEM(_OFFSET(x), &H8000000000000000~&&)
_ECHO "Unsigned overflow " + LTRIM$(STR$(lastErr))
lastErr = 0
m = _MEM(_OFFSET(x), 9223372036854775808.0#)
_ECHO "Floating overflow " + LTRIM$(STR$(lastErr))

m = _MEM(_OFFSET(x), LEN(x))
lastErr = 0
result = _MEMGET (m, m.OFFSET + 1, LONG)
_ECHO "Read beyond view " + LTRIM$(STR$(lastErr))
_MEMFREE m
ON ERROR GOTO 0

$CHECKING:OFF
m = _MEM(lastAddress, 2)
$CHECKING:ON
IF _MEMEXISTS(m) THEN SYSTEM 1
_ECHO "Unchecked invalid view stayed uninitialized"
SYSTEM

CaptureError:
lastErr = ERR
RESUME NEXT
