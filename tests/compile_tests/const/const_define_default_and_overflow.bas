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

' Test 5: DEFINT consulted, but widens to LONG and INTEGER64 if value exceeds type range
DEFINT A-Z
CONST DEFINT_WIDEN_TO_LONG = 70000
_ECHO DEFINT_WIDEN_TO_LONG

CONST DEFINT_WIDEN_TO_INT64 = 5000000000
_ECHO DEFINT_WIDEN_TO_INT64 > 4000000000&&

' Test 6: DEFDBL consulted for CONST
DEFDBL A-Z
CONST DBL_VAL = 10
_ECHO DBL_VAL

' Test 7: _DEFINE unsigned byte consulted, but widens if value exceeds 255
_DEFINE A-Z AS _UNSIGNED _BYTE
CONST UBYTE_WIDEN = 1000
_ECHO UBYTE_WIDEN

SYSTEM
