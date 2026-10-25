$CONSOLE:ONLY

' Test 1: Constant promotion when evaluated value overflows INTEGER
CONST BIG_CHUNK = 1024 * 1024
_ECHO BIG_CHUNK

' Test 2: Unsuffixed string constant is STRING
CONST GREETING = "Hello from CONST"
_ECHO GREETING

' Test 3: Unsuffixed float constant is floating point
CONST PI_APPROX = 3.14159
_ECHO PI_APPROX > 3

' Test 4: _DEFINE A-Z AS LONG sets default type to LONG for unsuffixed numeric constants
_DEFINE A-Z AS LONG
CONST DEF_CHUNK = 1024 * 1024
_ECHO DEF_CHUNK

CONST SMALL_NUM = 42
_ECHO SMALL_NUM

REDIM arr(0 TO DEF_CHUNK - 1) AS _BYTE
_ECHO LBOUND(arr)
_ECHO UBOUND(arr) = 1048575

SYSTEM
