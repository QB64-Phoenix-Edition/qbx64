$CONSOLE:ONLY
$IF VERSION < 1.22.12 THEN
    $ERROR 'This requires the latest version of QB64-PE from https://github.com/QB64-Phoenix-Edition/QB64pe/releases/latest'
$END IF
$IF VERSION >= 1.22.12 THEN
    _ECHO "compatible"
$END IF
$IF VERSION >= 4.0.0 THEN
    _ECHO "v4 or newer"
$END IF
$IF VERSION <= 4.7.0 THEN
    _ECHO "up to 4.7.0"
$END IF
$IF _QB64PE_ THEN
    _ECHO "qb64pe preset"
$END IF
$LET USER_VER = 3.14.1
$IF USER_VER > 3.9.0 THEN
    _ECHO "user_ver higher"
$ELSE
    _ECHO "user_ver lower"
$END IF
$IF MY_CUSTOM_FLAG = UNDEFINED THEN
    _ECHO "custom flag undefined"
$END IF
$LET MY_CUSTOM_FLAG = 1
$IF MY_CUSTOM_FLAG = DEFINED THEN
    _ECHO "custom flag defined"
$END IF
SYSTEM
